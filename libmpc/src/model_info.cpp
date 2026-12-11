#include "model_info.h"

#include <chrono>
#include <fstream>
#include <mutex>
#include <thread>
#include <unordered_map>

#include "data_protocol.h"
#include "default_config.h"
#include "ld_log.h"
#include "uart_comm_protocol/robot_comm_can_protocol.h"

namespace model_info {

namespace {

const char *const kModelConfigPath = MODEL_CONFIG_PATH;
constexpr int kSupportedVersionMajor = 1;


const char *const kMachineInfoPath = MACHINE_INFO_FILE;
const char *const kRtkMobileUpgradeBatch = "2437";  // B1.3 机器 rtk 直连

struct SnInfo {
    std::string sn;
    std::string ui_sn;
    bool has_valid_sn{false};
    bool rtk_mobile_upgrade_supported{true};
};

static SnInfo sn_info;

bool IsValidSn(const std::string &sn) {
    return sn.size() == 16;
}

// 读 machine_info.json（纯解析，不缓存；缓存见 sn_info）
SnInfo ParseSnInfo() {
    SnInfo sn_info;
    std::ifstream file(kMachineInfoPath);
    if (!file.is_open()) {
        LOGE("model_info: failed to read %s", kMachineInfoPath);
        return sn_info;
    }
    nlohmann::json root;
    try {
        file >> root;
    } catch (const std::exception &e) {
        LOGE("model_info: parse %s failed: %s", kMachineInfoPath, e.what());
        return sn_info;
    }
    if (root.contains("sn") && root["sn"].is_string()) {
        sn_info.sn = root["sn"].get<std::string>();
    }
    if (root.contains("ui_sn") && root["ui_sn"].is_string()) {
        sn_info.ui_sn = root["ui_sn"].get<std::string>();
    }
    LOGD("model_info: machine sn: %s, ui sn: %s", sn_info.sn.c_str(), sn_info.ui_sn.c_str());

    const bool sn_valid = IsValidSn(sn_info.sn);
    const bool ui_sn_valid = IsValidSn(sn_info.ui_sn);
    sn_info.has_valid_sn = sn_valid || ui_sn_valid;
    if (sn_valid) {
        sn_info.rtk_mobile_upgrade_supported = (sn_info.sn.substr(0, 4) >= kRtkMobileUpgradeBatch);
    } else if (ui_sn_valid) {
        sn_info.rtk_mobile_upgrade_supported = (sn_info.ui_sn.substr(4, 1) != "5");
    }
    return sn_info;
}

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

// 机型码提取（协议，代码维护，产线已统一两位码）：机型码 = sn[6:8]（第 7~8 位，如 "GD"/"A0"）。
// model_config.json 的 sn_codes 只覆盖整机 SN，ui_sn（算法板）不参与机型匹配。
std::string SnModelCode(const std::string &sn) {
    return sn.size() == 16 ? sn.substr(6, 2) : std::string();
}

// 机型条目 → ModelInfo：保留字段之外的 key 展开为 modules（无顺序语义，按 type 查询）
bool ParseModelEntry(const nlohmann::json &entry, ModelInfo &info) {
    bool chassis_explicit = false;

    if (entry.contains("model") && entry["model"].is_string()) {
        info.model = entry["model"].get<std::string>();
    }

    if (entry.contains("series") && entry["series"].is_string()) {
        info.series = SeriesFromString(entry["series"].get<std::string>());
        if (info.series == Series::kUnknown) {
            LOGW("model_info: model '%s' bad series '%s'", info.model.c_str(),
            entry["series"].get<std::string>().c_str());
        }
    } else {
        LOGW("model_info: model '%s' missing series", info.model.c_str());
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
            key == "chassis" || key == "chassis_params" || key == "_todo") {
            continue;  // 保留字段
        }
        if (key == "protocol" || key == "sn_source" || key == "sn_code_pos" ||
            key == "sn_code_len") {
            // 旧配置兼容：机型码约定已固化（2 位=整机 sn[6:8]），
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

        // 外设板碰撞方向是硬件能力参数：由机型配置声明哪些方向有传感器
        // （bit0 左 / bit1 正前 / bit2 右），运行期统一按掩码过滤，
        // 业务模块不再按机型名分支。
        if (rule->type == ModuleType::kPeripheralBoard) {
            const auto mask_it = cfg.params.find("collision_dir_mask");
            if (mask_it == cfg.params.end() || !mask_it->is_number_integer()) {
                LOGE("model_info: model '%s' peripheral_board missing/invalid collision_dir_mask, "
                     "assume 0xFF (all directions)",
                     info.model.c_str());
            } else {
                LOGI("model_info: model '%s' peripheral collision dir mask: 0x%02X",
                     info.model.c_str(), static_cast<uint8_t>(mask_it->get<int>()));
            }
        }

        if (it.value().contains("can_addr")) {
            if (!ParseCanAddr(it.value()["can_addr"], cfg.can_addr)) {
                LOGW("model_info: '%s' bad can_addr, use default", key.c_str());
                cfg.can_addr = 0;
            }
        }

         // 雷达同步板：配置写在 lidar 条目里，加载后提升为机型属性，不留在板卡参数中
        if (it.value().contains("sync_board")) {
            if (rule->type == ModuleType::kLidar) {
                const std::string sync_board = it.value().value("sync_board", "");
                info.lidar_sync_board = ModuleTypeFromString(sync_board);
                if (info.lidar_sync_board == ModuleType::kUnknown) {
                    LOGW("model_info: '%s' bad lidar sync_board '%s'", key.c_str(),
                         sync_board.c_str());
                }
                cfg.params.erase("sync_board");
            } else {
                LOGW("model_info: '%s' has sync_board, only lidar supports it", key.c_str());
            }
        }

        // 主雷达型号：同为 lidar 条目提升字段。"auto"/未填 = 运行时探测；
        // 指定型号（ld/rs/vanjee/la）= 跳过探测直接创建。LD 无探测路径，只能指定。
        if (rule->type == ModuleType::kLidar && it.value().contains("type")) {
            std::string type;
            if (it.value()["type"].is_string()) {
                type = it.value()["type"].get<std::string>();
            }
            if (type == "auto" || type.empty()) {
                info.lidar_type = "auto";
            } else if (type == "ld" || type == "rs" || type == "vanjee" || type == "la") {
                info.lidar_type = type;
            } else {
                LOGE("model_info: model '%s' bad lidar type '%s', fallback to auto",
                     info.model.c_str(), type.c_str());
                info.lidar_type = "auto";
            }
            cfg.params.erase("type");
        }

        // RTK 数据上行板：写通道仍走 rtk 自己的串口，读通道由该板转发
        if (it.value().contains("data_board")) {
            if (rule->type == ModuleType::kRtk) {
                const std::string data_board = it.value().value("data_board", "");
                info.rtk_data_board = ModuleTypeFromString(data_board);
                if (info.rtk_data_board == ModuleType::kUnknown) {
                    LOGW("model_info: '%s' bad rtk data_board '%s'", key.c_str(),
                         data_board.c_str());
                }
                cfg.params.erase("data_board");
            } else {
                LOGW("model_info: '%s' has data_board, only rtk supports it", key.c_str());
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
                // 可选第二串口（如 MGA 雷达），port2 与 baudrate_2 必须成对配置
                cfg.port2 = it.value().value("port2", "");
                cfg.baudrate_2 = it.value().value("baudrate_2", 0u);
                if ((!cfg.port2.empty()) != (cfg.baudrate_2 != 0)) {
                    LOGW("model_info: serial '%s' port2/baudrate_2 must be set together, second port ignored",
                         key.c_str());
                    cfg.port2.clear();
                    cfg.baudrate_2 = 0;
                }
            } else if (comm == "can") {
                cfg.comm_type = CommType::kCan;
                cfg.can_channel = it.value().value("can_channel", "");
                if (cfg.can_channel.empty()) {
                    LOGE("model_info: can '%s' missing can_channel, ignored", key.c_str());
                    continue;
                }
            } else if (comm == "forward") {
                // 经其他板转发：不单独占用设备，复用转发板的串口/CAN 链路
                cfg.comm_type = CommType::kForward;
                const std::string forward_board = it.value().value("forward_board", "");
                cfg.forward_board = ModuleTypeFromString(forward_board);
                if (cfg.forward_board == ModuleType::kUnknown) {
                    LOGE("model_info: forward '%s' missing/invalid forward_board '%s', ignored",
                         key.c_str(), forward_board.c_str());
                    continue;
                }
                if (cfg.forward_board == rule->type) {
                    LOGE("model_info: forward '%s' cannot be forwarded by itself, ignored",
                         key.c_str());
                    continue;
                }
            } else if (comm == "spi") {
                // 直挂 SPI（如 MGV LoRa 的 SX126x），port 为 spidev 设备路径
                cfg.comm_type = CommType::kSpi;
                cfg.port = it.value().value("port", "");
                if (cfg.port.empty()) {
                    LOGE("model_info: spi '%s' missing port, ignored", key.c_str());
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

// 读 model_config.json，按整机 SN 的机型码命中条目；任何异常返回 ok=false 和空 ModelInfo
ModelInfo LoadFromConfig(const std::string &sn, bool &ok) {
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

        // 反向索引：机型码 → 条目。码长即约定：2 位 = 整机 sn[6:8]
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
                if (key.size() != 2) {
                    LOGE("model_info: entry '%s' bad sn code '%s' (need 2 chars), ignored",
                         it.key().c_str(), key.c_str());
                    continue;
                }
                const auto res = index.emplace(key, &entry);
                if (!res.second) {
                    LOGE("model_info: duplicate sn code '%s', keep first", key.c_str());
                }
            }
        }

         // 匹配约定：机型码 = 整机 sn[6:8]（2 位码）；ui_sn（算法板）不参与机型匹配
        const std::string matched_code = SnModelCode(sn);
        if (matched_code.empty()) {
            LOGE("model_info: invalid sn (len=%zu), no model matched", sn.size());
            return ModelInfo{};
        }
        const auto hit = index.find(matched_code);
        if (hit == index.end()) {
            LOGE("model_info: no entry matched (sn=%s code=%s)", sn.c_str(),
                 matched_code.c_str());
            return ModelInfo{};
        }

        ModelInfo info;
        if (!ParseModelEntry(*hit->second, info)) {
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
    sn_info = ParseSnInfo();
    bool ok = false;
    ModelInfo info = LoadFromConfig(sn_info.sn, ok);
    if (!ok) {
        info.is_fallback = true;
    }
    return info;
}

std::mutex &InfoMutex() {
    static std::mutex mutex;
    return mutex;
}

ModelInfo &Info() {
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

Series SeriesFromString(const std::string &s) {
    if (s == "MGV") return Series::kMgv;
    if (s == "MGS") return Series::kMgs;
    if (s == "MGA") return Series::kMga;
    return Series::kUnknown;
}

const char *ToString(Series s) {
    switch (s) {
        case Series::kMgv: return "MGV";
        case Series::kMgs: return "MGS";
        case Series::kMga: return "MGA";
        default: return "unknown";
    }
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
    return sn_info.sn;
}

std::string GetUiSn() {
    return sn_info.ui_sn;
}

bool HasValidSn() {
    return sn_info.has_valid_sn;
}

bool IsRtkMobileModuleUpgradeSupported() {
    return sn_info.rtk_mobile_upgrade_supported;
}

bool Init(uint32_t timeout_ms) {
    if (timeout_ms > 0 && !sn_info.has_valid_sn) {
        const auto deadline = std::chrono::steady_clock::now() +
                              std::chrono::milliseconds(timeout_ms);
        while (std::chrono::steady_clock::now() < deadline) {
            sn_info = ParseSnInfo();
            if (sn_info.has_valid_sn) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
    return sn_info.has_valid_sn;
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

const std::string &LidarType() {
    return GetModelInfo().lidar_type;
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

uint8_t PeripheralCollisionDirMask() {
    const ModuleConfig *cfg = GetModuleConfig(ModuleType::kPeripheralBoard);
    if (cfg == nullptr) {
        return 0xFF;
    }
    const auto it = cfg->params.find("collision_dir_mask");
    if (it == cfg->params.end() || !it->is_number_integer()) {
        return 0xFF;
    }
    return static_cast<uint8_t>(it->get<int>());
}

DriveWheelHost GetDriveWheelHost() {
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
                        MOD_ID_BOARD_LEFT_WHEEL_VERINFO_FB};   // 原复用 0x74
                return &info;
            case ADDR_ID_RIGHT_WHEEL:
                info = {ADDR_ID_RIGHT_WHEEL,
                        CanAddr(ModuleType::kRightWheel, CAN_ADDR_RIGHT_WHEEL),
                        MCU_BINS_DRIVE_BOARD_SUBDIR, "drive_board",
                        MOD_ID_BOARD_RIGHT_WHEEL_VERINFO_FB};  // 原复用 0x7E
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
