#include <math.h>
#include <memory.h>
#include <algorithm>
#include <cstring>
#include <fstream>

#include "map_data.h"
#include "ld_log.h"

MapData::~MapData() {
    if (map_data_) {
        delete[] map_data_;
        map_data_ = nullptr;
    }
}

MapData::MapData(const MapData& copy) : param_(0, 0, 0, 0), map_data_(nullptr) {
    int old_size = MapSize();
    param_       = copy.param_;
    int map_size = param_.width_ * param_.height_;
    // 相同大小不重新申请释放内存
    if (old_size != map_size) {
        if (map_data_) {
            delete[] map_data_;
            map_data_ = nullptr;
        }
        if (map_size) {
            map_data_ = new uint8_t[map_size];
        }
    }
    if (map_size) {
        memcpy(map_data_, copy.map_data_, map_size);
    }
}

MapData::MapData(const MapData& copy, const Rect& rect) : param_(0, 0, 0, 0), map_data_(nullptr) {
    //判断数据合法
    if (rect.x < 0 || rect.y < 0 || rect.w < 0 || rect.h < 0 || rect.x + rect.w > copy.Width() ||
        rect.y + rect.h > copy.Height()) {
        LOGD("roi: %d, %d, %d, %d mapw %d maph %d", rect.x, rect.y, rect.w, rect.h, copy.Width(), copy.Height());
        EXPECTTRUE(false);
    }

    if (map_data_) {
        delete[] map_data_;
        map_data_ = nullptr;
    }
    int map_size = rect.w * rect.h;
    if (map_size) {
        map_data_ = new uint8_t[map_size];
    }

    param_.x_min_  = copy.param_.x_min_ + (rect.x) * copy.param_.resolution_;
    param_.y_min_  = copy.param_.y_min_ + (rect.y) * copy.param_.resolution_;
    param_.width_  = rect.w;
    param_.height_ = rect.h;
    //复制地图id
    uint64_t map_id = copy.param_.GetId();
    param_.SetId(map_id);
    //内存迁移
    for (int i = 0; i < rect.h; i++) {
        memcpy(&map_data_[i * param_.width_], &copy.map_data_[(rect.y + i) * copy.param_.width_ + rect.x], rect.w);
    }
}

MapData::MapData(MapParam param, uint8_t val) : param_(0, 0, 0, 0), map_data_(nullptr) {
    int old_size = MapSize();
    param_       = param;
    int map_size = param_.width_ * param_.height_;
    // 相同大小不重新申请释放内存
    if (old_size != map_size) {
        if (map_data_) {
            delete[] map_data_;
            map_data_ = nullptr;
        }
        if (map_size) {
            map_data_ = new uint8_t[map_size];
        }
    }
    if (map_size) {
        memset(map_data_, val, map_size);
    }
}

MapData::MapData(MapParam param, uint8_t* map_data) : param_(0, 0, 0, 0), map_data_(nullptr) {
    int old_size = MapSize();
    param_       = param;
    int map_size = param_.width_ * param_.height_;
    // 相同大小不重新申请释放内存
    if (old_size != map_size) {
        if (map_data_) {
            delete[] map_data_;
            map_data_ = nullptr;
        }
        if (map_size) {
            map_data_ = new uint8_t[map_size];
        }
    }
    if (map_size) {
        memcpy(map_data_, map_data, map_size);
    }
}

void MapData::Reconstruction(const MapParam& param, uint8_t* map_data) {
    int old_size = MapSize();
    param_       = param;
    int map_size = param_.width_ * param_.height_;
    // 相同大小不重新申请释放内存
    if (old_size != map_size) {
        if (map_data_) {
            delete[] map_data_;
            map_data_ = nullptr;
        }
        if (map_size) {
            map_data_ = new uint8_t[map_size];
        }
    }
    if (map_size) {
        memcpy(map_data_, map_data, map_size);
    }
}

MapData::MapData() : param_(0, 0, 0, 0), map_data_(nullptr) {}

uint32_t MapData::MapSize() const { return param_.width_ * param_.height_; }

uint32_t MapData::DataSize() const { return (sizeof(MapParam) + MapSize()); }

uint8_t* MapData::Serialize(uint32_t& len) {
    len         = DataSize();
    uint8_t* re = new uint8_t[len];

    uint8_t* p = re;

    memcpy(p, &param_, sizeof(param_));
    p += sizeof(param_);

    int map_size = param_.width_ * param_.height_;
    if (map_size) {
        memcpy(p, map_data_, map_size);
    }
    return re;
}

void MapData::Serialize(uint8_t* dst) {
    memcpy(dst, &param_, sizeof(param_));
    dst += sizeof(param_);

    int map_size = param_.width_ * param_.height_;
    if (map_size) {
        memcpy(dst, map_data_, map_size);
    }
}

void MapData::Deserialize(uint8_t* src) {
    int old_size = MapSize();
    memcpy((uint8_t*)&param_, src, sizeof(param_));
    src += sizeof(param_);

    int map_size = param_.width_ * param_.height_;

    // 相同大小不重新申请释放内存
    if (old_size != map_size) {
        if (map_data_) {
            delete[] map_data_;
            map_data_ = nullptr;
        }
        if (map_size) {
            map_data_ = new uint8_t[map_size];
        }
    }
    if (map_size) {
        memcpy(map_data_, src, map_size);
    }
}

int MapData::x2idx(float x) const { return param_.x2idx(x); }
int MapData::y2idx(float y) const { return param_.y2idx(y); }

float MapData::idx2x(unsigned int cx) const { return param_.idx2x(cx); }
float MapData::idx2y(unsigned int cy) const { return param_.idy2y(cy); }

uint8_t MapData::GetMapDataValue(uint32_t x, uint32_t y) { return map_data_[x + y * param_.width_]; }

uint64_t MapData::GetId() { return param_.GetId(); }
void MapData::SetId(uint64_t id) { param_.SetId(id); }

MapData& MapData::operator=(const MapData& map) {
    if (this != &map) {   ///< 如果是自身不操作
        int old_size = MapSize();
        param_       = map.param_;
        int map_size = param_.width_ * param_.height_;

        // 相同大小不重新申请释放内存
        if (old_size != map_size) {
            if (map_data_) {
                delete[] map_data_;
                map_data_ = nullptr;
            }
            if (map_size) {
                map_data_ = new uint8_t[map_size];
            }
        }
        if (map_size) {
            memcpy(map_data_, map.map_data_, map_size);
        }
    }
    return *this;
}

///< 重点函数
///< 这个函数必须通过 protocol\samples\maps\src\sample_maps.cpp 测试
void MapData::Resize(MapParam param_new, uint8_t ext_val) {
    if (abs(param_new.resolution_ - param_.resolution_) > 0.0001) {
        printf("Tmapdata resize error param_new.resolution_ %f "
               "param_.resolution_ %f \n",
               param_new.resolution_, param_.resolution_);
        EXPECTTRUE(false);
        return;
    }

    ////< 如果要求的 param_new  一定要能覆盖住  param_;
    ////< Resize后的 param 是param_new 与param_的最小外接矩形
    // float param_x_min     = param_.x_min_;
    // float param_y_min     = param_.y_min_;
    // float param_x_max     = param_.x_min_ + param_.resolution_ * param_.width_;
    // float param_y_max     = param_.y_min_ + param_.resolution_ * param_.height_;
    // float param_new_x_min = param_new.x_min_;
    // float param_new_y_min = param_new.y_min_;
    // float param_new_x_max = param_new.x_min_ + param_new.resolution_ * param_new.width_;
    // float param_new_y_max = param_new.y_min_ + param_new.resolution_ * param_new.height_;
    // float min_x           = (std::min)(param_x_min, param_new_x_min);
    // float min_y           = (std::min)(param_y_min, param_new_y_min);
    // float max_x           = (std::max)(param_x_max, param_new_x_max);
    // float max_y           = (std::max)(param_y_max, param_new_y_max);
    // param_new             = MapParam(min_x,                                        ///<
    //                                  min_y,                                        ///<
    //                                  (max_x - min_x) / param_.resolution_ + 0.5,   ///<
    //                                  (max_y - min_y) / param_.resolution_ + 0.5    ///<
    //             );

    // 相同参数直接返回
    if (param_new.width_ == param_.width_ && param_new.height_ == param_.height_ &&
        fabs(param_new.x_min_ - param_.x_min_) < param_.resolution_ &&
        fabs(param_new.y_min_ - param_.y_min_) < param_.resolution_) {
        return;
    }

    // LOGD("%f %f %d %d",param_new.x_min_,param_new.y_min_,param_new.width_,param_new.height_);
    // LOGD("%f %f %d %d",param_.x_min_,param_.y_min_,param_.width_,param_.height_);

    uint8_t* p_map_data_new = new uint8_t[param_new.width_ * param_new.height_]();
    memset(p_map_data_new, ext_val, param_new.width_ * param_new.height_);

    /// 调整一下param_new 只能为  param_new.y_min_ = param_.y_min_ + n * param_.resolution_;
    ///< 将浮点数变成整数
    int x_trans      = round((param_new.x_min_ - param_.x_min_) / param_.resolution_);
    int y_trans      = round((param_new.y_min_ - param_.y_min_) / param_.resolution_);
    param_new.x_min_ = param_.x_min_ + param_.resolution_ * x_trans;
    param_new.y_min_ = param_.y_min_ + param_.resolution_ * y_trans;

    // 两个区域相交部分重合区域坐标在老地图上的位置 相对于老地图
    int cross_area_start_x = (std::max)(x_trans, 0);
    int cross_area_start_y = (std::max)(y_trans, 0);
    int cross_area_end_x   = (std::min)(x_trans + param_new.width_, param_.width_);
    int cross_area_end_y   = (std::min)(y_trans + param_new.height_, param_.height_);

    if (cross_area_start_x < cross_area_end_x && cross_area_start_y < cross_area_end_y) {
        /// ROI 相交

        // ROI宽 拷贝长度
        int copy_len = cross_area_end_x - cross_area_start_x;

        /// roi 在新地图上的偏移
        int off_set_x = (std ::min)((std::max)(-x_trans, 0), param_new.width_);
        int off_set_y = (std ::min)((std::max)(-y_trans, 0), param_new.height_);

        for (int y = cross_area_start_y; y < cross_area_end_y; y++) {
            int dst_idx = (y - cross_area_start_y + off_set_y) * param_new.width_ + off_set_x;
            int src_idx = y * param_.width_ + cross_area_start_x;
            memcpy(&p_map_data_new[dst_idx], &map_data_[src_idx], copy_len);
        }
    }

    delete[] map_data_;
    map_data_ = p_map_data_new;
    param_    = param_new;
}

uint8_t* MapData::GetMapDataPtr() const { return map_data_; }

MapParam MapData::GetMapParam() const { return param_; }

bool MapData::Read(const std::string& file_name) {
    // LOGD("ReadTMapDataFromRawDataFile...");
    std::ifstream fin;
    fin.open(file_name, std::ios_base::in | std::ios_base::binary);

    if (fin.is_open()) {
        MapParam param_tmp;
        fin.read((char*)&param_tmp, sizeof(MapParam));
        Resize(param_tmp, 0);
        fin.read((char*)&map_data_[0], param_.width_ * param_.height_);

        fin.close();
        return true;
    }
    return false;
}

bool MapData::Write(const std::string& file_name) {
    std::ofstream ofs;
    ofs.open(file_name, std::ios_base::out | std::ios_base::binary);
    if (ofs.is_open()) {
        ofs.write((char*)&param_, sizeof(MapParam));
        ofs.write((char*)&map_data_[0], param_.width_ * param_.height_);
        ofs.flush();

        ofs.close();
        // LOGD("SaveTMapDataToRawDataFile Done.");
        return true;
    }
    // SaveTMapDataToFile(&mTmapShow, path);
    return false;
}

#ifdef OPENCV
MapData::MapData(cv::Mat grayPic) {}

cv::Mat MapData::GetOpencvMat() {
    // 返回opencv 数据接口 拷贝
    return cv::Mat(Height(), Width(), CV_8U, GetMapDataPtr()).clone();
}
#endif

// MapData MapData::RotateMap(Pose2D old_to_new_coord, uint8_t defValue) {
//     MapData new_map(param_, defValue);
//     uint8_t *new_map_ptr = new_map.GetMapDataPtr();
//     uint8_t *map_data_ptr = map_data_;

//     int w = param_.width_;
//     int h = param_.height_;

//     //矩阵变换
//     Eigen::Matrix3d old2new;
//     old2new(0, 0) = cos(old_to_new_coord.Phi());
//     old2new(0, 1) = -sin(old_to_new_coord.Phi());
//     old2new(0, 2) = old_to_new_coord.x;
//     old2new(1, 0) = sin(old_to_new_coord.Phi());
//     old2new(1, 1) = cos(old_to_new_coord.Phi());
//     old2new(1, 2) = old_to_new_coord.y;
//     old2new(2, 0) = 0;
//     old2new(2, 1) = 0;
//     old2new(2, 2) = 1;

//     Eigen::Matrix3d new2old = old2new.inverse();

//     Eigen::Matrix3d pix2w;
//     pix2w(0, 0) = DEFAULT_RESOLUTION;
//     pix2w(0, 1) = 0;
//     pix2w(0, 2) = param_.x_min_;
//     pix2w(1, 0) = 0;
//     pix2w(1, 1) = DEFAULT_RESOLUTION;
//     pix2w(1, 2) = param_.y_min_;
//     pix2w(2, 0) = 0;
//     pix2w(2, 1) = 0;
//     pix2w(2, 2) = 1;

//     Eigen::Matrix3d w2pix;
//     w2pix(0, 0) = 1.0f / DEFAULT_RESOLUTION;
//     w2pix(0, 1) = 0;
//     w2pix(0, 2) = -param_.x_min_ / DEFAULT_RESOLUTION;
//     w2pix(1, 0) = 0;
//     w2pix(1, 1) = 1.0f / DEFAULT_RESOLUTION;
//     w2pix(1, 2) = -param_.y_min_ / DEFAULT_RESOLUTION;
//     w2pix(2, 0) = 0;
//     w2pix(2, 1) = 0;
//     w2pix(2, 2) = 1;

//     ////转置之后的矩阵不是标准阵
//     // Eigen::Matrix3d w2pix = pix2w.reverse();
//     // LOGD("%f %f %f", w2pix(0, 0), w2pix(0, 1), w2pix(0, 2));
//     // LOGD("%f %f %f", w2pix(1, 0), w2pix(1, 1), w2pix(1, 2));
//     // LOGD("%f %f %f", w2pix(2, 0), w2pix(2, 1), w2pix(2, 2));
//     LOGD("=========");
//     int old_idx = 0;
//     int new_idx = 0;

//     Eigen::Matrix3d new_pix_2_old_pix = w2pix * new2old * pix2w;

//     double a00 = new_pix_2_old_pix(0, 0);
//     double a01 = new_pix_2_old_pix(0, 1);
//     double a02 = new_pix_2_old_pix(0, 2);
//     double a10 = new_pix_2_old_pix(1, 0);
//     double a11 = new_pix_2_old_pix(1, 1);
//     double a12 = new_pix_2_old_pix(1, 2);

//     int oldx, oldy;
//     for (int y = 0; y < h; y++) {
//         for (int x = 0; x < w; x++) {
//             new_idx = x + y * w;
//             oldx    = a00 * x + a01 * y + a02 + 0.5f;
//             oldy    = a10 * x + a11 * y + a12 + 0.5f;

//             if (oldx < 0 || oldx >= w || oldy < 0 || oldy >= h)
//                 continue;

//             old_idx          = oldx + oldy * w;
//             new_map_ptr[new_idx] = map_data_ptr[old_idx];
//         }
//     }
//  LOGD("=========");
//     return new_map;
// }