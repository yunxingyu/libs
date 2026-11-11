#include "model_info.h"

#include <chrono>
#include <fstream>
#include <mutex>
#include <thread>
#include <unordered_map>

#include "data_protocol.h"
#include "default_config.h"
#include "ld_log.h"
#include "sn_utils.h"
#include "uart_comm_protocol/robot_comm_can_protocol.h"

namespace model_info {

namespace {

const char *const kModelConfigPath = MODEL_CONFIG_PATH;
constexpr int kSupportedVersionMajor = 1;

// 模块类型注册表：key ↔ 枚举，唯一来源；need_comm=通讯模块（条目必须带 comm_type/port 等参数）
struct ModuleTypeRule {
    const char *key;
    ModuleType type;
    bool need_comm;
};

const ModuleTypeRule kModuleTypes[] = {
    {"main_board",       ModuleType::kMainBoard,       true},
    {"sensor_board",     ModuleType::kSensorBoard,     true},
    {"ui_board",         ModuleType::kUiBoard,         true},
    {"peripheral_board", ModuleType::kPeripheralBoard, true},
    {"rtk",              ModuleType::kRtk,             true},
    {"lora",             ModuleType::kLora,            true},
    {"lidar",            ModuleType::kLidar,           true},
    {"4g",               ModuleType::k4G,              false},
    {"battery",          ModuleType::kBattery,         false},
    {"camera",           ModuleType::kCamera,          false},
    {"edge_lidar",       ModuleType::kEdgeLidar,       true},
    {"ir_img",           ModuleType::kIrImg,           true},
    {"cutter_board",     ModuleType::kCutterBoard,     true},
    {"charge_board",     ModuleType::kChargeBoard,     true},
    {"collector_board",  ModuleType::kCollectorBoard,  true},
    {"front_wheel",      ModuleType::kFrontWheel,      true},
    {"left_steer",       ModuleType::kLeftSteer,       true},
    {"right_steer",      ModuleType::kRightSteer,      true},
    {"left_wheel",       ModuleType::kLeftWheel,       true},
    {"right_wheel",      ModuleType::kRightWheel,      true},
    {"edge_board",       ModuleType::kEdgeBoard,       true},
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

bool ParseCanAddr(const nlohmann::json &v, uint8_t &out) {
    try {
        if (v.is_string()) {
            const std::string s = v.get<std::string>();
            out = static_cast<uint8_t>(std::stoul(s, nullptr, 0));  // 支持 "0x0A"
            return true;
        }
        if (v.is_number_integer()) {
            out = static_cast<uint8_t>(v.get<int>());
            return true;
        }
    } catch (const std::exception &e) {
        LOGW("model_info: bad can_addr: %s", e.what());
    }
    return false;
}

// 机型码切片：整机 SN 有效 → sn[6:8]；整机无效、ui_sn 有效 → ui_sn[4:5]
//（算法板单独 SN，仅能力标志）。旧 sn_utils 的 sn[7:8] 单字符机型已统一
// 编码为 2 位码（如 GD/GQ），不再单独匹配。
std::string SnCodeAt(const std::string &sn, int pos, int len) {
    if (pos < 0 || len <= 0 || static_cast<size_t>(pos + len) > sn.size()) {
        return std::string();
    }
    return sn.substr(static_cast<size_t>(pos), static_cast<size_t>(len));
}

// 机型条目 → ModelInfo：保留字段之外的 key 展开为 modules（无顺序语义，按 type 查询）
bool ParseModelEntry(const nlohmann::json &entry, ModelInfo &info) {
    bool chassis_explicit = false;

    if (entry.contains("model") && entry["model"].is_string()) {
        info.model = entry["model"].get<std::string>();
    }
    if (entry.contains("chassis") && entry["chassis"].is_string()) {
        const std::string chassis = entry["chassis"].get<std::string>();
        if (chassis == "differential") {
            info.chassis = ChassisType::kDifferential;
            chassis_explicit = true;
        } else if (chassis == "ackermann") {
            info.chassis = ChassisType::kAckermann;
            chassis_explicit = true;
        } else {
            LOGE("model_info: bad chassis '%s', use ackermann", chassis.c_str());
        }
    }

    if (entry.contains("chassis_params") && entry["chassis_params"].is_object()) {
        const auto &p = entry["chassis_params"];
        info.chassis_params.wheel_diameter_front_mm =
            static_cast<uint16_t>(p.value("wheel_diameter_front_mm",
                                          static_cast<int>(info.chassis_params.wheel_diameter_front_mm)));
        info.chassis_params.wheel_diameter_rear_mm =
            static_cast<uint16_t>(p.value("wheel_diameter_rear_mm",
                                          static_cast<int>(info.chassis_params.wheel_diameter_rear_mm)));
        info.chassis_params.track_width_mm =
            static_cast<uint16_t>(p.value("track_width_mm",
                                          static_cast<int>(info.chassis_params.track_width_mm)));
        info.chassis_params.track_width_front_mm =
            static_cast<uint16_t>(p.value("track_width_front_mm",
                                          static_cast<int>(info.chassis_params.track_width_front_mm)));
        info.chassis_params.max_speed_mmps =
            static_cast<uint16_t>(p.value("max_speed_mmps",
                                          static_cast<int>(info.chassis_params.max_speed_mmps)));
        info.chassis_params.max_wheel_speed_mmps =
            static_cast<uint16_t>(p.value("max_wheel_speed_mmps",
                                          static_cast<int>(info.chassis_params.max_wheel_speed_mmps)));
    }

    if (entry.contains("zigzag_gap_levels")) {
        if (entry["zigzag_gap_levels"].is_array()) {
            for (const auto &v : entry["zigzag_gap_levels"]) {
                if (v.is_number_integer()) {
                    info.zigzag_gap_levels.push_back(static_cast<uint16_t>(v.get<int>()));
                } else {
                    LOGW("model_info: model '%s': bad zigzag gap level, ignored",
                         info.model.c_str());
                }
            }
        } else {
            LOGE("model_info: model '%s': zigzag_gap_levels is not an array, ignored",
                 info.model.c_str());
        }
    }

    if (entry.contains("_todo") && entry["_todo"].is_array()) {
        for (const auto &todo : entry["_todo"]) {
            if (todo.is_string()) {
                LOGW("model_info: model '%s' TODO: %s", info.model.c_str(),
                     todo.get<std::string>().c_str());
            }
        }
    }

    for (auto it = entry.begin(); it != entry.end(); ++it) {
        const std::string &key = it.key();
        if (key == "sn_codes" || key == "model" ||
            key == "chassis" || key == "chassis_params" ||
            key == "zigzag_gap_levels" || key == "_todo") {
            continue;  // 保留字段
        }
        if (key == "protocol" || key == "sn_source" || key == "sn_code_pos" ||
            key == "sn_code_len") {
            // 旧配置兼容：机型码约定已固化（2 位=整机 sn[6:8]，1 位=ui_sn[4:5]），
            // 协议代际已删除，这些字段不再需要
            LOGW("model_info: model '%s': '%s' is deprecated and ignored",
                 info.model.c_str(), key.c_str());
            continue;
        }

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
        if (it.value().contains("shared_with") && it.value()["shared_with"].is_string()) {
            cfg.shared_with = it.value()["shared_with"].get<std::string>();
        }
        if (it.value().contains("can_addr")) {
            if (!ParseCanAddr(it.value()["can_addr"], cfg.can_addr)) {
                LOGW("model_info: '%s' bad can_addr, use default", key.c_str());
                cfg.can_addr = 0;
            }
        }

        if (rule->need_comm) {
            const std::string comm = it.value().value("comm_type", "");
            if (comm == "serial") {
                cfg.comm_type = CommType::kSerial;
                cfg.port = it.value().value("port", "");
                cfg.baudrate = it.value().value("baudrate", 0u);
                if (cfg.port.empty()) {
                    LOGE("model_info: serial '%s' missing port, ignored", key.c_str());
                    continue;
                }
                if (cfg.baudrate == 0) {
                    // lidar "auto" 探测等场景波特率由驱动决定
                    LOGD("model_info: serial '%s' baudrate=0 (driver default)", key.c_str());
                }
            } else if (comm == "can") {
                cfg.comm_type = CommType::kCan;
                cfg.can_channel = it.value().value("can_channel", "");
                if (cfg.can_channel.empty()) {
                    LOGE("model_info: can '%s' missing can_channel, ignored", key.c_str());
                    continue;
                }
            } else {
                LOGE("model_info: '%s' bad comm_type '%s', ignored", key.c_str(), comm.c_str());
                continue;
            }
        }

        info.modules.push_back(std::move(cfg));
    }

    // 底盘类型与轮组模块的关系（SN 画像）：
    //   - 声明了轮组模块：按模块推导/校验底盘（差速=left_wheel+right_wheel 专用驱动板；
    //     阿克曼=front_wheel+left_steer+right_steer 专用板，舵轮必须独立成板）；
    //   - 未声明轮组模块：驱动轮在主板上（如老款前万向轮+后双电机轮机型），
    //     底盘只是运动学声明，由 chassis 字段决定。
    const bool has_drive = FindModule(info, ModuleType::kLeftWheel) != nullptr &&
                           FindModule(info, ModuleType::kRightWheel) != nullptr;
    const bool has_steer = FindModule(info, ModuleType::kFrontWheel) != nullptr &&
                           FindModule(info, ModuleType::kLeftSteer) != nullptr &&
                           FindModule(info, ModuleType::kRightSteer) != nullptr;
    if (has_drive && has_steer) {
        LOGE("model_info: both drive wheels and steer wheels configured");
        return false;
    }
    if (info.chassis == ChassisType::kDifferential && has_steer) {
        LOGE("model_info: differential chassis cannot have steer wheels");
        return false;
    }
    if (info.chassis == ChassisType::kAckermann && has_drive) {
        LOGE("model_info: ackermann chassis cannot have left/right_wheel drive boards");
        return false;
    }
    if (chassis_explicit && info.chassis == ChassisType::kAckermann && !has_steer) {
        LOGE("model_info: ackermann chassis requires front_wheel/left_steer/right_steer");
        return false;
    }
    if (!chassis_explicit) {
        if (has_drive) {
            info.chassis = ChassisType::kDifferential;
        } else if (has_steer) {
            info.chassis = ChassisType::kAckermann;
        }
    } else if (info.chassis == ChassisType::kDifferential && !has_drive) {
        LOGI("model_info: differential chassis without drive boards, wheels on main_board");
    }
    return true;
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

// 旧表兜底：只保留能力参数与协议代际；模块清单为空，调用方通过 IsFallback() 走旧行为
ModelInfo ConvertLegacyModelInfo(const sn_utils::ModelInfo &legacy) {
    ModelInfo info;
    info.model = legacy.model;
    info.is_use_rtk = legacy.is_use_rtk;
    info.is_use_lidar = legacy.is_use_lidar;
    info.is_support_4g = legacy.is_support_4g;
    info.battery.count = legacy.battery_count;
    info.battery.capacity_mah = legacy.battery_capacity;
    info.battery.charge_voltage_mv = legacy.charge_voltage;
    // 仅兜底路径使用旧表底盘：旧表没有模块清单。配置命中时底盘一律由模块清单决定。
    // 两边枚举各自维护，新增底盘类型时在此显式映射。
    switch (legacy.chassis) {
        case sn_utils::ChassisType::kDifferential:
            info.chassis = ChassisType::kDifferential;
            break;
        case sn_utils::ChassisType::kAckermann:
        default:
            info.chassis = ChassisType::kAckermann;
            break;
    }
    info.is_fallback = true;
    // 能力模块用 kNone 占位，使 HasRtk()/HasLidar() 等统一走 modules
    if (info.is_use_rtk) {
        ModuleConfig cfg;
        cfg.type = ModuleType::kRtk;
        info.modules.push_back(cfg);
    }
    if (info.is_use_lidar) {
        ModuleConfig cfg;
        cfg.type = ModuleType::kLidar;
        info.modules.push_back(cfg);
    }
    if (info.is_support_4g) {
        ModuleConfig cfg;
        cfg.type = ModuleType::k4G;
        info.modules.push_back(cfg);
    }
    // 轮组板占位：按旧表底盘类型补全，使 GetDriveWheelHost()/HasSteerBoards()/
    // HasModule(kFrontWheel) 等模块查询在兜底路径与配置路径行为一致，无需各自特判
    if (info.chassis == ChassisType::kAckermann) {
        for (ModuleType t : {ModuleType::kFrontWheel, ModuleType::kLeftSteer,
                             ModuleType::kRightSteer}) {
            ModuleConfig cfg;
            cfg.type = t;
            info.modules.push_back(cfg);
        }
    } else {
        for (ModuleType t : {ModuleType::kLeftWheel, ModuleType::kRightWheel}) {
            ModuleConfig cfg;
            cfg.type = t;
            info.modules.push_back(cfg);
        }
    }
    return info;
}

// 读 model_config.json，按 SN 候选码命中条目；任何异常回落旧表
ModelInfo LoadFromConfig(const std::string &sn, const std::string &ui_sn, bool &ok) {
    ok = false;
    std::ifstream file(kModelConfigPath);
    if (!file.is_open()) {
        LOGE("model_info: cannot open %s", kModelConfigPath);
        return ModelInfo{};
    }

    try {
        nlohmann::json root;
        file >> root;
        if (!root.is_object()) {
            LOGE("model_info: %s root is not an object", kModelConfigPath);
            return ModelInfo{};
        }

        if (!root.contains("version") || !root["version"].is_string()) {
            LOGE("model_info: missing version, reject");
            return ModelInfo{};
        }
        const std::string version = root["version"].get<std::string>();
        int major = 0;
        try {
            major = std::stoi(version);
        } catch (const std::exception &) {
            major = 0;
        }
        if (major != kSupportedVersionMajor) {
            LOGE("model_info: unsupported version '%s' (need major %d), reject",
                 version.c_str(), kSupportedVersionMajor);
            return ModelInfo{};
        }

        // 反向索引：机型码 → 条目。码长即约定：2 位 = 整机 sn[6:8]，1 位 = ui_sn[4:5]
        std::unordered_map<std::string, const nlohmann::json *> index;
        for (auto it = root.begin(); it != root.end(); ++it) {
            if (it.key() == "version" || !it.value().is_object()) {
                continue;
            }
            const auto &entry = it.value();
            if (!entry.contains("sn_codes") || !entry["sn_codes"].is_array()) {
                continue;
            }
            for (const auto &code : entry["sn_codes"]) {
                if (!code.is_string()) {
                    continue;
                }
                const std::string key = code.get<std::string>();
                if (key.size() != 1 && key.size() != 2) {
                    LOGE("model_info: entry '%s' bad sn code '%s' (need 1 or 2 chars), ignored",
                         it.key().c_str(), key.c_str());
                    continue;
                }
                const auto res = index.emplace(key, &entry);
                if (!res.second) {
                    LOGE("model_info: duplicate sn code '%s', keep first", key.c_str());
                }
            }
        }

        // 匹配约定与旧 sn_utils 等价：
        //   整机 SN 有效（16 位）→ sn[6:8]（2 位码）
        //   整机无效、ui_sn 有效 → ui_sn[4:5]（1 位码）
        const nlohmann::json *hit = nullptr;
        std::string matched_code;
        if (sn.size() == 16) {
            matched_code = SnCodeAt(sn, 6, 2);
        } else if (ui_sn.size() == 16) {
            matched_code = SnCodeAt(ui_sn, 4, 1);
        }
        if (!matched_code.empty()) {
            auto it = index.find(matched_code);
            if (it != index.end()) {
                hit = it->second;
            } else {
                matched_code.clear();
            }
        }
        if (hit == nullptr) {
            LOGE("model_info: no entry matched (sn=%s ui_sn=%s)",
                 sn.c_str(), ui_sn.c_str());
            return ModelInfo{};
        }

        ModelInfo info;
        if (!ParseModelEntry(*hit, info)) {
            LOGE("model_info: entry '%s' invalid, fallback", matched_code.c_str());
            return ModelInfo{};
        }
        FillCache(info);
        ok = true;
        LOGI("model_info: matched '%s', model '%s', chassis %d, modules %zu",
             matched_code.c_str(), info.model.c_str(), static_cast<int>(info.chassis),
             info.modules.size());
        return info;
    } catch (const std::exception &e) {
        LOGE("model_info: load %s failed: %s", kModelConfigPath, e.what());
        return ModelInfo{};
    }
}

ModelInfo LoadModelInfoWithFallback() {
    const std::string sn = sn_utils::GetMachineSn();
    const std::string ui_sn = sn_utils::GetUiSn();
    bool ok = false;
    ModelInfo info = LoadFromConfig(sn, ui_sn, ok);
    if (ok) {
        return info;
    }
    LOGW("model_info: config miss, fallback to legacy sn_utils table (sn=%s)", sn.c_str());
    return ConvertLegacyModelInfo(sn_utils::GetModelInfo());
}

std::mutex &InfoMutex() {
    static std::mutex mutex;
    return mutex;
}

ModelInfo &Info() {
    // 首次调用一次性加载，之后由 Reload() 显式刷新
    static ModelInfo info = LoadModelInfoWithFallback();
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

uint8_t DefaultCanAddr(ModuleType type) {
    switch (type) {
        case ModuleType::kMainBoard:    return CAN_ADDR_MAINBOARD;
        case ModuleType::kLeftSteer:    return CAN_ADDR_LEFT_STEER;
        case ModuleType::kRightSteer:   return CAN_ADDR_RIGHT_STEER;
        case ModuleType::kFrontWheel:   return CAN_ADDR_FRONT_WHEEL;
        case ModuleType::kEdgeBoard:    return CAN_ADDR_EDGE_CUT;
        case ModuleType::kCutterBoard:  return CAN_ADDR_BLADE;
        case ModuleType::kUiBoard:      return CAN_ADDR_UI;
        case ModuleType::kChargeBoard:  return CAN_ADDR_CHARGER;
        case ModuleType::kLeftWheel:    return CAN_ADDR_LEFT_WHEEL;
        case ModuleType::kRightWheel:   return CAN_ADDR_RIGHT_WHEEL;
        default:                        return 0;
    }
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

bool Init(uint32_t timeout_ms) {
    if (timeout_ms > 0 && !sn_utils::HasValidSn()) {
        const auto deadline = std::chrono::steady_clock::now() +
                              std::chrono::milliseconds(timeout_ms);
        while (std::chrono::steady_clock::now() < deadline) {
            if (sn_utils::Reload()) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    } else {
        sn_utils::Reload();
    }
    return Reload();
}

bool Reload() {
    ModelInfo info = LoadModelInfoWithFallback();
    {
        std::lock_guard<std::mutex> lock(InfoMutex());
        Info() = std::move(info);
    }
    LOGI("model_info: reloaded, model '%s', fallback=%d", GetModelInfo().model.c_str(),
         GetModelInfo().is_fallback);
    return !GetModelInfo().is_fallback;
}

const ModelInfo &GetModelInfo() {
    return Info();
}

bool IsFallback() {
    return GetModelInfo().is_fallback;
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

ChassisType Chassis() {
    return GetModelInfo().chassis;
}

const ChassisParams &GetChassisParams() {
    return GetModelInfo().chassis_params;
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

DriveWheelHost GetDriveWheelHost() {
    // 模块清单是唯一判据；兜底路径的轮组占位见 ConvertLegacyModelInfo
    return (HasModule(ModuleType::kLeftWheel) || HasModule(ModuleType::kRightWheel))
               ? DriveWheelHost::kDriveBoards
               : DriveWheelHost::kMainBoard;
}

bool HasSteerBoards() {
    // 只看舵轮板；前驱板是驱动板不是舵轮板，其存在性用 HasModule(kFrontWheel) 查询
    return HasModule(ModuleType::kLeftSteer) || HasModule(ModuleType::kRightSteer);
}

std::string SerialPort(ModuleType type, const std::string &fallback) {
    const auto *cfg = GetModuleConfig(type);
    if (cfg != nullptr && cfg->comm_type == CommType::kSerial && !cfg->port.empty()) {
        return cfg->port;
    }
    return fallback;
}

uint32_t SerialBaud(ModuleType type, uint32_t fallback) {
    const auto *cfg = GetModuleConfig(type);
    if (cfg != nullptr && cfg->comm_type == CommType::kSerial && cfg->baudrate != 0) {
        return cfg->baudrate;
    }
    return fallback;
}

std::string CanChannel(ModuleType type, const std::string &fallback) {
    const auto *cfg = GetModuleConfig(type);
    if (cfg != nullptr && cfg->comm_type == CommType::kCan && !cfg->can_channel.empty()) {
        return cfg->can_channel;
    }
    return fallback;
}

uint8_t CanAddr(ModuleType type, uint8_t fallback) {
    const auto *cfg = GetModuleConfig(type);
    if (cfg != nullptr && cfg->comm_type == CommType::kCan) {
        return cfg->can_addr != 0 ? cfg->can_addr : DefaultCanAddr(type);
    }
    return fallback;
}

const BoardUpgradeInfo *GetBoardUpgradeInfo(uint8_t logical_id) {
    // 每次按当前机型配置生成（CAN 地址可由 model_config.json 的 can_addr 覆盖），
    // 返回线程静态存储，调用方只读。
    static thread_local BoardUpgradeInfo info;

    // 逻辑板映射由底盘能力（SN 画像的轮组模块）决定，板号与物理板一一对应：
    //   差速底盘   0x19/0x1A → 左/右驱动板
    //   阿克曼底盘 0x18/0x16/0x15 → 前驱/左舵/右舵
    // 不在本机的板号返回 nullptr，调用方按“板不存在”跳过。
    if (GetDriveWheelHost() == DriveWheelHost::kDriveBoards) {
        switch (logical_id) {
            case ADDR_ID_LEFT_WHEEL:
                info = {ADDR_ID_LEFT_WHEEL,
                        CanAddr(ModuleType::kLeftWheel, CAN_ADDR_LEFT_WHEEL),
                        MCU_BINS_DRIVE_BOARD_SUBDIR, "drive_board",
                        MOD_ID_BOARD_FRONT_WHEEL_VERINFO_FB};
                return &info;
            case ADDR_ID_RIGHT_WHEEL:
                info = {ADDR_ID_RIGHT_WHEEL,
                        CanAddr(ModuleType::kRightWheel, CAN_ADDR_RIGHT_WHEEL),
                        MCU_BINS_DRIVE_BOARD_SUBDIR, "drive_board",
                        MOD_ID_BOARD_RIGHT_STEER_VERINFO_FB};
                return &info;
            default:
                return nullptr;
        }
    }
    switch (logical_id) {
        case ADDR_ID_FRONT_WHEEL:
            info = {ADDR_ID_FRONT_WHEEL,
                    CanAddr(ModuleType::kFrontWheel, CAN_ADDR_FRONT_WHEEL),
                    MCU_BINS_DRIVE_BOARD_SUBDIR, "drive_board",
                    MOD_ID_BOARD_FRONT_WHEEL_VERINFO_FB};
            return &info;
        case ADDR_ID_LEFT_STEER:
            info = {ADDR_ID_LEFT_STEER,
                    CanAddr(ModuleType::kLeftSteer, CAN_ADDR_LEFT_STEER),
                    MCU_BINS_STEER_BOARD_SUBDIR, "steer_board",
                    MOD_ID_BOARD_LEFT_STEER_VERINFO_FB};
            return &info;
        case ADDR_ID_RIGHT_STEER:
            info = {ADDR_ID_RIGHT_STEER,
                    CanAddr(ModuleType::kRightSteer, CAN_ADDR_RIGHT_STEER),
                    MCU_BINS_STEER_BOARD_SUBDIR, "steer_board",
                    MOD_ID_BOARD_RIGHT_STEER_VERINFO_FB};
            return &info;
        default:
            return nullptr;
    }
}

uint8_t LeftWheelBoardId() {
    return GetDriveWheelHost() == DriveWheelHost::kDriveBoards ? ADDR_ID_LEFT_WHEEL
                                                               : ADDR_ID_LEFT_STEER;
}

uint8_t RightWheelBoardId() {
    return GetDriveWheelHost() == DriveWheelHost::kDriveBoards ? ADDR_ID_RIGHT_WHEEL
                                                               : ADDR_ID_RIGHT_STEER;
}

} // namespace model_info
