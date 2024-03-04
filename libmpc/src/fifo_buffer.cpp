#include "fifo_buffer.h"
#include "string.h"

FifoBuffer::FifoBuffer(int maxsize)
{
    mHeader = mTail = 0;
    mMaxSize = maxsize;
    mRealMaxSize = maxsize + 1;
    mBuffer = new unsigned char[mRealMaxSize];
    InitLocker();
}

FifoBuffer::FifoBuffer():FifoBuffer(1024)
{
    
}

FifoBuffer::~FifoBuffer()
{
    if (mBuffer)
        delete[] mBuffer;
    ReleaseLocker();
}

void FifoBuffer::ClearAll()
{
    Lock();
    mHeader = mTail = 0;
    Unlock();
}

int FifoBuffer::Push(const unsigned char *in_buf, int len, int over_write)
{
    int ret;
    Lock();
    ret = UnsafePush(in_buf, len, over_write);
    Unlock();
    return ret;
}

int FifoBuffer::Pop(unsigned char *out_buf, int len)
{
    int ret;
    Lock();
    ret = UnsafePop(out_buf, len);
    Unlock();
    return ret;
}

int FifoBuffer::Size()
{
    Lock();
    int n = UnsafeSize();
    Unlock();
    return n;
}

int FifoBuffer::Full()
{
    Lock();
    int r = (UnsafeSize() >= mMaxSize);
    Unlock();
    return r;
}

int FifoBuffer::Empty()
{
    Lock();
    int r = (mTail == mHeader);
    Unlock();
    return r;
}

int FifoBuffer::UnsafePop(unsigned char *out_buf, int len)
{
    if (len > UnsafeSize())
        len = UnsafeSize();
    if (len == 0)
        return 0;
    int n = mRealMaxSize - mHeader;
    if (n >= len) {
        if (out_buf)
            memcpy(out_buf, mBuffer + mHeader, len);
        mHeader += len;
    } else {
        if (out_buf) {
            memcpy(out_buf, mBuffer + mHeader, n);
            memcpy(out_buf + n, mBuffer, len - n);
        }
        mHeader = len - n;
    }
    return len;
}

int FifoBuffer::UnsafePush(const unsigned char *in_buf, int len, int over_write)
{
    if (len < 0) {
        return -1;
    }
    int left = mMaxSize - UnsafeSize();
    //push more than maxsize,save newest data
    if (len > mMaxSize) {
        in_buf += len - mMaxSize;
        len = mMaxSize;
    }

    if (left < len) {
        if (over_write) //drop older data
            UnsafePop((unsigned char *)0, len - left);
        else {
            return -1;
        }
    }
    //copy data
    int n = mRealMaxSize - mTail;
    if (n >= len) { //do not need wrap
        memcpy(mBuffer + mTail, in_buf, len);
        mTail += len;
    } else {
        memcpy(mBuffer + mTail, in_buf, n);
        memcpy(mBuffer, in_buf + n, len - n);
        mTail = len - n;
    }
    return len;
}

int FifoBuffer::GetMaxSize() {
    return mMaxSize;
}

int FifoBuffer::UnsafeSize() {
    return (mTail - mHeader + mRealMaxSize) % mRealMaxSize;
}
