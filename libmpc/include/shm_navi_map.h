#pragma once
#include "shared_memory.h"
#include "occupancy_msg.h"
#include "map_data.h"
#include <vector>

class NaviMap
{
private:
    SharedMemory *shm_;                     ///< 共享内存
    SpinLock *spin_lock_;                   ///< 共享锁

    // MapData* remote_map_ptr_;

    MapParam* remote_map_param_ptr_;

    uint8_t* remote_map_data_ptr_;

    uint32_t* size_ = 0;


public:
    bool saveMap(std::string pathname, std::string savename); //出入保存的文件夹路径和yml文件名，如1，保存所有相关地图和文件得到1_map.yml，_compressed_occupancy_grid_global.bin";
    bool loadMap(std::string ymlfilename);//读取yml文件
    NaviMap();
    ~NaviMap();
    static NaviMap *GetInstance();
    NaviMap(const NaviMap &in) = delete;
    NaviMap &operator=(const NaviMap &in) = delete;

    // update whole
    bool updateRemoteMapToShm(const MapData &remote_map);

    // get 0为非清扫区域，255为清扫区域
    bool getRemoteMapFromShm(MapData &remote_map);

};

#define SHM_NAVIMAP NaviMap::GetInstance()
