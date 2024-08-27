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

#include <queue>
#include <thread>
#include <condition_variable>
#include <vector>

#define MJPGE_VIDEO_FILE "/mnt/mower_udisk/mjpge_video/mjpge_video_file"
#define MJPGE_VIDEO_PATH "/mnt/mower_udisk/mjpge_video"
#define MINUTE_VIO_DATA_SIZE    (15 * 400 * 1024)
#define TOTAL_VIO_DATA_SIZE     (MINUTE_VIO_DATA_SIZE * 60)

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

class UdiskFileStorage {

public:
    ~UdiskFileStorage();
    static UdiskFileStorage *GetInstance();
    UdiskFileStorage(const UdiskFileStorage &UdiskFileStorage) = delete;
    UdiskFileStorage &operator=(const UdiskFileStorage &UdiskFileStorage) = delete;

    int UdiskDataWrite(uint8_t *data_ptr, int data_size);
private:
    UdiskFileStorage();
    bool CreateNewFile(int fd, uint64_t size);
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

    ThreadSafeQueue<std::pair<uint8_t*, int>> write_queue_; // 存储数据指针和数据大小的队列
    std::thread write_thread_;
    bool thread_status_         {false};        
};


#define UDISKFILESTORAGE UdiskFileStorage::GetInstance()


