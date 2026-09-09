#pragma once

#include <cstdint>
#include <string>

namespace sn_utils {

// 机型参数，成员默认值即未命中/无SN时的兜底
struct ModelInfo {
    std::string model;
    bool is_use_rtk{true};
    bool is_use_lidar{false};
    bool is_support_4g{true};
    uint8_t battery_count{1};
    uint32_t battery_capacity{5000};
    uint16_t charge_voltage{28000};
};

std::string GetMachineSn();
std::string GetUiSn();

ModelInfo GetModelInfo();

bool HasValidSn();
bool IsUsingRtk();
bool IsUsingLidar();
bool IsSupport4G();

bool IsRtkMobileModuleUpgradeSupported();

} // namespace sn_utils
