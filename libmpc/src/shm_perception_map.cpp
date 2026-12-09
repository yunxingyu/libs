#include "shm_perception_map.h"
#include "default_config.h"
#include <cstring>
#include <iostream>
// #include <zlib.h>
#include <fstream>

using namespace perception_map;

void calMapSizes(perception_map::GridMapInfo &Info_local, perception_map::GridMapInfo &info_global, perception_map::GridMapInfo &info_block, int &local, int &global, int &block) {
    // 局部地图是正方形的固定长宽
    Info_local.stepLength_ = para_local_step;    // 0.01m
    Info_local.widthMeter_ = para_local_width;   // 3m
    Info_local.heightMeter_ = para_local_height; // 3m
    Info_local.width_ = Info_local.widthMeter_ / Info_local.stepLength_;
    Info_local.height_ = Info_local.heightMeter_ / Info_local.stepLength_;
    Info_local.size_ = Info_local.width_ * Info_local.height_;//可变
    Info_local.maxsize_ = Info_local.size_;//计算一次就固定大小
    Info_local.mapLeftTop_.x = -float(Info_local.widthMeter_) / 2; // X向右
    Info_local.mapLeftTop_.y = float(Info_local.heightMeter_) / 2; // Y向上
    // 全局地图是动态长宽的
    info_global.stepLength_ = para_global_step;    // 0.05m
    info_global.widthMeter_ = para_global_width;   // 100m 总面积5000平米
    info_global.heightMeter_ = para_global_height; // 50m
    info_global.width_ = info_global.widthMeter_ / info_global.stepLength_;
    info_global.height_ = info_global.heightMeter_ / info_global.stepLength_;
    info_global.size_ = info_global.width_ * info_global.height_;//可变
    info_global.maxsize_ = info_global.size_;//计算一次就固定大小

    info_global.mapLeftTop_.x = -float(info_global.widthMeter_) / 2; // X向右
    info_global.mapLeftTop_.y = float(info_global.heightMeter_) / 2; // Y向上
    // 分块地图
    info_block.stepLength_ = para_block_step; // 0.5m，长宽是全局地图的10倍。
    info_block.widthMeter_ = info_global.widthMeter_;
    info_block.heightMeter_ = info_global.heightMeter_;
    info_block.width_ = info_block.widthMeter_ / info_block.stepLength_;
    info_block.height_ = info_block.heightMeter_ / info_block.stepLength_;
    info_block.size_ = info_block.width_ * info_block.height_;//可变
    info_block.maxsize_ = info_block.size_;//计算一次就固定大小

    info_block.mapLeftTop_ = info_global.mapLeftTop_;

    local = Info_local.maxsize_;
    global = info_global.maxsize_;
    block = info_block.maxsize_;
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
        m_localmapSize * sizeof(GridWithHeight) +
        m_globalmapSize * sizeof(OccupancyGrid) +
        m_blockmapSize * sizeof(BlockGrid) + 
        sizeof(uint8_t) +
        sizeof(ShmCameraOccuStatus) +
        sizeof(ShmBodyDetectStatus);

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
        m_navi_state_ptr = nullptr;
        m_camera_occu_info_ptr = nullptr;
        m_body_detect_status_ptr = nullptr;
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
        m_navi_state_ptr = nullptr;
        m_camera_occu_info_ptr = nullptr;
        m_body_detect_status_ptr = nullptr;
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
    m_Map_local_ptr = shm_->Ptr<GridWithHeight>(offset);
    offset += sizeof(GridWithHeight) * m_localmapSize;
    m_Map_global_ptr = shm_->Ptr<OccupancyGrid>(offset);
    offset += sizeof(OccupancyGrid) * m_globalmapSize;
    m_Map_block_ptr = shm_->Ptr<BlockGrid>(offset);
    offset += sizeof(BlockGrid) * m_blockmapSize;
    m_navi_state_ptr = shm_->Ptr<uint8_t>(offset);
    m_camera_occu_info_ptr = shm_->Ptr<ShmCameraOccuStatus>(offset + sizeof(uint8_t));
    m_body_detect_status_ptr =
        shm_->Ptr<ShmBodyDetectStatus>(offset + sizeof(uint8_t) + sizeof(ShmCameraOccuStatus));

    // 初始化
    *m_Info_local_ptr = m_Info_local;
    *m_Info_global_ptr = m_Info_global;
    *m_Info_block_ptr = m_Info_block;
    perception_map::GridWithHeight localmaptemp[m_localmapSize];
    perception_map::OccupancyGrid globalmaptemp[m_globalmapSize];
    perception_map::BlockGrid blockmaptemp[m_blockmapSize];
    std::copy(localmaptemp, localmaptemp + m_localmapSize, m_Map_local_ptr);
    std::copy(globalmaptemp, globalmaptemp + m_globalmapSize, m_Map_global_ptr);
    std::copy(blockmaptemp, blockmaptemp + m_blockmapSize, m_Map_block_ptr);

    // 看是否有临时地图，加载临时地图
    //  std::string pathname = "oem/tmp/";
    //  std::string savename = "tmp_map";
    //  loadMap(pathname + savename + ".yml");
}

ShmPerceptionMap::~ShmPerceptionMap() {
    // 保存临时地图
    std::string pathname = "oem/tmp/";
    std::string savename = "tmp_perceptionMap";
    saveMap(pathname, savename);

    if (nullptr != shm_) {
        LOGE("ShmPerceptionMap destorying... \n");
        LOGE("delete shm_ \n");
        delete shm_;
    }
}

// //序列化地图并且压缩数据
// void serializeAndCompressOccupancyGrid(OccupancyGrid* map, int width, int height, std::string savename) {
//     std::vector<unsigned char> buffer(width * height * sizeof(OccupancyGrid));

//     // 将数组序列化到缓冲区中
//     memcpy(buffer.data(), map, buffer.size());

//     // 压缩数据
//     std::vector<unsigned char> compressed(buffer.size()); // 初始化压缩数据缓冲区大小
//     uLongf compressedSize = compressed.size(); // 初始化压缩数据大小变量
//     compress(compressed.data(), &compressedSize, buffer.data(), buffer.size());

//     // 将压缩后的数据保存到文件
//     std::ofstream outFile(savename, std::ios::binary); // 使用函数参数作为文件名
//     outFile.write(reinterpret_cast<const char*>(compressed.data()), compressedSize); // 写入压缩后的数据，长度为压缩后的大小
//     outFile.close();
// }

// // 反序列化并解压缩数据
// bool deserializeAndDecompressOccupancyGrid(OccupancyGrid* map, int width, int height, std::string filename) {
//     std::ifstream inFile(filename, std::ios::binary);
//     if (!inFile.is_open()) {
//         std::cerr << "Error opening file: " << filename << std::endl;
//         return false;
//     }

//     // 读取压缩后的数据
//     std::vector<unsigned char> compressed((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());

//     // 解压缩数据
//     std::vector<unsigned char> decompressed(width * height * sizeof(OccupancyGrid));
//     uLongf decompressedSize = decompressed.size();
//     if (uncompress(decompressed.data(), &decompressedSize, compressed.data(), compressed.size()) != Z_OK) {
//         std::cerr << "Error decompressing data" << std::endl;
//         return false;
//     }

//     // 将解压缩后的数据反序列化成 OccupancyGrid 数组
//     // 使用 std::copy 替代 memcpy
//     auto* start = reinterpret_cast<OccupancyGrid*>(decompressed.data());
//     std::copy(start, start + (decompressedSize / sizeof(OccupancyGrid)), map);

//     return true;
// }

// 序列化地图
void serializeOccupancyGrid(OccupancyGrid *map, int width, int height, std::string savename) {
    // 计算数据大小
    size_t dataSize = width * height * sizeof(OccupancyGrid);

    // 打开文件
    std::ofstream outFile(savename, std::ios::binary);
    if (!outFile.is_open()) {
        std::cerr << "Error opening file: " << savename << std::endl;
        return;
    }

    // 将数据写入文件
    outFile.write(reinterpret_cast<const char *>(map), dataSize);
    outFile.close();
}

// 反序列化数据
bool deserializeOccupancyGrid(OccupancyGrid *map, int width, int height, std::string filename) {
    // 打开文件
    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return false;
    }

    // 计算数据大小
    size_t dataSize = width * height * sizeof(OccupancyGrid);

    // 读取数据
    inFile.read(reinterpret_cast<char *>(map), dataSize);
    inFile.close();

    return true;
}

bool ShmPerceptionMap::saveMap(std::string pathname, std::string savename) {
    if (nullptr == shm_) {
        LOGE("luojinhong ShmPerceptionMap memory does not exist \n");
        LOGE("luojinhong ShmPerceptionMap saveMap fail \n");
        return false;
    }
    spin_lock_->lock();

    // 保存地图信息文件yml
    std::string fileyml = pathname + "/" + savename + "_map.yml";
    std::string gobalmapname = pathname + "/" + savename + "_compressed_occupancy_grid_global.bin";
    std::cout << "luojinhong ShmPerceptionMap fileyml:" << fileyml << std::endl;
    std::cout << "luojinhong ShmPerceptionMap gobalmapname:" << gobalmapname << std::endl;
    std::ofstream fs(fileyml);
    if (!fs.is_open()) {
        std::cout << "luojinhong Error: Unable to open file " << fileyml << std::endl;
        return false;
    }
    // 保存yml
    fs << "gridmap_version: " << gridmap_version << std::endl
       << "globalWidth: " << m_Info_global_ptr->widthMeter_ << std::endl
       << "globalHeight: " << m_Info_global_ptr->heightMeter_ << std::endl
       << "globalResolution: " << m_Info_global_ptr->stepLength_ << std::endl
       << "globalLeftDownX: " << m_Info_global_ptr->mapLeftTop_.x << std::endl
       << "globalLeftDownY: " << m_Info_global_ptr->mapLeftTop_.y - m_Info_global_ptr->height_ << std::endl
       << "gobalmapname: " << gobalmapname << std::endl;

    fs.close();

    // 保存地图文件
    // serializeAndCompressOccupancyGrid(m_Map_global_ptr, m_Info_global_ptr->width_, m_Info_global_ptr->height_, gobalmapname);
    serializeOccupancyGrid(m_Map_global_ptr, m_Info_global_ptr->width_, m_Info_global_ptr->height_, gobalmapname);
    spin_lock_->unlock();

    return true;
}

bool ShmPerceptionMap::loadMap(std::string ymlfilename) {
    if (nullptr == shm_) {
        LOGE("luojinhong ShmPerceptionMap memory does not exist \n");
        LOGE("luojinhong ShmPerceptionMap loadMap fail \n");
        return false;
    }
    spin_lock_->lock();
    int size = ymlfilename.size();
    if (ymlfilename.substr(size - 4, size) != ".yml") {
        std::cout << "luojinhong 输入文件名字不是.yml文件名" << std::endl;
        return false;
    }

    std::ifstream fs(ymlfilename);
    if (!fs.is_open()) {
        std::cout << "luojinhong 打不开文件.yml: " << ymlfilename << std::endl;
        return false;
    }

    float version, globalWidth, globalHeight, globalResolution, globalLeftDownX, globalLeftDownY;
    std::string gobalmapname;

    fs >> version >> globalWidth >> globalHeight >> globalResolution >> globalLeftDownX >> globalLeftDownY >> gobalmapname;
    fs.close();

    if (fabs(version - gridmap_version) > 0.01) {
        LOGE("luojinhong ShmPerceptionMap Map file version does not match \n");
        return false;
    }

    std::cout << "luojinhong 加载地图yml成功，文件名为：" << ymlfilename << std::endl;

    // 反序列化地图
    m_Info_global_ptr->widthMeter_ = globalWidth;
    m_Info_global_ptr->heightMeter_ = globalHeight;
    m_Info_global_ptr->stepLength_ = globalResolution;

    m_Info_global_ptr->mapLeftTop_.x = globalLeftDownX;
    m_Info_global_ptr->mapLeftTop_.y = globalLeftDownY + m_Info_global_ptr->heightMeter_;
    m_Info_global_ptr->width_ = m_Info_global_ptr->widthMeter_ / m_Info_global_ptr->stepLength_;
    m_Info_global_ptr->height_ = m_Info_global_ptr->heightMeter_ / m_Info_global_ptr->stepLength_;
    m_Info_global_ptr->size_ = m_Info_global_ptr->width_ * m_Info_global_ptr->height_;

    // deserializeAndDecompressOccupancyGrid(m_Map_global_ptr, m_Info_global_ptr->width_, m_Info_global_ptr->height_, gobalmapname);
    deserializeOccupancyGrid(m_Map_global_ptr, m_Info_global_ptr->width_, m_Info_global_ptr->height_, gobalmapname);
    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::updateLocalMapToShm(const perception_map::GridMapInfo &info, const perception_map::GridWithHeight *map) {

    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }

    int ret;
    int num = 0;
    do {
        num ++;
        ret = spin_lock_->lock();
        if (num >= 3){
            break;
        }
    } while(ret==-1);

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

bool ShmPerceptionMap::getLocalMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::GridWithHeight> &map) {

    // std::cout << "luojinhong getLocalMapFromShm  info        chargeY_:" << info.chargeMsg_.chargeY_ << std::endl;
    if (nullptr == shm_) {
        map.clear();
        LOGE("luojinhong ShmPerceptionMap memory does not exist \n");
        return false;
    }
    int ret;
    int num = 0;
    do {
        num ++;
        ret = spin_lock_->lock();
        if (num >= 3){
            break;
        }
    } while(ret==-1);

    info = *m_Info_local_ptr;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr  charge success:" << m_Info_local_ptr->chargeMsg_.hasDetectedFlag_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr    chargeAngle_:" << m_Info_local_ptr->chargeMsg_.chargeAngle_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr        chargeX_:" << m_Info_local_ptr->chargeMsg_.chargeX_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  m_Info_local_ptr        chargeY_:" << m_Info_local_ptr->chargeMsg_.chargeY_ << std::endl;

    // std::cout << "luojinhong getLocalMapFromShm  info  charge success:" << info.chargeMsg_.hasDetectedFlag_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  info    chargeAngle_:" << info.chargeMsg_.chargeAngle_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  info        chargeX_:" << info.chargeMsg_.chargeX_ << std::endl;
    // std::cout << "luojinhong getLocalMapFromShm  info        chargeY_:" << info.chargeMsg_.chargeY_ << std::endl;
    map.resize(info.maxsize_);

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
    map.resize(info.maxsize_);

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
    map.resize(info.maxsize_);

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

// 读取规控状态
bool ShmPerceptionMap::getNaviState(uint8_t &state) const {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    state = *m_navi_state_ptr;
    spin_lock_->unlock();
    return true;
}

// 更新规控状态
bool ShmPerceptionMap::updateNaviState(uint8_t state) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    *m_navi_state_ptr = state;
    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::updateCameraOccuInfo(ShmCameraOccuStatus camera_occu_info) {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    // 让指针指向共享内存中 CameraOccuInfo 的位置
    *m_camera_occu_info_ptr = camera_occu_info;
    spin_lock_->unlock();
    return true;
}

bool ShmPerceptionMap::getCameraOccuInfo(ShmCameraOccuStatus &info) const {
    if (nullptr == shm_) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    info = *m_camera_occu_info_ptr;
    spin_lock_->unlock();
    return true;
}

// 写入人体检测状态（整结构覆盖写，调用方需先 get 再合并，避免覆盖对方写的字段）
bool ShmPerceptionMap::updateBodyDetectStatus(const ShmBodyDetectStatus &body_status) {
    if (nullptr == shm_ || nullptr == m_body_detect_status_ptr) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    *m_body_detect_status_ptr = body_status;
    spin_lock_->unlock();
    return true;
}

// 读取人体检测状态
bool ShmPerceptionMap::getBodyDetectStatus(ShmBodyDetectStatus &body_status) const {
    if (nullptr == shm_ || nullptr == m_body_detect_status_ptr) {
        LOGE("ShmPerceptionMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();
    body_status = *m_body_detect_status_ptr;
    spin_lock_->unlock();
    return true;
}
