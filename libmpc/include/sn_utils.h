#pragma once

#include <cstdint>
#include <string>

namespace sn_utils {

// 底盘类型：与 model_info::ChassisType 一一对应（ConvertLegacyModelInfo 处映射），
// 新增底盘类型两边同步扩展。
enum class ChassisType : uint8_t {
    kAckermann = 0,
    kDifferential = 1,
};

// 机型参数，成员默认值即未命中/无SN时的兜底。
// 旧表没有模块清单，chassis 仅用于兜底时给 model_info 提供底盘类型。
struct ModelInfo {
    std::string model;
    bool is_use_rtk{true};
    bool is_use_lidar{false};
    bool is_support_4g{true};
    uint8_t battery_count{1};
    uint32_t battery_capacity{5000};
    uint16_t charge_voltage{28000};
    ChassisType chassis{ChassisType::kAckermann};
};

std::string GetMachineSn();
std::string GetUiSn();

ModelInfo GetModelInfo();

// 重新读取 machine_info.json（产线 SN 晚于进程启动时使用）。
bool Reload();

bool HasValidSn();
bool IsUsingRtk();
bool IsUsingLidar();
bool IsSupport4G();

bool IsRtkMobileModuleUpgradeSupported();

} // namespace sn_utils
