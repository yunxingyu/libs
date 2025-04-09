#include "shm_navi_map.h"
#include "default_config.h"
#include <cstring>
#include <iostream>
#include <fstream>

#define MAP_MAX_SIZE EXTEND_MAX_AREA * std::ceil(1 / (DEFAULT_RESOLUTION * DEFAULT_RESOLUTION)) // 10000平，一个栅格5cm
#define ELEC_BRIDGE_PATH_MAX_SIZE 4 * std::sqrt(EXTEND_MAX_AREA) * std::ceil(1 / (DEFAULT_RESOLUTION)) // 5cm一个点，一米20个点，总电子桥长暂定400m

static const uint32_t share_mem_size_ = sizeof(std::atomic_bool)        // spin_lock_
                                      + sizeof(MapParam)                // remote_map_param_ptr_
                                      + sizeof(uint32_t) * 3                // size_+ total_area_
                                      + sizeof(bool) *  2                // has_remote_map_
                                      + MAP_MAX_SIZE * sizeof(uint8_t)  // remote_map_data_ptr_
                                      + sizeof(uint32_t)                // elec_bridge_path_len_
                                      + ELEC_BRIDGE_PATH_MAX_SIZE * sizeof(Point2D)  //elec_bridge_path_point_ptr_
                                      + sizeof(Point2D);  // charger_point_ptr_

NaviMap::NaviMap() {
    shm_ = new SharedMemory(SHM_NAVIMAP_FILE, share_mem_size_);
    if (shm_ == nullptr) {
        LOGE("creat NaviMap sharememory failed \n");
        remote_map_param_ptr_ = nullptr;
        remote_map_data_ptr_ = nullptr;
        return;
    }
    uint32_t total_size = shm_->GetShareMemroySize();
    if (share_mem_size_ != total_size) {
        LOGD("share_mem_size_ = %d, total_size = %d", int(share_mem_size_), int(total_size));
        LOGE("creat NaviMap sharememory size failed\n");
        remote_map_param_ptr_ = nullptr;
        remote_map_data_ptr_ = nullptr;
        delete shm_;
        shm_ = nullptr;
        return;
    }

    spin_lock_ = new SpinLock(shm_->Ptr<std::atomic_bool>());
    size_t offset = sizeof(std::atomic_bool);

    size_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    ride_id_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    total_area_= shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    has_remote_map_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    can_acc_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    remote_map_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);

    remote_map_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += MAP_MAX_SIZE * sizeof(uint8_t);

    elec_bridge_path_len_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    elec_bridge_path_point_ptr_ = shm_->Ptr<Point2D>(offset);
    offset += sizeof(Point2D);

    charger_point_ptr_ = shm_->Ptr<Point2D>(offset);
}

NaviMap::~NaviMap() {
    if (nullptr != shm_) {
        LOGE("creat NaviMap sharememory  failed \n");
        delete shm_;
    }
}

NaviMap *NaviMap::GetInstance() {
    static NaviMap navi_map;
    return &navi_map;
}

bool NaviMap::updateRemoteMapToShm(const MapData &remote_map, bool is_remote) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (remote_map.MapSize() > MAP_MAX_SIZE) {
        LOGE("Exceed! Remote map size: %d, Exceeds limit: %d", remote_map.MapSize(), MAP_MAX_SIZE);
        spin_lock_->unlock();
        return false;
    }

    if (is_remote) {
        *has_remote_map_ = true;
    }
    *remote_map_param_ptr_ = remote_map.GetMapParam();
    *size_ = remote_map.MapSize();
    LOGD("remote map size = %d", *size_);

    std::copy(remote_map.GetMapDataPtr(), remote_map.GetMapDataPtr() + *size_, remote_map_data_ptr_);

    spin_lock_->unlock();
    return true;
}

bool NaviMap::getRemoteMapFromShm(MapData &remote_map) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (*size_ == 0) {
        spin_lock_->unlock();
        return false;
    } else {
        remote_map = MapData(*remote_map_param_ptr_, remote_map_data_ptr_);
    }
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateElecBridgePathToShm(const std::vector<Point2D> &path_points, bool all_reset) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    uint32_t input_path_len = path_points.size();
    if (all_reset) {
        if (input_path_len > ELEC_BRIDGE_PATH_MAX_SIZE) {
            LOGE("Input electronic bridge path exceeds the limit!");
            spin_lock_->unlock();
            return false;
        } else {
            memcpy((elec_bridge_path_point_ptr_), path_points.data(), input_path_len * sizeof(Point2D));
            *elec_bridge_path_len_ = input_path_len;
        }
    } else {
        if (*elec_bridge_path_len_ + input_path_len > ELEC_BRIDGE_PATH_MAX_SIZE) {
            LOGE("Input electronic bridge path exceeds the limit!");
            spin_lock_->unlock();
            return false;
        } else {
            memcpy((elec_bridge_path_point_ptr_ + *elec_bridge_path_len_), path_points.data(), input_path_len * sizeof(Point2D));
            *elec_bridge_path_len_ += input_path_len;
        }
    }
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetElecBridgePathFromShm(std::vector<Point2D> &path_points) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (*elec_bridge_path_len_ == 0) {
        // LOGD("No electronic bridge stored in Shm!");
        spin_lock_->unlock();
        return false;
    }

    path_points.resize(*elec_bridge_path_len_);
    memcpy(path_points.data(), elec_bridge_path_point_ptr_, *elec_bridge_path_len_ * sizeof(Point2D));

    spin_lock_->unlock();
    return true;
}

bool NaviMap::DeleteRemoteMapAndElecBridgeFromShm() {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    memset(remote_map_data_ptr_, 0, MAP_MAX_SIZE * sizeof(uint8_t));
    memset(elec_bridge_path_point_ptr_, 0, ELEC_BRIDGE_PATH_MAX_SIZE * sizeof(Point2D));
    *size_ = 0;
    *elec_bridge_path_len_ = 0;
    *has_remote_map_ = false;

    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateRemoteMapAreaToShm(uint32_t area) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    *total_area_ = area;
    LOGD("remote map mow area = %d [%.2f m^2]", *total_area_, (float) *total_area_ * 0.05 * 0.05);

    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetRemoteMapArea(uint32_t &area) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (total_area_ == nullptr) {
        spin_lock_->unlock();
        return false;
    }
    area = *total_area_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateChargerPointToShm(const Point2D &charger_point) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    charger_point_ptr_->x = charger_point.x;
    charger_point_ptr_->y = charger_point.y;
    LOGD("UpdateChargerPointToShm | charger point = (%d, %d)", charger_point.x, charger_point.y);
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetChargerPointFromShm(Point2D &charger_point) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (charger_point_ptr_ == nullptr) {
        spin_lock_->unlock();
        return false;
    }
    charger_point.x = charger_point_ptr_->x;
    charger_point.y = charger_point_ptr_->y;
    LOGD("GetChargerPointFromShm | charger point = (%d, %d)", charger_point.x, charger_point.y);
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateIfAccAvailable(bool can_acc) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (can_acc ^ *can_acc_) {
        LOGD("UpdateIfAccAvailable | can_acc = %d", can_acc);
    }
    *can_acc_ = can_acc;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetIfAccAvailable(bool &can_acc) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    can_acc = *can_acc_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::SetRideId(uint32_t ride_id) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (*ride_id_ != ride_id) {
        LOGD("SetRideId | ride_id changed from %d to %d", *ride_id_, ride_id);
        *ride_id_ = ride_id;
    }
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetRideId(uint32_t &ride_id) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    ride_id = *ride_id_;
    spin_lock_->unlock();
    return true;
}