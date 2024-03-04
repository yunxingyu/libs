#include "shm_perception_map.h"
#include "default_config.h"
#include <cstring>
#include <iostream>

using namespace perception_map;

void calMapSizes(perception_map::GridMapInfo &Info_local, perception_map::GridMapInfo &info_global, perception_map::GridMapInfo &info_block, int &local, int &global, int &block) {
    // 局部地图是正方形的固定长宽
    Info_local.stepLength_ = para_local_step;    // 0.01m
    Info_local.widthMeter_ = para_local_width;   // 3m
    Info_local.heightMeter_ = para_local_height; // 3m
    Info_local.width_ = Info_local.widthMeter_ / Info_local.stepLength_;
    Info_local.height_ = Info_local.heightMeter_ / Info_local.stepLength_;
    Info_local.size_ = Info_local.width_ * Info_local.height_;
    Info_local.mapLeftTop_.x = -float(Info_local.widthMeter_) / 2; // X向右
    Info_local.mapLeftTop_.y = float(Info_local.heightMeter_) / 2; // Y向上
    // 全局地图是动态长宽的
    info_global.stepLength_ = para_global_step;    // 0.05m
    info_global.widthMeter_ = para_global_width;   // 100m 总面积5000平米
    info_global.heightMeter_ = para_global_height; // 50m
    info_global.width_ = info_global.widthMeter_ / info_global.stepLength_;
    info_global.height_ = info_global.heightMeter_ / info_global.stepLength_;
    info_global.size_ = info_global.width_ * info_global.height_;
    info_global.mapLeftTop_.x = -float(info_global.widthMeter_) / 2; // X向右
    info_global.mapLeftTop_.y = float(info_global.heightMeter_) / 2; // Y向上
    // 分块地图
    info_block.stepLength_ = para_block_step; // 0.5m，长宽是全局地图的10倍。
    info_block.widthMeter_ = info_global.widthMeter_;
    info_block.heightMeter_ = info_global.heightMeter_;
    info_block.width_ = info_block.widthMeter_ / info_block.stepLength_;
    info_block.height_ = info_block.heightMeter_ / info_block.stepLength_;
    info_block.size_ = info_block.width_ * info_block.height_;
    info_block.mapLeftTop_ = info_global.mapLeftTop_;

    local = Info_local.size_;
    global = info_global.size_;
    block = info_block.size_;
}

ShmPerceptionMap *ShmPerceptionMap::GetInstance() {
    static ShmPerceptionMap perception_map;
    return &perception_map;
}

ShmPerceptionMap::ShmPerceptionMap(/* args */) {
    calMapSizes(m_Info_local, m_Info_global, m_Info_block, m_localmapSize, m_globalmapSize, m_blockmapSize);

    static const uint32_t share_mem_size_ =
        sizeof(std::atomic_bool) +
        3 * sizeof(GridMapInfo) +
        m_localmapSize * sizeof(OccupancyGrid) +
        m_globalmapSize * sizeof(OccupancyGrid) +
        m_blockmapSize * sizeof(BlockGrid);

    //
    shm_ = new SharedMemory(SHM_PERCEPTIONMAP_FILE, share_mem_size_);
    if (shm_ == nullptr) {
        LOGE("creat perceptionMap sharememory failed \n");
        m_Info_local_ptr = nullptr;
        m_Info_global_ptr = nullptr;
        m_Info_block_ptr = nullptr;
        m_Map_local_ptr = nullptr;
        m_Map_global_ptr = nullptr;
        m_Map_block_ptr = nullptr;
        return;
    }
    uint32_t total_size = shm_->GetShareMemroySize();
    if (share_mem_size_ != total_size) {
        LOGE("creat perceptionMap sharememory size failed\n");
        delete shm_;
        shm_ = nullptr;
        m_Info_local_ptr = nullptr;
        m_Info_global_ptr = nullptr;
        m_Info_block_ptr = nullptr;
        m_Map_local_ptr = nullptr;
        m_Map_global_ptr = nullptr;
        m_Map_block_ptr = nullptr;
        return;
    }

    spin_lock_ = new SpinLock(shm_->Ptr<std::atomic_bool>());
    size_t offset = sizeof(std::atomic_bool);
    m_Info_local_ptr = shm_->Ptr<GridMapInfo>(offset);
    offset += sizeof(GridMapInfo);
    m_Info_global_ptr = shm_->Ptr<GridMapInfo>(offset);
    offset += sizeof(GridMapInfo);
    m_Info_block_ptr = shm_->Ptr<GridMapInfo>(offset);
    offset += sizeof(GridMapInfo);
    m_Map_local_ptr = shm_->Ptr<OccupancyGrid>(offset);
    offset += sizeof(OccupancyGrid) * m_localmapSize;
    m_Map_global_ptr = shm_->Ptr<OccupancyGrid>(offset);
    offset += sizeof(OccupancyGrid) * m_globalmapSize;
    m_Map_block_ptr = shm_->Ptr<BlockGrid>(offset);

    // 初始化
    *m_Info_local_ptr = m_Info_local;
    *m_Info_global_ptr = m_Info_global;
    *m_Info_block_ptr = m_Info_block;
    perception_map::OccupancyGrid localmaptemp[m_localmapSize];
    perception_map::OccupancyGrid globalmaptemp[m_globalmapSize];
    perception_map::BlockGrid blockmaptemp[m_blockmapSize];
    std::copy(localmaptemp, localmaptemp + m_localmapSize, m_Map_local_ptr);
    std::copy(globalmaptemp, globalmaptemp + m_globalmapSize, m_Map_global_ptr);
    std::copy(blockmaptemp, blockmaptemp + m_blockmapSize, m_Map_block_ptr);
}

ShmPerceptionMap::~ShmPerceptionMap() {
    if (nullptr != shm_) {
        LOGE("ShmPerceptionMap destorying... \n");
        LOGE("delete shm_ \n");
        delete shm_;
    }
}

bool ShmPerceptionMap::updateLocalMapToShm(const perception_map::GridMapInfo &info, const perception_map::OccupancyGrid *map) {

    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }

    spin_lock_->lock();

    *m_Info_local_ptr = info;
    std::copy(map, map + m_localmapSize, m_Map_local_ptr);
    // std::memcpy(m_Map_local_ptr, map, m_localmapSize * sizeof(OccupancyGrid));

    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::updateGlobalMapToShm(const perception_map::GridMapInfo &info, const perception_map::OccupancyGrid *map) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }

    spin_lock_->lock();
    *m_Info_global_ptr = info;
    std::copy(map, map + m_globalmapSize, m_Map_global_ptr);
    // memcpy(m_Map_global_ptr, map, m_globalmapSize * sizeof(OccupancyGrid));

    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::updateBlockMapToShm(const perception_map::GridMapInfo &info, const perception_map::BlockGrid *map) {

    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }

    spin_lock_->lock();
    *m_Info_block_ptr = info;
    std::copy(map, map + m_blockmapSize, m_Map_block_ptr);
    // memcpy(m_Map_block_ptr, map, m_blockmapSize * sizeof(BlockGrid));

    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::updateGlobalMapToShmBySet(const perception_map::GridMapInfo &info, const std::vector<perception_map::OccupancyGrid> &grids, const std::vector<int> &indexs) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    if (grids.size() != indexs.size()) {
        LOGE("intput size does not corret \n");
        return false;
    }
    spin_lock_->lock();
    *m_Info_global_ptr = info;
    int num = grids.size();
    for (int i = 0; i < num; i++) {
        int index = indexs[i];
        m_Map_global_ptr[index] = grids[i];
    }

    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getLocalInfoFromShm(perception_map::GridMapInfo &info) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    info = *m_Info_local_ptr;
    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getGlobalInfoFromShm(perception_map::GridMapInfo &info) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    info = *m_Info_global_ptr;
    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getBlockInfoFromShm(perception_map::GridMapInfo &info) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    info = *m_Info_block_ptr;
    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getLocalMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::OccupancyGrid> &map) {

    // std::cout << "luojinhong getLocalMapFromShm  info        chargeY_:" << info.chargeMsg_.chargeY_ << std::endl;
    if (nullptr == shm_) {
        map.clear();
        LOGE("luojinhong ShmPerceptionMap memory does not exist \n");
        return false;
    }

    spin_lock_->lock();
    info = *m_Info_local_ptr;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr  charge success:" << m_Info_local_ptr->chargeMsg_.hasDetectedFlag_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr    chargeAngle_:" << m_Info_local_ptr->chargeMsg_.chargeAngle_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr        chargeX_:" << m_Info_local_ptr->chargeMsg_.chargeX_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr        chargeY_:" << m_Info_local_ptr->chargeMsg_.chargeY_ << std::endl;

    // std::cout << "luojinhong getLocalMapFromShm  info  charge success:" << info.chargeMsg_.hasDetectedFlag_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  info    chargeAngle_:" << info.chargeMsg_.chargeAngle_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  info        chargeX_:" << info.chargeMsg_.chargeX_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  info        chargeY_:" << info.chargeMsg_.chargeY_ << std::endl;
    map.resize(info.size_);

    std::copy(m_Map_local_ptr, m_Map_local_ptr + m_localmapSize, map.data());
    // memcpy(m_Map_local_ptr, map.data(), m_localmapSize * sizeof(OccupancyGrid));

    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getGlobalMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::OccupancyGrid> &map) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }

    spin_lock_->lock();
    info = *m_Info_global_ptr;
    map.resize(info.size_);

    std::copy(m_Map_global_ptr, m_Map_global_ptr + m_globalmapSize, map.data());
    // memcpy(m_Map_global_ptr, map.data(), m_globalmapSize * sizeof(OccupancyGrid));

    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getBlockMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::BlockGrid> &map) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }

    spin_lock_->lock();
    info = *m_Info_block_ptr;
    map.resize(info.size_);

    std::copy(m_Map_block_ptr, m_Map_block_ptr + m_blockmapSize, map.data());
    // memcpy(m_Map_block_ptr, map.data(), m_blockmapSize * sizeof(BlockGrid));

    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getAreaMapFromGlobalMapFromShm(MapData &global_map) const {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }

    const MapParam para = global_map.GetMapParam();
    const int roiWidth = para.width_;
    const int roiHeight = para.height_;

    spin_lock_->lock();
    const OccupancyGrid *mapPtr = m_Map_global_ptr;
    const GridMapInfo info = *m_Info_global_ptr;

    for (int r = 0; r < roiHeight; r++) {
        for (int c = 0; c < roiWidth; c++) {
            float x = para.idx2x(c);
            float y = para.idy2y(r);
            int indexR = 0;
            int indexC = 0;
            if (info.getIndex(x, y, indexR, indexC)) {
                int index1D = info.get1DIndex(indexR, indexC);
                OccupancyGrid value = mapPtr[index1D];
                global_map.SetMapDataValue(c, r, uint8_t(value.obstacles_));
            }
        }
    }

    spin_lock_->unlock();
    return true;
}
