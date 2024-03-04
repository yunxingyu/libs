
#ifndef __FRAME_QUEUE_H__
#define __FRAME_QUEUE_H__

#include <inttypes.h>
#include "fifo_buffer.h"

class FifoFrame : public FifoBuffer
{
public:
	FifoFrame(int32_t max_length);
	~FifoFrame();

	int32_t PushFrame(const uint8_t *frame_data, int32_t frame_len,bool over_write = false);
	int32_t PopFrame(uint8_t *frame_data, int32_t frame_buf_len);

private:
	int32_t PopFrameWithoutLock(uint8_t *frame_data, int32_t frame_buf_len);

};

#endif