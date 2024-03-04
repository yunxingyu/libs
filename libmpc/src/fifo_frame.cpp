#include "fifo_frame.h"

FifoFrame::FifoFrame(int32_t max_length) : FifoBuffer(max_length)
{
}

FifoFrame::~FifoFrame()
{
}

int32_t FifoFrame::PopFrameWithoutLock(uint8_t *frame_data, int32_t frame_buf_len)
{
    if (UnsafeSize() <= (int)sizeof(int32_t)) {
        return 0;
    }

    int32_t frame_size;
    UnsafePop((uint8_t *)&frame_size, sizeof(int32_t));
    int pop_size = frame_size < frame_buf_len ? frame_size : frame_buf_len;
    UnsafePop(frame_data, pop_size);
    if (pop_size < frame_size) {
        UnsafePop(NULL, frame_size - pop_size);//lost data
    }
    return pop_size < frame_size ? -1 : pop_size;
}

int32_t FifoFrame::PushFrame(const uint8_t * frame_data, int32_t frame_len,bool over_write)
{
    Lock();
    int32_t size = mMaxSize - UnsafeSize();
    if(!over_write)
    {
        if (size <= (int)sizeof(int32_t)) {
            Unlock();
            return 0;
        }
        size -= sizeof(int32_t);
        frame_len = frame_len < size ? frame_len : size;
        UnsafePush((uint8_t *)&frame_len, sizeof(frame_len), false);
        UnsafePush(frame_data, frame_len, false);
    }else{
        if (mMaxSize >= ((int)sizeof(int32_t) + frame_len)) {
            while(size <= ((int)sizeof(int32_t)+frame_len)) {
                PopFrameWithoutLock(NULL,mMaxSize);
                size = mMaxSize - UnsafeSize();
	        }
            UnsafePush((uint8_t *)&frame_len, sizeof(frame_len), false);
            UnsafePush(frame_data, frame_len, false);
        }
    }
    Unlock();

    return frame_len;
}

int32_t FifoFrame::PopFrame(uint8_t * frame_data, int32_t frame_buf_len)
{
    Lock();
    int pop_size = PopFrameWithoutLock(frame_data,frame_buf_len);
    Unlock();
    return pop_size;
}
