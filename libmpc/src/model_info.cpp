#include "model_info.h"

#include <fstream>
#include <unordered_map>

#include "default_config.h"
#include "ld_log.h"
#include "sn_utils.h"

namespace model_info {

namespace {

const char *const kModelConfigPath = MODEL_CONFIG_PATH;

// 模块类型注册表：key ↔ 枚举，唯一来源；need_comm=通讯模块（条目必须带 comm_type/port 等参数）
struct ModuleTypeRule {
    const char *key;
    ModuleType type;
    bool need_comm;
};

const ModuleTypeRule kModuleTypes[] = {
    {"main_board",   ModuleType::kMainBoard,   true},
    {"sensor_board", ModuleType::kSensorBoard, true},
    {"ui_board",     ModuleType::kUiBoard,     true},
    {"peripheral_board", ModuleType::kPeripheralBoard, true},
    {"rtk",          ModuleType::kRtk,         true},
    {"lora",         ModuleType::kLora,        true},
    {"lidar",        ModuleType::kLidar,       true},
    {"4g",           ModuleType::k4G,          false},
    {"battery",      ModuleType::kBattery,     false},
    {"camera",       ModuleType::kCamera,      false},
    {"edge_lidar",   ModuleType::kEdgeLidar,   true},
    {"ir_img",       ModuleType::kIrImg,       true},
    {"cutter_board", ModuleType::kCutterBoard, true},
    {"charge_board", ModuleType::kChargeBoard, true},
    {"front_wheel",  ModuleType::kFrontWheel,  true},
    {"left_steer",   ModuleType::kLeftSteer,   true},
    {"right_steer",  ModuleType::kRightSteer,  true},
    {"edge_board",   ModuleType::kEdgeBoard,   true},
};

constexpr size_t kModuleTypeCount = sizeof(kModuleTypes) / sizeof(kModuleTypes[0]);

const ModuleTypeRule *FindRuleByKey(const std::string &key) {
    for (size_t i = 0; i < kModuleTypeCount; ++i) {
        if (key == kModuleTypes[i].key) {
            return &kModuleTypes[i];
        }
    }
    return nullptr;
}

const ModuleConfig *FindModule(const ModelInfo &info, ModuleType type) {
    for (const auto &m : info.modules) {
        if (m.type == type) {
            return &m;
        }
    }
    return nullptr;
}

// 机型码提取（协议，代码维护，产线已统一两位码）：机型码 = sn[6:8]（第 7~8 位，如 "GD"/"A0"）。
// model_config.json 的 sn_codes 只覆盖整机 SN，ui_sn（算法板）不参与机型匹配。
// SN 解析代码不含机型相关字面量，码 → 机型数据的映射唯一来源为 model_config.json 的 sn_codes
std::string SnModelCode(const std::string &sn) {
    return sn.size() == 16 ? sn.substr(6, 2) : std::string();
}

// 机型条目 → ModelInfo：保留字段之外的 key 展开为 modules（无顺序语义，按 type 查询）
ModelInfo ParseModelEntry(const nlohmann::json &entry) {
    ModelInfo info;
    if (entry.contains("model") && entry["model"].is_string()) {
        info.model = entry["model"].get<std::string>();
    }

    for (auto it = entry.begin(); it != entry.end(); ++it) {
        const std::string &key = it.key();
        if (key == "sn_codes" || key == "model") continue;  // 保留字段

        const ModuleTypeRule *rule = FindRuleByKey(key);
        if (rule == nullptr) {
            LOGW("model_info: unknown key '%s' ignored", key.c_str());
            continue;
        }
        if (!it.value().is_object()) {
            LOGW("model_info: entry '%s' is not an object, ignored", key.c_str());
            continue;
        }

        ModuleConfig cfg;
        cfg.type = rule->type;
        cfg.params = it.value();  // 原样保留

        if (rule->need_comm) {
            const std::string comm = it.value().value("comm_type", "");
            if (comm == "serial") {
                cfg.comm_type = CommType::kSerial;
                cfg.port = it.value().value("port", "");
                cfg.baudrate = it.value().value("baudrate", 0);
                if (cfg.port.empty() || cfg.baudrate == 0) {
                    LOGW("model_info: serial '%s' missing port/baudrate, ignored", key.c_str());
                    continue;
                }
            } else if (comm == "can") {
                cfg.comm_type = CommType::kCan;
                cfg.can_channel = it.value().value("can_channel", "");
                if (cfg.can_channel.empty()) {
                    LOGW("model_info: can '%s' missing can_channel, ignored", key.c_str());
                    continue;
                }
            } else {
                LOGW("model_info: '%s' bad comm_type '%s', ignored", key.c_str(), comm.c_str());
                continue;
            }
        }

        info.modules.push_back(std::move(cfg));
    }
    return info;
}

// 从 modules 提取快取字段（唯一写入点）
void FillCache(ModelInfo &info) {
    info.is_use_rtk    = FindModule(info, ModuleType::kRtk) != nullptr;
    info.is_use_lidar  = FindModule(info, ModuleType::kLidar) != nullptr;
    info.is_support_4g = FindModule(info, ModuleType::k4G) != nullptr;

    if (const auto *bat = FindModule(info, ModuleType::kBattery)) {
        const auto &p = bat->params;
        info.battery.count = static_cast<uint8_t>(p.value("count", 1));
        info.battery.capacity_mah = p.value("capacity_mah", 5000u);
        info.battery.charge_voltage_mv =
            static_cast<uint16_t>(p.value("charge_voltage_mv", 28000));
    }
    if (const auto *cam = FindModule(info, ModuleType::kCamera)) {
        const auto &p = cam->params;
        // 缺键时沿用字段默认值，避免两处维护缺省
        info.camera.count =
            static_cast<uint8_t>(p.value("count", static_cast<int>(info.camera.count)));
        info.camera.has_rear_camera = p.value("has_rear_camera", info.camera.has_rear_camera);
    }
}

// 读 model_config.json，按整机 SN 的机型码命中条目；任何异常回落内置默认值
ModelInfo LoadModelInfo(const std::string &sn) {
    std::ifstream file(kModelConfigPath);
    if (!file.is_open()) {
        LOGE("model_info: cannot open %s, use built-in default", kModelConfigPath);
        return ModelInfo{};
    }

    try {
        nlohmann::json root;
        file >> root;
        if (!root.is_object()) {
            LOGE("model_info: %s root is not an object, use built-in default", kModelConfigPath);
            return ModelInfo{};
        }

        // sn_codes 反向索引：code → 条目
        std::unordered_map<std::string, const nlohmann::json *> code_index;
        for (auto it = root.begin(); it != root.end(); ++it) {
            if (!it.value().is_object() || !it.value().contains("sn_codes") ||
                !it.value()["sn_codes"].is_array()) {
                continue;
            }
            for (const auto &code : it.value()["sn_codes"]) {
                if (!code.is_string()) {
                    continue;
                }
                const auto res = code_index.emplace(code.get<std::string>(), &it.value());
                if (!res.second) {
                    LOGE("model_info: duplicate sn_code '%s' in entries, keep first",
                         code.get<std::string>().c_str());
                }
            }
        }

        const std::string code = SnModelCode(sn);
        if (code.empty()) {
            LOGE("model_info: invalid sn, use built-in default");
            return ModelInfo{};
        }
        const auto hit = code_index.find(code);
        if (hit == code_index.end()) {
            LOGE("model_info: no entry matched (sn=%s code=%s), use built-in default",
                 sn.c_str(), code.c_str());
            return ModelInfo{};
        }
        ModelInfo info = ParseModelEntry(*hit->second);
        FillCache(info);
        LOGI("model_info: entry matched by code '%s', model '%s', modules %zu",
             code.c_str(), info.model.c_str(), info.modules.size());
        return info;
    } catch (const std::exception &e) {
        LOGE("model_info: load %s failed: %s, use built-in default", kModelConfigPath, e.what());
        return ModelInfo{};
    }
}

// 首次调用一次性加载，之后全走缓存
const ModelInfo &GetModelInfoImpl() {
    static const ModelInfo info = LoadModelInfo(sn_utils::GetMachineSn());
    return info;
}

} // namespace

ModuleType ModuleTypeFromString(const std::string &key) {
    const ModuleTypeRule *rule = FindRuleByKey(key);
    return rule != nullptr ? rule->type : ModuleType::kUnknown;
}

const char *ToString(ModuleType t) {
    for (size_t i = 0; i < kModuleTypeCount; ++i) {
        if (t == kModuleTypes[i].type) {
            return kModuleTypes[i].key;
        }
    }
    return "unknown";
}

std::string GetMachineSn() {
    return sn_utils::GetMachineSn();
}

std::string GetUiSn() {
    return sn_utils::GetUiSn();
}

bool HasValidSn() {
    return sn_utils::HasValidSn();
}

bool IsRtkMobileModuleUpgradeSupported() {
    return sn_utils::IsRtkMobileModuleUpgradeSupported();
}

const ModelInfo &GetModelInfo() {
    return GetModelInfoImpl();
}

bool HasRtk() {
    return GetModelInfo().is_use_rtk;
}

bool HasLidar() {
    return GetModelInfo().is_use_lidar;
}

uint8_t CameraCount() {
    return GetModelInfo().camera.count;
}

bool HasRearCamera() {
    return GetModelInfo().camera.has_rear_camera;
}

bool HasModule(ModuleType type) {
    return GetModuleConfig(type) != nullptr;
}

const ModuleConfig *GetModuleConfig(ModuleType type) {
    for (const auto &m : GetModelInfo().modules) {
        if (m.type == type) {
            return &m;
        }
    }
    return nullptr;
}

} // namespace model_info
