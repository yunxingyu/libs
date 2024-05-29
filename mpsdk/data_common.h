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

typedef union {
    struct IrState_T {
        uint8_t reserved_0 : 1;   // 预留位0
        uint8_t right_mid : 1;    // 充电桩右中发射信号
        uint8_t left_mid : 1;     // 充电桩右中发射信号
        uint8_t right : 1;        // 充电桩右发射信号
        uint8_t left : 1;         // 充电桩左发射信号
        uint8_t near : 1;         // 充电桩近卫广角发射信号
        uint8_t far : 1;          // 充电桩远卫广角发射信号
    } state;                      // 状态
    uint8_t data;                 // 数据
} IrStateType;

typedef struct {
    IrStateType rec_left;    // 左接收头接收数据
    IrStateType rec_right;   // 右接收头接收数据
} ModIrFb;

typedef struct {
    uint8_t pose_type;  // 1.地图坐标 2.GPS经纬度坐标
    float pose[2];      // 地图坐标单位：m, 经纬度单位：°
} ModAntiLossPose;

typedef enum
{
    VSLAM_LOST = 0,      //跟踪失败
    VSLAM_SUCCESS,       //跟踪成功
    VSLAM_NOIMU,         //无IMU
    VSLAM_NOIMG,         //无图像
    VSLAM_INITIALIZING,  //正在初始化
    VSLAM_RELOCALIZING   //正在重定位
}VSlamStatus;

typedef struct
{
    VSlamStatus status; //状态
    int trackPtNum;     //跟踪的特征点数量
    int frameId;        //帧数量
    int keyFrameNum;    //关键帧数量
    int mapPointNum;    //路标点数量
    int trajNum;        //轨迹数量
    double frameTime;   //耗时
}ModVslamInfoFb;

#pragma pack(pop)   // 取消1字节对齐，恢复为默认4字节对齐
