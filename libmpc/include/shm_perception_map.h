
#pragma once
#include "map_data.h"
#include "occupancy_msg.h"
#include "shared_memory.h"
#include <vector>

class ShmPerceptionMap {
private:
    SharedMemory *shm_;   ///< 共享内存
    SpinLock *spin_lock_; ///< 共享锁

    perception_map::GridMapInfo m_Info_local;  //< 用于初始化
    perception_map::GridMapInfo m_Info_global; //< 用于初始化
    perception_map::GridMapInfo m_Info_block;  //< 用于初始化

    perception_map::GridMapInfo *m_Info_local_ptr;
    perception_map::GridMapInfo *m_Info_global_ptr;
    perception_map::GridMapInfo *m_Info_block_ptr;
    // perception_map::OccupancyGrid *m_Map_local_ptr;
    // perception_map::OccupancyGrid *m_Map_global_ptr;
    perception_map::GridWithHeight *m_Map_local_ptr;// GridWithHeight
    perception_map::OccupancyGrid *m_Map_global_ptr;

    perception_map::BlockGrid *m_Map_block_ptr;
    int m_localmapSize;
    int m_globalmapSize;
    int m_blockmapSize;

public:
    bool saveMap(std::string pathname, std::string savename); // 出入保存的文件夹路径和yml文件名，如1，保存所有相关地图和文件得到1_map.yml，_compressed_occupancy_grid_global.bin";
    bool loadMap(std::string ymlfilename);                    // 读取yml文件
    ShmPerceptionMap();
    ~ShmPerceptionMap();
    static ShmPerceptionMap *GetInstance();
    ShmPerceptionMap(const ShmPerceptionMap &in) = delete;
    ShmPerceptionMap &operator=(const ShmPerceptionMap &in) = delete;

    // update whole
    // bool updateLocalMapToShm(const perception_map::GridMapInfo &info, const perception_map::OccupancyGrid *map);
    bool updateLocalMapToShm(const perception_map::GridMapInfo &info, const perception_map::GridWithHeight *map);// GridWithHeight
    bool updateGlobalMapToShm(const perception_map::GridMapInfo &info, const perception_map::OccupancyGrid *map);
    bool updateBlockMapToShm(const perception_map::GridMapInfo &info, const perception_map::BlockGrid *map);
    // update part
    bool updateGlobalMapToShmBySet(const perception_map::GridMapInfo &info, const std::vector<perception_map::OccupancyGrid> &grids, const std::vector<int> &indexs);

    // get
    bool getLocalInfoFromShm(perception_map::GridMapInfo &info);
    bool getGlobalInfoFromShm(perception_map::GridMapInfo &info);
    bool getBlockInfoFromShm(perception_map::GridMapInfo &info);
    // bool getLocalMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::OccupancyGrid> &map);  // 0.694 ms
    bool getLocalMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::GridWithHeight> &map);  // 0.694 ms
    bool getGlobalMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::OccupancyGrid> &map); // 6.535 ms
    bool getBlockMapFromShm(perception_map::GridMapInfo &info, std::vector<perception_map::BlockGrid> &map);

    // 读取区域
    // 输入导航地图类型MapData，遍历物理位置，得到全局地图的编码字段obstacles_，通过OccupancyGrid里面的函数手动解码
    bool getAreaMapFromGlobalMapFromShm(MapData &global_map) const;
};

#define SHM_PERCEPTIONMAP ShmPerceptionMap::GetInstance()