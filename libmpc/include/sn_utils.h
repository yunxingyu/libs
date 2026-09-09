#pragma once

#include <string>

namespace sn_utils {

std::string GetMachineSn();
std::string GetUiSn();

bool HasValidSn();
bool IsUsingRtk();
bool IsUsingLidar();
bool IsSupport4G();

bool IsRtkMobileModuleUpgradeSupported();

} // namespace sn_utils
