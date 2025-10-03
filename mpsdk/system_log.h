#ifndef _LOG_SYSTEM_H_
#define _LOG_SYSTEM_H_

#include "data_protocol.h"
#include <stdint.h>

#pragma pack(push, 1)
// 日志枚举的定义需参考一代做调整，在一定做扩充
enum class LogType : int8_t {
    STRING_LOG = 0,    ///> 文本日志 字符串
    MOD_DATA,          ///> mod日志 二进制流
    STA_DATA,          ///> 统计检测埋点数据
    PATH_DATA,         ///> 行走路径
    PERCEP_GLOBAL_MAP, ///> 感知全局地图
    PERCEP_SUBMAP,     ///> 感知子地图图
    PERCEP_BOLCK_MAP,  ///> 感知分块地图
    PERCEP_RESULTS,    ///> 感知结果
    DISPARITY_MAP,     ///> 视差图
    RGB,               ///> rgb流
    H264,              ///> h264编码流
    MJPEG,             ///> mjpeg编码流
    Version,           ///> 软件版本
    NAVI_GLOBAL_MAP,   ///> 导航全局地图
    NAVI_SUB_MAP,      ///> 导航局部地图
    NAVI_PLAN_PATH,    ///> 导航规划路径
    RTK_LORA_MAP,      ///> rtk-lora信号图
    WIFI_4G_MAP,       ///> wifi-4g信号图
    MAINTENANCE_CHECK_STATE, ///> 维修自检状态
    AREA_SET = 25,///> 割草区域操作
    MCU_UPGRADE_PROGRESS,///> MCU升级进度
    FIRMWARE_DOWNLOAD_RESPONSE,///> 固件下载响应
    MCU_VERSION_RESPONSE,///> MCU版本上报
    Cnt,
};

typedef struct {
    RobotProtocolHeader protocol_head;
    SmallPackHead small_head; ///> mod_id mod_offset mod_len 保留一代上位机
    LogType data_type;        ///> 日志的数据类型
    int32_t real_len;         ///> 日志数据的长度
    char robot_sn[16];        ///> sn 加密 只有云服务器上用到， 放在这里上位机、文件也会有
} LogHead;

typedef struct {       ///> 感知结果内容描述
    uint8_t sys_count; ///> 信号同步
    // 0:grass_seg_result,10:charge_seg_result,20:grass_depth_fusion_result,30:charge_depth_fusion_result
    // 40:common_obstale_point_cloud,50:nograss_obstale_point_cloud,60:cliff_obstale_point_cloud,70:slope_obstale_point_cloud
    uint8_t type;        ///> 感知结果类型
    uint32_t len;        ///> 感知结果长度
    uint64_t time_stamp; ///> 得到感知结果时间戳
} PerceiveHead;

typedef struct {
    char system_version[64];  // 算法板软件版本号
    uint16_t main_board_ver;  // 主板软件版本号
    uint16_t exten_board_ver; // 扩展板软件版本号
    uint16_t base_board_ver;  // 基站板软件版本号
    char rtk_mobile_ver[16];  // rtk移动站模块软件版本号
    char rtk_base_ver[16];    // rtk基站模块软件版本号
} VersionInfoFb;

typedef struct {
    uint8_t channel_id;  ///> 0:双目左，1:双目右，2:鱼眼，3:视差图
    uint8_t pixel_size;  ///> 图像的点大小
    uint16_t width;      ///> 图像宽
    uint16_t height;     ///> 图像高
    uint32_t stream_len; ///> 流长度
} ImageHead;             ///> 图像相关

typedef struct {        ///> 导航地图头
    uint64_t id;
    int width;
    int height;
    float resolution;
    float x_min;
    float y_min;
    float map_area;
    uint32_t data_len;
} NaviMapHead;

#pragma pack(pop)

#endif // _LOG_SYSTEM_H_
