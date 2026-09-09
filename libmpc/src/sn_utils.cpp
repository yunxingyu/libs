#include "sn_utils.h"

#include "jsoncpp/jsonparse.h"
#include "ld_log.h"

namespace sn_utils {

namespace {

const char* const kMachineInfoPath = "/oem/bin/sys_data/factory/machine_info.json";
const char* const kRtkMobileUpgradeBatch = "2437"; // B1.3机器，rtk直连

// 机型配置表：SN编码 → 参数，新机型在这里加一行即可
struct ModelRule {
    const char *code;
    bool is_use_rtk;
    bool is_use_lidar;
    bool is_support_4g;
};

// MGA系列：型号码在 sn[6:8]
// code, is_use_rtk, is_use_lidar, is_support_4g
const ModelRule kMgaModels[] = {
    {"A0", true, true, true}, // R7-1600
    {"A1", true, true, true}, // R7-2000
    {"A2", true, true, true}, // R7-3000
};

// 单字符机型：sn[7]，与 mowpack_manager 的机型表保持一致
// code, is_use_rtk, is_use_lidar, is_support_4g
const ModelRule kCharModels[] = {
    {"D", true, false, true},  // Genie_1000
    {"E", true, false, true},  // Genie_3000
    {"F", true, false, true},  // Genie_5000
    {"G", true, false, false}, // Genie_600 老款，无4G
    {"H", true, false, true},  // Genie_600 新款
    {"I", true, false, true},  // Genie_600 新款
    {"J", true, false, true},  // MGV800
    {"P", true, false, true},  // M5
    {"Q", false, true, true},  // M5 LIDAR
    {"R", true, false, true},  // M9
    {"S", false, true, true},  // M8 LIDAR
    {"U", true, false, true},  // N8 (MGS03)
    {"V", false, true, true},  // N8 LIDAR (MGS03)
    {"W", true, true, true},   // M9 Pro
    {"X", true, true, true},   // M5 Pro
    {"Y", true, true, true},   // M9 Pro 800
    {"Z", true, true, true},   // M9/M5 pro — RK3576平台
};

// 算法版：ui_sn[4]
// code, is_use_rtk, is_use_lidar, is_support_4g
const ModelRule kUiSnModels[] = {
    {"0", true, false, true},
    {"1", true, false, true},
    {"2", true, false, false},
    {"3", true, false, true},
    {"4", true, false, true},
    {"5", false, true, true},
    {"6", true, true, true},
    {"7", true, true, true},
    {"8", false, false, true},
    {"9", true, true, true},
    {"A", true, true, true},
};

template <size_t N>
const ModelRule* FindRule(const ModelRule (&rules)[N], const std::string &code) {
    for (size_t i = 0; i < N; ++i) {
        if (code == rules[i].code) {
            return &rules[i];
        }
    }
    return nullptr;
}

bool IsValidSn(const std::string &sn) {
    return sn.size() == 16;
}

struct SnFlags {
    std::string sn;
    std::string ui_sn;
    bool has_valid_sn;
    bool is_use_rtk;
    bool is_use_lidar;
    bool is_support_4g;
    bool rtk_mobile_upgrade_supported;
};

// 首次调用时一次性解析 machine_info.json 并算出所有参数，之后全部走缓存
const SnFlags& GetFlags() {
    static const SnFlags flags = [] {
        SnFlags f{};
        f.is_use_rtk = true;
        f.is_support_4g = true;

        Json::Value root;
        if (!JsoncppParseRead::ReadFileToJson(kMachineInfoPath, root)) {
            LOGE("sn_utils: failed to read %s", kMachineInfoPath);
            return f;
        }
        if (root.isMember("sn") && root["sn"].isString()) {
            f.sn = root["sn"].asString();
        }
        if (root.isMember("ui_sn") && root["ui_sn"].isString()) {
            f.ui_sn = root["ui_sn"].asString();
        }
        LOGI("sn_utils: machine sn: %s, ui sn: %s", f.sn.c_str(), f.ui_sn.c_str());

        const bool sn_valid = IsValidSn(f.sn);
        const bool ui_sn_valid = IsValidSn(f.ui_sn);
        f.has_valid_sn = sn_valid || ui_sn_valid;

        const ModelRule *rule = nullptr;
        if (sn_valid) {
            // 先匹配2位型号码，再匹配单字符
            rule = FindRule(kMgaModels, f.sn.substr(6, 2));
            if (rule == nullptr) {
                rule = FindRule(kCharModels, f.sn.substr(7, 1));
            }
            if (rule == nullptr) {
                LOGD("sn_utils: unknown sn model code, use default flags");
            }
            f.rtk_mobile_upgrade_supported = (f.sn.substr(0, 4) >= kRtkMobileUpgradeBatch);
        } else if (ui_sn_valid) {
            rule = FindRule(kUiSnModels, f.ui_sn.substr(4, 1));
            if (rule == nullptr) {
                LOGD("sn_utils: unknown ui_sn model code, use default flags");
            }
            f.rtk_mobile_upgrade_supported = (f.ui_sn.substr(4, 1) != "5");
        } else {
            LOGD("sn and ui_sn are invalid, use default flags");
        }

        if (rule != nullptr) {
            f.is_use_rtk = rule->is_use_rtk;
            f.is_use_lidar = rule->is_use_lidar;
            f.is_support_4g = rule->is_support_4g;
        }

        LOGD("sn_utils: rtk:%d lidar:%d 4g:%d rtk_upgrade:%d",
             f.is_use_rtk, f.is_use_lidar, f.is_support_4g, f.rtk_mobile_upgrade_supported);
        return f;
    }();
    return flags;
}

} // namespace

std::string GetMachineSn() {
    return GetFlags().sn;
}

std::string GetUiSn() {
    return GetFlags().ui_sn;
}

bool HasValidSn() {
    return GetFlags().has_valid_sn;
}

bool IsUsingRtk() {
    return GetFlags().is_use_rtk;
}

bool IsUsingLidar() {
    return GetFlags().is_use_lidar;
}

bool IsSupport4G() {
    return GetFlags().is_support_4g;
}

bool IsRtkMobileModuleUpgradeSupported() {
    return GetFlags().rtk_mobile_upgrade_supported;
}

} // namespace sn_utils
