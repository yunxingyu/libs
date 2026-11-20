
#pragma once
#include "map_data.h"
#include "occupancy_msg.h"
#include "shared_memory.h"
#include <vector>

// 定义导航与感知信息交互shm, uint8_t承载8位状态信息，方便后续扩展
#define NAVI_ELEC_BRIDGE_MODE       1   // 第一位: 规控是否处于通过电子桥的模式
#define NAVI_ENABLE_LEFT_CAMERA     2   // 第二位: 左相机是否启用
#define NAVI_INSIDE_REMOTE_MAP      4   // 第三位: 是否在遥控地图内部；Y: 地图内部；N: 边界45cm环带或边界外
#define NAVI_SENSITIVITY_MODE_A     8   // 第四、五位: 灵敏度模式，共四个等级，规则如下：
#define NAVI_SENSITIVITY_MODE_B     16  // 四五位同时为0：默认中；四五位同时为1：关；四1五0：低灵敏度；四0五1：高灵敏度

typedef struct {
    bool valid = false; // 是否有效
    int side_left = 0; // 左侧摄像头    0-非遮挡 1-遮挡 2-透明遮挡
    int side_left_event = 0;  // 左侧摄像头事件 0-无事件 1-有事件
    int side_left_count = 0; // 左侧摄像头遮挡次数
    int side_left_working = 0; // 左侧摄像头工作状态 0-未工作 1-工作中
    int middle_left = 0; // 中间左侧摄像头
    int middle_left_event = 0;
    int middle_left_count = 0; // 中间左侧摄像头遮挡次数
    int middle_left_working = 0; // 中间左侧摄像头工作状态
    int middle_right = 0; // 中间右侧摄像头
    int middle_right_event = 0;
    int middle_right_count = 0; // 中间右侧摄像头遮挡次数
    int middle_right_working = 0; // 中间右侧摄像头工作状态
    int side_right = 0; // 右侧摄像头
    int side_right_event = 0;
    int side_right_count = 0; // 右侧摄像头遮挡次数
    int side_right_working = 0; // 右侧摄像头工作状态
    bool lightstatus = false; // 灯光状态 true-开 false-关
    int sunset = 0; // 日落时间 0-日落时间前 1-日落时间十五分钟后 2-日落时间半小时后
    uint64_t time_stamp = 0; // 时间戳

} ShmCameraOccuStatus;

// 人体检测状态块魔数：布局变化时同步升级，避免上下游结构不一致时读到脏值。
#define SHM_BODY_STATUS_MAGIC       0x424F4459u  // 'BODY'

// 人体检测状态（front_body/behind_body 由感知端计算写入，lidar_body 由导航端计算写入）
// 0=未检测到人体  1=预警（人体在预警范围内）  2=危险（人体已进入危险范围）
typedef struct {
    uint32_t magic = 0;      // 魔数 SHM_BODY_STATUS_MAGIC，0 表示从未写入过（读到假值不生效）
    uint64_t time_stamp = 0; // 感知端写入时间戳 ms
    int32_t front_body = 0;  // 前目（前摄五分类 body 像素 + 双目深度）: 0/1/2
    int32_t behind_body = 0; // 后目（后摄五分类 body 像素 + 单目深度）: 0/1/2
    int32_t lidar_body = 0;  // 雷达移动人体（导航端局部地图新增障碍判定）: 0/1/2
    int32_t valid = 0;       // 1=结构有效（配合 magic 双保险）
} ShmBodyDetectStatus;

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
    
    uint8_t *m_navi_state_ptr;

    ShmCameraOccuStatus *m_camera_occu_info_ptr; // 相机遮挡状态信息
    ShmBodyDetectStatus *m_body_detect_status_ptr = nullptr; // 人体检测状态（尾部追加）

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

    // 读取规控状态
    bool getNaviState(uint8_t &state) const;
    bool updateNaviState(uint8_t state);

    bool updateCameraOccuInfo(ShmCameraOccuStatus camera_occu_info);
    bool getCameraOccuInfo(ShmCameraOccuStatus &camera_occu_info) const; // 获取相机遮挡状态信息

    // 人体检测状态
    bool updateBodyDetectStatus(const ShmBodyDetectStatus &body_status);
    bool getBodyDetectStatus(ShmBodyDetectStatus &body_status) const;

};

#define SHM_PERCEPTIONMAP ShmPerceptionMap::GetInstance()