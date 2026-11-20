#include "config_manager.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <ctime>

#ifndef _WIN32
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

#include "default_config.h"
#include "event_bus.h"
#include "file_utils.h"
#include "shm_cfg.h"

namespace {
// ShmCfg 值区容量：SetString 强制 '\0' 的位置（布局定义见 shm_cfg.cpp）。
constexpr std::size_t kShmValueMaxLen = 127;

// 超过 shm 容量（>127 字符）的字符串/数组写入 shm 的占位标记：
// 读侧看到该标记时回落到 user_config.json（内存副本/文件）。
constexpr const char* kUserConfigOnlyMarker = "__USER_CONFIG_ONLY__";

constexpr int kRxBufLen = 512;

#ifndef _WIN32
// 掉电安全：数据 fsync 先于 rename。拔电池时只会留旧文件或完整新文件，
// 不会出现空/截断文件（后者会让下次启动把 user_config.json 判损坏并全量重建）。
bool FsyncFile(const std::string& path) {
    const int fd = ::open(path.c_str(), O_WRONLY);
    if (fd < 0) {
        LOGE("ConfigManager: open %s for fsync failed: %s", path.c_str(), strerror(errno));
        return false;
    }
    const bool ok = ::fsync(fd) == 0;
    if (!ok) {
        LOGE("ConfigManager: fsync %s failed: %s", path.c_str(), strerror(errno));
    }
    ::close(fd);
    return ok;
}

// rename 的目录项落盘（best-effort：失败仅日志，数据文件本身已安全）。
void SyncParentDir(const std::string& file_path) {
    const std::string dir = FileUtils::SplitNameFromFullPath(file_path);
    const int dfd = ::open(dir.c_str(), O_RDONLY);
    if (dfd < 0) return;
    if (::fsync(dfd) != 0) {
        LOGW("ConfigManager: fsync dir %s failed: %s", dir.c_str(), strerror(errno));
    }
    ::close(dfd);
}
#endif  // _WIN32

using nlohmann::json;

std::string jsonTypeName(const json& v) {
    switch (v.type()) {
        case json::value_t::number_integer:
        case json::value_t::number_unsigned: return "integer";
        case json::value_t::number_float:    return "number";
        case json::value_t::boolean:         return "boolean";
        case json::value_t::string:          return "string";
        case json::value_t::array:           return "array";
        case json::value_t::object:          return "object";
        default:                             return "null";
    }
}

bool metaTypeMatches(const std::string& meta, const json& v) {
    if (meta == "integer" || meta == "int") return v.is_number_integer();
    if (meta == "number" || meta == "float" || meta == "double") return v.is_number();
    if (meta == "boolean" || meta == "bool") return v.is_boolean();
    if (meta == "string") return v.is_string();
    if (meta == "array") return v.is_array();
    return true;  // 未知的元数据类型不校验
}

// 字段级校验：类型 / 范围 / 枚举。失败抛 TypeError / RangeError / EnumError。
void validateFieldValue(const std::string& key, const json& field, const json& value) {
    auto tit = field.find("type");
    if (tit != field.end() && tit->is_string()) {
        const std::string expect = tit->get<std::string>();
        if (!metaTypeMatches(expect, value)) {
            throw TypeError("type mismatch at '" + key + "': expected " + expect +
                            ", got " + jsonTypeName(value));
        }
    }

    if (value.is_number()) {
        const double d = value.get<double>();
        auto mn = field.find("minimum");
        if (mn != field.end() && mn->is_number() && d < mn->get<double>()) {
            throw RangeError("value " + std::to_string(d) + " below minimum " +
                             std::to_string(mn->get<double>()) + " at '" + key + "'");
        }
        auto mx = field.find("maximum");
        if (mx != field.end() && mx->is_number() && d > mx->get<double>()) {
            throw RangeError("value " + std::to_string(d) + " above maximum " +
                             std::to_string(mx->get<double>()) + " at '" + key + "'");
        }
    }

    auto en = field.find("enum");
    if (en != field.end() && en->is_array() && !en->empty()) {
        for (const auto& allowed : *en) {
            if (allowed == value) return;
        }
        throw EnumError("value not in enum at '" + key + "': " + value.dump());
    }
}

// is_ota_update 字段含义：true = 工程参数（值随 OTA 刷新，global.json 是唯一权威源）；
//                         false = 用户字段（用户参数/机器记录，如累计割草时间，进 user_config.json）。
// 本函数返回：字段是否为用户字段（显式 is_ota_update == false 才算，未标注按工程参数处理）。
bool isUserField(const json& field) {
    if (!field.is_object()) return false;
    auto it = field.find("is_ota_update");
    return it != field.end() && it->is_boolean() && !it->get<bool>();
}

// OTA 管理键判定：显式 is_ota_update:true 才返回 true，未标注返回 false——
// 防止新旧格式混布（固件与配置不同步升级）时误删用户值。
// 标错翻转的救援路径必然显式写 true，不受此保守规则影响
bool isOtaManagedField(const json& field) {
    auto it = field.find("is_ota_update");
    return it != field.end() && it->is_boolean() && it->get<bool>();
}
}  // namespace

// ========== 生命周期 ==========

ConfigManager::ConfigManager() = default;

ConfigManager::~ConfigManager() {
    Shutdown();
}

ConfigManager::ConfigManager(ConfigManager&& other) noexcept {
    MoveFrom(std::move(other));
}

ConfigManager& ConfigManager::operator=(ConfigManager&& other) noexcept {
    if (this != &other) {
        Shutdown();
        MoveFrom(std::move(other));
    }
    return *this;
}

bool ConfigManager::Init(const InitArgs& args) {
    if (ready_.load(std::memory_order_acquire)) {
        last_error_ = "already initialized";
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }

    global_config_path_ = args.global_config_path.empty() ? CONFIG_MANAGER_GLOBAL_PATH
                                                          : args.global_config_path;
    user_config_path_ = args.user_config_path.empty() ? CONFIG_MANAGER_USER_PATH
                                                      : args.user_config_path;
    flush_interval_ms_ = args.flush_interval_ms;
    last_error_.clear();

    if (!LoadGlobalConfig(global_config_path_)) return false;

    const bool user_ok = LoadOrCreateUserConfig(user_config_path_);
    if (!user_ok) {
        LOGW("ConfigManager: user config unavailable, user keys fall back to defaults");
        user_root_ = json::object();
    }
    // 用户键路由集：user_root_ 顶层对象键（键集合运行期静态，构建后只读无锁）
    user_keys_.clear();
    for (auto it = user_root_.begin(); it != user_root_.end(); ++it) {
        if (it.key() != "_meta" && it.value().is_object()) user_keys_.insert(it.key());
    }
    global_ready_.store(true, std::memory_order_release);

    if (!user_ok) return false;

    bool shm_created = false;
    if (!AttachShm()) {
        try {
            if (!ShmCfg::CreateSkeleton(user_root_)) return false;
        } catch (const std::exception& e) {
            last_error_ = std::string("create shm exception: ") + e.what();
            LOGE("ConfigManager::Init %s", last_error_.c_str());
            return false;
        }
        shm_created = true;
        if (!AttachShm()) return false;
    }

    // 只有本进程新建 skeleton 时才用内存值回填，避免后启动的读者进程
    // 用本地 user_config.json 覆盖其他进程刚写入的较新值。
    if (shm_created) {
        FillShmFromMemory();
        // 回填会置 write_flag，吞掉避免首轮 flush 空写盘（合并为全键扫描，
        // 即使吞掉期间有远端写入，之后任一轮 flush 都会带上）
        if (shm_cfg_ != nullptr) shm_cfg_->TestAndClearWriteFlag();
    }

    if (!StartEventBus()) return false;

    ready_.store(true, std::memory_order_release);

    // Init 前注册的订阅也要能收远端变更；纯读者 + 无订阅则不起任何线程
    if (!subscriptions_.empty()) {
        std::unique_lock<std::shared_mutex> lock(sub_mtx_);
        EnsureRxThread();
    }

    if (flush_interval_ms_ > 0) StartFlushTimer();

    LOGI("ConfigManager ready: global=%s user=%s shm=%s owner_flush=%d",
         global_config_path_.c_str(), user_config_path_.c_str(), SHM_CFG_FILE,
         flush_interval_ms_ > 0 ? 1 : 0);
    return true;
}

bool ConfigManager::Ready() const noexcept {
    return ready_.load(std::memory_order_acquire);
}

const std::string& ConfigManager::LastError() const noexcept {
    return last_error_;
}

// --- Init 内部步骤（仅 Init 单线程阶段调用，不加锁） ---

bool ConfigManager::LoadGlobalConfig(const std::string& path) {
    if (!FileUtils::FileExist(path)) {
        last_error_ = "global config not found: " + path;
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    std::string content;
    if (!FileUtils::ReadFileToStr(path.c_str(), content)) {
        last_error_ = "read global config failed: " + path;
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    try {
        global_root_ = json::parse(content);
    } catch (const json::parse_error& e) {
        last_error_ = std::string("global config parse error: ") + e.what();
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    if (!global_root_.is_object()) {
        last_error_ = "global config is not a JSON object: " + path;
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    return true;
}

bool ConfigManager::LoadOrCreateUserConfig(const std::string& path) {
    if (!FileUtils::FileExist(path)) {
        // 旧 MGS 机器 OTA 到 MGA 配置体系：首次启动优先把旧平铺配置里的
        // 用户值迁移过来，避免直接按 global 默认值重建、丢掉用户设置。
        if (ImportLegacyFlatConfig()) {
            LOGI("ConfigManager: imported legacy config -> %s", path.c_str());
            return SyncUserConfigWithGlobal();
        }
        LOGW("ConfigManager: user config missing, creating from global: %s", path.c_str());
        return CreateUserConfigFromGlobal();
    }
    return LoadUserConfigWithSync();
}

bool ConfigManager::ImportLegacyFlatConfig() {
    const std::string legacy_path = JSON_CONFIG_NVS_FILE;
    if (!FileUtils::FileExist(legacy_path)) {
        return false;
    }

    std::string content;
    if (!FileUtils::ReadFileToStr(legacy_path.c_str(), content)) {
        LOGE("ConfigManager: read legacy config %s failed", legacy_path.c_str());
        return false;
    }
    json legacy_root;
    try {
        legacy_root = json::parse(content);
    } catch (const std::exception& e) {
        LOGE("ConfigManager: parse legacy config %s failed: %s", legacy_path.c_str(), e.what());
        return false;
    }
    if (!legacy_root.is_object()) {
        LOGE("ConfigManager: legacy config %s is not an object", legacy_path.c_str());
        return false;
    }

    json imported = json::object();
    int migrated = 0;
    int defaulted = 0;
    int rejected = 0;

    // 旧固件没有 enable_adaptive_head 时，用 mow_head 推导（与旧 update_config.cpp 一致）
    const bool legacy_has_adaptive = legacy_root.contains("enable_adaptive_head");

    for (auto it = global_root_.begin(); it != global_root_.end(); ++it) {
        const std::string& key = it.key();
        const json& field = it.value();
        if (key == "_meta" || !field.is_object() || !isUserField(field)) {
            continue;  // 工程参数（is_ota_update=true）由 OTA 管理，不进用户配置
        }

        json out_field = field;  // 保留 type/minimum/maximum/enum/desc 等元数据
        bool use_legacy = legacy_root.contains(key);
        json legacy_value = use_legacy ? legacy_root[key] : json();

        if (key == "enable_adaptive_head" && !legacy_has_adaptive && legacy_root.contains("mow_head")) {
            const json& mow_head = legacy_root["mow_head"];
            if (mow_head.is_number_integer()) {
                legacy_value = (mow_head.get<int64_t>() == 180) ? 1 : 0;
                use_legacy = true;
                LOGI("ConfigManager: derive enable_adaptive_head=%lld from legacy mow_head=%lld",
                     static_cast<long long>(legacy_value.get<int64_t>()),
                     static_cast<long long>(mow_head.get<int64_t>()));
            }
        }

        if (use_legacy) {
            bool value_ok = true;
            try {
                validateFieldValue(key, field, legacy_value);
                if (legacy_value.is_number_integer()) {
                    const int64_t v = legacy_value.get<int64_t>();
                    if (v < INT32_MIN || v > INT32_MAX) {
                        value_ok = false;
                        LOGW("ConfigManager: legacy '%s'=%lld out of int32 range, keep default",
                             key.c_str(), static_cast<long long>(v));
                    }
                }
            } catch (const ConfigError& e) {
                value_ok = false;
                LOGW("ConfigManager: legacy '%s' value %s rejected (%s), keep default",
                     key.c_str(), legacy_value.dump().c_str(), e.what());
            }
            if (value_ok) {
                out_field["value"] = legacy_value;
                migrated++;
            } else {
                rejected++;
            }
        } else {
            defaulted++;
        }
        imported[key] = std::move(out_field);
    }

    imported["_meta"]["created_at"] = CurrentTimestampIso8601();
    imported["_meta"]["migrated_at"] = CurrentTimestampIso8601();
    imported["_meta"]["migrated_from"] = legacy_path;
    if (legacy_root.contains("cfg_version") && legacy_root["cfg_version"].is_string()) {
        imported["_meta"]["legacy_cfg_version"] = legacy_root["cfg_version"];
    }

    user_root_ = std::move(imported);
    if (!WriteUserConfigToFile(user_root_)) {
        last_error_ = "migrate legacy config failed: " + user_config_path_;
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        user_root_ = json::object();
        return false;
    }

    // 归档旧文件：避免恢复出厂（删除 user_config.json）后再次导入旧值
    const std::string archive_path = legacy_path + ".legacy";
    FileUtils::RemoveFile(archive_path.c_str());
    if (!FileUtils::RenameFile(legacy_path.c_str(), archive_path.c_str())) {
        LOGW("ConfigManager: archive legacy config %s failed, file kept", legacy_path.c_str());
    }

    LOGI("ConfigManager: legacy config migrated: %d user values, %d defaults kept, %d rejected "
         "(legacy=%s, user=%s)",
         migrated, defaulted, rejected, archive_path.c_str(), user_config_path_.c_str());
    return true;
}

// 场景 A：user_config.json 不存在（首次开机 / 恢复出厂）。
bool ConfigManager::CreateUserConfigFromGlobal() {
    user_root_ = json::object();
    for (auto it = global_root_.begin(); it != global_root_.end(); ++it) {
        if (it.key() == "_meta" || !it.value().is_object()) continue;
        if (isUserField(it.value())) user_root_[it.key()] = it.value();
    }
    user_root_["_meta"]["created_at"] = CurrentTimestampIso8601();
    if (!WriteUserConfigToFile(user_root_)) {
        last_error_ = "create user config failed: " + user_config_path_;
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    LOGI("ConfigManager: created user config %s (%zu user fields)",
         user_config_path_.c_str(), user_root_.size() - 1);
    return true;
}

bool ConfigManager::LoadUserConfigWithSync() {
    std::string content;
    if (!FileUtils::ReadFileToStr(user_config_path_.c_str(), content)) {
        last_error_ = "read user config failed: " + user_config_path_;
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    try {
        json parsed = json::parse(content);
        if (!parsed.is_object()) throw std::runtime_error("not an object");
        user_root_ = std::move(parsed);
    } catch (const std::exception& e) {
        LOGW("ConfigManager: user config corrupt (%s), backup and rebuild from global", e.what());
        // 备份损坏文件便于现场取证（只保留最近一份）；重建全部按 global 默认值
        const std::string corrupt = user_config_path_ + ".corrupt";
        FileUtils::RemoveFile(corrupt.c_str());
        FileUtils::RenameFile(user_config_path_.c_str(), corrupt.c_str());
        user_root_ = json::object();
    }
    return SyncUserConfigWithGlobal();
}

// 场景 B：每次 Init 同步。补齐新增字段、刷新元数据、保留用户值与孤儿字段。
bool ConfigManager::SyncUserConfigWithGlobal() {
    bool changed = false;

    for (auto git = global_root_.begin(); git != global_root_.end(); ++git) {
        const std::string& key = git.key();
        const json& gfield = git.value();
        if (key == "_meta" || !gfield.is_object()) continue;

        auto uit = user_root_.find(key);
        if (uit == user_root_.end()) {
            if (isUserField(gfield)) {
                user_root_[key] = gfield;  // OTA 新增字段，按默认值生效
                changed = true;
                LOGI("ConfigManager: sync add new field '%s'", key.c_str());
            }
            continue;
        }

        // 残留是标错期间的旧值，清除后由 global.json 权威值接管——翻转即救援
        if (isOtaManagedField(gfield)) {
            user_root_.erase(uit);
            changed = true;
            LOGI("ConfigManager: sync purge user_config residue '%s' (is_ota_update=true)",
                 key.c_str());
            continue;
        }
        if (!uit->is_object()) {
            *uit = gfield;
            changed = true;
            continue;
        }

        // 保留用户值，元数据（类型/范围/枚举等）以新版 global 为准
        json fresh = gfield;
        auto vit = uit->find("value");
        if (vit != uit->end()) {
            try {
                validateFieldValue(key, gfield, *vit);
                fresh["value"] = *vit;
            } catch (const ConfigError& e) {
                LOGW("ConfigManager: sync reset '%s' to default (%s)", key.c_str(), e.what());
                changed = true;  // 用户值不再合法，回落到 global 默认值
            }
        } else {
            changed = true;
        }
        if (uit->dump() != fresh.dump()) changed = true;
        *uit = std::move(fresh);
    }

    if (!user_root_.contains("_meta") || !user_root_["_meta"].is_object() ||
        !user_root_["_meta"].contains("created_at")) {
        user_root_["_meta"]["created_at"] = CurrentTimestampIso8601();
        changed = true;
    }

    if (changed) {
        if (!WriteUserConfigToFile(user_root_)) {
            last_error_ = "sync write user config failed: " + user_config_path_;
            LOGE("ConfigManager::Init %s", last_error_.c_str());
            return false;
        }
    }
    return true;
}

bool ConfigManager::AttachShm() {
    if (!FileUtils::FileExist(SHM_CFG_FILE)) {
        shm_cfg_.reset();
        return false;
    }
    try {
        shm_cfg_ = std::make_unique<ShmCfg>();
    } catch (const std::exception& e) {
        last_error_ = std::string("attach shm failed: ") + e.what();
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    return true;
}

// Init 单线程阶段调用（仅在本次 Init 新建了 shm 时）。
// user_config.json 是 shm 的唯一数据源，各字段直接取其当前 value。
void ConfigManager::FillShmFromMemory() {
    if (!shm_cfg_) return;
    for (auto it = user_root_.begin(); it != user_root_.end(); ++it) {
        if (it.key() == "_meta" || !it.value().is_object()) continue;
        auto vit = it.value().find("value");
        if (vit != it.value().end()) WriteToShm(it.key(), *vit);
    }
}

// 仅创建发送通道（无线程）。接收线程见 EnsureRxThread，由首次 Subscribe 懒启动。
// push/sub 均用 EventBus 内置默认 url：rx 线程固定订阅默认 hub，发送若可自定义
// url 会与接收不对称（本进程发的事件别人收不到），故不暴露定制入口。
bool ConfigManager::StartEventBus() {
    try {
        std::lock_guard<std::mutex> lk(send_mtx_);
        // cnt=0：纯发送实例，不建 SUB socket；push url 用内置默认
        ev_send_ = std::make_unique<EventBus>(nullptr, 0);
    } catch (const std::exception& e) {
        last_error_ = std::string("EventBus Init failed: ") + e.what();
        LOGE("ConfigManager::Init %s", last_error_.c_str());
        return false;
    }
    return true;
}

// 懒启动 EventBus 接收线程（调用方须持有 sub_mtx_）。幂等：已启动则跳过。
// 启动后运行到 Shutdown，订阅清零也不停——RxThreadFunc 的 DispatchSubscriptions
// 要拿 sub_mtx_ 共享锁，持锁 join 会死锁。
void ConfigManager::EnsureRxThread() {
    if (!ready_.load(std::memory_order_acquire)) return;  // 未初始化/已 Shutdown：留给 Init 启动
    if (rx_thread_.joinable()) return;
    try {
        stop_rx_.store(false, std::memory_order_release);
        rx_thread_ = std::thread(&ConfigManager::RxThreadFunc, this);
    } catch (const std::exception& e) {
        // 订阅仍保留：本地 Set 的分发不受影响，只是收不到远端变更
        LOGW("ConfigManager: rx thread start failed, remote notify disabled: %s", e.what());
    }
}

void ConfigManager::StartFlushTimer() {
    stop_flush_.store(false, std::memory_order_release);
    const int interval = flush_interval_ms_;
    flush_thread_ = std::thread([this, interval]() {
        const auto period = std::chrono::milliseconds(interval);
        while (!stop_flush_.load(std::memory_order_acquire)) {
            // 分片睡眠，保证 shutdown 能及时退出
            const auto deadline = std::chrono::steady_clock::now() + period;
            while (!stop_flush_.load(std::memory_order_acquire) &&
                   std::chrono::steady_clock::now() < deadline) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            if (stop_flush_.load(std::memory_order_acquire)) break;
            Flush();  // FlushImpl 内部按 write_flag 判定，无变更时近零开销
        }
    });
}

// 停线程 → flush → 释放资源。幂等，dtor / move 前调用。
void ConfigManager::Shutdown() noexcept {
    stop_rx_.store(true, std::memory_order_release);
    stop_flush_.store(true, std::memory_order_release);
    if (rx_thread_.joinable()) rx_thread_.join();
    if (flush_thread_.joinable()) flush_thread_.join();

    {
        std::lock_guard<std::mutex> lk(send_mtx_);
        ev_send_.reset();
    }
    ev_recv_.reset();  // rx 线程已 join，安全释放

    // Owner（flush_interval_ms_>0）退出前终 flush；纯读者不落盘。
    // FlushImpl 内部按 write_flag 判定，含其他进程遗留的未落盘变更。
    if (flush_interval_ms_ > 0 && !user_config_path_.empty()) {
        try {
            std::unique_lock<std::shared_mutex> lk(mutex_);
            FlushImpl();
        } catch (...) {  // noexcept 契约：析构路径吞掉一切异常
        }
    }

    ready_.store(false, std::memory_order_release);
    global_ready_.store(false, std::memory_order_release);
    user_keys_.clear();
    shm_cfg_.reset();
}

// 移动语义：rx/flush 线程捕获 this，运行中的实例不可安全移动，
// 因此源对象若 ready 则先 shutdown（flush 落盘）。目标对象移动后
// 处于未初始化状态，需要重新 Init。
void ConfigManager::MoveFrom(ConfigManager&& other) {
    if (other.ready_.load(std::memory_order_acquire)) {
        LOGW("ConfigManager: moving a running instance, source shut down");
        other.Shutdown();
    }

    global_config_path_ = std::move(other.global_config_path_);
    user_config_path_ = std::move(other.user_config_path_);
    flush_interval_ms_ = other.flush_interval_ms_;
    last_error_ = std::move(other.last_error_);

    shm_cfg_ = std::move(other.shm_cfg_);
    ev_send_ = std::move(other.ev_send_);
    // ev_recv_ / 线程在 shutdown 后不存在

    ready_.store(false, std::memory_order_release);
    global_ready_.store(false, std::memory_order_release);
    user_keys_.clear();
}

// ========== 读取辅助（供头文件模板调用） ==========

bool ConfigManager::IsUserKey(const std::string& key) const {
    return user_keys_.count(key) > 0;
}

// 工程读路径（global_root_ Init 后不可变，无锁安全）：
// 1) 顶层扁平键（叶子为含 "value" 的对象时自动解包）；2) 嵌套 dotted path 兜底
// （逐层下钻，叶子同样解包）。移植自 ParamManager::ResolveNode，
// 保持嵌套路径与元数据字段（如 "field.desc"）可读。
const nlohmann::json* ConfigManager::ResolveGlobalNode(const std::string& dottedPath) const {
    const nlohmann::json* node = nullptr;
    auto top = global_root_.find(dottedPath);
    if (top != global_root_.end()) {
        node = &*top;
    } else {
        // 嵌套兜底：按 '.' 逐层下钻
        node = &global_root_;
        std::size_t start = 0;
        bool ok = true;
        while (start <= dottedPath.size()) {
            std::size_t end = dottedPath.find('.', start);
            if (end == std::string::npos) end = dottedPath.size();
            if (end == start) { ok = false; break; }  // 空段（连续/首尾点号）
            if (!node->is_object()) { ok = false; break; }
            auto child = node->find(dottedPath.substr(start, end - start));
            if (child == node->end()) { ok = false; break; }
            node = &*child;
            start = end + 1;
        }
        if (!ok) return nullptr;
    }
    // 叶子是含 "value" 的对象时自动解包（global.json 字段格式），否则原样返回
    if (node->is_object()) {
        auto vit = node->find("value");
        if (vit != node->end()) return &*vit;
    }
    return node;
}

// Get 兜底值源（超长标记 / 键不在 shm 键表时）：user_config.json 文件优先。
// 不读 user_root_ 内存副本——它只是本进程 Init 时的快照，其它进程 flush 落盘的
// 新值永远看不见；文件是设备侧值的真身，且经 tmp+rename 原子写，读到的总是完整内容。
// 仍找不到再查 global 内存副本（工程参数只读场景；Init 后不变，无需加锁）。
bool ConfigManager::CopyFieldValue(const std::string& key, json& out) const {
    std::string content;
    if (FileUtils::ReadFileToStr(user_config_path_.c_str(), content)) {
        try {
            const json root = json::parse(content);
            const auto it = root.find(key);
            if (it != root.end() && it->is_object()) {
                auto vit = it->find("value");
                if (vit != it->end()) {
                    out = *vit;
                    return true;
                }
            }
        } catch (const std::exception&) {
            // 文件损坏/读失败：落到 global 兜底
        }
    }
    auto git = global_root_.find(key);
    if (git != global_root_.end() && git->is_object()) {
        auto vit = git->find("value");
        if (vit != git->end()) {
            out = *vit;
            return true;
        }
    }
    return false;
}

bool ConfigManager::ReadShmInt(const std::string& key, int32_t& out) const {
    if (!shm_cfg_) return false;
    if (shm_cfg_->GetKeyType(key.c_str()) != ShmCfg::KeyType::INT) return false;
    out = shm_cfg_->GetInt(key.c_str(), 0);
    return true;
}

bool ConfigManager::ReadShmBool(const std::string& key, bool& out) const {
    if (!shm_cfg_) return false;
    if (shm_cfg_->GetKeyType(key.c_str()) != ShmCfg::KeyType::BOOL) return false;
    out = shm_cfg_->GetBool(key.c_str(), false);
    return true;
}

bool ConfigManager::ReadShmDouble(const std::string& key, double& out) const {
    if (!shm_cfg_) return false;
    if (shm_cfg_->GetKeyType(key.c_str()) != ShmCfg::KeyType::FLOAT) return false;
    out = shm_cfg_->GetDouble(key.c_str(), 0.0);
    return true;
}

bool ConfigManager::ReadShmString(const std::string& key, std::string& out) const {
    if (!shm_cfg_) return false;
    // 锁内拷贝到栈缓冲（新重载内部含类型检查），避免锁外读 shm 指针被并发写撕裂
    char buf[kShmValueMaxLen + 1];  // 值区定长 128B（布局见 shm_cfg.cpp）
    if (!shm_cfg_->GetString(key.c_str(), buf, static_cast<int32_t>(sizeof(buf)))) return false;
    out = buf;
    return true;
}

// 按实际 JSON 类型取值（工具/诊断用）：与 Get 路由一致。
bool ConfigManager::GetJson(const std::string& key, json& out) const {
    if (!global_ready_.load(std::memory_order_acquire)) return false;

    // 工程键 / 嵌套路径 / 未声明键：global_root_ 内存直读
    if (!IsUserKey(key)) {
        const json* node = ResolveGlobalNode(key);
        if (node == nullptr) return false;
        out = *node;
        return true;
    }

    if (!ready_.load(std::memory_order_acquire)) return false;

    // 用户键：shm 实时值（数组以 JSON 文本存于 STRING 槽，按前缀还原）
    switch (shm_cfg_ ? shm_cfg_->GetKeyType(key.c_str()) : ShmCfg::KeyType::UNDEFINEED) {
        case ShmCfg::KeyType::INT: {
            int32_t v = 0;
            if (ReadShmInt(key, v)) {
                out = v;
                return true;
            }
            break;
        }
        case ShmCfg::KeyType::BOOL: {
            bool v = false;
            if (ReadShmBool(key, v)) {
                out = v;
                return true;
            }
            break;
        }
        case ShmCfg::KeyType::FLOAT: {
            double v = 0.0;
            if (ReadShmDouble(key, v)) {
                out = v;
                return true;
            }
            break;
        }
        case ShmCfg::KeyType::STRING: {
            std::string v;
            if (ReadShmString(key, v) && v != kUserConfigOnlyMarker) {
                if (!v.empty() && (v.front() == '[' || v.front() == '{')) {
                    try {
                        out = json::parse(v);
                        return true;
                    } catch (const json::exception&) {
                        // 非 JSON 文本的普通字符串，落到下方原样返回
                    }
                }
                out = v;
                return true;
            }
            break;
        }
        default:
            break;
    }

    // 兜底：user_config.json 文件 → global 默认值
    return CopyFieldValue(key, out);
}

// ========== 写入路径 ==========

std::string ConfigManager::Get(const std::string& key, const char* defaultValue) {
    return Get<std::string>(key, std::string(defaultValue));
}

bool ConfigManager::Set(const std::string& key, const char* value) {
    return Set<std::string>(key, std::string(value));
}

// 无 schema 校验：shm 键表即准入——未知键、类型不匹配时 WriteToShm 返回 false，Set 如实报失败。
// 不更新内存副本：shm 是运行期唯一值源，flush 时读回合并落盘。
bool ConfigManager::SetJsonValue(const std::string& key, const json& value, std::string& err) {
    // shm 值区上限 128B：超长字符串/数组只能写回落标记，Get 会读回旧值，故直接拒绝
    if (shm_cfg_ != nullptr &&
        shm_cfg_->GetKeyType(key.c_str()) == ShmCfg::KeyType::STRING) {
        const std::string s = value.is_string() ? value.get<std::string>() : value.dump();
        if (s.size() > kShmValueMaxLen) {
            err = "value too large for shm (>127 chars) at '" + key + "'";
            return false;
        }
    }

    // 只写 shm：跨进程 write_flag 由 ShmCfg::Set* 置位，Owner 进程据此触发 flush
    if (!WriteToShm(key, value)) {
        err = "key '" + key + "' not in shm key table (or type mismatch), value not written";
        return false;
    }
    return true;
}

// shm 访问由其内部自旋锁保证并发安全。返回是否真正写入：
// false = 无 shm / 键不在键表 / 类型不匹配跳过（SetJsonValue 据此拒写报错）。
bool ConfigManager::WriteToShm(const std::string& key, const json& value) {
    if (!shm_cfg_) return false;
    bool written = false;
    const ShmCfg::KeyType kt = shm_cfg_->GetKeyType(key.c_str());
    switch (kt) {
        case ShmCfg::KeyType::INT:
            if (value.is_number_integer()) {
                shm_cfg_->SetInt(key.c_str(), value.get<int32_t>());
                written = true;
            } else {
                LOGW("ConfigManager: shm type INT but json %s at '%s', skip",
                     jsonTypeName(value).c_str(), key.c_str());
            }
            break;
        case ShmCfg::KeyType::BOOL:
            if (value.is_boolean()) {
                shm_cfg_->SetBool(key.c_str(), value.get<bool>());
                written = true;
            } else {
                LOGW("ConfigManager: shm type BOOL but json %s at '%s', skip",
                     jsonTypeName(value).c_str(), key.c_str());
            }
            break;
        case ShmCfg::KeyType::FLOAT:
            if (value.is_number()) {
                shm_cfg_->SetDouble(key.c_str(), value.get<double>());
                written = true;
            } else {
                LOGW("ConfigManager: shm type FLOAT but json %s at '%s', skip",
                     jsonTypeName(value).c_str(), key.c_str());
            }
            break;
        case ShmCfg::KeyType::STRING: {
            std::string s;
            if (value.is_string()) {
                s = value.get<std::string>();
            } else {
                // 数组等序列化为 JSON 文本存入 shm（≤127 字符），否则标记回落
                s = value.dump();
            }
            if (s.size() > kShmValueMaxLen) s = kUserConfigOnlyMarker;
            shm_cfg_->SetString(key.c_str(), s.c_str());
            written = true;
            break;
        }
        default:
            break;  // key 不在 shm 中
    }
    return written;
}

// Set() 写路径：本地分发 + 广播。调用前须已释放 mutex_。
void ConfigManager::NotifyChanged(const std::string& key) {
    {
        std::lock_guard<std::mutex> lk(send_mtx_);
        if (ev_send_) {
            // payload = key + '\0'，接收方按 C 字符串解析
            ev_send_->SendEvent(EV_USER_PREF_CHANGED, key.c_str(),
                                static_cast<int32_t>(key.size() + 1));
        }
    }
    DispatchSubscriptions(key);
}

// ========== 订阅 ==========

uint32_t ConfigManager::Subscribe(const std::string& key, ChangeCallback cb) {
    if (!cb) return 0;
    std::unique_lock<std::shared_mutex> lock(sub_mtx_);
    const uint32_t token = next_token_++;
    subscriptions_[key].push_back(SubEntry{token, std::move(cb)});
    EnsureRxThread();  // 首次订阅时懒启动接收线程，收远端变更
    return token;
}

void ConfigManager::Unsubscribe(uint32_t token) {
    if (token == 0) return;
    std::unique_lock<std::shared_mutex> lock(sub_mtx_);
    for (auto it = subscriptions_.begin(); it != subscriptions_.end(); ++it) {
        auto& vec = it->second;
        auto rm = std::remove_if(vec.begin(), vec.end(),
                                 [token](const SubEntry& e) { return e.token == token; });
        if (rm != vec.end()) {
            vec.erase(rm, vec.end());
            if (vec.empty()) subscriptions_.erase(it);
            return;  // token 全局唯一
        }
    }
}

void ConfigManager::UnsubscribeKey(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(sub_mtx_);
    subscriptions_.erase(key);
}

void ConfigManager::UnsubscribeAll() {
    std::unique_lock<std::shared_mutex> lock(sub_mtx_);
    subscriptions_.clear();
}

// 先在锁内拷贝回调，再在锁外执行，避免回调中调用 subscribe 造成死锁。
void ConfigManager::DispatchSubscriptions(const std::string& key) {
    std::vector<ChangeCallback> cbs;
    {
        std::shared_lock<std::shared_mutex> lock(sub_mtx_);
        cbs.reserve(subscriptions_.size());
        for (const auto& kv : subscriptions_) {
            if (!MatchPattern(key, kv.first)) continue;
            for (const auto& e : kv.second) cbs.push_back(e.cb);
        }
    }
    for (const auto& cb : cbs) {
        try {
            cb(key);
        } catch (const std::exception& e) {
            LOGW("ConfigManager: subscriber exception on '%s': %s", key.c_str(), e.what());
        }
    }
}

// "key" 精确匹配；"key.*" 匹配 key 及其点分子键；"*" 匹配所有。
bool ConfigManager::MatchPattern(const std::string& key, const std::string& pattern) {
    if (pattern == "*") return true;
    if (pattern == key) return true;
    if (pattern.size() >= 2 && pattern.back() == '*') {
        const std::string prefix = pattern.substr(0, pattern.size() - 1);  // 含尾部 '.'
        if (prefix.back() != '.') return false;
        const std::string base = prefix.substr(0, prefix.size() - 1);
        if (key == base) return true;
        return key.size() > prefix.size() &&
               key.compare(0, prefix.size(), prefix) == 0;
    }
    return false;
}

// ========== EventBus 接收线程 ==========

void ConfigManager::RxThreadFunc() {
    {
        // WaitEvent 单线程约束：接收实例只在本线程创建与使用。
        // 只收不发，hub 地址用 EventBus 内置默认。
        const EV_ID sub_list[] = {EV_USER_PREF_CHANGED};
        ev_recv_ = std::make_unique<EventBus>(sub_list, 1);
    }

    uint8_t buf[kRxBufLen];
    const char* self = FileUtils::GetCurAppName();

    while (!stop_rx_.load(std::memory_order_acquire)) {
        const int32_t n = ev_recv_->WaitEvent(buf, sizeof(buf), 200);
        if (n <= 0) continue;

        EvMsg msg(buf, n);
        if (!msg.valid || msg.id != EV_USER_PREF_CHANGED) continue;
        if (msg.from != nullptr && self != nullptr &&
            std::strncmp(msg.from, self, sizeof(EventBus::EvHeader::from)) == 0) {
            continue;  // 自发事件（本地已在 NotifyChanged 分发）
        }
        if (msg.data == nullptr || msg.data_len <= 0) continue;

        const std::string key(reinterpret_cast<const char*>(msg.data),
                              strnlen(reinterpret_cast<const char*>(msg.data),
                                      static_cast<std::size_t>(msg.data_len)));
        if (key.empty()) continue;

        DispatchSubscriptions(key);
    }
}

// ========== 持久化 ==========

bool ConfigManager::Flush() {
    if (!ready_.load(std::memory_order_acquire)) return false;
    std::unique_lock<std::shared_mutex> lock(mutex_);
    return FlushImpl();
}

bool ConfigManager::Dirty() const noexcept {
    return shm_cfg_ != nullptr && shm_cfg_->IsWriteFlagSet();
}

// 调用方须持有 mutex_
// 持久化：从 shm 读回运行期值（唯一值源）合并进富格式内存副本后落盘。
// 触发源 = shm write_flag（跨进程脏位，任一进程 Set 置位；TestAndClear 取走并清零）。
// 写盘失败时 flag 已清零，本轮变更由下次任一进程 Set 重新置位或退出前终 flush 兜底
// （合并是全键扫描，幂等）。孤儿键 / 超长标记键保持副本原值（基线或上次成功写入的值）。
bool ConfigManager::FlushImpl() {
    if (shm_cfg_ == nullptr || !shm_cfg_->TestAndClearWriteFlag()) return true;
    for (auto it = user_root_.begin(); it != user_root_.end(); ++it) {
        if (it.key() == "_meta" || !it->is_object()) continue;
        auto vit = it->find("value");
        if (vit == it->end()) continue;
        const std::string& key = it.key();
        bool v_bool = false;
        int32_t v_int = 0;
        double v_dbl = 0.0;
        std::string v_str;
        switch (shm_cfg_->GetKeyType(key.c_str())) {
            case ShmCfg::KeyType::INT:
                if (ReadShmInt(key, v_int)) *vit = v_int;
                break;
            case ShmCfg::KeyType::BOOL:
                if (ReadShmBool(key, v_bool)) *vit = v_bool;
                break;
            case ShmCfg::KeyType::FLOAT:
                if (ReadShmDouble(key, v_dbl)) *vit = v_dbl;
                break;
            case ShmCfg::KeyType::STRING:
                if (!ReadShmString(key, v_str) || v_str == kUserConfigOnlyMarker) break;
                if (vit->is_array()) {
                    try {
                        json parsed = json::parse(v_str);
                        if (parsed.is_array()) *vit = std::move(parsed);
                    } catch (const json::exception&) {
                        // 数组还原失败，保持副本原值
                    }
                } else {
                    *vit = v_str;
                }
                break;
            default:
                break;  // 不在 shm 键表（孤儿键），保持副本原值
        }
    }
    return WriteUserConfigToFile(user_root_);
}

// tmp + rename 原子写。调用方须持有 mutex_（或处于 Init 单线程阶段）。
// 数据先 fsync 再 rename，rename 后目录项 fsync：掉电时要么旧文件要么完整新文件。
bool ConfigManager::WriteUserConfigToFile(const json& root) {
    std::string content;
    try {
        content = root.dump(2);
    } catch (const std::exception& e) {
        LOGE("ConfigManager: serialize user config failed: %s", e.what());
        return false;
    }

    const std::string tmp = user_config_path_ + ".tmp";

    const int32_t written =
        FileUtils::WriteBinaryFile(tmp.c_str(), content.data(), static_cast<int32_t>(content.size()));
    if (written != static_cast<int32_t>(content.size())) {
        LOGE("ConfigManager: write %s failed (%d/%zu)", tmp.c_str(), written, content.size());
        return false;
    }
#ifndef _WIN32
    if (!FsyncFile(tmp)) {
        return false;
    }
#endif
    if (!FileUtils::RenameFile(tmp.c_str(), user_config_path_.c_str())) {
        LOGE("ConfigManager: rename %s -> %s failed", tmp.c_str(), user_config_path_.c_str());
        return false;
    }
#ifndef _WIN32
    SyncParentDir(user_config_path_);
#endif
    LOGI("ConfigManager: user config saved (%zu bytes) -> %s", content.size(), user_config_path_.c_str());
    return true;
}

// ========== 诊断 / 辅助 ==========

// 路由统一（OPT-01）：用户键查 user_root_，工程键/嵌套路径查 global_root_
bool ConfigManager::Has(const std::string& key) const {
    if (!global_ready_.load(std::memory_order_acquire)) return false;
    if (!IsUserKey(key)) return ResolveGlobalNode(key) != nullptr;
    std::shared_lock<std::shared_mutex> lock(mutex_);
    const auto it = user_root_.find(key);
    return it != user_root_.end() && it->is_object();
}

void ConfigManager::Dump() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    LOGI("ConfigManager: user_config (%s) shm_dirty=%d",
         user_config_path_.c_str(),
         (shm_cfg_ != nullptr && shm_cfg_->IsWriteFlagSet()) ? 1 : 0);
    LOGI("%s", user_root_.dump(2).c_str());
}

std::vector<std::string> ConfigManager::ListUserConfigKeys() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    std::vector<std::string> keys;
    keys.reserve(user_root_.size());
    for (auto it = user_root_.begin(); it != user_root_.end(); ++it) {
        if (it.key() == "_meta") continue;
        if (!isUserField(it.value())) continue;
        keys.push_back(it.key());
    }
    std::sort(keys.begin(), keys.end());
    return keys;
}

// 孤儿字段（global 已无此键）视为用户所有。
std::string ConfigManager::CurrentTimestampIso8601() {
    char buf[32];
    const std::time_t t = std::time(nullptr);
    std::tm tm_;
#ifdef _WIN32
    gmtime_s(&tm_, &t);
#else
    gmtime_r(&t, &tm_);
#endif
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm_);
    return buf;
}

// ========== 全局单例 ==========

// Meyers 单例：C++11 起静态局部变量初始化线程安全。
// Init 失败缓存失败态不重试：避免每次调用重复 Init 的日志风暴，失败靠进程重启恢复；
// 但 global.json 加载成功时工程键仍可读（global_ready_ 分层就绪）。
ConfigManager& ConfigManager::GetInstance() {
    static ConfigManager inst = [] {
        ConfigManager c;
        ConfigManager::InitArgs args;  // 默认路径
        args.flush_interval_ms = 0;    // 纯读者；Owner 进程 mpm 请自建实例
        if (!c.Init(args)) {
            LOGW("ConfigManager::GetInstance init failed: %s", c.LastError().c_str());
        }
        return c;
    }();
    return inst;
}
