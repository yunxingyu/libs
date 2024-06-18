#include "shm_navi_map_show.h"
#include "default_config.h"
#include <cstring>
#include <iostream>
#include <fstream>

#define MAP_MAX_SIZE 5000 * 20 * 20     // navimap 5000平，一个栅格5cm
#define NAVIMAP_PART_SIZE 4 * 20 * 20   // navimap_part 2m*2m 共40*40格
#define LOCALMAP_SIZE 9 * 20 * 20       // localmap 9平，一个栅格5cm
#define PLAN_PATH_SIZE 500              // path_plan 规划点，暂定500个。电子桥上规划点会很多
static const uint32_t share_mem_size_ = sizeof(std::atomic_bool)        // spin_lock_
                                      + sizeof(uint32_t)                // navi_map_all_size_
                                      + sizeof(MapParam)                // navi_map_all_param_ptr_
                                      + MAP_MAX_SIZE * sizeof(uint8_t)  // navi_map_all_param_ptr_
                                      + sizeof(MapParam)                // navi_map_part_param_ptr_
                                      + NAVIMAP_PART_SIZE * sizeof(uint8_t)     // navi_map_part_data_ptr_
                                      + sizeof(MapParam)                        // localmap_param_ptr_
                                      + LOCALMAP_SIZE * sizeof(uint8_t)         // localmap_param_ptr_
                                      + PLAN_PATH_SIZE * sizeof(Point2D)        // plan_path_data_ptr_
                                      + sizeof(uint32_t)                        // plan_path_data_len_
                                      + sizeof(uint64_t) * 4;                   // time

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
        plan_path_data_ptr_ = nullptr;
        plan_path_data_len_ = nullptr;
        last_update_navimap_all_time_ = nullptr;
        last_update_navimap_part_time_ = nullptr;
        last_update_localmap_time_ = nullptr;
        last_update_plan_path_time_ = nullptr;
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
        plan_path_data_ptr_ = nullptr;
        plan_path_data_len_ = nullptr;
        last_update_navimap_all_time_ = nullptr;
        last_update_navimap_part_time_ = nullptr;
        last_update_localmap_time_ = nullptr;
        last_update_plan_path_time_ = nullptr;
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
    
    last_update_navimap_all_time_ = shm_->Ptr<uint64_t>(offset);
    offset += sizeof(uint64_t);
    last_update_navimap_part_time_ = shm_->Ptr<uint64_t>(offset);
    offset += sizeof(uint64_t);
    last_update_localmap_time_ = shm_->Ptr<uint64_t>(offset);
    offset += sizeof(uint64_t);
    last_update_plan_path_time_ = shm_->Ptr<uint64_t>(offset);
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
    *navi_map_all_param_ptr_ = navi_map.GetMapParam();
    *navi_map_all_size_ = navi_map.MapSize();
    std::copy(navi_map.GetMapDataPtr(), navi_map.GetMapDataPtr() + *navi_map_all_size_, navi_map_all_data_ptr_);
    *last_update_navimap_all_time_ = Now();
    
    // 显示割草面积
    uint32_t total_area;
    uint16_t mow_area;
    SHM_NAVIMAP->GetRemoteMapArea(total_area);
    SHM_PATH->GetMowArea(mow_area);
    area_data_.map_area = (float) total_area * 0.05 * 0.05;
    area_data_.mow_area = (float) mow_area * 0.05 * 0.05;
    shm_mod_.SetModByID(MOD_ID_MOW_RECORD, &area_data_);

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

    // 显示割草面积
    uint32_t total_area;
    uint16_t mow_area;
    SHM_NAVIMAP->GetRemoteMapArea(total_area);
    SHM_PATH->GetMowArea(mow_area);
    area_data_.map_area = (float) total_area * 0.05 * 0.05;
    area_data_.mow_area = (float) mow_area * 0.05 * 0.05;
    shm_mod_.SetModByID(MOD_ID_MOW_RECORD, &area_data_);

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