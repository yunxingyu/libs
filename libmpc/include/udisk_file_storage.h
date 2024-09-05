#pragma once

/**
 * @file udisk_file_storage.h
 * @author zhoukanghua(you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2024-08-27
 * 
 * @copyright Copyright (c) 2024
 * 
 */

#include "spin_lock.h"
#include "date_time.h"
#include "file_utils.h"
#include <mutex>
#include <fstream>
#include <iostream>
#include <ld_log.h>
#include <string>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/statvfs.h>
#include "ld_log.h"

#include <queue>
#include <thread>
#include <condition_variable>
#include <vector>

#define MJPGE_VIDEO_FILE "/mnt/mower_udisk/mjpge_video/mjpge_video_file"
#define MJPGE_VIDEO_PATH "/mnt/mower_udisk/mjpge_video"
#define MINUTE_VIO_DATA_SIZE    (15 * 400 * 1024)
#define TOTAL_VIO_DATA_SIZE     (MINUTE_VIO_DATA_SIZE * 60)

#pragma pack(push, 1)
#define VIO_DATA_PROTPCOL       "VIODATA"
typedef struct {
    uint8_t type;           // 类型
    uint64_t count;         // 计数
    uint64_t time_stamp;    // 时间戳 [us]
    uint32_t len;           // 长度
} VioDataHead;
#pragma pack(pop)

#define MAX_VIO_DATA_SIZE       (400 * 1024 * 4)
#define VIO_BUFFER_SIZE         (MAX_VIO_DATA_SIZE + sizeof(VIO_DATA_PROTPCOL) + sizeof(VioDataHead))
#define VIO_BUFFER_LEN          (5)

template <typename T>
class ThreadSafeQueue {
public:
    void push(T data) {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        data_queue_.push(data);
        queue_cond_.notify_one();
    }

    bool pop(T& data) {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        queue_cond_.wait(lock, [this] { return !data_queue_.empty(); });
        data = data_queue_.front();
        data_queue_.pop();
        return true;
    }

    size_t size() {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        return data_queue_.size();
    }

private:
    std::queue<T> data_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_cond_;
};

class BufferPool {

public:
    BufferPool() {
        // 初始化缓冲区池
        for (int i = 0; i < pool_size_; i++) {
            buffer_pool_.push_back(std::make_pair(new uint8_t[buffer_size_], false));
            LOGW("buffer_pool address:%p", buffer_pool_.back().first);
        }
    }

    ~BufferPool() {
        // 清空缓冲区池并释放内存
        for (auto &buffer_pair : buffer_pool_) {
            delete[] buffer_pair.first;
            buffer_pair.first = nullptr;
        }
        buffer_pool_.clear();
    }

    uint8_t * GetBuffer() {
        std::lock_guard<std::mutex> lock(pool_mutex_);
        if (buffer_pool_.empty()) {
            throw std::runtime_error("Buffer pool is empty");
            return nullptr;
        }
        for (int i = 0; i < pool_size_; i++) {
            if (buffer_pool_[i].second == false) {
                buffer_pool_[i].second = true;
                return buffer_pool_[i].first;
            }
        }
        return nullptr;
    }

    void ReleaseBuffer(uint8_t *buffer_ptr) {
        std::lock_guard<std::mutex> lock(pool_mutex_);
        if (buffer_pool_.empty()) {
            throw std::runtime_error("Buffer pool is empty");
            return;
        }
        for (auto &buffer_pair : buffer_pool_) {
            if (buffer_pair.first == buffer_ptr) {
                buffer_pair.second = false;
            }
        }
    }

private:
    std::vector<std::pair<uint8_t*, bool>>    buffer_pool_;
    int buffer_size_               {VIO_BUFFER_SIZE};
    int pool_size_                 {VIO_BUFFER_LEN};
    std::mutex pool_mutex_;
};

class UdiskFileStorage {

public:
    ~UdiskFileStorage();
    static UdiskFileStorage *GetInstance();
    UdiskFileStorage(const UdiskFileStorage &UdiskFileStorage) = delete;
    UdiskFileStorage &operator=(const UdiskFileStorage &UdiskFileStorage) = delete;

    int UdiskDataWrite(uint8_t *data_ptr, int data_size, uint8_t type, uint64_t time_stamp);
private:
    UdiskFileStorage();
    bool CreateNewFile();
    void WriteToFileThread();
    void GetAvailableSpace(const char* mountPoint);

private:
    static UdiskFileStorage * instance_;
    static std::mutex instance_mutex_;
    std::mutex file_mutex_;
    int fd_                     {-1};
    SpinLock *spin_lock_        {nullptr};      // 共享锁
    bool is_instered_           {false};        // U盘是否被插入
    uint8_t *mmap_ptr_          {nullptr};      // 映射空间指针
    uint8_t *cur_mmap_ptr_      {nullptr};      // 实时指针
    uint64_t write_size_        {0};            // 文件写入大小
    int mmap_size_              {0};            // 映射空间大小 
    int remain_size_            {0};            // 映射写入大小
    char cur_file_name_[128]    {0};            // 文件路径

    BufferPool buffer_pool_;
    ThreadSafeQueue<std::pair<uint8_t*, uint32_t>> write_queue_; // 存储数据指针和数据大小的队列
    std::thread write_thread_;
    bool thread_status_         {false};
    uint64_t count_             {0};     
};


#define UDISKFILESTORAGE UdiskFileStorage::GetInstance()


