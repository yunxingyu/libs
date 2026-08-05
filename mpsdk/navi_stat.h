#ifndef __NAVI_STAT_H__
#define __NAVI_STAT_H__

#include <stdbool.h>
#include <stdint.h>
#include <vector>
#include <cstring>
#include "ld_log.h"
#pragma once
#pragma pack(push, 1)

typedef enum : uint8_t {
    SPT_NORMAL = 0,             // 通用轨迹类型（转场轨迹）
    SPT_ZIGZAG,                 // 弓字割草轨迹
    SPT_REAL_WALL_FOLLOW,       // 沿边轨迹类型
    SPT_USER_AREA_TRANSITION,   // 区域转场轨迹类型（电子桥）
    SPT_DEAL_ERROR,             // 错误处理轨迹类型
    SPT_FIND_CHARGER,           // 回充轨迹类型
    SPT_REMOTE_CONTROL,         // 遥控轨迹类型
    SPT_REMOTE_FORBID_CONTROL,  // 遥控禁区轨迹类型
    SPT_RIDE_ON_BORDER,         // 骑线割草轨迹类型
    SPT_CREATE_ELECBRIDGE,      // 创建电子桥轨迹类型
    SPT_EDIT_BORDER,            // 边界编辑轨迹类型
    SPT_CHARGER_AREA_MOW,       // 窝边草轨迹类型
    SPT_DUMP_GRASS,             // 倒草轨迹类型
    SPT_RELOCATE,               // 重定位轨迹类型
    SPT_EDGE_CUTTING,           //打边轨迹类型
    SPT_DEFAULT
}ShowPoseType;

typedef struct {
    int32_t x; ///< x坐标[mm]
    int32_t y; ///< y坐标[mm]
    int16_t phi; /// -3140 - 3140 
    ShowPoseType type;
} Point2D;

typedef struct {
    int32_t x; ///< x坐标[mm]
    int32_t y; ///< y坐标[mm]
    int16_t phi; /// -3140 - 3140 
    ShowPoseType type;
    int8_t clean_time = 0; ///< 显示标志位，0不显示，1显示
} Point2DForShow;

typedef enum : uint8_t {
    NAVI_MOW_NULL = 0,
    NAVI_MOW_IDEL,          ///< 待机模式
    NAVI_MOW_TOTAL,         ///< 全局割草
    NAVI_MOW_AREA,          ///< 区域割草
    NAVI_MOW_RIDE_ON_BORDER,///< 骑线割草
    NAVI_STEP_MODE,         ///< 步进任务
    NAVI_RELOCATE_MODE,     ///< 重定位任务
    NAVI_TARGET_MODE,       ///< 到点任务
    NAVI_FIND_CHAGER,       ///< 回充任务
    NAVI_SEARCH_CHARGER,    ///< 寻充桩任务
    NAVI_FREE_CONTROL_MODE, ///< 外部控速（遥控等）
    NAVI_FIND_CHAGER_NEARNESS,  ///< 回充到下桩点任务
    NAVI_FIND_CHARGER_ORIGINAL, ///<原路返回
    NAVI_RECORD_MAP,        ///< 标记地图
    NAVI_RECORD_FORBID,     ///< 标记禁区
    NAVI_ACTIVE_FORBID,     ///< 激活禁区
    NAVI_RECORD_ELECBRIDGE, ///< 建电子桥
    NAVI_MOW_REGION,      ///< 分区割草
    NAVI_EDIT_BORDER,     ///< 编辑边界
    NAVI_TARGET_MODE_EDIT_BORDER,  ///< 编辑边界的定点到达
    NAVI_MOW_CHARGER_REGION, ///< 窝边草任务
    NAVI_MOW_TARGET, ///< 定点割草任务
    NAVI_RECORD_DUMP_AREA, ///< 标记倒草区域任务
    NAVI_GOTO_DUMPING,      ///< 前往倒草
    NAVI_EDGE_CUTTING, //打边
    NAVI_MOW_MAX
} NaviSubMode;

// 显示到上位机的状态
typedef enum : uint8_t {
    NAVI_IDLE = 0,
    MOW_ZIGZAG,            // 割草弓子
    MOW_TRANS,             // 割草转场
    MOW_ALONG_WALL,        // 割草小沿墙
    MOW_BIG_ALONG_WALL,    // 割草大沿墙
    MOW_ELEC_BRIDGE_TRANS, // 区域间转场
    FC_GO_DOCK,            // 回充导航
    FC_ON_DOCK,            // 回充上桩
    ESCAPE_TRAP,           // 脱困
    RELOCATION,            // 重定位
    EXIT_DOCK,             // 下桩
    ACC_MAPPING,           // ACC建图
    ACC_BACKTRACK,         // ACC回溯
    ACC_ORIGINAL_FC,       // ACC原路回充
    REMOTE_MAPPING,        // 遥控建图
    REMOTE_FORBID,         // 遥控建禁区
    RETURN_TO_BORDER,      // 原路返回
    TARGET,                // 到点运动
    RIDE_ON_BORDER,        // 骑线切割
    FREE_CONTROL,          // 自由遥控
    ESCAPE_BIG_ALONG_WALL, // 沿墙脱困
    GOTO_PAUSE_POINT,      // 前往断点
    GOTO_AREA,             // 前往划区
    GOTO_BORDER,           // 前往边界
    PASS_THROUGH_ELEC_BRIDGE, // 通过电子桥
    FC_ALONG_WALL,         // 回充小沿墙
    ESCAPE_BACK_REGION,    // 出界回界
    ESCAPE_FORBID_AREA,    // 脱离禁区
    ESCAPE_NAVI_TARGET,    // 导航脱困
    ESCAPE_SLIP,           // 打滑脱困
    BACK_EACAPE,           // 脱困后退
    BACK_ALONG_WALL,       // 沿墙后退
    BACK_TRANS,            // DWA后退
    REMOTE_CREATE_ELECBRIDGE, // 遥控建电子桥
    EDIT_BORDER,          // 编辑边界
    CHARGER_REGION_MOW,    // 窝边草
    FC_FINAL_GO_DOCK,   // 回充最终导航
    MOW_TARGET,            // 定点到达
    CHECK_DUMP_REGION,     // 倒草区域检查
    CREATE_DUMP_REGION,    // 标记倒草点
    GOTO_DUMP_AREA,        // 前往倒草区域
    DUMP_GRASS,            // 倒草
    MOW_DUMP_REGION_OUT,   // 割倒草区时的转场
    MOW_LDIAR_SAVING_REGION_OUT, // 割草挽救区时的转场
    EDGE_CUTTING
} NaviShowMode;

typedef enum : uint8_t {
    NEED_MOW_AREA = 0, ///< 割草区域
    FORBID_AREA,       ///< 禁区区域
} AreaType;

typedef enum : uint8_t {
    INIT = 0, ///< 初始化
    PAUSE,    ///< 暂停
    RESUME,   ///< 继续
    STOP,     ///< 停止
} ControlType;
typedef enum : uint8_t {
    Y_DIRECTION = 0,    ///< 地图Y方向弓子
    X_DIRECTION,        ///< 地图X方向弓子
    AUTO_DIRECTION,     ///< 自动选择方向（正北）
} DirectionType;

// navi规控结构体
struct MowPath{
    uint32_t path_len;                 ///< 路径总长度
    uint64_t path_id;                  ///< 与一次清扫id绑定
    std::vector<Point2DForShow> path_points;  ///< 路径点坐标
};

// 电子桥
struct ElectronicBridge {
    bool is_closed = false;         ///< 电子桥开闭状态
    uint32_t path_len = 0;          ///< 路径总长度 (点个数)
    float length = 0;               ///< 电子桥总长度 (距离) [m]
    std::vector<Point2D> path;      ///< 路径点坐标

    ElectronicBridge() {}
    ElectronicBridge(const ElectronicBridge& tmp) {
        is_closed = tmp.is_closed;
        length = tmp.length;
        path_len = tmp.path_len;
        path = tmp.path;
    }
};

struct Area{
    AreaType area_type;              ///< 区域类型
    uint16_t area_id;                 ///< 区域id
    uint8_t clean_times;             ///< 该区域第几次清扫
    uint8_t enable_adaptive_heading; ///< 自适应割草方向开关，1：开启，0：关闭
    uint8_t mow_heading;             ///< 割草方向[0°, 180°]
    uint16_t zigzag_gap;              ///< 弓子间距 [mm]
    uint16_t zigzag_max_line_speed;  ///< 弓子最大线速度 [mm/s] 最大350mm/s
    uint16_t zigzag_max_angle_speed; ///< 弓子最大角速度 [毫弧度/s]
    uint8_t clean_order;            // 是一次任务中的第几个区域，0表示第一个区域，1表示第二个区域，以此类推
    bool visual_ignore_obstacle_switch; ///< 视觉避障开关，1：开启，0：关闭
    uint8_t obstacle_avoid_level;    ///< 避障等级 0：低等级避障，1：中等级避障，2：高等级避障
    std::vector<std::pair<int32_t, int32_t>> points; ///< 区域点坐标，一般为矩形4个点[mm]

    Area() {
        area_type = NEED_MOW_AREA;
        area_id = -1;
        clean_times = -1;
        enable_adaptive_heading = 0;
        mow_heading = 0;
        zigzag_gap = 0;
        zigzag_max_line_speed = 0;
        zigzag_max_angle_speed = 0;
        clean_order = 0;
        visual_ignore_obstacle_switch = 1;
        obstacle_avoid_level = 1;
    }
    
    ///< 反序列化
    Area(uint8_t *ptr) {
        memcpy(&area_type, ptr, sizeof(AreaType));
        ptr += sizeof(AreaType);
        memcpy(&area_id, ptr, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(&clean_times, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(&enable_adaptive_heading, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(&mow_heading, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(&zigzag_gap, ptr, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(&zigzag_max_line_speed, ptr, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(&zigzag_max_angle_speed, ptr, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(&clean_order, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(&visual_ignore_obstacle_switch, ptr, sizeof(bool));
        ptr += sizeof(bool);
        memcpy(&obstacle_avoid_level, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);

        uint32_t vectorSize = 0;
        memcpy(&vectorSize, ptr, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        if (vectorSize > 0) {
            points.resize(vectorSize);
            for (uint32_t i = 0; i < vectorSize; i++) {
                memcpy(&points[i].first, ptr, sizeof(int32_t));
                ptr += sizeof(int32_t);
                memcpy(&points[i].second, ptr, sizeof(int32_t));
                ptr += sizeof(int32_t);
            }
        }
    }

    ///< 获取长度
    uint32_t GetBinSize() {
        uint32_t size = sizeof(AreaType) + sizeof(uint16_t) +  sizeof(uint8_t) + sizeof(uint8_t) +
                        sizeof(uint8_t) + sizeof(uint16_t) + sizeof(uint16_t) +
                        sizeof(uint16_t) + sizeof(uint8_t) + sizeof(bool) +
                        sizeof(uint8_t) + sizeof(uint32_t) +
                        points.size() * sizeof(std::pair<int32_t, int32_t>);
        return size;
    }

    ///< 序列化,失败会返回需要的内存长度，成功返回-1
    int GetBin(uint8_t *ptr, uint32_t ptr_len) {
        uint32_t total_size = GetBinSize();
        if (total_size != ptr_len) {
            LOGD("total_size is %d, ptr_len is %d",total_size,ptr_len);
            return total_size;
        }
        memcpy(ptr, &area_type, sizeof(AreaType));
        ptr += sizeof(AreaType);
        memcpy(ptr, &area_id, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(ptr, &clean_times, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &enable_adaptive_heading, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &mow_heading, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &zigzag_gap, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(ptr, &zigzag_max_line_speed, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(ptr, &zigzag_max_angle_speed, sizeof(uint16_t));
        ptr += sizeof(uint16_t);
        memcpy(ptr, &clean_order, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &visual_ignore_obstacle_switch, sizeof(bool));
        ptr += sizeof(bool);
        memcpy(ptr, &obstacle_avoid_level, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        uint32_t vectorSize = points.size();
        memcpy(ptr, &vectorSize, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        LOGD("vectorSize is %d,",vectorSize);
        int32_t tmp = 0;
        for (uint32_t i = 0; i < vectorSize; i++) {
            ///< gcc g++标准导致无法正常通过，原因暂未知，且无法使用memcpy_s,先用临时变量缓存通过编译
            tmp = points[i].first;
            memcpy(ptr, &tmp, sizeof(int32_t));
            ptr += sizeof(int32_t);
            tmp = points[i].second;
            memcpy(ptr, &tmp, sizeof(int32_t));
            ptr += sizeof(int32_t);
        }
        return -1;
    }
};
struct NavigatorParamCtl{
    NaviSubMode sub_mode;     ///< 割草任务
    ControlType control_type; ///< 控制具体类型

    //NaviStepParam 步进信息
    uint32_t step_dis;   ///< 步进允许得最大移动距离 [mm]
    int16_t step_v;      ///< 步进时使用得线速度 [mm/s]
    uint32_t step_angle; ///< 步进允许得最大角度变化 [角度]
    int16_t step_w;      ///< 步进时使用得线速度 [毫弧度/s]
    uint8_t is_task_resume;  ///< 任务是否恢复，1：恢复；0：未恢复
    uint8_t is_resume_near; ///< 就近点续割
    uint8_t relocate_adjust_charger; ///<重定位时校准充电桩的位姿， 1：需要校准，0：不需要校准
    ///< 到点任务目标
    Point2D target_point;

    //NaviMowParam 割草相关
    std::vector<Area> areas;         ///< 割草清扫区域
    std::vector<Area> total_areas;   ///< 分区割草全部待清扫区域

    NavigatorParamCtl() {
        sub_mode = NAVI_MOW_NULL;
        control_type = INIT;

        step_dis = 0.0;
        step_v = 0.0;
        step_angle = 0.0;
        step_w = 0.0;
        is_task_resume    = 0;
        relocate_adjust_charger = 0;
        is_resume_near    = 0;
        target_point.x    = 0;
        target_point.y    = 0;
    }

    ///<反序列化
    NavigatorParamCtl(uint8_t *ptr) {
        memcpy(&sub_mode, ptr, sizeof(NaviSubMode));
        ptr += sizeof(NaviSubMode);
        memcpy(&control_type, ptr, sizeof(ControlType));
        ptr += sizeof(ControlType);
        memcpy(&step_dis, ptr, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        memcpy(&step_v, ptr, sizeof(int16_t));
        ptr += sizeof(int16_t);
        memcpy(&step_angle, ptr, sizeof(uint32_t));
        ptr += sizeof(uint32_t);        
        memcpy(&step_w, ptr, sizeof(int16_t));
        ptr += sizeof(int16_t);
        memcpy(&is_task_resume, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(&is_resume_near, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(&relocate_adjust_charger, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(&target_point, ptr, sizeof(Point2D));
        ptr += sizeof(Point2D);
        uint32_t vectorSize = 0;
        memcpy(&vectorSize, ptr, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        if (vectorSize > 0) {
            areas.resize(vectorSize);
            for (size_t i = 0; i < vectorSize; i++) {
                areas[i] = Area(ptr);
                ptr += areas[i].GetBinSize();
            }
        }
        vectorSize = 0;
        memcpy(&vectorSize, ptr, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        if (vectorSize > 0) {
            total_areas.resize(vectorSize);
            for (size_t i = 0; i < vectorSize; i++) {
                total_areas[i] = Area(ptr);
                ptr += total_areas[i].GetBinSize();
            }
        }
    }

    ///<获取总长度
    uint32_t GetBinSize() {
        uint32_t size = sizeof(NaviSubMode) + sizeof(ControlType) + sizeof(uint32_t) +
                        sizeof(int16_t) + sizeof(uint32_t) + sizeof(int16_t) + sizeof(uint8_t) + 
                        sizeof(uint8_t) + sizeof(uint8_t) + sizeof(Point2D) + sizeof(uint32_t) +
                        sizeof(uint32_t);
        for (size_t i = 0; i < areas.size(); i++) {
            size += areas[i].GetBinSize();
        }
        for (size_t i = 0; i < total_areas.size(); i++) {
            size += total_areas[i].GetBinSize();
        }
        return size;
    }

    ///< 序列化,失败会返回需要的内存长度，成功返回-1
    int GetBin(uint8_t *ptr, uint32_t ptr_len) {
        uint32_t total_size = GetBinSize();
        if (total_size != ptr_len) {
            return total_size;
        }
        memcpy(ptr, &sub_mode, sizeof(NaviSubMode));
        ptr += sizeof(NaviSubMode);
        memcpy(ptr, &control_type, sizeof(ControlType));
        ptr += sizeof(ControlType);
        memcpy(ptr, &step_dis, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        memcpy(ptr, &step_v, sizeof(int16_t));
        ptr += sizeof(int16_t);
        memcpy(ptr, &step_angle, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        memcpy(ptr, &step_w, sizeof(int16_t));
        ptr += sizeof(int16_t);
        memcpy(ptr, &is_task_resume, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &is_resume_near, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &relocate_adjust_charger, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &target_point, sizeof(Point2D));
        ptr += sizeof(Point2D);

        uint32_t vectorSize = areas.size();
        memcpy(ptr, &vectorSize, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        if (vectorSize > 0) {
            for (size_t i = 0; i < vectorSize; i++) {
                uint32_t size       = areas[i].GetBinSize();
                if (areas[i].GetBin(ptr, size) != -1) {
                    LOGD("something error ");
                }
                ptr += size;
            }
        }

        vectorSize = total_areas.size();
        memcpy(ptr, &vectorSize, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        if (vectorSize > 0) {
            for (size_t i = 0; i < vectorSize; i++) {
                uint32_t size       = total_areas[i].GetBinSize();
                if (total_areas[i].GetBin(ptr, size) != -1) {
                    LOGD("something error ");
                }
                ptr += size;
            }
        }
        return -1;
    }
};
#pragma pack(pop)
#endif
