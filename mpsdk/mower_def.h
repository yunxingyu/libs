#pragma once

#include "enum_reflect.h"
#include <atomic>
#include <array>

DECLARE_ENUM(MowStatus, "",
    MS_IDLE,
    MS_PAUSE,
    MS_CHARGING,
    MS_SLEEP,
    MS_OTA,
    MS_POSITION,
    MS_MOW,
    MS_MOW_ZONE,
    MS_MOW_POINT,
    MS_BUILD_MAP,
    MS_BACK_TO_CHARGER,
    MS_RESUME_TO_MOW_POINT,
    MS_SHUTDOWN,
    MS_REMOTE_CTRL,
    MS_FACTORY,
    MS_DORMANT,
    MS_CAMERA_CLEAN,
    MS_GO_TARGET_POINT,
    MS_MOW_BORDER,
    MS_MOW_AUTO_ZONE,
    MS_MOW_CHARGER_REGION,
    MS_MOW_DUMP_GRASS,
    MS_CNT
)


typedef enum {
   MSST_NULL = 0,
   MSST_BUILD_MAP_MANUAL,
   MSST_BUILD_MAP_AUTO,
   MSST_BUILD_FORBOD,
   MSST_BUILD_BRIDGE,
   MSST_BUILD_EDIT_MAP,
   MSST_BUILD_OUT_DUMP_ZONE,
} MS_SUB_TASK;

typedef enum {
    MS_SUB_NULL = 0,
    MS_SUB_AUTO_BUILD_MAP,
    MS_SUB_REMOTE_BUILD_MAP,
    MS_SUB_REMOTE_BUILD_FORBID,
    MS_SUB_REMOTE_BUILD_BRIDGE,
    MS_SUB_EDIT_MAP,
    MS_SUB_GO_EDIT_MAP_POINT,
    MS_SUB_FREE_CTRL,
    MS_SUB_BUILD_OUT_DUMP_ZONE,
    MS_SUB_DUMPPING,
    MS_SUB_RELOCATING,   // 当前正在进行重定位
    MS_SUB_MAX,
} MOWER_SUB_STATUS;

enum class WorkMode : uint8_t {
    MOW = 0, //碎草
    GRASS_COLLECT, //集草
    LEAF_COLLECT //集落叶
};

enum class PathSpaceLevel : uint8_t {
    PRECISION_LEVEL = 0, // 精割档
    EFFICIENT_LEVEL = 1, // 高效档
};

enum class TRStatus : uint8_t {
    STOPPED,
    RUNNING,
    PAUSED,
};

typedef enum TASK_cmd_type {
    TASKCMD_NONE = 0,   // 待机模式
    TASKCMD_FOLLOW_WIRE_START = 11,   // 沿线_开启 : AA AB 0A
    TASKCMD_FOLLOW_WIRE_PAUSE,        // 沿线_暂停
    TASKCMD_FOLLOW_WIRE_RESUME,       // 沿线_继续
    TASKCMD_FOLLOW_WIRE_END,          // 沿线_结束

    TASKCMD_MOWER_START = 21,   // 割草_开启 （当前调试用，直接全局覆盖）: AA AB 01
    TASKCMD_MOWER_PAUSE,        // 割草_暂停
    TASKCMD_MOWER_RESUME,       // 割草_继续
    TASKCMD_MOWER_END,          // 割草_结束

    TASKCMD_BACK_CHARGER_START = 31,   // 回充_开启
    TASKCMD_BACK_CHARGER_PAUSE,        // 回充_暂停
    TASKCMD_BACK_CHARGER_RESUME,       // 回充_继续
    TASKCMD_BACK_CHARGER_END,          // 回充_结束

    TASKCMD_FIND_WIRE_START = 41,   // 找线_开启
    TASKCMD_FIND_WIRE_PAUSE,        // 找线_暂停
    TASKCMD_FIND_WIRE_RESUME,       // 找线_继续
    TASKCMD_FIND_WIRE_END,          // 找线_结束

    TASKCMD_OTA_START,              // 开始升级

    TASKCMD_MAX,
} TASK_CMD;

#pragma pack(push, 1) // 让编译器1字节对齐
typedef struct {
    float x;         // 断点x 地图坐标
    float y;         // 断点y 地图坐标
    float z;         // 断点y 地图坐标
    float ratio;     // 断线值的比例(单位为10000,即给出122，则百分比为0.122%) 0，100为无效值 
    float precision; // 断点值的精度(单位为10000)
    float radius;    // 半径，给不出给0 
} BreakPointData;

typedef struct {
    int32_t header_ = 0;    ///< 队列所在数据的头指针位置
    int32_t tail_ = 0;      ///< 队列所在数据的尾指针位置
    int32_t max_size_ = 0;  ///< 队列分配内存大小
    int32_t count_ = 0;     ///< 队列实际大小
    int32_t user_data_ = 0; ///< for user data, not used by this class
    int64_t tx_index_ = 0;  ///< for user data, not used by this class 表示在fifo中累计写入的数据包数量,在单个fifo中是唯一且自增的值
    int64_t rx_index_ = 0;  ///< for user data, not used by this class 表示在fifo中累计读取的数据包数量,在单个fifo中是唯一且自增的值
    int64_t loss_ = 0;      ///< 统计由于消息消费速度低于消息生产速度时出现队列尾部数据被覆盖消息的累计数量,现象为丢包,用于评估该FIFO的消息处理质量
    int32_t error_ = 0;     ///< 统计由于锁超时导致的强制重置锁的累计次数,用于评估FIFO锁的稳定性,正常应为0,数值越大代表越不稳定
    int32_t lock_cnt_ = 0;  ///< 统计锁冲突的累积次数
    bool last_write_completed  = false;   ///< 上一次写入是否完成
    std::atomic_bool locker{false};
} QueueInfo;


#pragma pack(pop) // 取消1字节对齐，恢复为默认4字节对齐
// 检查是否处于工作状态；
inline bool IsWorkingState(MowStatus status) {
    switch (status) {
        case MowStatus::MS_MOW:
        case MowStatus::MS_MOW_ZONE:
        case MowStatus::MS_MOW_POINT:
        case MowStatus::MS_BUILD_MAP:
        case MowStatus::MS_BACK_TO_CHARGER:
        case MowStatus::MS_GO_TARGET_POINT:
        case MowStatus::MS_REMOTE_CTRL:
        case MowStatus::MS_MOW_BORDER:
        case MowStatus::MS_MOW_AUTO_ZONE:
        case MowStatus::MS_MOW_CHARGER_REGION:
        case MowStatus::MS_MOW_DUMP_GRASS:
            return true;
        default:
            return false;
    }
}

inline bool IsMowStatus(MowStatus status) {
    switch (status) {
        case MowStatus::MS_MOW:
        case MowStatus::MS_MOW_ZONE:
        case MowStatus::MS_MOW_POINT:
        case MowStatus::MS_MOW_BORDER:
        case MowStatus::MS_MOW_AUTO_ZONE:
        case MowStatus::MS_MOW_CHARGER_REGION:
            return true;
        default:
            return false;
    }
}
