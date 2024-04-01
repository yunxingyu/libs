#ifndef _SHM_MPMC_QUEUE_H_
#define _SHM_MPMC_QUEUE_H_

#include "mower_def.h"
#include "shared_memory.h"
#include "spin_lock.h"
#include <atomic>

#define NO_SPECIFY_TYPE -1

class ShmMpmcFrame {
public:
#pragma pack(push, 1)
    typedef struct {
        int8_t frame_type{NO_SPECIFY_TYPE};
        int32_t len{0};
        int64_t index{0};
        uint8_t check_sum{0};
    } FrameHeader;

    typedef struct {
        FrameHeader head;
        int32_t buffer_len{0};
        uint8_t *buffer{NULL};
    } Frame;
#pragma pack(pop)
    // use the shm to store data
    explicit ShmMpmcFrame(const char *name, int32_t size);

    ~ShmMpmcFrame();

    ShmMpmcFrame(const ShmMpmcFrame &shm_mpmc_queue) = delete;
    ShmMpmcFrame &operator=(const ShmMpmcFrame &shm_mpmc_queue) = delete;

    /**
     * @brief Clear all buf
     */
    void ClearAll(void);

    /**
     * @brief Get the size of the data in queue
     * @return int32_t the size of the data in queue
     */
    int32_t Size(void) const;

    /**
     * @brief Get the max size of the fifo
     * @return the max size of the fifo
     */
    int32_t MaxSize(void) { return queue_info_ ? queue_info_->max_size_ : 0; }

    /**
     * @brief Check if the queue is full
     * @return bool true is full, false is not full
     */
    bool Full(void) const;

    /**
     * @brief Check if the queue is empty
     * @return bool true is empty, false is not empty
     */
    bool Empty(void) const;

    /**
     * @brief Get the Error Count
     * @return int32_t
     */
    int32_t GetErrorCount() { return queue_info_ ? queue_info_->error_ : 0; };

    /**
     * @brief Get the Loss Count
     * @return int32_t
     */
    int64_t GetLossCount() { return queue_info_ ? queue_info_->loss_ : 0; };

    /**
     * @brief Get the Buffer Count object
     * @return int64_t
     */
    int64_t GetBufferCount() { return queue_info_ ? queue_info_->tx_index_ : 0; };

    /**
     * @brief Push frame to frame queue
     * @param frame The frame to push
     * @param over_write if over_write == 1 and the left space of fifo is not
     * @return int32_t if over_write == 0 and there are not enough data left, this
     * function will return -1, else will return the len;
     */
    int32_t PushFrame(Frame &frame, int32_t over_write);

    /**
     * @brief Pop frame from frame queue
     * @param Frame The Frame to pop to
     * @return int32_t the actual length poped;
     */
    int32_t PopFrame(Frame &frame);

    /**
     * @brief Pop frame from frame queue
     * @param Frame The Frame to pop to
     * @param timeout the timeout of the pop, timeout <= 0 is non-blocking
     * @return int32_t the actual length poped;
     */
    int32_t PopFrame(Frame &frame, int32_t timeout);

    /**
     * @brief Pop Specified type frame from frame queue frame.head.frame_type is Specified type frame
     * @param Frame The Frame to pop to
     * @return int32_t the actual length poped;
     */
    int32_t PopTypeFrame(Frame &frame);
 
    /**
     * @brief Pop Specified type frame from frame queue frame.head.frame_type is Specified type frame
     * @param Frame The Frame to pop to
     * @param timeout the timeout of the pop, timeout <= 0 is non-blocking
     * @return int32_t the actual length poped;
     */
    int32_t PopTypeFrame(Frame &frame, int32_t timeout);

private:
    int Lock() {
        int ret = spin_locker_->lock();
        if (queue_info_) {
            if (ret == -1) {
                queue_info_->lock_cnt_++;
            } else if (ret == -2) {
                queue_info_->error_++;
            }
        }
        return ret;
    }
    int TryLock() { return spin_locker_->trylock(); }
    void Unlock() {
        spin_locker_->unlock();
    }

    /**
     * @brief 从队列中弹出指定长度的数据(不安全), 弹出的数据长度最大为队列的长度。
     * @param buffer 用于存储弹出的数据
     * @param buffer_len 返回弹出的数据长度
     * @return int32_t 返回弹出数据的长度
     */
    int32_t UnsafePop(uint8_t *buffer, int32_t buffer_len);
    uint8_t CalculateHeadCheckSum(FrameHeader head);
private:
    FrameHeader frame_head_;
    const uint8_t frame_head_len_{sizeof(FrameHeader)};
    QueueInfo *queue_info_ = nullptr;
    uint8_t *buffer_ = nullptr;
    SharedMemory *shm_;
    SpinLock *spin_locker_;

    int32_t read_pos_;
    int64_t read_index_;
};

#endif // _SHM_MPMC_QUEUE_H_
