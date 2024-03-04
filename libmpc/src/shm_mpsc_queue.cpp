
#include "shm_mpsc_queue.h"
#include <stdio.h>
#include <string.h>

MpscQueue::MpscQueue(const char *name, int32_t size) {
    shm_ = new SharedMemory(name, size + sizeof(QueueInfo));
    queue_info_ = shm_->Ptr<QueueInfo>();
    buffer_ = shm_->Ptr<uint8_t>(sizeof(QueueInfo));

    if (shm_->IsOpenExist() == false) {
        // init the queue element if new created
        queue_info_->header_ = 0;
        queue_info_->tail_ = 0;
        queue_info_->max_size_ = size;
        queue_info_->count_ = 0;
        queue_info_->user_data_ = 0;
        queue_info_->tx_index_ = 0;
        queue_info_->rx_index_ = 0;
        queue_info_->loss_ = 0;
        queue_info_->error_ = 0;
        queue_info_->lock_cnt_ = 0;
        queue_info_->locker.store(false);
    }

    // get the Spinlock for the shared memory
    spin_locker_ = new SpinLock(&queue_info_->locker);
}

MpscQueue::MpscQueue(int32_t size) {
    uint8_t *buffer = new uint8_t[size + sizeof(QueueInfo)];
    queue_info_ = (QueueInfo *)buffer;
    buffer_ = buffer + sizeof(QueueInfo);

    // init the queue element
    queue_info_->header_ = 0;
    queue_info_->tail_ = 0;
    queue_info_->max_size_ = size;
    queue_info_->count_ = 0;
    queue_info_->user_data_ = 0;
    queue_info_->tx_index_ = 0;
    queue_info_->rx_index_ = 0;
    queue_info_->loss_ = 0;
    queue_info_->error_ = 0;
    queue_info_->lock_cnt_ = 0;
    queue_info_->locker.store(false);

    shm_ = nullptr;
    // get the Spinlock for the shared memory
    spin_locker_ = new SpinLock(&queue_info_->locker);
}

/**
 * @brief 适用于外部传入已经创建好的queue_buff,通常用于调试
 * @param queue_buff
 */
MpscQueue::MpscQueue(char *queue_buff) {
    unsigned char *buffer = (unsigned char *)queue_buff; // new uint8_t[size + sizeof(QueueInfo)];
    queue_info_ = (QueueInfo *)buffer;
    buffer_ = buffer + sizeof(QueueInfo);

    // get the Spinlock for the shared memory
    shm_ = nullptr;
    spin_locker_ = new SpinLock(&queue_info_->locker);
}

MpscQueue::~MpscQueue() {
    if (shm_) { ///> 共享内存的释放
        delete shm_;
        shm_ = nullptr;
        queue_info_ = nullptr;
    }
    if (queue_info_) { ///> 类构造时申请的内存释放
        delete queue_info_;
        queue_info_ = nullptr;
    }
    if (spin_locker_) delete spin_locker_;
}

void MpscQueue::ClearAll() {
    Lock();
    queue_info_->tail_ = queue_info_->header_;
    queue_info_->count_ = 0;
    Unlock();
}

int32_t MpscQueue::Push(const unsigned char *in_buf, int32_t len, int32_t over_write) {
    int32_t ret;
    Lock();
    ret = UnsafePush(in_buf, len, over_write);
    Unlock();
    return ret;
}

int32_t MpscQueue::Pop(unsigned char *out_buf, int32_t len) {
    int32_t ret;
    Lock();
    ret = UnsafePop(out_buf, len);
    Unlock();
    return ret;
}

int32_t MpscQueue::Size() {
    return queue_info_->count_;
}

int32_t MpscQueue::Full() {
    return queue_info_->count_ == queue_info_->max_size_;
}

int32_t MpscQueue::Empty() {
    return queue_info_->count_ == 0;
}

/**
 * @brief 从队列中弹出指定长度的数据(不安全), 弹出的数据长度最大为队列的长度。
 * @param out_buf 用于存储弹出的数据
 * @param len 返回弹出的数据长度
 * @return int32_t
 */
int32_t MpscQueue::UnsafePop(unsigned char *out_buf, int32_t len) {
    if (len == 0) {
        return 0;
    }
    if (len > queue_info_->count_) {
        len = queue_info_->count_;
    }

    int32_t n = queue_info_->max_size_ - queue_info_->header_;

    if (n >= len) {
        if (out_buf) {
            memcpy(out_buf, buffer_ + queue_info_->header_, len);
        }
        queue_info_->header_ += len;
    } else {
        if (out_buf) {
            memcpy(out_buf, buffer_ + queue_info_->header_, n);
            memcpy(out_buf + n, buffer_, len - n);
        }
        queue_info_->header_ = len - n;
    }

    queue_info_->count_ -= len;
    return len;
}

/**
 * @brief 向队列中写入指定长度的数据(不安全),当写入的数据长度大于队列最大长度时会仅写入数据尾部的数据,数据长度为队列的最大长度
 * @param in_buf 待写入的数据
 * @param len 待写入的数据长度
 * @param over_write 写入策略: 非0时为覆写策略,当写入的数据长度大于剩余空间时自动从队列头弹出旧数据; 为0时为非覆写策略,当写入的数据长度大于剩余空间时则报错返回-1
 * @return int32_t
 */
int32_t MpscQueue::UnsafePush(const unsigned char *in_buf, int32_t len, int32_t over_write) {
    if (len < 0) {
        return -1;
    }

    int32_t left = queue_info_->max_size_ - queue_info_->count_;
    // push more than max_size,save newest data
    if (len > queue_info_->max_size_) {
        in_buf += len - queue_info_->max_size_;
        len = queue_info_->max_size_;
    }

    if (left < len) {
        // drop older data
        if (over_write) {
            UnsafePop((unsigned char *)0, len - left);
        } else {
            return -1;
        }
    }

    // copy data
    int32_t n = queue_info_->max_size_ - queue_info_->tail_;
    if (n >= len) { // do not need wrap
        memcpy(buffer_ + queue_info_->tail_, in_buf, len);
        queue_info_->tail_ += len;
    } else {
        memcpy(buffer_ + queue_info_->tail_, in_buf, n);
        memcpy(buffer_, in_buf + n, len - n);
        queue_info_->tail_ += len;
        queue_info_->tail_ = queue_info_->tail_ % queue_info_->max_size_;
    }
    queue_info_->count_ += len;
    return len;
}
