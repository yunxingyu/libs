#include "shm_mpmc_frame.h"
#include "ld_log.h"

ShmMpmcFrame::ShmMpmcFrame(const char *name, int32_t size) {
    shm_ = new SharedMemory(name, size + sizeof(QueueInfo));
    queue_info_ = shm_->Ptr<QueueInfo>();
    buffer_ = shm_->Ptr<uint8_t>(sizeof(QueueInfo));

    if (shm_->IsOpenExist() == false) {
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
        queue_info_->last_write_completed = true;
        queue_info_->locker.store(false);
    }

    // get the Spinlock for the shared memory
    spin_locker_ = new SpinLock(&queue_info_->locker);

    read_index_ = queue_info_->tx_index_;
    read_pos_ = queue_info_->tail_;
}

ShmMpmcFrame::~ShmMpmcFrame() {
    if (shm_) {
        delete shm_;
        shm_ = nullptr;
        queue_info_ = nullptr;
    }
    if (spin_locker_) {
        delete spin_locker_;
        spin_locker_ = nullptr;
    }
}

uint8_t ShmMpmcFrame::CalculateHeadCheckSum(FrameHeader head) {
    return (head.frame_type + head.len + head.index);
}

void ShmMpmcFrame::ClearAll(void) {
    Lock();
    queue_info_->header_ = 0;
    queue_info_->tail_ = 0;
    queue_info_->count_ = 0;
    queue_info_->user_data_ = 0;
    queue_info_->tx_index_ = 0;
    queue_info_->rx_index_ = 0;
    queue_info_->loss_ = 0;
    queue_info_->error_ = 0;
    queue_info_->lock_cnt_ = 0;
    Unlock();
}

int32_t ShmMpmcFrame::Size(void) const {
    return queue_info_->count_;
}

bool ShmMpmcFrame::Full(void) const {
    return queue_info_->count_ == queue_info_->max_size_;
}

bool ShmMpmcFrame::Empty(void) const {
    return queue_info_->count_ == 0;
}

int32_t ShmMpmcFrame::PushFrame(Frame &frame, int32_t over_write) {
    if (NULL == frame.buffer || frame.buffer_len <= 0) {
        LOGE("Invalid input parameter frame.buffer_len: %d", frame.buffer_len);
        return -1;
    }

    frame.head.len = frame.buffer_len;
    if (queue_info_->max_size_ < frame.head.len + frame_head_len_) {
        LOGE("memroy not enough frame_head_len_:%d queue_info_->max_size_:%d", frame_head_len_, queue_info_->max_size_);
        return -1;
    }

    Lock();
    // 上一次写入是否正常完成
    if(queue_info_->last_write_completed) {
        queue_info_->last_write_completed = false;
    } else {
        LOGE("Last write not complete, rest shm queue!!!");
        queue_info_->header_   = 0;
        queue_info_->tail_     = 0;
        queue_info_->tx_index_ = 0;
        queue_info_->rx_index_ = 0;
        queue_info_->count_    = 0;
    }
    int32_t push_len = 0;
    int32_t free_size = queue_info_->max_size_ - queue_info_->count_;
    int32_t frame_len = frame.head.len + frame_head_len_;

    if (free_size < frame_len) {
        if (over_write) {
            while (free_size < frame_len) {
                // int32_t pop_len = frame_len - free_size;
                int32_t read_pos = read_pos_;
                // LOGE("queue_info_->header_: %d read_pos_:%d", queue_info_->header_, read_pos_);
                read_pos_ = queue_info_->header_;
                FrameHeader top_frame;
                int pop_len = UnsafePop((uint8_t *)&top_frame, frame_head_len_);
                read_pos_ = read_pos;
                if (pop_len != frame_head_len_) {
                    LOGE("pop head failed pop_len:%d frame_head_len_:%d", pop_len, frame_head_len_);
                    Unlock();
                    return 0;
                }
                uint8_t cal_check_sum = CalculateHeadCheckSum(top_frame);
                if(cal_check_sum != top_frame.check_sum) {
                    LOGE("pop frame head check sum error, calculate:%d, real:%d, reset", cal_check_sum, top_frame.check_sum);
                    queue_info_->header_   = 0;
                    queue_info_->tail_     = 0;
                    queue_info_->tx_index_ = 0;
                    queue_info_->rx_index_ = 0;
                    queue_info_->count_    = 0;
                    Unlock();
                    return -3;
                }
                // LOGE("queue_info_->header_: %d read_pos_:%d", queue_info_->header_, read_pos_);
                // LOGE("frame_type:%d index:%lld len:%d", top_frame.frame_type, top_frame.index, top_frame.len);
                queue_info_->header_ = queue_info_->header_ + frame_head_len_ + top_frame.len;
                queue_info_->header_ = queue_info_->header_ % queue_info_->max_size_;
                queue_info_->count_ = queue_info_->count_ - frame_head_len_ - top_frame.len;
                free_size = queue_info_->max_size_ - queue_info_->count_;
                // LOGE("queue_info_->header_: %d", queue_info_->header_);
                // LOGE("free memroy not enough free_size:%d frame.head.len:%d frame_head_len_:%d", free_size, frame.head.len, frame_head_len_);
            }
        } else {
            LOGE("free memroy not enough free_size:%d frame_len:%d ", free_size, frame_len);
            Unlock();
            return -1;
        }
    }

    // copy head + frame buffer data
    int32_t left = queue_info_->max_size_ - queue_info_->tail_;
    frame.head.index = ++queue_info_->tx_index_;
    frame.head.check_sum = CalculateHeadCheckSum(frame.head);
    // LOGD("frame_type:%d index:%lld len:%d", frame.head.frame_type, frame.head.index, frame.head.len);
    // LOGD("queue_info_->max_size_ :%d queue_info_->tail_:%d left:%d frame_len:%d ", queue_info_->max_size_, queue_info_->tail_, left, frame_len);
    if (left >= frame_len) { // do not need wrap
        uint8_t *head_ptr = (uint8_t *)(&frame.head);
        memcpy(buffer_ + queue_info_->tail_, head_ptr, frame_head_len_);
        queue_info_->tail_ += frame_head_len_;
        memcpy(buffer_ + queue_info_->tail_, frame.buffer, frame.head.len);
        queue_info_->tail_ += frame.head.len;
    } else {
        uint8_t *head_ptr = (uint8_t *)(&frame.head);
        if (left >= frame_head_len_) {
            // copy head
            memcpy(buffer_ + queue_info_->tail_, head_ptr, frame_head_len_);
            queue_info_->tail_ += frame_head_len_;
            left -= frame_head_len_;
            // copy frame
            memcpy(buffer_ + queue_info_->tail_, frame.buffer, left);
            queue_info_->tail_ += left;
            memcpy(buffer_, frame.buffer + left, frame.head.len - left);
            queue_info_->tail_ += (frame.head.len - left);
        } else {
            // copy head
            memcpy(buffer_ + queue_info_->tail_, head_ptr, left);
            memcpy(buffer_, head_ptr + left, frame_head_len_ - left);
            // copy frame
            memcpy(buffer_ + frame_head_len_ - left, frame.buffer, frame.head.len);
            queue_info_->tail_ += frame_len;
        }
        queue_info_->tail_ = queue_info_->tail_ % queue_info_->max_size_;
    }
    queue_info_->count_ += frame_len;
    push_len = frame.head.len;
    queue_info_->last_write_completed = true;
    Unlock();
    return push_len;
}

int32_t ShmMpmcFrame::PopFrame(Frame &frame) {
    if (NULL == frame.buffer || frame.buffer_len <= 0) {
        LOGE("Invalid input parameter frame.buffer_len: %d", frame.buffer_len);
        return -1;
    }

    if (TryLock() != 0) {
        //LOGE("try lock failed read_pos_:%d ", read_pos_);
        return -2;
    }

    if (!queue_info_->last_write_completed) {
        LOGE("Write data is not completed!!!");
        Unlock();
        return -3;
    }

    if (queue_info_->tx_index_ == read_index_) { // don`t have data
        // LOGD("queue no data read_index_:%lld queue_info_->tx_index_:%lld !!!", read_index_, queue_info_->tx_index_);
        Unlock();
        return 0;
    }

    int32_t pop_len = 0;
    int32_t read_pos = read_pos_;
    read_pos_ = queue_info_->header_;
    FrameHeader top_frame;
    pop_len = UnsafePop((uint8_t *)&top_frame, frame_head_len_);
    read_pos_ = read_pos; // 还原读数据指针
    if (pop_len != frame_head_len_) {
        LOGE("pop head failed pop_len:%d frame_head_len_:%d", pop_len, frame_head_len_);
        Unlock();
        return 0;
    }

    if (read_index_ < top_frame.index) { // reader is too old, the reader is behind the head of the queue
        // move the reader to the first frame of the queue
        queue_info_->loss_ += top_frame.index - read_index_;
        read_index_ = top_frame.index;
        read_pos_ = queue_info_->header_;
        // LOGD("read_index_:%lld queue_info_->tx_index_ :%lld top_frame.index:%lld", read_index_, queue_info_->tx_index_, top_frame.index);
    }

    FrameHeader read_frame_head;
    pop_len = UnsafePop((uint8_t *)&read_frame_head, frame_head_len_);
    if (pop_len != frame_head_len_) {
        LOGE("pop head failed pop_len:%d frame_head_len_:%d", pop_len, frame_head_len_);
        Unlock();
        return 0;
    }

    uint8_t cal_check_sum = CalculateHeadCheckSum(read_frame_head);
    if(cal_check_sum != read_frame_head.check_sum) {
        LOGE("Pop frame head check sum error, calculate:%d, real:%d, reset", cal_check_sum, read_frame_head.check_sum);
        read_index_ = top_frame.index;
        read_pos_ = queue_info_->header_;
        Unlock();
        return -4;
    }

    frame.head.frame_type = read_frame_head.frame_type;
    frame.head.index = read_frame_head.index;
    frame.head.len = read_frame_head.len;
    read_index_ = frame.head.index;
    // LOGD("frame_type:%d index:%lld len:%d", frame.head.frame_type, frame.head.index, frame.head.len);
    if (frame.buffer_len < read_frame_head.len) {
        int32_t loss_len = read_frame_head.len - frame.buffer_len;
        pop_len = UnsafePop(NULL, loss_len);
        if (pop_len != loss_len) {
            LOGE("pop loss failed pop_len:%d loss_len:%d", pop_len, loss_len);
        }

        pop_len = UnsafePop(frame.buffer, frame.buffer_len);
        if (pop_len != frame.buffer_len) {
            LOGE("pop head failed pop_len:%d frame.buffer_len:%d", pop_len, frame.buffer_len);
        }
    } else {
        pop_len = UnsafePop(frame.buffer, read_frame_head.len);
        if (pop_len != read_frame_head.len) {
            LOGE("pop head failed pop_len:%d read_frame_head.len:%d", pop_len, read_frame_head.len);
        }
    }
    queue_info_->last_write_completed = true;
    Unlock();

    return pop_len;
}

int32_t ShmMpmcFrame::PopFrame(Frame &frame, int32_t timeout) {
    if (NULL == frame.buffer || frame.buffer_len <= 0) {
        LOGE("Invalid input parameter frame.buffer_len: %d", frame.buffer_len);
        return -1;
    }
    int32_t pop_size = 0;
    do {
        pop_size = PopFrame(frame);
        if (pop_size <= 0 && timeout > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            timeout--;
        }
    } while (pop_size < 0 && timeout > 0);
    return pop_size;
}

int32_t ShmMpmcFrame::PopTypeFrame(Frame &frame) {
    if (NULL == frame.buffer || frame.buffer_len <= 0) {
        LOGE("Invalid input parameter frame.buffer_len: %d", frame.buffer_len);
        return -1;
    }

    if (TryLock() != 0) {
        //LOGE("try lock failed read_pos_:%d ", read_pos_);
        return 0;
    }

    if (queue_info_->tx_index_ == read_index_) { // don`t have data
        // LOGD("queue no data read_index_:%lld queue_info_->tx_index_:%lld !!!", read_index_, queue_info_->tx_index_);
        Unlock();
        return 0;
    }

    int32_t pop_len = 0;
    int32_t read_pos = read_pos_;
    read_pos_ = queue_info_->header_;
    FrameHeader top_frame;
    pop_len = UnsafePop((uint8_t *)&top_frame, frame_head_len_);
    read_pos_ = read_pos; // 还原读数据指针
    if (pop_len != frame_head_len_) {
        LOGE("pop head failed pop_len:%d frame_head_len_:%d", pop_len, frame_head_len_);
        Unlock();
        return 0;
    }
    if (read_index_ < top_frame.index) { // reader is too old, the reader is behind the head of the queue
        // move the reader to the first frame of the queue
        queue_info_->loss_ += top_frame.index - read_index_;
        read_index_ = top_frame.index;
        read_pos_ = queue_info_->header_;
        // LOGD("read_index_:%lld queue_info_->tx_index_ :%lld top_frame.index:%lld", read_index_, queue_info_->tx_index_, top_frame.index);
    }

    int8_t frame_type = frame.head.frame_type;
    do {
        FrameHeader read_frame_head;
        pop_len = UnsafePop((uint8_t *)&read_frame_head, frame_head_len_);
        if (pop_len != frame_head_len_) {
            LOGE("pop head failed pop_len:%d frame_head_len_:%d", pop_len, frame_head_len_);
            Unlock();
            return 0;
        }
        frame_type = read_frame_head.frame_type;
        read_index_ = read_frame_head.index;
        if (frame.head.frame_type != read_frame_head.frame_type) {
            pop_len = UnsafePop(NULL, read_frame_head.len);
            if (pop_len != read_frame_head.len) {
                LOGE("pop frame failed pop_len:%d frame_len_:%d", pop_len, read_frame_head.len);
                Unlock();
                return 0;
            }
        } else {
            frame.head.frame_type = read_frame_head.frame_type;
            frame.head.index = read_frame_head.index;
            frame.head.len = read_frame_head.len;
            read_index_ = frame.head.index;
            if (frame.buffer_len < read_frame_head.len) {
                int32_t loss_len = read_frame_head.len - frame.buffer_len;
                pop_len = UnsafePop(NULL, loss_len);
                if (pop_len != loss_len) {
                    LOGE("pop loss failed pop_len:%d loss_len:%d", pop_len, loss_len);
                }
                pop_len = UnsafePop(frame.buffer, frame.buffer_len);
                if (pop_len != frame.buffer_len) {
                    LOGE("pop frame failed pop_len:%d frame.buffer_len:%d", pop_len, frame.buffer_len);
                }
            } else {
                pop_len = UnsafePop(frame.buffer, read_frame_head.len);
                if (pop_len != read_frame_head.len) {
                    LOGE("pop frame failed pop_len:%d read_frame_len:%d", pop_len, read_frame_head.len);
                }
            }
        }
        if (queue_info_->tx_index_ == read_index_) { // don`t have data
            // LOGD("queue no data read_index_:%lld queue_info_->tx_index_:%lld !!!", read_index_, queue_info_->tx_index_);
            pop_len = 0;
            break;
        }
    } while (frame_type != frame.head.frame_type);

    Unlock();
    return pop_len;
}

int32_t ShmMpmcFrame::PopTypeFrame(Frame &frame, int32_t timeout) {
    if (NULL == frame.buffer || frame.buffer_len <= 0) {
        LOGE("Invalid input parameter frame.buffer_len: %d", frame.buffer_len);
        return -1;
    }
    int32_t pop_size = 0;
    do {
        pop_size = PopTypeFrame(frame);
        if (pop_size <= 0 && timeout > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            timeout--;
        }
    } while (pop_size < 0 && timeout > 0);
    return pop_size;
}

int32_t ShmMpmcFrame::UnsafePop(uint8_t *buffer, int32_t buffer_len) {
    if (buffer_len == 0) {
        return 0;
    }

    if (queue_info_->count_ < buffer_len) { // don`t have data
        buffer_len = queue_info_->count_;
    }

    int32_t left = queue_info_->max_size_ - read_pos_;
    // LOGD("UnsafePop read_pos_:%d buffer_len:%d left:%d!!!", read_pos_, buffer_len, left);
    if (left >= buffer_len) {
        if (buffer) {
            memcpy(buffer, buffer_ + read_pos_, buffer_len);
        }
        read_pos_ += buffer_len;
    } else {
        if (buffer) {
            memcpy(buffer, buffer_ + read_pos_, left);
            memcpy(buffer + left, buffer_, buffer_len - left);
        }
        read_pos_ = buffer_len - left;
    }
    return buffer_len;
}
