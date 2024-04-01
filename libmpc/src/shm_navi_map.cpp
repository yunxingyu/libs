#include "shm_navi_map.h"
#include "default_config.h"
#include <cstring>
#include <iostream>
// #include <zlib.h>
#include <fstream>

#define MAP_MAX_SIZE 5000 * 100 // 5000平，一个栅格10cm

static const uint32_t share_mem_size_ = sizeof(std::atomic_bool) + sizeof(MapParam) + sizeof(uint32_t) +
                                        MAP_MAX_SIZE * sizeof(uint8_t);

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

    remote_map_param_ptr_ = shm_->Ptr<MapParam>(offset);
    offset += sizeof(MapParam);

    remote_map_data_ptr_ = shm_->Ptr<uint8_t>(offset);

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

bool NaviMap::updateRemoteMapToShm(const MapData &remote_map) {
    if (nullptr == shm_) {
        LOGE("NaviMap memory does not exist \n");
        return false;
    }

    spin_lock_->lock();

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

    // LOGD("remote map size = %d", *size_);

    if (*size_ == 0) {
        // LOGE("ERROR, no data");
        return false;
    } else {

        remote_map = MapData(*remote_map_param_ptr_, remote_map_data_ptr_);

    }



    spin_lock_->unlock();
    return true;
}

