#include "shm_navi_map_show.h"
#include "default_config.h"
#include <cstring>
#include <iostream>
#include <fstream>

#define MAP_MAX_SIZE EXTEND_MAX_AREA * std::ceil(1 / (DEFAULT_RESOLUTION * DEFAULT_RESOLUTION))     // navimap 5000平，一个栅格5cm
#define NAVIMAP_PART_SIZE int(4 * std::ceil(1 / (DEFAULT_RESOLUTION * DEFAULT_RESOLUTION)))   // navimap_part 2m*2m 共40*40格
#define LOCALMAP_SIZE int(9 * std::ceil(1 / (DEFAULT_RESOLUTION * DEFAULT_RESOLUTION)))       // localmap 9平，一个栅格5cm
#define PLAN_PATH_SIZE 4000              // path_plan 规划点，暂定500个。电子桥上规划点会很多
#define SIGNAL_MAP_MAX_SIZE EXTEND_MAX_AREA * std::ceil(1 / (0.5 * 0.5))
static const uint32_t share_mem_size_ = sizeof(std::atomic_bool)        // spin_lock_
                                      + sizeof(uint32_t) * 3                // navi_map + lora rtk wifi 4G_map_size_
                                      + sizeof(MapParam)                // navi_map_all_param_ptr_
                                      + MAP_MAX_SIZE * sizeof(uint8_t)  // 导航图
                                      + SIGNAL_MAP_MAX_SIZE * sizeof(uint8_t) * 2  // 两个信号图
                                      + sizeof(MapParam) * 3                // 导航图+两个信号图
                                      + NAVIMAP_PART_SIZE * sizeof(uint8_t)     // navi_map_part_data_ptr_
                                      + sizeof(MapParam)                        // localmap_param_ptr_
                                      + LOCALMAP_SIZE * sizeof(uint8_t)         // localmap_param_ptr_
                                      + PLAN_PATH_SIZE * sizeof(Point2D)        // plan_path_data_ptr_
                                      + sizeof(uint32_t)                        // plan_path_data_len_
                                      + sizeof(uint64_t) * 5;                   // time

NaviMapShow::NaviMapShow() {
    shm_ = new SharedMemory(SHM_NAVIMAP_SHOW_FILE, share_mem_size_);
    if (shm_ == nullptr) {
        LOGE("creat NaviMapShow sharememory failed \n");
        navi_map_all_size_ = nullptr;
        navi_map_all_param_ptr_ = nullptr;
        navi_map_all_data_ptr_ = nullptr;
        navi_map_part_param_ptr_ = nullptr;
        navi_map_part_data_ptr_ = nullptr;
        localmap_param_ptr_ = nullptr;
        localmap_data_ptr_ = nullptr;
        lora_rtk_map_size_ = nullptr;
        lora_rtk_param_ptr_ = nullptr;
        lora_rtk_data_ptr_ = nullptr;
        wifi_4G_map_size_ = nullptr;
        wifi_4G_param_ptr_ = nullptr;
        wifi_4G_data_ptr_ = nullptr;
        plan_path_data_ptr_ = nullptr;
        plan_path_data_len_ = nullptr;
        last_update_navimap_all_time_ = nullptr;
        last_update_navimap_part_time_ = nullptr;
        last_update_localmap_time_ = nullptr;
        last_update_plan_path_time_ = nullptr;
        last_update_signal_map_time_ = nullptr;
        return;
    }
    uint32_t total_size = shm_->GetShareMemroySize();
    if (share_mem_size_ != total_size) {
        LOGE("creat NaviMapShow sharememory size failed\n");
        navi_map_all_size_ = nullptr;
        navi_map_all_param_ptr_ = nullptr;
        navi_map_all_data_ptr_ = nullptr;
        navi_map_part_param_ptr_ = nullptr;
        navi_map_part_data_ptr_ = nullptr;
        localmap_param_ptr_ = nullptr;
        localmap_data_ptr_ = nullptr;
        lora_rtk_map_size_ = nullptr;
        lora_rtk_param_ptr_ = nullptr;
        lora_rtk_data_ptr_ = nullptr;
        wifi_4G_map_size_ = nullptr;
        wifi_4G_param_ptr_ = nullptr;
        wifi_4G_data_ptr_ = nullptr;
        plan_path_data_ptr_ = nullptr;
        plan_path_data_len_ = nullptr;
        last_update_navimap_all_time_ = nullptr;
        last_update_navimap_part_time_ = nullptr;
        last_update_localmap_time_ = nullptr;
        last_update_plan_path_time_ = nullptr;
        last_update_signal_map_time_ = nullptr;
        delete shm_;
        shm_ = nullptr;
        return;
    }

    spin_lock_ = new SpinLock(shm_->Ptr<std::atomic_bool>());
    size_t offset = sizeof(std::atomic_bool);

    navi_map_all_size_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);
    navi_map_all_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);
    navi_map_all_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += MAP_MAX_SIZE * sizeof(uint8_t);

    navi_map_part_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);
    navi_map_part_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += NAVIMAP_PART_SIZE * sizeof(uint8_t);

    localmap_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);
    localmap_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += LOCALMAP_SIZE * sizeof(uint8_t);

    plan_path_data_ptr_ = shm_->Ptr<Point2D>(offset);
    offset += PLAN_PATH_SIZE * sizeof(Point2D);
    plan_path_data_len_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);
    
    lora_rtk_map_size_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);
    lora_rtk_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);
    lora_rtk_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += SIGNAL_MAP_MAX_SIZE * sizeof(uint8_t);
    
    wifi_4G_map_size_ = shm_->Ptr<uint32_t>(offset);
    offset += sizeof(uint32_t);
    wifi_4G_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);
    wifi_4G_data_ptr_ = shm_->Ptr<uint8_t>(offset);
    offset += SIGNAL_MAP_MAX_SIZE * sizeof(uint8_t);

    last_update_navimap_all_time_ = shm_->Ptr<uint64_t>(offset);
    offset += sizeof(uint64_t);
    last_update_navimap_part_time_ = shm_->Ptr<uint64_t>(offset);
    offset += sizeof(uint64_t);
    last_update_localmap_time_ = shm_->Ptr<uint64_t>(offset);
    offset += sizeof(uint64_t);
    last_update_plan_path_time_ = shm_->Ptr<uint64_t>(offset);
    offset += sizeof(uint64_t);
    last_update_signal_map_time_ = shm_->Ptr<uint64_t>(offset);
}

NaviMapShow::~NaviMapShow() {
    if (nullptr != shm_) {
        LOGE("creat NaviMapShow sharememory  failed \n");
        delete shm_;
    }
}

NaviMapShow *NaviMapShow::GetInstance() {
    static NaviMapShow navi_map;
    return &navi_map;
}


/* Update and Get Navi Map All */
bool NaviMapShow::UpdateNaviMapAllToShm(const MapData &navi_map) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (navi_map.MapSize() > MAP_MAX_SIZE) {
        LOGE("UpdateNaviMapAllToShm | Input navi_map size exceeds the limit!");
        spin_lock_->unlock();
        return false;
    }
    *navi_map_all_param_ptr_ = navi_map.GetMapParam();
    *navi_map_all_size_ = navi_map.MapSize();
    std::copy(navi_map.GetMapDataPtr(), navi_map.GetMapDataPtr() + *navi_map_all_size_, navi_map_all_data_ptr_);
    *last_update_navimap_all_time_ = Now();

    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetNaviMapAllFromShm(MapData &navi_map) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    if (*navi_map_all_size_ == 0) {
        spin_lock_->unlock();
        return false;
    } else {
        navi_map = MapData(*navi_map_all_param_ptr_, navi_map_all_data_ptr_);
    }
    spin_lock_->unlock();
    return true;
}


/* Update and Get Navi Map Part */
bool NaviMapShow::UpdateNaviMapPartToShm(const MapData &navi_map_part) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    *navi_map_part_param_ptr_ = navi_map_part.GetMapParam();
    std::copy(navi_map_part.GetMapDataPtr(), navi_map_part.GetMapDataPtr() + NAVIMAP_PART_SIZE, navi_map_part_data_ptr_);
    *last_update_navimap_part_time_ = Now();

    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetNaviMapPartFromShm(MapData &navi_map_part) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    navi_map_part = MapData(*navi_map_part_param_ptr_, navi_map_part_data_ptr_);
    spin_lock_->unlock();
    return true;
}


/* Update and Get Local Map */
bool NaviMapShow::UpdateLocalMapToShm(const MapData &local_map) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    *localmap_param_ptr_ = local_map.GetMapParam();
    std::copy(local_map.GetMapDataPtr(), local_map.GetMapDataPtr() + LOCALMAP_SIZE, localmap_data_ptr_);
    *last_update_localmap_time_ = Now();
    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetLocalMapFromShm(MapData &local_map) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    local_map = MapData(*localmap_param_ptr_, localmap_data_ptr_);
    
    spin_lock_->unlock();
    return true;
}


bool NaviMapShow::UpdateSignalMapToShm(const MapData &lora_rtk_map, const MapData &wifi_4G_map) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    if (lora_rtk_map.MapSize() > SIGNAL_MAP_MAX_SIZE || wifi_4G_map.MapSize() > SIGNAL_MAP_MAX_SIZE) {
        LOGE("UpdateSignalMapToShm | Input signal_map size exceeds the limit!");
        spin_lock_->unlock();
        return false;
    }
    
    *lora_rtk_param_ptr_ = lora_rtk_map.GetMapParam();
    *lora_rtk_map_size_ = lora_rtk_map.MapSize();
    std::copy(lora_rtk_map.GetMapDataPtr(), lora_rtk_map.GetMapDataPtr() + *lora_rtk_map_size_, lora_rtk_data_ptr_);
    
    *wifi_4G_param_ptr_ = wifi_4G_map.GetMapParam();
    *wifi_4G_map_size_ = wifi_4G_map.MapSize();
    std::copy(wifi_4G_map.GetMapDataPtr(), wifi_4G_map.GetMapDataPtr() + *wifi_4G_map_size_, wifi_4G_data_ptr_);
    
    *last_update_signal_map_time_ = Now();

    spin_lock_->unlock();
    return true;
}

bool NaviMapShow::GetLoraRtkSignalMapFromShm(MapData &lora_rtk_map) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    lora_rtk_map = MapData(*lora_rtk_param_ptr_, lora_rtk_data_ptr_);
    spin_lock_->unlock();
    return true;
}

bool NaviMapShow::GetWifi4GSignalMapFromShm(MapData &wifi_4G_map) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    wifi_4G_map = MapData(*wifi_4G_param_ptr_, wifi_4G_data_ptr_);
    spin_lock_->unlock();
    return true;
}

/* Update and Get Plan Path */
bool NaviMapShow::UpdatePlanPathToShm(const std::vector<Point2D> &plan_path) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    uint32_t input_path_len = plan_path.size();
    if (input_path_len > PLAN_PATH_SIZE) {
        LOGE("Input path path exceeds the limit!");
        spin_lock_->unlock();
        return false;
    } else {
        memcpy(plan_path_data_ptr_, plan_path.data(), input_path_len * sizeof(Point2D));
        *plan_path_data_len_ = input_path_len;
        *last_update_plan_path_time_ = Now();
    }
    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetPlanPathFromShm(std::vector<Point2D> &plan_path) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    plan_path.resize(*plan_path_data_len_);
    memcpy(plan_path.data(), plan_path_data_ptr_, *plan_path_data_len_ * sizeof(Point2D));
    spin_lock_->unlock();
    return true;
}


/* Get Last Update Time */
bool NaviMapShow::GetLastUpdateNavimapAllTime(uint64_t &time) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return 0;
    }
    spin_lock_->lock();
    time = *last_update_navimap_all_time_;
    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetLastUpdateNavimapPartTime(uint64_t &time) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return 0;
    }
    spin_lock_->lock();
    time = *last_update_navimap_part_time_;
    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetLastUpdateLocalmapTime(uint64_t &time) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return 0;
    }
    spin_lock_->lock();
    time = *last_update_localmap_time_;
    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetLastUpdatePlanPathTime(uint64_t &time) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return 0;
    }
    spin_lock_->lock();
    time = *last_update_plan_path_time_;
    spin_lock_->unlock();
    return true;
}
bool NaviMapShow::GetLastUpdateSignalMapTime(uint64_t &time) {
    if (nullptr == shm_) {
        LOGE("NaviMapShow memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    time = *last_update_signal_map_time_;
    spin_lock_->unlock();
    return true;
}