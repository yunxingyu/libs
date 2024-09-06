#include "mow_default_config.h"
#include "default_config.h"
#include "file_utils.h"
#include "jsoncpp/jsonparse.h"
#include "ld_log.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <json/json.h>
#include <mutex>

namespace MowDefaultConfig {
    std::mutex mutex_;

    /**
     * @brief 配置是否存在
     */
    bool IsConfigExit(void) {
        return std::filesystem::exists(JSON_DEFAULT_CONFIG_NVS_FILE);
    }

    /**
     * @brief 从JSON文件读取参数
     */
    bool ReadConfig(Json::Value &root) {
        std::string file_name = JSON_DEFAULT_CONFIG_NVS_FILE;
        return JsoncppParseRead().ReadFileToJson(file_name, root);
    }

    /**
     * @brief 将参数保存到JSON文件
     */
    bool SaveConfig(const Json::Value &root) {
        std::string file_name = JSON_DEFAULT_CONFIG_NVS_FILE;

        std::ofstream fout;
        fout.open(file_name, std::ios::binary);
        if (!fout.is_open()) {
            LOGE("Failed to open file: %s", file_name.c_str());
            return false;
        }

        std::string config_str;
        JsoncppParseRead::ParseJsonToString(config_str, root);
        LOGD("save size: %d", config_str.size());
        LOGD("save config: %s", config_str.c_str());
        fout.write(config_str.c_str(), config_str.size());
        fout.close();

        return true;
    }

    /**
     * @brief 读取特定元素值
     */
    bool GetValue(const char *key, bool defaultValue) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        if (!ReadConfig(root)) {
            return defaultValue;
        }

        if (root.isMember(key) && root[key].asBool()) {
            return root[key].asBool();
        }

        return defaultValue;
    }

    int GetValue(const char *key, int defaultValue) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        if (!ReadConfig(root)) {
            return defaultValue;
        }

        if (root.isMember(key) && root[key].isInt()) {
            return root[key].asInt();
        }

        return defaultValue;
    }

    double GetValue(const char *key, double defaultValue) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        if (!ReadConfig(root)) {
            return defaultValue;
        }

        if (root.isMember(key) && root[key].isDouble()) {
            return root[key].asDouble();
        }

        return defaultValue;
    }

    std::string GetValue(const char *key, const char *defaultValue) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        if (!ReadConfig(root)) {
            return defaultValue;
        }

        if (root.isMember(key) && root[key].isString()) {
            return root[key].asString();
        }

        return std::string(defaultValue);
    }

    /**
     * @brief 写入特定元素值
     */
    bool SetValue(const char *key, bool value) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        ReadConfig(root);

        if (root.isMember(key) && root[key].asBool() == value) {
            return true;
        }

        root[key] = value;
        if (!SaveConfig(root)) {
            LOGE("Failed to save default config");
            return false;
        }

        return true;
    }

    bool SetValue(const char *key, int value) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        ReadConfig(root);

        if (root.isMember(key) && root[key].asInt() == value) {
            return true;
        }

        root[key] = value;
        if (!SaveConfig(root)) {
            LOGE("Failed to save default config");
            return false;
        }

        return true;
    }

    bool SetValue(const char *key, double value) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        ReadConfig(root);

        if (root.isMember(key) && root[key].asDouble() == value) {
            return true;
        }

        root[key] = value;
        if (!SaveConfig(root)) {
            LOGE("Failed to save default config");
            return false;
        }

        return true;
    }

    bool SetValue(const char *key, const char *value) {
        std::lock_guard<std::mutex> guard(mutex_);

        Json::Value root;
        ReadConfig(root);

        if (root.isMember(key) && root[key].asString() == std::string(value)) {
            return true;
        }

        root[key] = std::string(value);
        if (!SaveConfig(root)) {
            LOGE("Failed to save default config");
            return false;
        }

        return true;
    }
} // namespace MowDefaultConfig
