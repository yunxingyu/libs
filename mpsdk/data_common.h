#pragma once
#pragma pack(push, 1)   // 让编译器对这个结构作1字节对齐
/**
 * 除去MOD相关定义，其余公共定义部分放在此文件，便于管理
*/

// 上位机 下行 指令
typedef enum {
    DEBUGERCMD_MOW_ONOFF = 0,               // 割草启停
    DEBUGERCMD_HOME_ONOFF,                  // 回充启停
    DEBUGERCMD_VERSION_REQUEST,             // 版本信息请求
    DEBUGERCMD_LORA_CONFIGURE_REQUEST,      // LORA配对请求
    DEBUGERCMD_REMOTE_MAP,                  // 遥控建图
    DEBUGERCMD_GET_GLOBAL_MAP_REQUEST,      // 获取全局地图请求
} MowerDebugerCmd;

typedef struct {
    bool occlusion_camera[4];   ///< 相机是否遮挡，0[双目左];1[侧面左];2[侧面右];3[双目右]
} CameraOcclusion;

// 图像闭环
typedef struct {
    uint8_t type;           // 图像类型
    uint32_t len;           // 图像长度
    uint64_t time_stamp;    // 时间戳
    bool isSide;            // 是否为沿边相机
} DataCloseLoopObject;

#pragma pack(pop)   // 取消1字节对齐，恢复为默认4字节对齐