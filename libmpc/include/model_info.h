#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace model_info {

// 模块通讯方式：kNone 表示无独立通讯（battery / camera / 4g 等参数型模块）
enum class CommType { kNone, kSerial, kCan, kForward, kSpi };

// 产品系列
enum class Series { kUnknown, kMgv, kMgs, kMga };

// 底盘类型：运动学与轮组拓扑；未显式配置时由轮组模块（left_wheel/right_wheel/front_wheel/steer）推导
// 机型差异统一由模块清单（HasModule/HasSteerBoards/GetDriveWheelHost）+ 底盘类型表达。
enum class ChassisType { kAckermann, kDifferential };

enum class ModuleType {
    kMainBoard, kSensorBoard, kUiBoard, kPeripheralBoard,
    kRtk, kLora, kLidar, k4G, kBattery, kCamera,
    kEdgeLidar, kIrImg,
    kCutterBoard, kChargeBoard, kCollectorBoard,
    kFrontWheel, kLeftSteer, kRightSteer,
    kLeftWheel, kRightWheel,
    kEdgeBoard,
    kUnknown,
};

// key ↔ 枚举映射（唯一来源，加载与日志共用）
ModuleType ModuleTypeFromString(const std::string &key);
const char *ToString(ModuleType t);

// 产品系列映射
Series SeriesFromString(const std::string &s);
const char *ToString(Series s);

// 单个模块条目：params 为配置中该条目的原始 JSON（原样保留，类型/嵌套/数组不丢）
struct ModuleConfig {
    ModuleType type{ModuleType::kUnknown};
    CommType comm_type{CommType::kNone};   // 板卡填 serial/can；battery/camera/4g 为 kNone
    ModuleType forward_board{ModuleType::kUnknown};  // forward: 转发板类型（如 main_board / ui_board）
    std::string port;                      // serial: 设备路径, "auto"=探测
    uint32_t baudrate{0};
    std::string port2;                     // serial: 第二端口（如 MGA 雷达）
    uint32_t baudrate_2{0};                // serial: 第二端口波特率
    std::string can_channel;               // can: "can0"
    uint8_t can_addr{0};                   // can: 板地址，0 表示按 ModuleType 内置映射
    nlohmann::json params;                 // 条目原始 JSON（含 can_addr等）
};

// 机型属性：电池（参数型条目，无通讯参数）
struct BatteryInfo {
    uint8_t count{1};                    // 电池数量
    uint32_t capacity_mah{5000};         // 单包容量
    uint16_t charge_voltage_mv{28000};   // 充电电压
};

// 机型属性：摄像头（参数型条目，无通讯参数）
struct CameraInfo {
    uint8_t count{2};                    // 摄像头总数（含后视）
    bool has_rear_camera{false};         // 是否有后视
};

// 差速底盘机械参数；阿克曼参数第一阶段仍用现有实现
struct ChassisParams {
    uint16_t wheel_diameter_front_mm{160};
    uint16_t wheel_diameter_rear_mm{170};
    uint16_t track_width_mm{330};            // 后轮轮距：转向解算与里程反馈都以后轴为准
    uint16_t track_width_front_mm{300};      // 前轮轮距：前轴按 V ∓ ω·前轮距/2 跟随；0=未配置
    uint16_t max_speed_mmps{1000};
    uint16_t max_wheel_speed_mmps{2000};
};

struct ModelInfo {
    std::string model;                   // 上报机型名（MOD_ID_PRODUCT_INFO_FB)
    Series series{Series::kUnknown};     // 产品系列：MGV / MGS / MGA
    std::string lidar_type{"auto"};
    ModuleType lidar_sync_board{ModuleType::kUnknown};  // 雷达同步板（如 ui_board / sensor_board）
    ModuleType rtk_data_board{ModuleType::kUnknown};    // RTK 数据上行板（写通道仍走 rtk 自己的串口）
    ChassisType chassis{ChassisType::kAckermann};  // 由轮组模块清单推导/校验
    std::vector<ModuleConfig> modules;
    ChassisParams chassis_params;

    // ---- 以下均为快取字段：加载时由 modules 提取，运行期只读 ----
    bool is_use_rtk{true};               // == HasRtk()
    bool is_use_lidar{false};            // == HasLidar()
    bool is_support_4g{true};            // == HasModule(ModuleType::k4G)
    BatteryInfo battery;                 // battery 条目提取
    CameraInfo camera;                   // camera 条目提取

    bool is_fallback{false};             // config 未命中，使用默认能力占位（原旧表兜底）
};

// 板级 OTA 映射：逻辑板号 → CAN 地址 / 固件目录 / 版本槽
struct BoardUpgradeInfo {
    uint8_t logical_id;      // shm/事件层逻辑板号（ADDR_ID_*）
    uint8_t can_addr;        // CAN 目标地址
    const char *bin_dir;     // MCU_BINS_*_SUBDIR 完整子目录
    const char *prefix;      // steer_board / drive_board
    int32_t version_mod_id;  // 版本槽
};

// ---- SN 接口（原 sn_utils，签名不变）----
std::string GetMachineSn();
std::string GetUiSn();
bool HasValidSn();
bool IsRtkMobileModuleUpgradeSupported();

// 初始化/重载（产线 SN 晚于进程启动时使用）。
// Init(timeout_ms) 会在超时内轮询 machine_info.json，SN 有效后立即加载配置。
bool Init(uint32_t timeout_ms = 0);
bool Reload();

const ModelInfo &GetModelInfo();
bool IsFallback();

// ---- 机型属性 ----
bool HasRtk();    // == HasModule(ModuleType::kRtk)
bool HasLidar();
const std::string &LidarType();
uint8_t CameraCount();    // 摄像头总数（含后视）
bool HasRearCamera();     // 是否有后视
ChassisType Chassis();
const ChassisParams &GetChassisParams();

// ---- 模块查询（通用入口）----
bool HasModule(ModuleType type);
// 未配置该类型模块时返回 nullptr；同 type 多实例时返回第一个
const ModuleConfig *GetModuleConfig(ModuleType type);

// ---- 模块能力参数 ----
// 外设板碰撞方向有效位掩码：取 peripheral_board.collision_dir_mask（bit0 左/bit1 前/bit2 右）。
// 机型差异只在配置里表达，调用方不感知具体机型；未配置/非法时返回 0xFF（全向），
// 并在配置加载阶段打错误日志。
uint8_t PeripheralCollisionDirMask();

// ---- 驱动轮宿主与舵轮板（硬件归属；运动学看 Chassis()）----
// 驱动轮由谁直接带动：专用左右驱动板（控制 0x02B/0x02C、快包组装 odom、V2 帧解析）
// 或主板（控制 0x025 左右后轮速度、0x115/0x1B1 上报）。差速底盘不必然是驱动板——
// 老款机型（前万向轮+后双电机轮）的驱动轮就在主板上。
enum class DriveWheelHost { kMainBoard, kDriveBoards };
DriveWheelHost GetDriveWheelHost();
// 是否存在舵轮板（左右转向执行器板，阿克曼独有）。
// 前驱板是驱动板不是舵轮板，其存在性用 HasModule(kFrontWheel) 查询。
bool HasSteerBoards();

// 串口/CAN 参数：配置缺失时返回调用方给的兜底值（阶段一保持旧宏行为）
std::string SerialPort(ModuleType type, const std::string &fallback);
uint32_t SerialBaud(ModuleType type, uint32_t fallback);
std::string CanChannel(ModuleType type, const std::string &fallback);
uint8_t CanAddr(ModuleType type, uint8_t fallback);
// ModuleType 内置 CAN 地址映射
uint8_t DefaultCanAddr(ModuleType type);

// 逻辑板号 → OTA 映射；当前产品不需要该板时返回 nullptr
const BoardUpgradeInfo *GetBoardUpgradeInfo(uint8_t logical_id);

// 左/右轮位的逻辑板号：差速=左右驱动板，阿克曼=左右舵轮板。
// 升级链路据此装配步骤（配合 GetBoardUpgradeInfo），业务代码不再按机型分支
uint8_t LeftWheelBoardId();
uint8_t RightWheelBoardId();

} // namespace model_info
