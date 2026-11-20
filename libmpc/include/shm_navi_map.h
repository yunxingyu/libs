#pragma once
#include "shared_memory.h"
#include "occupancy_msg.h"
#include "map_data.h"
#include <vector>
#include "navi_stat.h"
#include <map>

class NaviMap
{
private:
    SharedMemory *shm_;                     ///< 共享内存
    SpinLock *spin_lock_;                   ///< 共享锁

    // 遥控地图
    uint32_t* size_ = 0;
    uint32_t* total_area_ = 0;
    bool* has_remote_map_;
    MapParam* remote_map_param_ptr_;
    uint8_t* remote_map_data_ptr_;
    uint32_t* segmap_size_ = 0; // 分区地图大小
    MapParam* seg_map_param_ptr_;
    uint8_t* seg_map_data_ptr_;
    uint32_t* confmap_size_ = 0; // 置信度地图大小
    MapParam* conf_map_param_ptr_;
    uint8_t* conf_map_data_ptr_;
    Point2D *charger_point_ptr_;

    // 电子桥
    uint32_t* elec_bridge_path_len_ = 0;
    Point2D *elec_bridge_path_point_ptr_;

    // acc
    bool* can_acc_;

    // 碰撞检测标志位
    bool* reflex_action_;

    // 刀盘安全等级（0/1/2，见 PersonAlertLevel）。
    // 内存布局在共享内存末尾，见 shm_navi_map.cpp 构造函数
    uint8_t* person_alert_level_;

    // 机器是否在后退
    bool* is_backing_;

    // 是否在倒草区内
    bool* in_dump_region_;

    // 是否入侵倒草区
    bool* close_dump_region_warn_;

    // 能否创建倒草区
    uint8_t* can_create_dump_region_;

    // 能否结束建电子桥的标志位
    bool* create_elebridge_done_;
    // 能否开始建电子桥的标志位
    bool* create_elebridge_start_;

    //编辑边界时机器是否在边界上的标志位
    bool* edit_border_start_;
    bool* edit_border_end_;

    // 骑线
    uint32_t* ride_id_ = 0;

    //自适应割草角度
    uint8_t* adaptive_mow_heading_;

    // 无效骑线段
    uint32_t* invalid_ride_ids_len_ = 0;
    uint32_t *invalid_ride_ids_;
    uint32_t* invalid_edge_cutting_ids_len_ = 0;
    uint32_t *invalid_edge_cutting_ids_;

public:
    // 刀盘安全等级：数值必须和 moving_person_detector.cpp 里的 kAlert* 一致
    enum PersonAlertLevel : uint8_t {
        PERSON_ALERT_NONE = 0,    // 没有雷达数据 / 没有运动目标
        PERSON_ALERT_MOVING = 1,  // 局部图内检出运动目标（保持到目标离开局部图）
        PERSON_ALERT_NEAR = 2,    // 任意雷达点贴到车身外轮廓 0.2m 内（保持到该点离开局部图）
    };

    // bool saveMap(std::string pathname, std::string savename); //出入保存的文件夹路径和yml文件名，如1，保存所有相关地图和文件得到1_map.yml，_compressed_occupancy_grid_global.bin";
    // bool loadMap(std::string ymlfilename); //读取yml文件
    NaviMap();
    ~NaviMap();
    static NaviMap *GetInstance();
    NaviMap(const NaviMap &in) = delete;
    NaviMap &operator=(const NaviMap &in) = delete;


    bool updateRemoteMapToShm(const MapData &remote_map, bool is_remote = true);
    bool getRemoteMapFromShm(MapData &remote_map); // 0 = 非清扫区域，255和128 = 清扫区域，64 = 电子桥
    bool updateSegMapToShm(const MapData &seg_map);
    bool getSegMapFromShm(MapData &seg_map); // 0~127 = 非清扫区域，128 = 电子桥, 255 = 图外
    bool updateConfMapToShm(const MapData &conf_map);
    bool getConfMapFromShm(MapData &conf_map); //
    bool ExistRemoteMap() {return *has_remote_map_;}
    uint64_t GetRemoteMapId() {return remote_map_param_ptr_->GetId();}

    bool UpdateElecBridgePathToShm(const std::vector<Point2D> &path_points, bool all_reset = false);
    bool GetElecBridgePathFromShm(std::vector<Point2D> &path_points);
    bool UpdateElecBridgePathToShm(const std::map<int32_t, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges, bool all_reset = false);
    bool GetElecBridgePathFromShm(std::map<int32_t, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges);

    bool DeleteRemoteMapAndElecBridgeFromShm();

    bool UpdateRemoteMapAreaToShm(uint32_t area);
    bool GetRemoteMapArea(uint32_t &area);

    bool UpdateChargerPointToShm(const Point2D &charger_point);
    bool GetChargerPointFromShm(Point2D &charger_point);

    bool UpdateIfAccAvailable(bool can_acc);
    bool GetIfAccAvailable(bool &can_acc);

    bool UpdateIsReflexAction(bool reflex_action);
    bool GetIsReflexAction(bool &reflex_action);

    bool UpdatePersonAlertLevel(uint8_t level);
    bool GetPersonAlertLevel(uint8_t &level);

    bool UpdateIsBacking(bool is_backing);
    bool GetIsBacking(bool &is_backing);

    bool UpdateIfInsideDumpRegion(bool in_dump_region);
    bool GetIfInsideDumpRegion(bool &in_dump_region);

    bool UpdateCloseDumpRegionWarn(bool is_warn);
    /**
     * @brief 创建电子桥、倒草区时获取是否入侵倒草区状态
     * 距离倒草区中心点两米范围内，则认为入侵倒草区，入侵需提醒用户远离
     * @param is_warn 是否入侵倒草区
     * @return true 入侵
     * @return false 未入侵
     */
    bool GetCloseDumpRegionWarn(bool &is_warn);

    bool UpdateCanCreateDumpRegion(uint8_t can_create);
    bool GetCanCreateDumpRegion(uint8_t &can_create);

    bool UpdateCreateElecBridgeStart(bool create_ebridge_start);
    bool GetCreateElecBridgeStart(bool &create_ebridge_start);

    bool UpdateCreateElecBridgeDone(bool create_ebridge_done);
    bool GetCreateElecBridgeDone(bool &create_ebridge_done);

    bool UpdateEditBorderStart(bool is_robot_on_border);
    bool GetEditBorderStart(bool &is_robot_on_border);
    bool UpdateEditBorderEnd(bool is_robot_on_border);
    bool GetEditBorderEnd(bool &is_robot_on_border);

    bool SetRideId(uint32_t ride_id);
    bool GetRideId(uint32_t &ride_id);

    bool SetAdaptiveMowHeading(uint8_t heading);
    bool GetAdaptiveMowHeading(uint8_t &heading);

    uint8_t GetCurID(int32_t x, int32_t y);
    /**
     * @brief 判断点是否处于地图内
     * 点位于地图区域内返回地图内，位于图外则返回地图外
     * @param x x坐标毫米单位长度mm
     * @param y y坐标毫米单位长度mm
     * @return true 地图内
     * @return false 地图外
     */
    bool GetCurInsideMap(int32_t x, int32_t y);
    bool GetCenterPoseByID(uint8_t target_id, Pose2D &center_pose);

    bool SetInvalidRideIds(const std::vector<uint32_t> &invalid_ride_ids);
    bool GetInvalidRideIds(std::vector<uint32_t> &invalid_ride_ids);
    bool SetInvalidEdgeCuttingIds(const std::vector<uint32_t> &invalid_edge_cutting_ids);
    bool GetInvalidEdgeCuttingIds(std::vector<uint32_t> &invalid_edge_cutting_ids);
    bool Init();
};

#define SHM_NAVIMAP NaviMap::GetInstance()
