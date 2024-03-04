#include "shm_map.h"

#include "default_config.h"
#include "file_utils.h"
#include "ld_log.h"

ShmMap::ShmMap(const char *shm_file, int32_t width, int32_t height, int32_t pixel_size, float resolution) {
    width_ = width;
    height_ = height;
    pixel_size_ = pixel_size;
    resolution_ = resolution;

    // calculate shm size
    int32_t map_size = width * height * pixel_size;
    shm_ = new SharedMemory(shm_file, map_size);
    if(shm_ == NULL) {
        LOGE("Open shm map failed\n");
        data_ = NULL;
        return;
    }
    data_ = shm_->Ptr<void>();
}

ShmMap::~ShmMap() {
    if(shm_) delete shm_;
}

const void *ShmMap::GetPixel(int32_t x, int32_t y) const {
    if(data_ == NULL) return NULL;
    if(x < 0 || x >= width_ || y < 0 || y >= height_) return NULL;
    return (void *)((char *)data_ + (y * width_ + x) * pixel_size_);
}

void ShmMap::SetPixel(int32_t x, int32_t y, const void *pixel) {
    if(data_ == NULL) return;
    if(x < 0 || x >= width_ || y < 0 || y >= height_) return;
    memcpy((char *)data_ + (y * width_ + x) * pixel_size_, pixel, pixel_size_);
}

int32_t ShmMap::ExpendSize(int32_t width, int32_t height) {
    if(data_ == NULL) return -1;
    if(width <= width_ || height <= height_) return 0;
    int32_t map_size = width * height * pixel_size_;
    if(shm_->ExpendSize(map_size) == 0) return -1;
    width_ = width;
    height_ = height;
    data_ = shm_->Ptr<void>();
    return 0;
}

int32_t ShmMap::Save(const char *filename) const {
    if(data_ == NULL) return -1;
    return FileUtils::WriteBinaryFile(filename, data_, width_ * height_ * pixel_size_);
}

int32_t ShmMap::Load(const char *filename) {
    if(data_ == NULL) return -1;
    return FileUtils::ReadBinaryFile(filename, data_, width_ * height_ * pixel_size_);
}

int32_t ShmMap::GetWidth() const {
    return width_;
}

int32_t ShmMap::GetHeight() const {
    return height_;
}

int32_t ShmMap::GetPixelSize() const {
    return pixel_size_;
}

float ShmMap::GetResolution() const {
    return resolution_;
}

float ShmMap::GetArea() const {
    return width_ * height_ * resolution_ * resolution_;
}

void *ShmMap::GetRawData() {
    return data_;
}

bool ShmMap::IsVaild() const {
    return data_ != NULL;
}



