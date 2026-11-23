#include "shm_navi_map.h"
#include "default_config.h"
#include <cstring>
#include <iostream>
#include <fstream>

#define MAP_MAX_SIZE EXTEND_MAX_AREA * std::ceil(1 / (DEFAULT_RESOLUTION * DEFAULT_RESOLUTION)) // 10000平，一个栅格5cm
#define ELEC_BRIDGE_PATH_MAX_SIZE 4 * std::sqrt(EXTEND_MAX_AREA) * std::ceil(1 / (DEFAULT_RESOLUTION)) // 5cm一个点，一米20个点，总电子桥长暂定400m
#define RIDE_ID_MAX_NUM 1000 // 骑线段最大数量
#define EDGE_CUTTING_ID_MAX_NUM 1000 // 打边段最大数量
static const uint32_t share_mem_size_ = sizeof(std::atomic_bool)        // spin_lock_
                                      + sizeof(MapParam) * 3               // remote_map_param_ptr_ + seg_map_param_ptr_ + conf_map_param_ptr_
                                      + sizeof(uint32_t) * 3                // size_+ total_area_
                                      + sizeof(uint32_t)                 // segmap_size_
                                      + sizeof(uint32_t)                 // confmap_size_
                                      + sizeof(bool) *  10               // has_remote_map_
                                      + MAP_MAX_SIZE * sizeof(uint8_t) * 3  // remote_map_data_ptr_ + seg_map_data_ptr_ + conf_map_data_ptr_
                                      + sizeof(uint32_t)                // elec_bridge_path_len_
                                      + ELEC_BRIDGE_PATH_MAX_SIZE * sizeof(Point2D)  //elec_bridge_path_point_ptr_
                                      + sizeof(Point2D)  // charger_point_ptr_
                                      + sizeof(uint8_t) * 2  // adaptive_mow_heading_
                                      + sizeof(uint32_t) * (RIDE_ID_MAX_NUM + 1)  // invalid_ride_ids_ + invalid_ride_ids_len_
                                      + sizeof(uint32_t) * (EDGE_CUTTING_ID_MAX_NUM + 1) // invalid_edge_cutting_ids_ + invalid_edge_cutting_ids_len_
                                      + sizeof(uint8_t);                 // person_alert_level_

NaviMap::NaviMap() {
    shm_ = new SharedMemory(SHM_NAVIMAP_FILE, share_mem_size_);
    if (shm_ == nullptr) {
        LOGE("creat NaviMap sharememory failed \n");
        remote_map_param_ptr_ = nullptr;
        remote_map_data_ptr_ = nullptr;
        seg_map_data_ptr_ = nullptr;
        seg_map_param_ptr_ = nullptr;
        conf_map_data_ptr_ = nullptr;
        conf_map_param_ptr_ = nullptr;
        return;
    }
    uint32_t total_size = shm_->GetShareMemroySize();
    if (share_mem_size_ != total_size) {
        LOGD("share_mem_size_ = %d, total_size = %d", int(share_mem_size_), int(total_size));
        LOGE("creat NaviMap sharememory size failed\n");
        remote_map_param_ptr_ = nullptr;
        remote_map_data_ptr_ = nullptr;
        seg_map_data_ptr_ = nullptr;
        seg_map_param_ptr_ = nullptr;
        conf_map_data_ptr_ = nullptr;
        conf_map_param_ptr_ = nullptr;
        delete shm_;
        shm_ = nullptr;
        return;
    }

    spin_lock_ = new SpinLock(shm_->Ptr<std::atomic_bool>());
    size_t offset = sizeof(std::atomic_bool);

    size_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    segmap_size_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    confmap_size_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    ride_id_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    total_area_= shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    has_remote_map_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    can_acc_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    reflex_action_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    is_backing_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    in_dump_region_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    close_dump_region_warn_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    can_create_dump_region_ = shm_->Ptr<uint8_t>(offset);
    offset += sizeof(uint8_t);

    create_elebridge_done_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    create_elebridge_start_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    edit_border_start_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    edit_border_end_ = shm_->Ptr<bool>(offset);
    offset += sizeof(bool);

    remote_map_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);

    remote_map_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += MAP_MAX_SIZE * sizeof(uint8_t);

    seg_map_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += MAP_MAX_SIZE * sizeof(uint8_t);

    seg_map_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);

    conf_map_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += MAP_MAX_SIZE * sizeof(uint8_t);

    conf_map_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);

    elec_bridge_path_len_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    elec_bridge_path_point_ptr_ = shm_->Ptr<Point2D>(offset);
    
    offset += (ELEC_BRIDGE_PATH_MAX_SIZE * sizeof(Point2D));

    charger_point_ptr_ = shm_->Ptr<Point2D>(offset);
    offset += sizeof(Point2D);

    adaptive_mow_heading_ = shm_->Ptr<uint8_t>(offset);
    offset += sizeof(uint8_t);

    invalid_ride_ids_len_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);

    invalid_ride_ids_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t) * RIDE_ID_MAX_NUM;

    invalid_edge_cutting_ids_len_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);
    LOGD("NaviMap init | invalid_edge_cutting_ids_len_=%p", (void*)invalid_edge_cutting_ids_len_);

    invalid_edge_cutting_ids_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t) * EDGE_CUTTING_ID_MAX_NUM;
    LOGD("NaviMap init | invalid_edge_cutting_ids_=%p", (void*)invalid_edge_cutting_ids_);

    person_alert_level_ = shm_->Ptr<uint8_t>(offset);
    offset += sizeof(uint8_t);

    *elec_bridge_path_len_ = 0;
    *adaptive_mow_heading_ = 255;
    *invalid_ride_ids_len_ = 0;
    *invalid_edge_cutting_ids_len_ = 0;
    *person_alert_level_ = PERSON_ALERT_NONE;
    LOGD("NaviMap init | all pointers initialized successfully, final offset=%zu", offset);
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

bool NaviMap::updateSegMapToShm(const MapData &seg_map) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (seg_map.MapSize() > MAP_MAX_SIZE) {
        LOGE("Exceed! seg_map map size: %d, Exceeds limit: %d", seg_map.MapSize(), MAP_MAX_SIZE);
        spin_lock_->unlock();
        return false;
    }

    *seg_map_param_ptr_ = seg_map.GetMapParam();
    *segmap_size_ = seg_map.MapSize();
    LOGD("segmap map size = %d", *segmap_size_);

    std::copy(seg_map.GetMapDataPtr(), seg_map.GetMapDataPtr() + *segmap_size_, seg_map_data_ptr_);

    spin_lock_->unlock();
    return true;
}

bool NaviMap::getSegMapFromShm(MapData &seg_map) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (*segmap_size_ == 0) {
        spin_lock_->unlock();
        return false;
    } else {
        seg_map = MapData(*seg_map_param_ptr_, seg_map_data_ptr_);
    }
    spin_lock_->unlock();
    return true;
}

bool NaviMap::updateConfMapToShm(const MapData &conf_map) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (conf_map.MapSize() > MAP_MAX_SIZE) {
        LOGE("Exceed! conf_map map size: %d, Exceeds limit: %d", conf_map.MapSize(), MAP_MAX_SIZE);
        spin_lock_->unlock();
        return false;
    }

    *conf_map_param_ptr_ = conf_map.GetMapParam();
    *confmap_size_ = conf_map.MapSize();
    LOGD("confmap map size = %d", *confmap_size_);

    std::copy(conf_map.GetMapDataPtr(), conf_map.GetMapDataPtr() + *confmap_size_, conf_map_data_ptr_);

    spin_lock_->unlock();
    return true;
}

bool NaviMap::getConfMapFromShm(MapData &conf_map) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (*confmap_size_ == 0) {
        spin_lock_->unlock();
        return false;
    } else {
        conf_map = MapData(*conf_map_param_ptr_, conf_map_data_ptr_);
    }
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateElecBridgePathToShm(const std::vector<Point2D> &path_points, bool all_reset) {
    LOGD("have to use the new interface, save.");
    return false;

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
    LOGD("have to use the new interface, read.");
    return false;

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

bool NaviMap::UpdateElecBridgePathToShm(const std::map<int32_t, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges, bool all_reset) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    uint32_t input_byte_len = 0;
    uint32_t all_point_size = 0;
    for (const auto& bridge : elec_bridges) {
        input_byte_len += sizeof(int32_t);//id
        input_byte_len += sizeof(int32_t);//point size
        input_byte_len += bridge.second.size() * sizeof(std::pair<int32_t, int32_t>);//points
        all_point_size += bridge.second.size();
    }
    LOGD("raw elec shm size = %d, add point size:%d, add shm size:%d, bridge size:%d", 
        *elec_bridge_path_len_, all_point_size, input_byte_len, elec_bridges.size());

    //elec_bridge_path_len_表示字节长度
    char* dest_ptr = reinterpret_cast<char*>(elec_bridge_path_point_ptr_);
    if (all_reset) {
        if (all_point_size > ELEC_BRIDGE_PATH_MAX_SIZE 
            || input_byte_len > (ELEC_BRIDGE_PATH_MAX_SIZE * sizeof(Point2D))) {
            LOGE("Input electronic bridge path exceeds the limit!");
            spin_lock_->unlock();
            return false;
        } else {
            int addLen = 0;
            for (const auto& bridge : elec_bridges) {
                memcpy(dest_ptr + addLen, &bridge.first, sizeof(int32_t));
                addLen += sizeof(int32_t);
                int32_t point_size = bridge.second.size();
                memcpy(dest_ptr + addLen, &point_size, sizeof(int32_t));
                addLen += sizeof(int32_t);
                memcpy(dest_ptr + addLen, bridge.second.data(), point_size * sizeof(std::pair<int32_t, int32_t>));
                addLen += point_size * sizeof(std::pair<int32_t, int32_t>);
            }
            *elec_bridge_path_len_ = input_byte_len;
        }
    } else {
        if ((*elec_bridge_path_len_) / 8 + all_point_size > ELEC_BRIDGE_PATH_MAX_SIZE
            || (*elec_bridge_path_len_ + input_byte_len) > (ELEC_BRIDGE_PATH_MAX_SIZE * sizeof(Point2D))) {
            LOGE("Input electronic bridge path exceeds the limit!");
            spin_lock_->unlock();
            return false;
        } else {
            int addLen = *elec_bridge_path_len_;
            for (const auto& bridge : elec_bridges) {
                memcpy(dest_ptr + addLen, &bridge.first, sizeof(int32_t));
                addLen += sizeof(int32_t);
                int32_t point_size = bridge.second.size();
                memcpy(dest_ptr + addLen, &point_size, sizeof(int32_t));
                addLen += sizeof(int32_t);
                memcpy(dest_ptr + addLen, bridge.second.data(), point_size * sizeof(std::pair<int32_t, int32_t>));
                addLen += point_size * sizeof(std::pair<int32_t, int32_t>);
            }
            //memcpy((reinterpret_cast<const char*>(elec_bridge_path_point_ptr_) + *elec_bridge_path_len_), path_points.data(), input_byte_len * sizeof(Point2D));
            *elec_bridge_path_len_ += input_byte_len;
        }
    }
    LOGD("update elec shm size = %d", *elec_bridge_path_len_);
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetElecBridgePathFromShm(std::map<int32_t, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (*elec_bridge_path_len_ == 0) {
        LOGD("No electronic bridge stored in Shm!");
        spin_lock_->unlock();
        return false;
    }

    uint32_t readLength = 0;
    int32_t id, point_size;
    const char* src_ptr = reinterpret_cast<const char*>(elec_bridge_path_point_ptr_);
    while (1) {
        if (readLength + 8 >= *elec_bridge_path_len_) {
            break;
        }

        memcpy(&id, src_ptr + readLength, sizeof(int32_t));
        readLength += sizeof(int32_t);
        memcpy(&point_size, src_ptr + readLength, sizeof(int32_t));
        readLength += sizeof(int32_t);
        //LOGD("find one bridge id:%d, point size:%d", id, point_size);
        if (readLength + point_size * sizeof(std::pair<int32_t, int32_t>) > *elec_bridge_path_len_) {
            break;
        }

        const auto* points_src = reinterpret_cast<const std::pair<int32_t, int32_t>*>(src_ptr + readLength);
        std::vector<std::pair<int32_t, int32_t>> path_points(points_src, points_src + point_size);
        readLength += point_size * sizeof(std::pair<int32_t, int32_t>);
        
        elec_bridges.emplace(id, std::move(path_points));
    }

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
    memset(seg_map_data_ptr_, 0, MAP_MAX_SIZE * sizeof(uint8_t));
    memset(elec_bridge_path_point_ptr_, 0, ELEC_BRIDGE_PATH_MAX_SIZE * sizeof(Point2D));
    *size_ = 0;
    *segmap_size_ = 0;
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

bool NaviMap::UpdateIsReflexAction(bool reflex_action) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (reflex_action ^ *reflex_action_) {
        LOGD("UpdateIfAccAvailable | can_acc = %d", reflex_action);
    }
    *reflex_action_ = reflex_action;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetIsReflexAction(bool &reflex_action) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    reflex_action = *reflex_action_;
    spin_lock_->unlock();
    return true;
}

// 刀盘安全等级：0 无目标 / 1 有运动目标 / 2 有雷达点贴近车身，由感知层锁存后下发
bool NaviMap::UpdatePersonAlertLevel(uint8_t level) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (level != *person_alert_level_) {
        LOGD("UpdatePersonAlertLevel | level = %d", level);
    }
    *person_alert_level_ = level;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetPersonAlertLevel(uint8_t &level) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    level = *person_alert_level_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateIsBacking(bool is_backing) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (is_backing ^ *is_backing_) {
        LOGD("UpdateIsBacking | is_backing = %d", is_backing);
    }
    *is_backing_ = is_backing;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetIsBacking(bool &is_backing) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    is_backing = *is_backing_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateIfInsideDumpRegion(bool in_dump_region) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (in_dump_region ^ *in_dump_region_) {
        LOGD("UpdateIfInsideDumpRegion | in_dump_region = %d", in_dump_region);
    }
    *in_dump_region_ = in_dump_region;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetIfInsideDumpRegion(bool &in_dump_region) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    in_dump_region = *in_dump_region_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateCloseDumpRegionWarn(bool is_warn) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (is_warn ^ *close_dump_region_warn_) {
        LOGD("UpdateCloseDumpRegionWarn | is_warn = %d", is_warn);
    }
    *close_dump_region_warn_ = is_warn;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetCloseDumpRegionWarn(bool &is_warn) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    is_warn = *close_dump_region_warn_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateCanCreateDumpRegion(uint8_t can_create) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (can_create ^ *can_create_dump_region_) {
        LOGD("UpdateCanCreateDumpRegion | can_create = %d", can_create);
    }
    *can_create_dump_region_ = can_create;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetCanCreateDumpRegion(uint8_t &can_create) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    can_create = *can_create_dump_region_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateCreateElecBridgeDone(bool create_ebridge_done) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (create_ebridge_done ^ *create_elebridge_done_) {
        LOGD("UpdateCreateElecBridgeDone | create_ebridge_done = %d", create_ebridge_done);
    }
    *create_elebridge_done_ = create_ebridge_done;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetCreateElecBridgeDone(bool &create_ebridge_done) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    create_ebridge_done = *create_elebridge_done_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateCreateElecBridgeStart(bool create_ebridge_start) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (create_ebridge_start ^ *create_elebridge_start_) {
        LOGD("UpdateCreateElecBridgeStart | create_ebridge_start = %d", create_ebridge_start);
    }
    *create_elebridge_start_ = create_ebridge_start;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetCreateElecBridgeStart(bool &create_ebridge_start) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    create_ebridge_start = *create_elebridge_start_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateEditBorderStart(bool is_robot_on_border) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (is_robot_on_border ^ *edit_border_start_) {
        LOGD("UpdateIsRobotOnBorder | is_robot_on_border = %d", is_robot_on_border);
    }
    *edit_border_start_ = is_robot_on_border;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetEditBorderStart(bool &is_robot_on_border) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    is_robot_on_border = *edit_border_start_;
    spin_lock_->unlock();
    return true;
}

bool NaviMap::UpdateEditBorderEnd(bool is_robot_on_border) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (is_robot_on_border ^ *edit_border_end_) {
        LOGD("UpdateEditBorderEnd | is_robot_on_border = %d", is_robot_on_border);
    }
    *edit_border_end_ = is_robot_on_border;
    spin_lock_->unlock();
    return true;
}
bool NaviMap::GetEditBorderEnd(bool &is_robot_on_border) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    is_robot_on_border = *edit_border_end_;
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

bool NaviMap::SetAdaptiveMowHeading(uint8_t heading) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    *adaptive_mow_heading_ = heading;
    LOGD("set adaptive mow heading: %d", *adaptive_mow_heading_);
    spin_lock_->unlock();

    return true;
}

bool NaviMap::GetAdaptiveMowHeading(uint8_t &heading) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    heading = *adaptive_mow_heading_;
    //LOGD("get adaptive mow heading: %d", *adaptive_mow_heading_);
    spin_lock_->unlock();

    return true;
}

uint8_t NaviMap::GetCurID(int32_t px, int32_t py) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return -1;
    }
    if (segmap_size_ == 0) {
        LOGD("No segment map available");
        return -1;  
    }
    spin_lock_->lock();
    Pose2D pose(px / 1000.0, py / 1000.0, 0);
    LOGD("GetCurID | pose: (%.2f, %.2f)", pose.x, pose.y);
    int x = (*seg_map_param_ptr_).x2idx(pose.x);
    int y = (*seg_map_param_ptr_).y2idx(pose.y);

    LOGD("(*seg_map_param_ptr_).width_ = %d, (*seg_map_param_ptr_).height_ = %d", 
        (*seg_map_param_ptr_).width_, (*seg_map_param_ptr_).height_);

    int index = x + y * (*seg_map_param_ptr_).width_;
    int id = seg_map_data_ptr_[index];
    LOGD("GetCurID | x: %d, y: %d, id: %d", x, y, id);

    spin_lock_->unlock();
    return id;
}

bool NaviMap::GetCurInsideMap(int32_t px, int32_t py) {
    uint8_t id = GetCurID(px, py);
    if (id >= 0 && id < 128) 
        return true;
    else
        return false;
}

bool NaviMap::GetCenterPoseByID(uint8_t target_id, Pose2D &center_pose) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist\n");
        return false;
    }
    if (segmap_size_ == 0 || (*seg_map_param_ptr_).width_ <= 0 || (*seg_map_param_ptr_).height_ <= 0) {
        LOGD("No segment map available");
        return false;
    }

    spin_lock_->lock();

    int width = (*seg_map_param_ptr_).width_;
    int height = (*seg_map_param_ptr_).height_;
    double sum_x = 0.0, sum_y = 0.0;
    int count = 0;

    // 第一遍：求质心
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int index = x + y * width;
            uint8_t id = seg_map_data_ptr_[index];
            if (id == target_id) {
                double wx = (*seg_map_param_ptr_).idx2x(x);
                double wy = (*seg_map_param_ptr_).idy2y(y);
                sum_x += wx;
                sum_y += wy;
                count++;
            }
        }
    }

    if (count == 0) {
        spin_lock_->unlock();
        LOGW("GetCenterPoseByID | ID=%d not found in segment map", target_id);
        return false;
    }

    double cx = sum_x / count;
    double cy = sum_y / count;
    // 检查质心是否落在目标区域内（非凸区域的质心可能在外部）
    int cx_idx = (*seg_map_param_ptr_).x2idx(cx);
    int cy_idx = (*seg_map_param_ptr_).y2idx(cy);
    bool centroid_in_region = false;
    if (cx_idx >= 0 && cx_idx < width && cy_idx >= 0 && cy_idx < height) {
        if (seg_map_data_ptr_[cx_idx + cy_idx * width] == target_id) {
            centroid_in_region = true;
        }
    }
    if (centroid_in_region) {
        center_pose.x = cx;
        center_pose.y = cy;
    } else {
        // 质心落在区域外，在区域内找离质心近、且不贴边的点
        const int dx4[4] = {-1, 1, 0, 0};
        const int dy4[4] = {0, 0, -1, 1};
        // 收集所有目标像素，按到质心像素距离排序
        std::vector<std::pair<int, int>> candidates;
        candidates.reserve(count);
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (seg_map_data_ptr_[x + y * width] == target_id) {
                    candidates.emplace_back(x, y);
                }
            }
        }
        std::sort(candidates.begin(), candidates.end(),
            [&](const std::pair<int, int>& a, const std::pair<int, int>& b) {
                double da = std::hypot(a.first - cx_idx, a.second - cy_idx);
                double db = std::hypot(b.first - cx_idx, b.second - cy_idx);
                return da < db;
            });

        int best_x = -1, best_y = -1;
        for (const auto& c : candidates) {
            int x = c.first, y = c.second;
            // 检查4邻域是否都在区域内（排除边界像素）
            bool on_border = false;
            for (int k = 0; k < 4; k++) {
                int nx = x + dx4[k];
                int ny = y + dy4[k];
                if (nx < 0 || nx >= width || ny < 0 || ny >= height ||
                    seg_map_data_ptr_[nx + ny * width] != target_id) {
                    on_border = true;
                    break;
                }
            }
            if (!on_border) {
                best_x = x;
                best_y = y;
                break; // 离质心最近的非边界点
            }
        }
        if (best_x >= 0) {
            center_pose.x = (*seg_map_param_ptr_).idx2x(best_x);
            center_pose.y = (*seg_map_param_ptr_).idy2y(best_y);
            LOGD("GetCenterPoseByID | centroid (%.3f, %.3f) outside region, fallback to inner (%.3f, %.3f)",
                 cx, cy, center_pose.x, center_pose.y);
        } else if (!candidates.empty()) {
            // 所有点都在边界上（极细区域），回退到最近的点
            best_x = candidates[0].first;
            best_y = candidates[0].second;
            center_pose.x = (*seg_map_param_ptr_).idx2x(best_x);
            center_pose.y = (*seg_map_param_ptr_).idy2y(best_y);
        } else {
            center_pose.x = cx;
            center_pose.y = cy;
        }
    }
    center_pose.SetPhi(0);
    spin_lock_->unlock();
    LOGD("GetCenterPoseByID | id=%d -> center (%.3f, %.3f)", target_id, center_pose.x, center_pose.y);
    return true;
}


bool NaviMap::SetInvalidRideIds(const std::vector<uint32_t> &invalid_ride_ids) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    
    uint32_t input_ids_len = invalid_ride_ids.size();
    LOGD("SetInvalidRideIds | invalid_ride_ids size: %d", input_ids_len);
    if (input_ids_len > RIDE_ID_MAX_NUM) {
        LOGE("Input invalid_ride_ids exceeds the limit!");
        input_ids_len = RIDE_ID_MAX_NUM;
    } 
    memcpy(invalid_ride_ids_, invalid_ride_ids.data(), input_ids_len * sizeof(uint32_t));
    *invalid_ride_ids_len_ = input_ids_len;

    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetInvalidRideIds(std::vector<uint32_t> &invalid_ride_ids) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    invalid_ride_ids.resize(*invalid_ride_ids_len_);
    memcpy(invalid_ride_ids.data(), invalid_ride_ids_, *invalid_ride_ids_len_ * sizeof(uint32_t));

    spin_lock_->unlock();
    return true;
}
bool NaviMap::SetInvalidEdgeCuttingIds(const std::vector<uint32_t> &invalid_edge_cutting_ids) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    LOGD("SetInvalidEdgeCuttingIds | shm_=%p, invalid_edge_cutting_ids_=%p, invalid_edge_cutting_ids_len_=%p",
         (void*)shm_, (void*)invalid_edge_cutting_ids_, (void*)invalid_edge_cutting_ids_len_);

    if (invalid_edge_cutting_ids_ == nullptr) {
        LOGE("SetInvalidEdgeCuttingIds | FATAL: invalid_edge_cutting_ids_ is nullptr!");
        spin_lock_->unlock();
        return false;
    }
    if (invalid_edge_cutting_ids_len_ == nullptr) {
        LOGE("SetInvalidEdgeCuttingIds | FATAL: invalid_edge_cutting_ids_len_ is nullptr!");
        spin_lock_->unlock();
        return false;
    }

    uint32_t input_ids_len = invalid_edge_cutting_ids.size();
    LOGD("SetInvalidEdgeCuttingIds | invalid_edge_cutting_ids size: %d", input_ids_len);
    if (input_ids_len > EDGE_CUTTING_ID_MAX_NUM) {
        LOGE("Input invalid_edge_cutting_ids exceeds the limit!");
        input_ids_len = EDGE_CUTTING_ID_MAX_NUM;
    }

    LOGD("SetInvalidEdgeCuttingIds | before memcpy, input data=%p, dest=%p, size=%lu",
         (void*)invalid_edge_cutting_ids.data(), (void*)invalid_edge_cutting_ids_, (unsigned long)(input_ids_len * sizeof(uint32_t)));

    memcpy(invalid_edge_cutting_ids_, invalid_edge_cutting_ids.data(), input_ids_len * sizeof(uint32_t));
    *invalid_edge_cutting_ids_len_ = input_ids_len;

    LOGD("SetInvalidEdgeCuttingIds | memcpy done, len set to %d", input_ids_len);

    spin_lock_->unlock();
    return true;
}

bool NaviMap::GetInvalidEdgeCuttingIds(std::vector<uint32_t> &invalid_edge_cutting_ids) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    invalid_edge_cutting_ids.resize(*invalid_edge_cutting_ids_len_);
    memcpy(invalid_edge_cutting_ids.data(), invalid_edge_cutting_ids_, *invalid_edge_cutting_ids_len_ * sizeof(uint32_t));

    spin_lock_->unlock();
    return true;
}
bool NaviMap::Init() {
    return true;
}