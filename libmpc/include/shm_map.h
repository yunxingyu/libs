
#pragma once

#include <inttypes.h>
#include "shared_memory.h"

class ShmMap {

public:
    ShmMap(const char *shm_file, int32_t width, int32_t height, int32_t pixel_size, float resolution);
    ~ShmMap();

    const void *GetPixel(int32_t x, int32_t y) const;
    void SetPixel(int32_t x, int32_t y, const void *pixel);
    int32_t ExpendSize(int32_t width, int32_t height);

    int32_t GetWidth() const;
    int32_t GetHeight() const;
    int32_t GetPixelSize() const;
    float GetResolution() const;

    float GetArea() const;
    void *GetRawData();

    int32_t Save(const char *filename) const;
    int32_t Load(const char *filename);

    bool IsVaild() const;

private:
    int32_t width_;
    int32_t height_;
    int32_t pixel_size_;
    float resolution_;

    void *data_;
    SharedMemory *shm_;
    int32_t shm_fd_;
    char shm_file_[];
};