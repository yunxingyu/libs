#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "navi_stat.h"
#include "data_protocol.h"
#include "mower_def.h"

#pragma pack(push, 1)   // 让编译器对这个结构作1字节对齐
/**
 * 除去MOD相关定义，其余公共定义部分放在此文件，便于管理
*/

typedef struct {
    uint32_t rss; // 常驻内存大小，进程实际占用的物理内存大小
    uint32_t rss_min;
    uint32_t rss_max;
    uint32_t uss; //  唯一集内存大小，进程独有的内存使用量，不包括任何共享内存
    uint32_t uss_min;
    uint32_t uss_max;
} NodeMemInfo;
typedef struct {
    uint8_t cpu_percent;     // cpu 占用率
    uint8_t cpu_percent_max; // cpu 最大占用率
} NodeCpuInfo;

typedef struct {
    int node_pid;
    char node_name[16];
    NodeCpuInfo cpu_info;
    NodeMemInfo mem_info;
} NodeResInfo;

#define NODE_COUNT 11
#define SYS_RES_COLLECTOR_CYCLE 10 // 系统资源采集周期10s
typedef struct {
    uint8_t node_conut = 0; // 节点个数
    NodeResInfo node_res_info[NODE_COUNT];
} MowNodeResInfo;

typedef struct {
    char net_name[8];    // 网络设备名
    uint32_t rx;         // 总共接收数据量
    uint32_t average_rx; // 10s 平均接收值
    uint32_t tx;         // 总共发送数据量
    uint32_t average_tx; // 10s 平均发送值
    uint64_t count_time; // 上次统计时间
} NetInfo;

#define NET_COUNT 2
typedef struct {
    uint8_t net_conut = NET_COUNT;  //  网络设备个数
    NetInfo net_info[NET_COUNT];
} MowNetInfo;

typedef struct {
    uint8_t usr_cpu;
    uint8_t sys_cpu;
    uint8_t nic_cpu;
    uint8_t io_cpu;
    uint8_t idle_cpu;
    uint8_t irq_cpu;
    uint8_t sirq_cpu;
} SystemCpuInfo;

typedef struct {
    uint32_t total;
    uint32_t free;
    uint32_t buffers;
    uint32_t cached;
    uint32_t shmem;
    uint32_t slab;
} SystemMemInfo;

#define THERMAL_COUNT 6
typedef struct {
    int16_t thermal_zone[THERMAL_COUNT];
} SysTempInfo;

typedef struct {
    int16_t wifi_rssi;
    int16_t four_g_rssi;
} RssiInfo;

typedef struct {
    MowNodeResInfo mow_node_res_info;
    SystemMemInfo sys_mem_info;
    SystemCpuInfo sys_cpu_info;
} SystemResInfo_S;

typedef struct {
    SystemResInfo_S sys_res_info;
    MowNetInfo mow_net_info;
    SysTempInfo sys_temp_info;
    RssiInfo rssi_info;
} SystemInfo_S;

// 上位机 下行 指令
typedef enum {
    DEBUGERCMD_MOW_ONOFF = 0,               // 割草启停
    DEBUGERCMD_HOME_ONOFF,                  // 回充启停
    DEBUGERCMD_VERSION_REQUEST,             // 版本信息请求
    DEBUGERCMD_LORA_CONFIGURE_REQUEST,      // LORA配对请求
    DEBUGERCMD_REMOTE_MAP,                  // 遥控建图
    DEBUGERCMD_GET_GLOBAL_MAP_REQUEST,      // 获取全局地图请求
    DEBUGERCMD_DELETE_GLOBAL_MAP_REQUEST,   // 删除全局地图请求
    DEBUGERCMD_ENTER_INDOOR_MODE,           // 进入室内测试模式
    DEBUGERCMD_EXIT_INDOOR_MODE,            // 退出室内测试模式
    DEBUGERCMD_ENTER_ANTI_LOSS,             // 进入防丢模式
    DEBUGERCMD_EXIT_ANTI_LOSS = 10,         // 退出防丢模式
    DEBUGERCMD_SAFETY_REGULATION,           // 安规模式
    DEBUGERCMD_GET_SIGNAL_MAP,              // 获取信号图
    DEBUGERCMD_EFFICIENT_MOW_MODE,          // 割草高效模式
    DEBUGERCMD_INEFFICIENT_MOW_MODE,        // 割草低效模式
    DEBUGERCMD_TERMINAL_CTL,                // 终端命令
    DEBUGERCMD_VSLAM_FACTORY_TEST,          // 算法工厂跑机测试
    DEBUGERCMD_RTK_MODULE_CLOD_START,       // RTK模块冷启动
    DEBUGERCMD_CONTINUE_BUILD_MAP,          // 继续建图
    DEBUGERCMD_FINISH_BUILD_MAP,            // 完成建图
    DEBUGERCMD_RTK_INTERFERE_FACTORY_TEST = 20,  // RTK干扰工厂跑机测试
    DEBUGERCMD_LOG_UPLOAD_SWITCH,           // 日志上传开关
    DEBUGERCMD_MAINTENANCE_ENTER,           // 进入维修模式
    DEBUGERCMD_MAINTENANCE_EXIT,            // 推出维修模式
    DEBUGERCMD_MAINTENANCE_CHECK,           // 维修自检指令
} MowerDebugerCmd;

typedef enum : uint8_t {
    OTA_SOC_PACKAGE = 0,            // 算法板升级
    OTA_MAINBOARD_PACKAGE,          // 底盘板升级
    OTA_EXTENBOARD_PACKAGE,         // 扩展版升级
    OTA_RTKBOARD_PACKAGHE,          // 基站板升级
} MowerDebugerOtaCmd;
typedef struct {
    MowerDebugerOtaCmd ota_cmd;     // OTA指令
    char firmware_url[128];         // 固件下载链接
} ModDebugerOtaCtl;

typedef struct {
    uint8_t cmd_len;            // 长度
    char cmd[128];              // 指令
} MowerDebuggerTerminalCtl;     // 上位机输入Linux终端命令

typedef struct {
    char file_url[128];             // 文件下载链接
    char file_path[128];            // 文件下载路径
    char flag_str[16];              // 文件标志位，用于区分不同文件
    int timeout_sec;                // 超时时间 [秒]
} DownLoadFile;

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
    double pose[2];     // 地图坐标单位：m, 经纬度单位：°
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

typedef union {
    struct RtkErrState_T {
        uint32_t rtk_base_rtk_comm : 1;             // RTK基站RTK模块通讯异常
        uint32_t rtk_base_imu_comm : 1;             // RTK基站IMU通讯异常
        uint32_t rtk_base_move : 1;                 // RTK基站异常移动
        uint32_t rtk_base_slope : 1;                // RTK基站异常倾斜
        uint32_t lora_mobile_lora_comm : 1;         // LORA移动站LORA模块通讯异常
        uint32_t lora_mobile_not_pair : 1;          // LORA移动站未配对
        uint32_t lora_mobile_base_comm : 1;         // LORA移动站基站通讯异常
        uint32_t lora_mobile_page_timeout : 1;      // LORA移动站基站数据分包超时
        uint32_t lora_mobile_package_timeout : 1;   // LORA移动站基站数据整包超时
        uint32_t lora_mobile_base_comm_timeout : 1; // LORA移动站基站通讯超时
        uint32_t rtk_mobile_rtk_comm : 1;           // RTK移动站RTK模块通讯异常
        uint32_t rtk_mobile_rtk_timeout : 1;        // RTK移动站RTK模块通讯超时
        uint32_t rtk_mobile_sats_comm : 1;          // RTK移动站搜星异常
        uint32_t rtk_mobile_sats_week : 1;          // RTK移动站卫星信号弱
        uint32_t rtk_mobile_pose_qual : 1;          // RTK移动站无差分数据
        uint32_t rtk_mobile_pose_qual_week : 1;     // RTK移动站差分信号弱
        uint32_t rtk_mobile_pose : 1;               // RTK移动站未定位
        uint32_t rtk_mobile_sats_foresee : 1;       // RTK移动站无预见星
        uint32_t rtk_mobile_base_score_invalid : 1; // RTK移动站检测基站打分未有效
        uint32_t rtk_mobile_base_score_low : 1;     // RTK移动站检测基站打分低
    } state;
    uint32_t data;
} ModRtkErrorStateFb;

typedef struct {
    uint8_t power_on;     // 1.正常启动 2.防丢启动
} ModPowerOnFb;

typedef struct {
    uint8_t mow_type;          ///< 割草类型    
    uint32_t mow_time;         ///< 割草时长 [秒]
    uint16_t mow_area;         ///< 已割草总面积[平方米]
    uint16_t recharge_times;   ///< 低电回充次数
    uint8_t start_reason;      ///< 割草开始原因
    uint8_t end_reason;        ///< 割草结束原因
    uint64_t start_time;       ///< 开始割草时间 [年-月-日-时-分-秒]
    uint64_t end_time;         ///< 结束割草时间 [年-月-日-时-分-秒]
} ModMowRecordFb;

enum MowStartReson { 
    MOW_START_BY_KEY = 0,
    MOW_START_BY_APP,
    MOW_START_BY_SCHEDULE
};

enum MowSpeedMode {
    MOW_SPEED_NORMAL = 0,
    MOW_SPEED_HIGH,
};
typedef struct {
    NaviShowMode state;  // 规控状态
} ModNaviStatusFb;

typedef struct {
    float roll;
    float pitch;
} ModRtkBaseImuAnglesFb;

typedef struct {
    TRStatus mow_status;
    uint32_t mow_time;         ///< 割草时长 [秒]
    uint16_t mow_area;         ///< 已割草总面积[平方米]
    uint16_t recharge_times;   ///< 低电回充次数
    uint8_t start_reason;      ///< 割草开始原因
    uint8_t end_reason;        ///< 割草结束原因
    uint64_t start_time;       ///< 开始割草时间 [年-月-日-时-分-秒]
    uint64_t end_time;         ///< 结束割草时间 [年-月-日-时-分-秒]
} ModMowStatusFb;

typedef struct {
    bool is_warning;             // 超负荷预警
    bool is_overload;            // 超负荷标志
    uint16_t overload_current;   // 超负荷电流，单位：mA
    uint16_t overload_time;      // 超负荷时间，单位：s
    uint16_t early_warning_time; // 超负荷提前预警时间，单位：s
    float keep_time;             // 持续时间，单位：s
} CutterStatus;

#define CUTTER_STATUS_LIST_NUM 6
#define CUTTER_STATUS_RECOVER_INDEX 0
#define CUTTER_STATUS_OVERLOAD_INDEX 1
#define CUTTER_STATUS_STALL_INDEX (CUTTER_STATUS_LIST_NUM - 1)

typedef struct {
    bool is_warning;
    bool is_overload;
    uint16_t current;
    uint8_t status_num;
    CutterStatus cutter_status[CUTTER_STATUS_LIST_NUM];
} ModCutterStatusFb;

#define RTK_FACTORY_FREQUENCY_NUM 6
#define RTK_FACTORY_SATELLITE_NUM 2
#define RTK_FACTORY_SATELLITE_AUTO_NUM 4

typedef struct {
    uint8_t satellite_id;          // 卫星号
    uint8_t signal_strength;       // 载噪比
    float signal_strength_average; // 平均载噪比
} SatelliteInfo;

typedef struct {
    uint8_t system_id;    // 系统ID
    uint8_t frequency_id; // 频点ID
    SatelliteInfo satellite_info[RTK_FACTORY_SATELLITE_NUM + RTK_FACTORY_SATELLITE_AUTO_NUM];
} FrequencyInfo;

typedef struct {
    FrequencyInfo frequency_info[RTK_FACTORY_FREQUENCY_NUM];
} ModRtkFactoryFb;

typedef struct {
    uint8_t system_id;                               // 系统ID
    uint8_t frequency_id;                            // 频点ID
    uint8_t satellite_id[RTK_FACTORY_SATELLITE_NUM]; // 卫星号
} SatelliteInfoCtl;

typedef struct {
    SatelliteInfoCtl satellite_info_ctrl[RTK_FACTORY_FREQUENCY_NUM];
} ModRtkFactoryCtl;

typedef struct {
    bool is_rtk_base_score_valid;   // RTK基站打分有效
    bool is_rtk_base_score_good;    // RTK基站打分良好
    uint8_t rtk_base_status;        // RTK基站状态
    uint8_t rtk_mobile_status;      // RTK移动站状态
    uint8_t rtk_base_score;         // RTK基站打分
    uint8_t rtk_base_score_average; // RTK基站平均打分
    uint8_t single_sats;            // 共视单频卫星数
    uint8_t multi_sats;             // 共视多频卫星数
} ModRtkMobileFb;

typedef struct {
    int status;             // 0 默认； -1 无效； 1 安防内； 2 安防外
} ModSecurityProtectorFb;

typedef struct {
    int result;                 // 1成功，-1失败
    int protect_nums;           // 剩余可解锁次数
    uint64_t protect_time;      // 可以解锁pin码的时间 成功为0
} CheckPinResult;

typedef struct {
    char start_time[20];            // 开始时间YYMMDDHHMMSS
    char end_time[20];              // 结束时间YYMMDDHHMMSS
    int rtk_sta_cnt[5];             // rtk状态个数：[0]:所有解, [1]:4固定解, [2]:5浮点解, [3]:2伪距差分解, [4]:1单点解
    int rtk_fix_ence_cnt[4];        // 固定解置信度个数:[0]:0, [1]:1-3, [2]:4-6, [3]:7-9
    int rtk_diff_age[6];            // rtk差分龄期个数:[0]:0-3, [1]:4-7, [2]:8-15, [3]:16-60, [4]:61-120, [5]:120+
    int rtk_diff_age_time;          // 差分龄期超7s的持续时间大于2分钟的次数
    int rtk_lora_sta_cnt[2];        // lora状态值个数:[0]:正常,[1]:异常
    int rtk_base_score;             // 基站分数
    int rtk_lora_age[5];            // lora龄期个数:[0]:0-3,[1]:4-7,[2]:8-15,[3]:16-60;[4]60+
    int rtk_sat_num[3];             // 卫星数：[0]:流动站,[1]:基站,[2]:公共
    double rtk_sta_cnt_pct[4];      // rtk状态个数所占比例
    double rtk_fix_ence_pct[4];     // 固定解置信度个数所占比例
    double rtk_diff_age_pct[6];     // rtk差分龄期个数所占比例
    double rtk_lora_sta_pct[2];     // lora状态个数所占比例
    double rtk_lora_age_pct[5];     // lora龄期个数所占比例
} ModRTKDataTagFb;                  // RTK埋点数据

typedef struct {
    char check_state[256];
} ModMaintenanceCheckFb;

typedef struct {
    int8_t left_side_camera_occu_status = 0;
    int8_t left_middle_camera_occu_status = 0;
    int8_t right_middle_camera_occu_status = 0;
    int8_t right_side_camera_occu_status = 0;
} ModOccuCheckInfo;

typedef struct {
    bool ping_result;       // ping结果，false失败，true通过
    bool rssi_result;       // 4g rssi结果，false失败，true通过
    int16_t four_g_rssi;    // 4g rssi
} Check4GResult;

typedef union {
    struct AdaptStatus_T {
        uint8_t up : 1;          ///< 刀盘自适应上升
        uint8_t stop : 1;        ///< 刀盘自适应停止
        uint8_t stall : 1;       ///< 刀盘堵转
        uint8_t stall_error : 1; ///< 刀盘堵转报错
    } state;
    uint8_t data;
} AdaptStatusType;

typedef struct {
    AdaptStatusType adapt_status;
    uint32_t adapt_height;
    uint32_t control_height;
} ModCutterAdaptFb;

#pragma pack(pop)   // 取消1字节对齐，恢复为默认4字节对齐
