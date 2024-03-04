#include "map_param.h"
MapParam::MapParam() {
    width_ = 90;
    height_ = 90;
    resolution_ = DEFAULT_RESOLUTION;
    x_min_ = -(width_ / 2) * resolution_;
    y_min_ = -(height_ / 2) * resolution_;
    id_ = 0;
}

MapParam::MapParam(const MapParam &copy) {
    width_ = copy.width_;
    height_ = copy.height_;
    resolution_ = copy.resolution_;
    x_min_ = copy.x_min_;
    y_min_ = copy.y_min_;
    id_ = copy.GetId();
}

MapParam::~MapParam() {}

MapParam::MapParam(int w, int h, float r, float x_min, float y_min) {
    width_ = w;
    height_ = h;
    resolution_ = r;
    x_min_ = x_min;
    y_min_ = y_min;
    id_ = 0;
}

MapParam::MapParam(float x_min, float y_min, int w, int h) {
    width_ = w;
    height_ = h;
    resolution_ = DEFAULT_RESOLUTION;
    x_min_ = x_min;
    y_min_ = y_min;
    id_ = 0;
}
MapParam &MapParam::operator=(const MapParam &map_param) {
    if (&map_param == this) {
        return *this;
    }
    width_ = map_param.width_;
    height_ = map_param.height_;
    resolution_ = map_param.resolution_;
    x_min_ = map_param.x_min_;
    y_min_ = map_param.y_min_;
    id_ = map_param.GetId();
    return *this;
}
int MapParam::x2idx(float x) const {
    int tempX = floor((x - x_min_) / resolution_ /* + 0.5f*/);
    tempX = tempX < width_ - 1 ? tempX : width_ - 1; // 防止溢出
    tempX = tempX > 0 ? tempX : 0;
    return tempX;
}

int MapParam::y2idx(float y) const {
    int tempY = floor((y - y_min_) / resolution_ /* + 0.5f*/);
    tempY = tempY < height_ - 1 ? tempY : height_ - 1; // 防止溢出
    tempY = tempY > 0 ? tempY : 0;
    return tempY;
}

float MapParam::idx2x(unsigned int cx) const { return x_min_ + (cx + 0.5f) * resolution_; } // 加上半个像素

float MapParam::idy2y(unsigned int cy) const { return y_min_ + (cy + 0.5f) * resolution_; } // 加上半个像素

uint64_t MapParam::GetId() const { return id_; }

void MapParam::SetId(uint64_t id) { id_ = id; }
