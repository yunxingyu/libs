#pragma once
#include "shared_memory.h"
#include "occupancy_msg.h"
#include "map_data.h"
#include <vector>
#include "navi_stat.h"
#include "shm_navi_map.h"
#include "shm_mod.h"
#include "shm_path.h"
#include "data_common.h"
#include "data_protocol.h"

// navi_map各个图层表示：
#define NAVIMAP_UNKNOWN 0                // 未探索区域
#define NAVIMAP_NEED_MOW 1               // 需要清扫
#define NAVIMAP_MAPZ_OBSTACLE 2          // MAP_Z上各类障碍物
#define NAVIMAP_CHARGER 4                // 充电桩
#define NAVIMAP_ELEC_BRIDGE 8            // 电子桥
#define NAVIMAP_RIDABLE_BORDER 16        // 可骑行边界
#define NAVIMAP_I_CLEANED 32             // 目标地图
#define NAVIMAP_RTK_SIGNAL 64            // RTK信号强弱图; 已修改为忽略补割区域
#define NAVIMAP_FORBID 128               // 禁区

// local_map 在 【robot_perception.h】 中定义了:
// #define OBSTACLE   0b01111111
// #define CLIFF      0b10111111
// #define BACKGROUND 0b11011111
// #define ROAD       0b11101111
// #define WATER      0b11110111
// #define SOIL       0b11111011
// #define ANIMAL     0b11111101



class NaviMapShow
{
private:
    SharedMemory *shm_;                     ///< 共享内存
    SpinLock *spin_lock_;                   ///< 共享锁
    
    uint32_t* navi_map_all_size_ = 0;
    MapParam* navi_map_all_param_ptr_;
    uint8_t* navi_map_all_data_ptr_;

    MapParam* navi_map_part_param_ptr_;
    uint8_t* navi_map_part_data_ptr_;

    MapParam* localmap_param_ptr_;
    uint8_t* localmap_data_ptr_;
    
    uint32_t* lora_rtk_map_size_ = 0;
    MapParam* lora_rtk_param_ptr_;
    uint8_t* lora_rtk_data_ptr_;

    uint32_t* wifi_4G_map_size_ = 0;
    MapParam* wifi_4G_param_ptr_;
    uint8_t* wifi_4G_data_ptr_;

    Point2D* plan_path_data_ptr_;
    uint32_t* plan_path_data_len_ = 0;

    uint64_t* last_update_navimap_all_time_;
    uint64_t* last_update_navimap_part_time_;
    uint64_t* last_update_localmap_time_;
    uint64_t* last_update_plan_path_time_;
    uint64_t* last_update_signal_map_time_;

public:
    NaviMapShow();
    ~NaviMapShow();
    static NaviMapShow *GetInstance();
    NaviMapShow(const NaviMapShow &in) = delete;
    NaviMapShow &operator=(const NaviMapShow &in) = delete;
    
    /**
     * @brief 更新整个导航地图； when: 开机初始化NAVIMAP_MANAGER时、遥控地图和电子桥更新时、导航地图扩展时、
     */
    bool UpdateNaviMapAllToShm(const MapData &navi_map); // 更新整个导航地图

    /**
     * @brief 更新整个导航地图中改变的部分：以机器人为中心2m*2m的方块； when: 障碍物地图MapZ改动时
     */
    bool UpdateNaviMapPartToShm(const MapData &navi_map_part);

    /**
     * @brief 更新局部地图；when: 导航启动时，1s一次
     */
    bool UpdateLocalMapToShm(const MapData &local_map);

    /**
     * @brief 更新导航中的规划路径; 上位机每次拿到更新的规划路径都要先清除上次的规划路径。若拿到空列表，也清除上次的路径
     */
    bool UpdatePlanPathToShm(const std::vector<Point2D> &plan_path);

    /**
     * @brief 更新信号地图：LORA, RTK, WIFI, 4G
     */
    bool UpdateSignalMapToShm(const MapData &lora_rtk_map, const MapData &wifi_4G_map);


    /**
     * @brief 获取整个导航地图
     */
    bool GetNaviMapAllFromShm(MapData &navi_map);

    /**
     * @brief 获取整个导航地图中改变的部分的地图
     */
    bool GetNaviMapPartFromShm(MapData &navi_map_part);

    /**
     * @brief 获取局部地图
     */
    bool GetLocalMapFromShm(MapData &local_map);

    /**
     * @brief 获取导航规划路径
     */
    bool GetPlanPathFromShm(std::vector<Point2D> &plan_path);

    /**
     * @brief 获取lora_rtk信号地图
     */
    bool GetLoraRtkSignalMapFromShm(MapData &lora_rtk_map);

    /**
     * @brief 获取wifi_4G信号地图
     */
    bool GetWifi4GSignalMapFromShm(MapData &wifi_4G_map);

    /**
     * @brief 获取上次更新整张导航地图的时间戳
     */
    bool GetLastUpdateNavimapAllTime(uint64_t &time);

    /**
     * @brief 获取上次更新导航地图中改变的部分的时间戳
     */
    bool GetLastUpdateNavimapPartTime(uint64_t &time);

    /**
     * @brief 获取上次更新局部地图的时间戳
     */
    bool GetLastUpdateLocalmapTime(uint64_t &time);

    /**
     * @brief 获取上次更新规划轨迹的时间戳
     */
    bool GetLastUpdatePlanPathTime(uint64_t &time);
    
    /**
     * @brief 获取上次更新信号地图的时间戳
     */
    bool GetLastUpdateSignalMapTime(uint64_t &time);
};

#define SHM_NAVIMAP_SHOW NaviMapShow::GetInstance()
