#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <nlohmann/json.hpp>

#include "ld_log.h"

class ShmCfg;
class EventBus;

// ========== 默认路径（可通过编译宏覆盖） ==========
#ifndef CONFIG_MANAGER_GLOBAL_PATH
#define CONFIG_MANAGER_GLOBAL_PATH "/oem/mowpack/configs/global.json"
#endif
#ifndef CONFIG_MANAGER_USER_PATH
#define CONFIG_MANAGER_USER_PATH "/userdata/mp_data/user_config.json"
#endif

// ========== 异常层次（设计文档 §7.3） ==========
class ConfigError : public std::runtime_error {
public:
    explicit ConfigError(const std::string& msg) : std::runtime_error(msg) {}
};

class TypeError : public ConfigError {
public:
    explicit TypeError(const std::string& msg) : ConfigError(msg) {}
};

class RangeError : public ConfigError {
public:
    explicit RangeError(const std::string& msg) : ConfigError(msg) {}
};

class EnumError : public ConfigError {
public:
    explicit EnumError(const std::string& msg) : ConfigError(msg) {}
};

class NotInitializedError : public ConfigError {
public:
    explicit NotInitializedError(const std::string& msg) : ConfigError(msg) {}
};

class ShmError : public ConfigError {
public:
    explicit ShmError(const std::string& msg) : ConfigError(msg) {}
};

class FileError : public ConfigError {
public:
    explicit FileError(const std::string& msg) : ConfigError(msg) {}
};

// 模板辅助：判断 T 是否为 std::vector
namespace cfg_detail {
template <typename T>
struct is_vector : std::false_type {};
template <typename T, typename A>
struct is_vector<std::vector<T, A>> : std::true_type {};
}  // namespace cfg_detail


class ConfigManager {
public:
    /// 初始化参数结构
    struct InitArgs {
        std::string global_config_path;   // global.json 源文件路径（默认值，OTA 整体替换）
        std::string user_config_path;     // user_config.json 文件路径（当前值，OTA 保留）
        int flush_interval_ms = 1000;     // user_config.json 刷新间隔；<=0 表示纯读者，不启动定时 flush
    };

    /// 变更回调：key=变更路径
    using ChangeCallback = std::function<void(const std::string& key)>;

    ConfigManager();
    ~ConfigManager();  // 自动停线程并 flush user_config.json

    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    ConfigManager(ConfigManager&&) noexcept;
    ConfigManager& operator=(ConfigManager&&) noexcept;

    // ========== 生命周期 ==========

    /// 初始化：加载 global.json、创建/同步 user_config.json、挂载/创建 shm_cfg、
    /// 创建 EventBus 发送通道，并按需启动（可选的）定时 flush 线程。
    /// 接收线程不在此时启动：首次 Subscribe 时懒启动。因此纯读者且无订阅的
    /// 进程不持有任何线程。
    bool Init(const InitArgs& args);

    /// 是否已初始化且就绪
    bool Ready() const noexcept;

    /// 初始化错误信息（Init 失败后有效）
    const std::string& LastError() const noexcept;

    // ========== 读取操作 ==========
    template <typename T>
    T Get(const std::string& key, const T& defaultValue);

    /// 不带默认值读取
    template <typename T>
    T Get(const std::string& key) const;

    /// 字符串字面量默认值重载，等价于 Get<std::string>(key, std::string(def))
    std::string Get(const std::string& key, const char* defaultValue);

    /// 键是否存在于 user_config.json（含元数据的用户字段）
    bool Has(const std::string& key) const;

    // ========== 写入操作 ==========

    /// 设置值：127B 值区上限检查 → 写 shm_cfg（未知键/类型不匹配在 shm 层跳过）→
    /// 本地分发订阅回调 + 广播 EV_USER_PREF_CHANGED。不更新内存副本：
    /// shm 是运行期唯一值源，flush 时从 shm 读回合并进 user_config.json。
    /// 超限/系统错误返回 false 并 LOGW，不抛异常（§12.3）。
    template <typename T>
    bool Set(const std::string& key, const T& value);

    /// 字符串字面量写入重载
    bool Set(const std::string& key, const char* value);

    // ========== 订阅机制 ==========

    /// 订阅变更。key 支持通配符："key" 精确匹配；"key.*" 匹配 key 及其点分子键；"*" 匹配所有。
    /// 首次订阅会懒启动 EventBus 接收线程（用于接收其他进程的变更通知）。
    /// @return 订阅令牌（>0），失败返回 0
    uint32_t Subscribe(const std::string& key, ChangeCallback cb);

    /// 按令牌取消订阅
    void Unsubscribe(uint32_t token);

    /// 取消某模式的所有订阅
    void UnsubscribeKey(const std::string& key);

    /// 取消所有订阅
    void UnsubscribeAll();

    // ========== 持久化 ==========

    /// 强制持久化：把 shm 当前值按 key 合并进富格式内存副本后，
    /// 写 user_config.json 到磁盘（tmp + rename 原子写）
    bool Flush();

    /// 是否有未落盘的修改（shm 跨进程脏位，任一进程 Set 置位；Owner flush 后清零）
    bool Dirty() const noexcept;

    // ========== 诊断 ==========

    /// 导出当前 user_config.json 状态到日志
    void Dump() const;

    // ========== 辅助函数 ==========

    /// user_config.json 中全部可调用户字段
    std::vector<std::string> ListUserConfigKeys() const;

private:
    struct SubEntry {
        uint32_t token = 0;
        ChangeCallback cb;
    };

    // --- Init 内部步骤（config_manager.cpp） ---
    bool LoadGlobalConfig(const std::string& path);
    bool LoadOrCreateUserConfig(const std::string& path);
    bool CreateUserConfigFromGlobal();
    bool LoadUserConfigWithSync();
    bool SyncUserConfigWithGlobal();
    bool AttachShm();
    void FillShmFromMemory();
    bool StartEventBus();  // 仅建发送通道（无线程），push/sub 均用 EventBus 内置默认 url
    void EnsureRxThread();  // 懒启动接收线程；调用方须持有 sub_mtx_
    void StartFlushTimer();
    void Shutdown() noexcept;
    void MoveFrom(ConfigManager&& other);

    bool IsUserKey(const std::string& key) const;
    // 返回节点指针或 nullptr；global_root_ 在 Init 后不可变，无锁安全。
    const nlohmann::json* ResolveGlobalNode(const std::string& dottedPath) const;
    bool CopyFieldValue(const std::string& key, nlohmann::json& out) const;
    bool ReadShmInt(const std::string& key, int32_t& out) const;
    bool ReadShmBool(const std::string& key, bool& out) const;
    bool ReadShmDouble(const std::string& key, double& out) const;
    bool ReadShmString(const std::string& key, std::string& out) const;
    bool SetJsonValue(const std::string& key, const nlohmann::json& value, std::string& err);
    bool WriteToShm(const std::string& key, const nlohmann::json& value);  // shm 自旋锁保证并发安全；类型不匹配跳过并 LOGW
    void NotifyChanged(const std::string& key);
    void DispatchSubscriptions(const std::string& key);
    void RxThreadFunc();
    bool FlushImpl();  // 调用方须持有 mutex_
    bool WriteUserConfigToFile(const nlohmann::json& root);  // 调用方须持有 mutex_ 或处于 Init 单线程阶段
    static bool MatchPattern(const std::string& key, const std::string& pattern);
    static std::string CurrentTimestampIso8601();

    // --- 状态 ---
    mutable std::shared_mutex mutex_;  // 保护 global_root_ / user_root_
    nlohmann::json global_root_;       // global.json
    nlohmann::json user_root_;         // user_config.json 内存副本（元数据 + 当前值）
    
    std::unordered_set<std::string> user_keys_;

    std::string global_config_path_;
    std::string user_config_path_;
    int flush_interval_ms_ = 1000;

    std::string last_error_;
    // global.json 已加载：工程键可读（user_config/shm 故障不拖垮工程参数）
    std::atomic<bool> global_ready_{false};
    std::atomic<bool> ready_{false};

    std::unique_ptr<ShmCfg> shm_cfg_;

    std::mutex send_mtx_;                // 保护 ev_send_（SendEvent 可多线程调用）
    std::unique_ptr<EventBus> ev_send_;  // 仅发送
    std::unique_ptr<EventBus> ev_recv_;  // 仅 rx_thread_ 使用（WaitEvent 单线程约束）
    std::thread rx_thread_;
    std::thread flush_thread_;
    std::atomic<bool> stop_rx_{false};
    std::atomic<bool> stop_flush_{false};

    mutable std::shared_mutex sub_mtx_;
    std::unordered_map<std::string, std::vector<SubEntry>> subscriptions_;
    uint32_t next_token_ = 1;
};

/// 全局单例：首次调用时以默认路径初始化（flush_interval_ms=0，纯读者；
/// 不订阅则不持有任何线程。Owner 进程 mpm 请自建实例并传
/// flush_interval_ms=1000，见设计文档 §16.3）。
/// 测试需要隔离状态时请自建 ConfigManager 实例。
ConfigManager& GLOBAL_CONFIG();

// ========== 模板实现 ==========

template <typename T>
T ConfigManager::Get(const std::string& key, const T& defaultValue) {
    if (!global_ready_.load(std::memory_order_acquire)) {
        LOGE("ConfigManager: not initialized, Get '%s' returns default", key.c_str());
        return defaultValue;
    }

    // 工程键 / 嵌套路径 / 未声明键：global_root_ 内存直读，零 IO 零锁。
    // 保持 ParamManager 宽容语义：未命中返回默认值。
    if (!IsUserKey(key)) {
        const nlohmann::json* node = ResolveGlobalNode(key);
        if (node == nullptr) return defaultValue;
        try {
            return node->get<T>();
        } catch (const std::exception& e) {
            LOGE("ConfigManager: Get '%s' failed: %s", key.c_str(), e.what());
            return defaultValue;
        }
    }

    // 用户键：要求完整就绪（user_config + shm）
    if (!ready_.load(std::memory_order_acquire)) {
        LOGE("ConfigManager: user tier not ready, Get '%s' returns default", key.c_str());
        return defaultValue;
    }

    // 1) 标量优先读 shm（跨进程实时值）
    if constexpr (std::is_same_v<T, bool>) {
        bool v = false;
        if (ReadShmBool(key, v)) return v;
    } else if constexpr (std::is_integral_v<T>) {
        int32_t v = 0;
        if (ReadShmInt(key, v)) return static_cast<T>(v);
    } else if constexpr (std::is_floating_point_v<T>) {
        double v = 0.0;
        if (ReadShmDouble(key, v)) return static_cast<T>(v);
    } else if constexpr (std::is_same_v<T, std::string>) {
        std::string v;
        if (ReadShmString(key, v) && v != "__USER_CONFIG_ONLY__") return v;
    }

    // 2) 数组：读 shm 的 JSON 序列化串——与标量一致，shm 是运行期唯一值源，
    //    本进程/其它进程 Set 后立即可见
    if constexpr (cfg_detail::is_vector<T>::value) {
        std::string raw;
        if (ReadShmString(key, raw) && raw != "__USER_CONFIG_ONLY__") {
            try {
                return nlohmann::json::parse(raw).get<T>();
            } catch (const std::exception& e) {
                LOGE("ConfigManager: Get '%s' from shm failed: %s", key.c_str(), e.what());
            }
        }
    }

    // 3) 兜底：user_config.json 文件（超长标记 / 键不在 shm 时；内存副本只是
    //    Init 快照，跨进程落盘的新值看不见），仍无则回落 global 默认值
    nlohmann::json field_value;
    if (CopyFieldValue(key, field_value)) {
        try {
            return field_value.get<T>();
        } catch (const std::exception& e) {
            LOGE("ConfigManager: Get '%s' failed: %s", key.c_str(), e.what());
            return defaultValue;
        }
    }

    return defaultValue;
}

template <typename T>
T ConfigManager::Get(const std::string& key) const {
    if (!global_ready_.load(std::memory_order_acquire)) {
        LOGE("ConfigManager: not initialized, Get '%s' returns T{}", key.c_str());
        return T{};
    }

    // 工程键 / 嵌套路径 / 未声明键：global_root_ 内存直读
    if (!IsUserKey(key)) {
        const nlohmann::json* node = ResolveGlobalNode(key);
        if (node == nullptr) {
            LOGE("ConfigManager: '%s' not found", key.c_str());
            return T{};
        }
        try {
            return node->get<T>();
        } catch (const std::exception& e) {
            LOGE("ConfigManager: type mismatch at '%s': %s", key.c_str(), e.what());
            return T{};
        }
    }

    if (!ready_.load(std::memory_order_acquire)) {
        LOGE("ConfigManager: user tier not ready, Get '%s' returns T{}", key.c_str());
        return T{};
    }

    if constexpr (std::is_same_v<T, bool>) {
        bool v = false;
        if (ReadShmBool(key, v)) return v;
    } else if constexpr (std::is_integral_v<T>) {
        int32_t v = 0;
        if (ReadShmInt(key, v)) return static_cast<T>(v);
    } else if constexpr (std::is_floating_point_v<T>) {
        double v = 0.0;
        if (ReadShmDouble(key, v)) return static_cast<T>(v);
    } else if constexpr (std::is_same_v<T, std::string>) {
        std::string v;
        if (ReadShmString(key, v) && v != "__USER_CONFIG_ONLY__") return v;
    }

    // 数组类型读取，__USER_CONFIG_ONLY__，代表数组超限，不在 shm 键表，直接从配置文件读取
    if constexpr (cfg_detail::is_vector<T>::value) {
        std::string raw;
        if (ReadShmString(key, raw) && raw != "__USER_CONFIG_ONLY__") {
            try {
                return nlohmann::json::parse(raw).get<T>();
            } catch (const std::exception& e) {
                LOGE("ConfigManager: bad value at '%s': %s", key.c_str(), e.what());
                return T{};
            }
        }
    }

    nlohmann::json field_value;
    if (CopyFieldValue(key, field_value)) {
        try {
            return field_value.get<T>();
        } catch (const std::exception& e) {
            LOGE("ConfigManager: type mismatch at '%s': %s", key.c_str(), e.what());
            return T{};
        }
    }

    LOGE("ConfigManager: '%s' not found", key.c_str());
    return T{};
}

template <typename T>
bool ConfigManager::Set(const std::string& key, const T& value) {
    if (!ready_.load(std::memory_order_acquire)) {
        LOGE("ConfigManager: not initialized, Set '%s' ignored", key.c_str());
        return false;
    }

    nlohmann::json jv;
    try {
        jv = value;  // 经 nlohmann adl_serializer（原生支持 vector / 矩阵 / 自定义 to_json）
    } catch (const std::exception& e) {
        LOGW("ConfigManager: Set '%s' value conversion failed: %s", key.c_str(), e.what());
        return false;
    }

    std::string err;
    if (!SetJsonValue(key, jv, err)) {
        LOGW("ConfigManager: Set '%s' failed: %s", key.c_str(), err.c_str());
        return false;
    }

    NotifyChanged(key);
    return true;
}
