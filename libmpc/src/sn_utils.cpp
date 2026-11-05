#include "sn_utils.h"

#include <mutex>

#include "jsoncpp/jsonparse.h"
#include "ld_log.h"

namespace sn_utils {

namespace {

const char* const kMachineInfoPath = "/oem/bin/sys_data/factory/machine_info.json";
const char* const kRtkMobileUpgradeBatch = "2437"; // B1.3机器，rtk直连

// 机型配置表：SN编码 → 参数，新机型在这里加一行即可。
// 阶段一仍作为 model_config.json 未命中时的只读兜底；阶段二迁移完成后删除。
struct ModelRule {
    std::string code;
    ModelInfo info;
};

// MGA系列：型号码在 sn[6:8]
const ModelRule kMgaModels[] = {
    {"A0", {"R7-1600", true, true, true, 2, 2500, 48000}},
    {"A1", {"R7-2000", true, true, true, 2, 2500, 48000}},
    {"A2", {"R7-3000", true, true, true, 3, 2500, 48000}},
    {"A3", {"R5-600", false, true, true, 2, 2000, 48000, ChassisType::kDifferential}},
    {"A4", {"R5-1200", false, true, true, 2, 2000, 48000, ChassisType::kDifferential}},
};

// 单字符机型：sn[7]，与 mowpack_manager 的机型表保持一致
const ModelRule kCharModels[] = {
    {"D", {"Genie_1000", true, false, true, 1, 5000, 28000}},
    {"E", {"Genie_3000", true, false, true, 2, 10000, 28000}},
    {"F", {"Genie_5000", true, false, true, 2, 10000, 28000}},
    {"G", {"Genie_600", true, false, false, 1, 2500, 24000}}, // 老款，无4G
    {"H", {"Genie_600", true, false, true, 1, 2500, 24000}},  // 新款
    {"I", {"Genie_600", true, false, true, 1, 2500, 24000}},  // 新款
    {"J", {"MGV800", true, false, true, 1, 4000, 28000}},
    {"P", {"M5", true, false, true, 1, 2500, 28000}},
    {"Q", {"M5 LIDAR", false, true, true, 1, 2500, 28000}},
    {"R", {"M9", true, false, true, 1, 5000, 28000}},
    {"S", {"M8 LIDAR", false, true, true, 1, 5000, 28000}},
    {"U", {"N8", true, false, true, 2, 10000, 28000}},        // MGS03
    {"V", {"N8 LIDAR", false, true, true, 2, 10000, 28000}},  // MGS03
    {"W", {"M9 Pro", true, true, true, 1, 5000, 28000}},
    {"X", {"M5 Pro", true, true, true, 1, 2500, 28000}},
    {"Y", {"M9 Pro 800", true, true, true, 1, 5000, 28000}},
    {"Z", {"", true, true, true, 1, 5000, 28000}},            // M9/M5 pro — RK3576平台
};

// 算法版：ui_sn[4]（无机型属性，仅能力标志）
// code, {model, is_use_rtk, is_use_lidar, is_support_4g, battery_count, battery_capacity, charge_voltage}
const ModelRule kUiSnModels[] = {
    {"0", {"", true, false, true, 1, 5000, 28000}},
    {"1", {"", true, false, true, 1, 5000, 28000}},
    {"2", {"", true, false, false, 1, 5000, 28000}},
    {"3", {"", true, false, true, 1, 5000, 28000}},
    {"4", {"", true, false, true, 1, 5000, 28000}},
    {"5", {"", false, true, true, 1, 5000, 28000}},
    {"6", {"", true, true, true, 1, 5000, 28000}},
    {"7", {"", true, true, true, 1, 5000, 28000}},
    {"8", {"", false, false, true, 1, 5000, 28000}},
    {"9", {"", true, true, true, 1, 5000, 28000}},
    {"A", {"", true, true, true, 1, 5000, 28000}},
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
    bool has_valid_sn{false};
    ModelRule rule;
    bool rtk_mobile_upgrade_supported{true};
};

SnFlags ParseFlags() {
    SnFlags f{};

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
        f.rule = *rule;
    }

    LOGD("sn_utils: model:%s rtk:%d lidar:%d 4g:%d battery:%d capacity:%d cv:%d chassis:%d rtk_upgrade:%d",
         f.rule.info.model.c_str(), f.rule.info.is_use_rtk, f.rule.info.is_use_lidar,
         f.rule.info.is_support_4g, f.rule.info.battery_count, f.rule.info.battery_capacity,
         f.rule.info.charge_voltage, static_cast<int>(f.rule.info.chassis),
         f.rtk_mobile_upgrade_supported);
    return f;
}

std::mutex &FlagsMutex() {
    static std::mutex mutex;
    return mutex;
}

SnFlags &Flags() {
    static SnFlags flags = ParseFlags();
    return flags;
}

// 所有访问都拷贝一份，Reload 与读取之间不暴露内部引用
SnFlags GetFlagsCopy() {
    std::lock_guard<std::mutex> lock(FlagsMutex());
    return Flags();
}

} // namespace

std::string GetMachineSn() {
    return GetFlagsCopy().sn;
}

std::string GetUiSn() {
    return GetFlagsCopy().ui_sn;
}

ModelInfo GetModelInfo() {
    return GetFlagsCopy().rule.info;
}

bool HasValidSn() {
    return GetFlagsCopy().has_valid_sn;
}

bool IsUsingRtk() {
    return GetFlagsCopy().rule.info.is_use_rtk;
}

bool IsUsingLidar() {
    return GetFlagsCopy().rule.info.is_use_lidar;
}

bool IsSupport4G() {
    return GetFlagsCopy().rule.info.is_support_4g;
}

bool IsRtkMobileModuleUpgradeSupported() {
    return GetFlagsCopy().rtk_mobile_upgrade_supported;
}

bool Reload() {
    SnFlags parsed = ParseFlags();
    {
        std::lock_guard<std::mutex> lock(FlagsMutex());
        Flags() = std::move(parsed);
    }
    return HasValidSn();
}

} // namespace sn_utils
