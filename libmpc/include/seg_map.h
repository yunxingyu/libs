
#pragma once

#include <fstream>
#include <functional>
#include <inttypes.h>

template <typename T>
class SegmentMap {
public:
    /// @brief 构造函数，创建一个地图，地图大小为 width * height，分辨率为 resolution，
    ///        child_map是将地图分成多个子地图，每个子地图大小为 child_map_w * child_map_h，
    ///        如果 child_map_w 或 child_map_h 为 0，则不分子地图，建议分辨率为0.01m, child_map_w = 32, child_map_h = 32
    /// @param width 地图宽度
    /// @param height 地图高度
    /// @param resolution 地图分辨率, 每个像素点的边长所代表的实际长度
    /// @param child_map_w 子地图宽度
    /// @param child_map_h 子地图高度
    SegmentMap(int32_t width, int32_t height, float resolution, int32_t child_map_w, int32_t child_map_h) {
        if (child_map_h == 0 || child_map_h >= height) {
            child_map_w_ = width;
            child_map_h_ = height;
            child_map_count_ = 1;
            child_map_w_factor_ = 1;
        } else {
            child_map_w_ = child_map_w;
            child_map_h_ = child_map_h;
            child_map_w_factor_ = ((width_ + child_map_w_ - 1) / child_map_w_);
             // calculate child map count, round up
            child_map_count_ = child_map_w_factor_ * ((height + child_map_h_ - 1) / child_map_h_);
        }

        width_ = width;
        height_ = height;
        resolution_ = resolution;
        // Create child maps
        child_maps_ = new ChildSegmentMap<T>[child_map_count_];
        // Calculate child map x, y
        for (int32_t i = 0; i < child_map_count_; i++) {
            child_maps_[i].x_ = (i % child_map_w_factor_) * child_map_w_;
            child_maps_[i].y_ = (i / child_map_w_factor_) * child_map_h_;
            child_maps_[i].data_ = nullptr;
        }

        // Create empty data
        memset(&empty_data_, 0, sizeof(T));
    }
    /// @brief 构造函数，从文件加载地图数据
    /// @param filename 文件名
    SegmentMap(const char *filename) {
        Load(filename);
    }
    /// @brief  构造函数，从缓冲区加载地图数据
    /// @param data 数据缓冲区指针
    /// @param size 数据缓冲区大小
    SegmentMap(const uint8_t *data, int32_t size) {
        Load(data, size);
    }
    ~SegmentMap() {
        Clear();
        delete[] child_maps_;
    }

    void SetEmptyValue(T &empty_value) {
        empty_data_ = empty_value;
    }

    /// @brief 获取地图宽度
    /// @return 地图宽度
    int32_t GetWidth() const { return width_; }
    /// @brief 获取地图高度
    /// @return 地图高度
    int32_t GetHeight() const { return height_; }
    /// @brief 获取地图分辨率
    /// @return 地图分辨率
    int32_t GetResolution() const { return resolution_; }
      /// @brief 获取子地图宽度
    /// @return 子地图宽度
    int32_t GetChildMapWidth() const { return child_map_w_; }
    /// @brief 获取子地图高度
    /// @return 子地图高度
    int32_t GetChildMapHeight() const { return child_map_h_; }

    /// @brief 获取地图大小
    /// @return 地图大小
    int32_t GetMapSize() const { return width_ * height_; }
    /// @brief 获取地图数据大小，表示地图数据序列化后的大小
    /// @return 地图数据大小
    int32_t GetMapDataSize() const {
        int32_t size = 0;
        size += sizeof(int32_t) * 2; // width, height
        size += sizeof(float);       // resolution
        size += sizeof(T);           // pixel data size
        size += sizeof(int32_t) * 3; // child_map_w, child_map_h, child_map_count
        size += sizeof(int32_t);     // non-empty child map count
        for (int32_t i = 0; i < child_map_count_; i++)
            if (child_maps_[i].data_ != nullptr) {
                size += sizeof(int32_t) * 3;                    // child map index, x, y
                size += sizeof(T) * width_ * child_maps_[i].h_; // child map data
            }
        return size;
    }
    /// @brief 获取地图面积，(长 * 分辨率) * (宽 * 分辨率)
    /// @return 地图面积
    float GetMapArea() const { return width_ * resolution_ * height_ * resolution_; }

    /// @brief 判断像素点是否为空
    /// @param x 像素点的x坐标
    /// @param y 像素点的y坐标
    /// @return 是否为空
    bool IsEmptyPixel(int32_t x, int32_t y) const {
        return GetChildMap(x, y, false) == nullptr;
    }

    /// @brief 获取地图数据
    /// @param x 地图数据的起始x坐标
    /// @param y 地图数据的起始y坐标
    /// @return 地图数据指针
    const T *GetPixel(int32_t x, int32_t y) const {
        auto child_map = GetChildMap(x, y, false);
        if (child_map == nullptr) return &empty_data_;

        // calculate x, y in child map
        int32_t child_map_x = x - child_map->x_;
        int32_t child_map_y = y - child_map->y_;
        return &child_map->data_[child_map_y * width_ + child_map_x];
    }

    /// @brief 设置地图数据
    /// @param x 地图数据的起始x坐标
    /// @param y 地图数据的起始y坐标
    /// @param pixel 地图数据指针
    /// @return 设置是否成功
    int32_t SetPixel(int32_t x, int32_t y, T *pixel) {
        auto child_map = GetChildMap(x, y, true);
        if (child_map == nullptr) return 0;
        // calculate x, y in child map
        int32_t child_map_x = x - child_map->x_;
        int32_t child_map_y = y - child_map->y_;
        child_map->data_[child_map_y * width_ + child_map_x] = *pixel;
        return 1;
    }

    int32_t SetPixel(int32_t x, int32_t y, T &pixel) {
        return SetPixel(x, y, &pixel);
    }

    /// @brief 以子地图为单位，遍历指定范围内的地图数据，x,y 将在每个子地图中运动。
    /// @param callback 遍历回调函数
    /// @param x 遍历起始x坐标
    /// @param y 遍历起始y坐标
    /// @param w 遍历宽度
    /// @param h 遍历高度
    /// @return 遍历的像素点数量
    int32_t ForPixelInEachChildMap(std::function<void(int32_t x, int32_t y, T *pixel)> func, int32_t x, int32_t y, int32_t w, int32_t h) {
        auto *start_child_map = GetChildMap(x, y, false);
        if (start_child_map == nullptr) return 0;
    }

    /// @brief 清空地图数据
    void Clear() {
        for (int32_t i = 0; i < child_map_count_; i++)
            if (child_maps_[i].data_ != nullptr) {
                delete child_maps_[i].data_;
                child_maps_[i].data_ = nullptr;
            }
    }

    /// @brief 重置地图大小
    /// @param new_w 新的地图宽度
    /// @param new_h 新的地图高度
    /// @return 重置是否成功
    int32_t Resize(int32_t new_w, int32_t new_h) {
        
        int32_t new_child_map_count = ((new_w + child_map_w_ - 1) / child_map_w_) * ((new_h + child_map_h_ - 1) / child_map_h_);
        ChildSegmentMap<T> *new_child_maps = new ChildSegmentMap<T>[new_child_map_count];
        for (int32_t i = 0; i < new_child_map_count; i++) {
            new_child_maps[i].x_ = (i % ((new_w + child_map_w_ - 1) / child_map_w_)) * child_map_w_;
            new_child_maps[i].y_ = (i / ((new_w + child_map_w_ - 1) / child_map_w_)) * child_map_h_;
            new_child_maps[i].data_ = nullptr;
        }
        // copy data
        for (int32_t i = 0; i < child_map_count_; i++) {
            if (child_maps_[i].data_ == nullptr) continue;
            // for each child map, copy data to new child map
            new_child_maps[i].data_ = new T[child_map_w_ * child_map_h_];
            memset(new_child_maps[i].data_, 0, sizeof(T) * child_map_w_ * child_map_h_);
            // copy lines
            int32_t copy_line_count = child_map_h_;
            if (child_maps_[i].y_ + child_map_h_ > new_h) copy_line_count = new_h - child_maps_[i].y_;
            for (int32_t j = 0; j < copy_line_count; j++) {
                memcpy(&new_child_maps[i].data_[j * child_map_w_], &child_maps_[i].data_[j * width_], sizeof(T) * child_map_w_);
            }
        }

        Clear();
        delete[] child_maps_;
        child_maps_ = new_child_maps;
        child_map_count_ = new_child_map_count;
        child_map_w_factor_ = ((width_ + child_map_w_ - 1) / child_map_w_);
        height_ = new_h;
        width_ = new_w;
        return 1;
    }

    /// @brief  从另一个地图拷贝数据
    /// @param src 另一个地图
    /// @param src_x 源地图起始x坐标
    /// @param src_y 源地图起始y坐标
    /// @param src_w 源地图需要拷贝的宽度
    /// @param src_h 源地图需要拷贝的高度
    /// @param dst_x 目标地图起始x坐标
    /// @param dst_y 目标地图起始y坐标
    /// @return 拷贝的像素点数量
    int32_t CopyFrom(const SegmentMap<T> *src, int32_t src_x, int32_t src_y, int32_t src_w, int32_t src_h, int32_t dst_x, int32_t dst_y) {
        Clear();
        delete[] child_maps_;
        width_ = src_w;
        height_ = src_h;
        resolution_ = src->resolution_;
        child_map_h_ = src->child_map_h_;
        child_map_w_ = src->child_map_w_;
        child_map_count_ = src->child_map_count_;
        child_map_w_factor_ = src->child_map_w_factor_;
        child_maps_ = new ChildSegmentMap<T>[child_map_count_];
        // Calculate child map x, y
        for (int32_t i = 0; i < child_map_count_; i++) {
            child_maps_[i].x_ = (i % child_map_w_factor_) * child_map_w_;
            child_maps_[i].y_ = (i / child_map_w_factor_) * child_map_h_;
            child_maps_[i].data_ = nullptr;
        }

        // copy data
        for (int32_t i = 0; i < child_map_count_; i++) {
            if (child_maps_[i].data_ == nullptr) continue;
            // for each child map, copy data to new child map
            child_maps_[i].data_ = new T[child_map_w_ * child_map_h_];
            memset(child_maps_[i].data_, 0, sizeof(T) * child_map_w_ * child_map_h_);
            // copy lines
            int32_t copy_line_count = child_map_h_;
            if (child_maps_[i].y_ + child_map_h_ > height_) copy_line_count = height_ - child_maps_[i].y_;
            for (int32_t j = 0; j < copy_line_count; j++) {
                memcpy(&child_maps_[i].data_[j * child_map_w_], &src->child_maps_[i].data_[j * width_], sizeof(T) * child_map_w_);
            }
        }
        return 1;
    }

    /// @brief  从另一个地图拷贝数据
    /// @param src 另一个地图
    /// @return 拷贝的像素点数量
    int32_t CopyFrom(const SegmentMap<T> *src) {
        return CopyFrom(src, 0, 0, src->width_, src->height_, 0, 0);
    }

    /// @brief 保存地图数据到文件
    /// @param filename 文件名
    /// @param x 需要保存的起始x坐标
    /// @param y 需要保存的起始y坐标
    /// @param w 需要保存的宽度
    /// @param h 需要保存的高度
    /// @return 保存的像素点数量
    int32_t Save(const char *filename, int32_t x, int32_t y, int32_t w, int32_t h) {
        // file layout:
        // 4 bytes: width
        // 4 bytes: height
        // 4 bytes: resolution
        // sizeof(T) bytes: pixel data size
        // 4 bytes: child_map_w
        // 4 bytes: child_map_h
        // 4 bytes: child_map_count
        // 4 bytes: non-empty child map count
        // non-empty child map datas(n child maps):
        //     4 bytes: child map index
        //     4 bytes: child map w
        //     4 bytes: child map y
        //     4 bytes: child map h
        //     sizeof(T) * child map w * child map h bytes: child map data

        std::fstream file;
        file.open(filename, std::ios::out | std::ios::binary);
        if (!file.is_open()) return -1;
        // write width, height, resolution
        file.write((char *)&width_, sizeof(int32_t));
        file.write((char *)&height_, sizeof(int32_t));
        file.write((char *)&resolution_, sizeof(float));
        // write pixel data size
        int32_t pixel_data_size = sizeof(T);
        file.write((char *)&pixel_data_size, sizeof(int32_t));
        // write child map w, h, child map count
        file.write((char *)&child_map_w_, sizeof(int32_t));
        file.write((char *)&child_map_h_, sizeof(int32_t));
        file.write((char *)&child_map_count_, sizeof(int32_t));
        // write non-empty child map count
        int32_t non_empty_child_map_count = 0;
        for (int32_t i = 0; i < child_map_count_; i++)
            if (child_maps_[i].data_ != nullptr) non_empty_child_map_count++;
        file.write((char *)&non_empty_child_map_count, sizeof(int32_t));
        // write non-empty child map datas
        for (int32_t i = 0; i < child_map_count_; i++) {
            if (child_maps_[i].data_ == nullptr) continue;
            // write child map index, x, y
            file.write((char *)&i, sizeof(int32_t));
            file.write((char *)&child_maps_[i].x_, sizeof(int32_t));
            file.write((char *)&child_maps_[i].y_, sizeof(int32_t));
            // write child map data
            file.write((char *)child_maps_[i].data_, sizeof(T) * child_maps_[i].w_ * child_maps_[i].h_);
        }
        // calculate total size
        int32_t total_size = file.tellg();
        file.close();
        return total_size;
    }
    /// @brief 保存地图数据到数据缓冲区
    /// @param filename 文件名
    /// @return 保存的像素点数量
    int32_t Save(const char *filename) {
        return Save(filename, 0, 0, width_, height_);
    }
    /// @brief 从文件加载地图数据
    /// @param filename 文件名
    /// @return 加载的像素点数量
    int32_t Load(const char *filename) {
        std::fstream file;
        file.open(filename, std::ios::in | std::ios::binary);
        if (!file.is_open()) return -1;
        // clear old data
        Clear();
        delete[] child_maps_;
        // read width, height, resolution
        file.read((char *)&width_, sizeof(int32_t));
        file.read((char *)&height_, sizeof(int32_t));
        file.read((char *)&resolution_, sizeof(float));
        // read pixel data size
        int32_t pixel_data_size = 0;
        file.read((char *)&pixel_data_size, sizeof(int32_t));
        // read child map w, h, child map count
        file.read((char *)&child_map_w_, sizeof(int32_t));
        file.read((char *)&child_map_h_, sizeof(int32_t));
        file.read((char *)&child_map_count_, sizeof(int32_t));
        // read non-empty child map count
        int32_t non_empty_child_map_count = 0;
        file.read((char *)&non_empty_child_map_count, sizeof(int32_t));
        // read non-empty child map datas
        child_maps_ = new ChildSegmentMap<T>[child_map_count_];
        for (int32_t i = 0; i < non_empty_child_map_count; i++) {
            // read child map index, x, y
            int32_t child_map_index = 0;
            file.read((char *)&child_map_index, sizeof(int32_t));
            if (child_map_index < 0 || child_map_index >= child_map_count_) break;
            ChildSegmentMap<T> *child_map = &child_maps_[child_map_index];
            file.read((char *)&child_map->x_, sizeof(int32_t));
            file.read((char *)&child_map->y_, sizeof(int32_t));
            // read child map data
            child_map->data_ = new T[width_ * child_map->h_];
            file.read((char *)child_map->data_, sizeof(T) * child_map->w_ * child_map->h_);
        }
        file.close();
    }
    /// @brief 保存地图数据到缓冲区
    /// @param data 地图数据缓冲区指针
    /// @param size 地图数据缓冲区大小
    /// @param x 需要保存的起始x坐标
    /// @param y 需要保存的起始y坐标
    /// @param w 需要保存的宽度
    /// @param h 需要保存的高度
    /// @return 保存的像素点数量
    int32_t Save(const uint8_t *data, int32_t size, int32_t x, int32_t y, int32_t w, int32_t h) {
        // memory layout is the same as file layout
        if (size < GetMapDataSize()) return -1;
        // write width, height, resolution
        int32_t *ptr = (int32_t *)data;
        *ptr++ = width_;
        *ptr++ = height_;
        *((float *)ptr) = resolution_;
        ptr++;
        // write pixel data size
        *ptr++ = sizeof(T);
        // write child map w, h, child map count
        *ptr++ = child_map_w_;
        *ptr++ = child_map_h_;
        *ptr++ = child_map_count_;
        // write non-empty child map count
        int32_t non_empty_child_map_count = 0;
        for (int32_t i = 0; i < child_map_count_; i++)
            if (child_maps_[i].data_ != nullptr) non_empty_child_map_count++;
        *ptr++ = non_empty_child_map_count;
        // write non-empty child map datas
        for (int32_t i = 0; i < child_map_count_; i++) {
            if (child_maps_[i].data_ == nullptr) continue;
            // write child map index, x, y
            *ptr++ = i;
            *ptr++ = child_maps_[i].x_;
            *ptr++ = child_maps_[i].y_;
            // write child map data
            int32_t data_size = sizeof(T) * child_maps_[i].w_ * child_maps_[i].h_;
            memcpy(ptr, child_maps_[i].data_, data_size);
            ptr += data_size;
        }
        return (uint8_t *)ptr - data;
    }

    /// @brief 保存地图数据到缓冲区
    /// @param data 地图数据缓冲区指针
    /// @param size 地图数据缓冲区大小
    /// @return 保存的像素点数量
    int32_t Save(const uint8_t *data, int32_t size) {
        return Save(data, size, 0, 0, width_, height_);
    }

    /// @brief 从缓冲区加载地图数据
    /// @param data 地图数据缓冲区指针
    /// @param size 地图数据缓冲区大小
    /// @return 加载的像素点数量
    int32_t Load(const uint8_t *data, int32_t size) {
        // memory layout is the same as file layout
        if (size < GetMapDataSize()) return -1;
        // clear old data
        Clear();
        delete[] child_maps_;
        // read width, height, resolution
        int32_t *ptr = (int32_t *)data;
        width_ = *ptr++;
        height_ = *ptr++;
        resolution_ = *((float *)ptr);
        ptr++;
        // read pixel data size
        int32_t pixel_data_size = 0;
        pixel_data_size = *ptr++;
        // read child map w, h, child map count
        child_map_w_ = *ptr++;
        child_map_h_ = *ptr++;
        child_map_count_ = *ptr++;
        // read non-empty child map count
        int32_t non_empty_child_map_count = 0;
        non_empty_child_map_count = *ptr++;
        // read non-empty child map datas
        child_maps_ = new ChildSegmentMap<T>[child_map_count_];
        for (int32_t i = 0; i < non_empty_child_map_count; i++) {
            // read child map index, x, y
            int32_t child_map_index = 0;
            child_map_index = *ptr++;
            ChildSegmentMap<T> *child_map = &child_maps_[child_map_index];
            child_map->x_ = *ptr++;
            child_map->y_ = *ptr++;
            // read child map data
            child_map->Create();
            int32_t data_size = sizeof(T) * child_map->w_ * child_map->h_;
            memcpy(child_map->data_, ptr, data_size);
            uint8_t *data_ptr = (uint8_t *)ptr;
            data_ptr += data_size;
            ptr = (int32_t *)data_ptr;
        }
        return (uint8_t *)ptr - data;
    }

private:
    template <typename TT>
    struct ChildSegmentMap {
        int32_t x_;
        int32_t y_;
        TT *data_ = nullptr;
    };

    float resolution_;
    int32_t width_, height_;
    int32_t child_map_h_, child_map_w_;
    ChildSegmentMap<T> *child_maps_;
    int32_t child_map_count_, child_map_w_factor_;
    T empty_data_;

    /// @brief 获取给定像素点所在的子地图
    /// @param x 像素的x坐标
    /// @param y 像素的y坐标
    /// @param create_if_empty 如果子地图数据是空，是否创建
    /// @return 像素指针
    ChildSegmentMap<T> *GetChildMap(int32_t x, int32_t y, bool create_if_empty = false) const {
        // Calulate child map index
        int32_t child_map_index = (x / child_map_w_) + (y / child_map_h_) * child_map_w_factor_;
        // check if child map exist, if not exist and create_if_not_exist is true, create it
        if (child_map_index < 0 || child_map_index >= child_map_count_) return nullptr;
        auto child_map = &child_maps_[child_map_index];
        if (child_map->data_ == nullptr) {
            if (!create_if_empty) return nullptr;
            child_map->data_ = new T[child_map_w_ * child_map_h_];
            memset(child_map->data_, 0, sizeof(T) * child_map_w_ * child_map_h_);
        }
        return child_map;
    }
};