
#ifndef __FIFO_BUFFER_H__
#define __FIFO_BUFFER_H__

#include <pthread.h>

class FifoBuffer {
public:
	FifoBuffer(int MaxSize);
	FifoBuffer();
	~FifoBuffer();

	//Clear all buf
	void ClearAll();

	//Push buffer to FiFo
	//@param in_buf The buffer to push
	//@param len The length of in_buf
	//@param over_write if over_write == 1 and the left space of fifo is not enough, the data in fifo will been over_write by new data
	//@return if over_write == 0 and there are not enough data left, this function will return -1, else will return the len;
	int Push(const unsigned char *in_buf, int len, int over_write);
	//Pop buffer from FiFo
	//@param out_buf The buffer to pop to
	//@param len The length of out_buf
	//@return the actual length poped;
	int Pop(unsigned char *out_buf, int len);

	//Get the size of the data in FIFO
	//@return the size of the data in FIFO
	int Size();
	//Check if the FIFO is full
	//@return 1 is full, 0 is not full
	int Full();
	//Check if the FIFO is empty
	//@return 1 is empty, 0 is not empty
	int Empty();

	//Get the max size of the FIFO
	//@return the max size of the FIFO
	int GetMaxSize();

protected:
	int UnsafeSize();
	int UnsafePop(unsigned char *out_buf, int len);
	int UnsafePush(const unsigned char *in_buf, int len, int over_write);

	int mHeader, mTail;
	int mMaxSize, mRealMaxSize;
	unsigned char *mBuffer;

	pthread_mutex_t mLocker;
	void InitLocker() { pthread_mutex_init(&mLocker, 0); }
	void Lock() { pthread_mutex_lock(&mLocker); }
	void Unlock() { pthread_mutex_unlock(&mLocker); }
	void ReleaseLocker() { pthread_mutex_destroy(&mLocker); }

};

#endif
