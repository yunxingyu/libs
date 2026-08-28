#pragma once

#include <cstddef>
#include <ctime>
#include <memory>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "ld_log.h"

class ParamManager {
public:
    ParamManager();
    ~ParamManager();

    ParamManager(const ParamManager&) = delete;
    ParamManager& operator=(const ParamManager&) = delete;

    bool Load(const std::string& path);
    bool ReloadIfChanged();

    bool Has(const std::string& dottedPath) const;

    template <typename T>
    T Get(const std::string& dottedPath, const T& defaultValue) const;

    template <typename T>
    T Get(const std::string& dottedPath) const;

    bool Loaded() const noexcept;
    std::size_t Size() const;

private:
    mutable std::shared_mutex mutex_;

    struct FileState {
        std::string path;
        std::size_t size = 0;
        std::time_t mtime = 0;
    };
    FileState fileState_;

    std::unique_ptr<nlohmann::json> root_;

    bool DoLoad(const std::string& path);
    bool StatChanged(const FileState& current, const FileState& previous) const noexcept;
    static std::vector<std::string_view> SplitDottedPath(std::string_view path);
    const nlohmann::json* ResolveNode(const std::string& dottedPath) const;
};

ParamManager& ParamManagerInstance();

/// 全局单例：首次访问时自动加载 /oem/configs/global_config.json。
/// 工程参数（global 节点）读这个；调用方无需再写 Load + Loaded 判断。
ParamManager& GLOBAL_PARAM();

template <typename T>
T ParamManager::Get(const std::string& dottedPath, const T& defaultValue) const {
    const nlohmann::json* node = ResolveNode(dottedPath);
    if (node == nullptr) {
        LOGD("ParamManager: '%s' not found, use default", dottedPath.c_str());
        return defaultValue;
    }
    try {
        return node->get<T>();
    } catch (const nlohmann::json::type_error& e) {
        LOGE("ParamManager: type mismatch at '%s': %s", dottedPath.c_str(), e.what());
        return defaultValue;
    }
}

template <typename T>
T ParamManager::Get(const std::string& dottedPath) const {
    const nlohmann::json* node = ResolveNode(dottedPath);
    if (node == nullptr) {
        LOGE("ParamManager: '%s' not found", dottedPath.c_str());
        return T{};
    }
    try {
        return node->get<T>();
    } catch (const nlohmann::json::type_error& e) {
        LOGE("ParamManager: type mismatch at '%s': %s", dottedPath.c_str(), e.what());
        return T{};
    }
}
