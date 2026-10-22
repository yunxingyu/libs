#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace model_info {

// 模块通讯方式：kNone 表示无独立通讯（battery / camera / 4g 等参数型模块）
enum class CommType { kNone, kSerial, kCan };

enum class ModuleType {
    kMainBoard, kSensorBoard, kUiBoard, kPeripheralBoard,
    kRtk, kLora, kLidar, k4G, kBattery, kCamera,
    kEdgeLidar, kIrImg,
    kCutterBoard, kChargeBoard,
    kFrontWheel, kLeftSteer, kRightSteer, kEdgeBoard,
    kUnknown,
};

// key ↔ 枚举映射（唯一来源，加载与日志共用）
ModuleType ModuleTypeFromString(const std::string &key);
const char *ToString(ModuleType t);

// 单个模块条目：params 为配置中该条目的原始 JSON（原样保留，类型/嵌套/数组不丢）
struct ModuleConfig {
    ModuleType type{ModuleType::kUnknown};
    CommType comm_type{CommType::kNone};   // 板卡填 serial/can；battery/camera/4g 为 kNone
    std::string port;                      // serial: 设备路径, "auto"=探测
    uint32_t baudrate{0};
    std::string can_channel;               // can: "can0"
    nlohmann::json params;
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

struct ModelInfo {
    std::string model;                   // 上报机型名（MOD_ID_PRODUCT_INFO_FB）
    std::vector<ModuleConfig> modules;

    // ---- 以下均为快取字段：加载时由 modules 提取，运行期只读 ----
    bool is_use_rtk{true};               // == HasRtk()
    bool is_use_lidar{false};            // == HasLidar()
    bool is_support_4g{true};            // == HasModule(ModuleType::k4G)
    BatteryInfo battery;                 // battery 条目提取
    CameraInfo camera;                   // camera 条目提取
};

// ---- SN 接口（原 sn_utils，签名不变）----
std::string GetMachineSn();
std::string GetUiSn();
bool HasValidSn();
bool IsRtkMobileModuleUpgradeSupported();

// ---- 机型属性 ----
// 首次调用一次性加载 /oem/mowpack/configs/model_config.json（按 SN 候选码命中机型条目），
const ModelInfo &GetModelInfo();

bool HasRtk();    // == HasModule(ModuleType::kRtk)
bool HasLidar();  // == HasModule(ModuleType::kLidar)
uint8_t CameraCount();    // 摄像头总数（含后视）
bool HasRearCamera();     // 是否有后视

// ---- 模块查询（通用入口）----
bool HasModule(ModuleType type);
// 未配置该类型模块时返回 nullptr；同 type 多实例时返回第一个
const ModuleConfig *GetModuleConfig(ModuleType type);

} // namespace model_info
