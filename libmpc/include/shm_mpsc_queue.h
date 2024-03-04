
/**
 * @file fifo_buffer_shm.h
 * @author Gavin (ggh@ldrobot.com)
 * @brief 先进先出队列管理
 * @version 0.1
 * @date 2022-06-08
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <pthread.h>
#include <string>
#include <atomic>

#include "shared_memory.h"
#include "spin_lock.h"
#include "mower_def.h"

class MpscQueue {
public:
    // use the shm to store data
    explicit MpscQueue(const char *name, int32_t size);

    // use the memory to store data
    explicit MpscQueue(int32_t size);

    // use the memory to debug
    explicit MpscQueue(char *queue_buff);

    ~MpscQueue();

    /**
     * @brief Clear all buf
     */
    void ClearAll();

    /**
     * @brief Push buffer to FiFo
     * @param in_buf The buffer to push
     * @param len The length of in_buf
     * @param over_write if over_write == 1 and the left space of fifo is not
     * @return int32_t if over_write == 0 and there are not enough data left, this
     * function will return -1, else will return the len;
     */
    int32_t Push(const unsigned char *in_buf, int32_t len, int32_t over_write);

    /**
     * @brief Pop buffer from FiFo
     * @param out_buf The buffer to pop to
     * @param len The length of out_buf
     * @return int32_t the actual length poped;
     */
    int32_t Pop(unsigned char *out_buf, int32_t len);

    /**
     * @brief Get the size of the data in FIFO
     * @return int32_t the size of the data in FIFO
     */
    int32_t Size();

    /**
     * @brief Get the max size of the fifo
     * @return the max size of the fifo
     */
    int32_t MaxSize() { return queue_info_ ? queue_info_->max_size_ : 0; }

    /**
     * @brief Check if the FIFO is full
     * @return int32_t 1 is full, 0 is not full
     */
    int32_t Full();

    /**
     * @brief Check if the FIFO is empty
     * @return int32_t 1 is empty, 0 is not empty
     */
    int32_t Empty();

    /**
     * @brief Get the Error Count
     * @return int32_t 
     */
    int32_t GetErrorCount() { return queue_info_ ? queue_info_->error_ : 0;  };

    /**
     * @brief Get the Loss Count
     * @return int32_t 
     */
    int64_t GetLossCount() { return queue_info_ ? queue_info_->loss_ : 0;  };
    
    /**
     * @brief Get the Buffer Count object
     * @return int64_t 
     */
    int64_t GetBufferCount() { return queue_info_ ? queue_info_->tx_index_ : 0;  };

    /**
     * @brief Get the Queue Info object
     * @return QueueInfo 
     */
    QueueInfo* GetQueueInfo() { return queue_info_;  };

protected:
    /**
     * @brief 返回队列中有效数据长度
     * @return int32_t 
     */
    int32_t UnsafeSize();
    
    /**
     * @brief 从队列中弹出指定长度的数据(不安全), 弹出的数据长度最大为队列的长度。
     * @param out_buf 用于存储弹出的数据
     * @param len 返回弹出的数据长度
     * @return int32_t 
     */
    int32_t UnsafePop(unsigned char *out_buf, int32_t len);

    /**
     * @brief 向队列中写入指定长度的数据(不安全),当写入的数据长度大于队列最大长度时会仅写入数据尾部的数据,数据长度为队列的最大长度
     * @param in_buf 待写入的数据
     * @param len 待写入的数据长度
     * @param over_write 写入策略: 非0时为覆写策略,当写入的数据长度大于剩余空间时自动从队列头弹出旧数据; 为0时为非覆写策略,当写入的数据长度大于剩余空间时则报错返回-1
     * @return int32_t 
     */
    int32_t UnsafePush(const unsigned char *in_buf, int32_t len, int32_t over_write);

    QueueInfo *queue_info_ = nullptr;
    unsigned char *buffer_ = nullptr;

    int32_t shm_id_;
    int32_t total_max_size_;

    SharedMemory *shm_;
    SpinLock *spin_locker_;

    void InitLocker() {}
    int Lock(char *data = nullptr) { 
            int ret = spin_locker_->lock(); 
            if(queue_info_) {
                if(ret == -1) {
                    queue_info_->lock_cnt_++;
                } else if(ret == -2) {
                    queue_info_->error_++;
                }
            }
            return ret;
        }
    int TryLock() { return spin_locker_->trylock(); }
    void Unlock() { 
        spin_locker_->unlock(); 
    }
    void ReleaseLocker() {}
};
