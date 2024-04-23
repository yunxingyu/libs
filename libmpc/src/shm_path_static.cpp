#include "shm_path_static.h"
#include <cmath>
#include "date_time.h"
#include "default_config.h"
#include "file_utils.h"
#include "ld_log.h"

#define PATH_STATIC_NUMBER 50       //< 能存放静态路径的条数
#define PATH_STATIC_MAX_SIZE  4000      //< 单条静态路径的点数 20点/m * 200m = 4000
// OFFSET_OF(MowPath, path_points) 为MowPath 前两个path_len、path_id成员的长度和
static const uint32_t share_mem_size_ = sizeof(std::atomic_bool) 
                                      + OFFSET_OF(ElectronicBridge, path) * PATH_STATIC_NUMBER
                                      + sizeof(Point2D) * PATH_STATIC_MAX_SIZE * PATH_STATIC_NUMBER;

ShmPathStatic::ShmPathStatic() {
    shm_ = new SharedMemory(SHM_PATH_STATIC_FILE, share_mem_size_);
    if (shm_ == nullptr) {
        LOGE("creat path_static sharememory failed \n");
        return;
    }
    uint32_t total_size = shm_->GetShareMemroySize();
    if (share_mem_size_ != total_size) {
        LOGE("creat path_static sharememory size failed\n");
        delete shm_;
        shm_ = nullptr;
        return;
    }

    spin_lock_ = new SpinLock(shm_->Ptr<std::atomic_bool>());
    size_t offset = sizeof(std::atomic_bool);

    len_count_ptr_ = shm_->Ptr<uint32_t>(offset);   // 初始化电子桥数量记录指针
    // LOGD("path_static sharememory existed %d electronic bridge!",*len_count_ptr_);
    offset += sizeof(uint32_t);

    path_static_list_ptr_ = shm_->Ptr<ElectronicBridge>(offset);    // 初始化电子桥内存块
    offset += OFFSET_OF(ElectronicBridge, path) * PATH_STATIC_NUMBER;   // OFFSET_OF(ElectronicBridge, path) = 35

    path_static_point_ptr_ = shm_->Ptr<Point2D>(offset);            // 初始化电子桥路径内存块
    path_capacity_ = (share_mem_size_ - offset) / sizeof(Point2D);
}

ShmPathStatic::~ShmPathStatic() {
    if (nullptr != shm_) {
        LOGE("creat path_static sharememory failed \n");
        delete shm_;
    }
}

ShmPathStatic *ShmPathStatic::GetInstance() {
    static ShmPathStatic shm_path_static;
    return &shm_path_static;
}

uint32_t ShmPathStatic::GetElectronicLen() {
    return *len_count_ptr_;
}

bool ShmPathStatic::AddPathStaticPoint(uint32_t elec_bridge_id, const std::vector<Point2D> &path_points, bool reset) {
    if (nullptr == shm_) {
        LOGE("creat path_static sharememory failed \n");
        return false;
    }
    
    if (elec_bridge_id + 1 > (*len_count_ptr_)) {
        ++(*len_count_ptr_);  // 出现新的电子桥
        LOGD("++(*len_count_ptr_)");
        LOGD("elec_bridge_id= %d, (*len_count_ptr_)= %d", elec_bridge_id, (*len_count_ptr_));
    }
    
    /*计算空间是否能够存储*/
    spin_lock_->lock();
    uint32_t input_path_len = path_points.size();
    ElectronicBridge* cur_id_elec_bridge_ptr = path_static_list_ptr_ + elec_bridge_id;
    Point2D* cur_id_path_ptr = path_static_point_ptr_ + elec_bridge_id * PATH_STATIC_MAX_SIZE;

    // 内存代码，勿动！！
    if (reset) {
        if (input_path_len > PATH_STATIC_MAX_SIZE) {
            memcpy((cur_id_path_ptr), path_points.data(), PATH_STATIC_MAX_SIZE * sizeof(Point2D));
            __updateElectronicBridgeLength(cur_id_elec_bridge_ptr, cur_id_path_ptr, path_points, PATH_STATIC_MAX_SIZE);
            cur_id_elec_bridge_ptr->path_len = PATH_STATIC_MAX_SIZE;
            LOGE("input:%d paths but memroy insufficient only store %d paths ", input_path_len, PATH_STATIC_MAX_SIZE);
        } else {
            memcpy((cur_id_path_ptr), path_points.data(), input_path_len * sizeof(Point2D));
            __updateElectronicBridgeLength(cur_id_elec_bridge_ptr, cur_id_path_ptr, path_points, input_path_len);
            cur_id_elec_bridge_ptr->path_len = input_path_len;
        }
    } else {
        if (cur_id_elec_bridge_ptr->path_len == PATH_STATIC_MAX_SIZE) {
            LOGE("input:%d paths but memroy insufficient already store %d paths ", input_path_len, cur_id_elec_bridge_ptr->path_len);
            spin_lock_->unlock();
            return false;
        }
        if ((input_path_len + cur_id_elec_bridge_ptr->path_len) > PATH_STATIC_MAX_SIZE) {
            int path_len = PATH_STATIC_MAX_SIZE - cur_id_elec_bridge_ptr->path_len;
            memcpy((cur_id_path_ptr + cur_id_elec_bridge_ptr->path_len), path_points.data(), path_len * sizeof(Point2D));
            __updateElectronicBridgeLength(cur_id_elec_bridge_ptr, cur_id_path_ptr, path_points, path_len);
            cur_id_elec_bridge_ptr->path_len += path_len;
            LOGE("input:%d paths but memroy insufficient only store %d paths ", input_path_len, path_len);
        } else {
            memcpy((cur_id_path_ptr + cur_id_elec_bridge_ptr->path_len), path_points.data(), input_path_len * sizeof(Point2D));
            __updateElectronicBridgeLength(cur_id_elec_bridge_ptr, cur_id_path_ptr, path_points, input_path_len);
            cur_id_elec_bridge_ptr->path_len += input_path_len;
            // LOGD("ShmPathStatic::AddPathStaticPoint(): recording, input_path_len = %d, cur_id_elec_bridge_ptr->path_len = %d", 
            //     input_path_len,cur_id_elec_bridge_ptr->path_len);
        }
    }

    spin_lock_->unlock();
    return true;
}

void ShmPathStatic::__updateElectronicBridgeLength(ElectronicBridge* cur_id_elec_bridge_ptr, 
                                                   Point2D* cur_id_path_ptr, 
                                                   const std::vector<Point2D> &path_points, 
                                                   uint32_t vaild_len) {
    if (nullptr == shm_) {
        LOGE("creat path_static sharememory failed \n");
        return;
    }
    if (vaild_len > path_points.size()) {
        LOGE("__updateElectronicBridgeLength() | ERROR: vaild_len > path_points.size()!");
        return;
    }
    if (path_points.size() == 0) {
        LOGE("path_points.size() == 0 !");
        return;
    }

    spin_lock_->lock();
    if (vaild_len > 1) {
        // 路径点两个及以上
        Point2D last_point = path_points[0];
        for (uint32_t i = 1; i < vaild_len; ++i) {
            float tmp = std::hypot(path_points[i].x - last_point.x, path_points[i].y - last_point.y) / 1000;
            cur_id_elec_bridge_ptr->length += tmp;
            last_point = path_points[i];
        }
    }

    if (cur_id_elec_bridge_ptr->path_len > 0) {
        int end_x = (cur_id_path_ptr + cur_id_elec_bridge_ptr->path_len - 1)->x;
        int end_y = (cur_id_path_ptr + cur_id_elec_bridge_ptr->path_len - 1)->y;
        // LOGD("endxy(%d,%d)",end_x,end_y);
        float tmp = std::hypot(path_points[0].x - end_x, path_points[0].y - end_y) / 1000;
        if (tmp > 0.15) {
            LOGE("Something Wrong! update Electronic Bridge Length Failed!");
        }
        cur_id_elec_bridge_ptr->length += tmp;
    }

    // LOGD("Update no.%d electronic bridge length, now = %.2f", *len_count_ptr_-1, cur_id_elec_bridge_ptr->length);

    spin_lock_->unlock();
}

bool ShmPathStatic::GetAllPathStaticPoint(std::vector<ElectronicBridge>* elec_bridge_list) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    if (*len_count_ptr_ == 0) {
        LOGD("0 electronic bridge in path_static sharememory!");
        return false;
    }
    for (uint32_t i = 0; i < *len_count_ptr_; ++i) {
        ElectronicBridge* cur_elec_bridge_ptr = path_static_list_ptr_ + i;
        Point2D* cur_path_ptr = path_static_point_ptr_ + i * PATH_STATIC_MAX_SIZE;
        ElectronicBridge tmp_elec_bridge(*cur_elec_bridge_ptr);
        // 这里的 (*cur_elec_bridge_ptr).path 为空，还需要对path赋值
        std::vector<Point2D> cur_path;
        for (uint32_t j = 0; j < cur_elec_bridge_ptr->path_len; ++j) {
            cur_path.emplace_back(*(cur_path_ptr + j));
        }
        // 注意这里获取电子桥，会创建临时path，不会改变共享内存中 ElectronicBridge:path
        tmp_elec_bridge.path = cur_path;
        tmp_elec_bridge.endpoint[0] = cur_path.front();
        tmp_elec_bridge.endpoint[1] = cur_path.back();
        if (tmp_elec_bridge.path.size() != 0 && cur_path_ptr != nullptr) {
            elec_bridge_list->push_back(tmp_elec_bridge);
        } else {
            LOGD("GetAllPathStaticPoint(): Get no.%d electronic bridge failed!",i);
            return false;
        }
    }

    spin_lock_->unlock();
    return true;
}