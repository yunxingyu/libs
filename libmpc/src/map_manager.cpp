#include "map_manager.h"
#include "date_time.h"
#include "default_config.h"
#include "file_utils.h"
#include "jsoncpp/jsonparse.h"
#include "ld_log.h"
#include "shm_cfg.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <stdio.h>
#include <string>
#include <unordered_set>
#include <vector>

namespace map_manager {

/**
 * @brief 读取json文件
 * @param {string} &file_name 文件名
 * @param {Value} &des_json 目标json
 * @return {bool} 是否成功
 */
bool readFileToJson(const std::string &file_name, Json::Value &des_json) {
    std::ifstream fin(file_name, std::ios::binary);

    if (!fin.is_open()) {
        LOGE("Failed to open file: %s", file_name.c_str());
        return false;
    }

    std::stringstream buffer;
    buffer << fin.rdbuf();
    std::string json_str = buffer.str();
    fin.close();

    Json::Reader reader;
    if (!reader.parse(json_str, des_json)) {
        LOGE("Failed to parse json: %s", reader.getFormatedErrorMessages());
        return false;
    }

    return true;
}

/**
 * @brief 获取地图列表
 * @param {vector<std::string>} &map_files_list 地图列表
 * @return {bool} 是否成功
 */
bool getMapList(std::vector<std::string> &map_files_list) {
    // 检测目录是否存在
    if (FileUtils::FileDirExists(MAP_FILE_DIR) == false) {
        LOGW("Failed to find directory: %s\n", MAP_FILE_DIR);
        return false;
    }

    std::vector<std::string> files_list;
    if (FileUtils::GetRegFileList(MAP_FILE_DIR, files_list) < 0) {
        LOGE("Failed to open directory: %s\n", MAP_FILE_DIR);
        return false;
    }

    std::vector<std::string>().swap(map_files_list);
    for (const auto &filename : files_list) {
        size_t dotPos = filename.rfind('.');
        if (dotPos != std::string::npos) {
            std::string extension = filename.substr(dotPos + 1);
            std::string baseName = filename.substr(0, dotPos);
            if (extension == "json") {
                map_files_list.push_back(baseName);
            }
        }
    }

    return true;
}


/**
 * @brief 读取默认地图名字
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool getDefaultMapName(std::string &map_name) {
    ShmCfg mp_config;
    map_name = mp_config.GetString("map_name", "");
    return true;
}

/**
 * @brief 设置默认地图
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool setDefaultMapName(const std::string &map_name) {
    ShmCfg mp_config;
    std::string default_map_name;
    default_map_name = mp_config.GetString("map_name", "");
    if (map_name == default_map_name) {
        return true;
    } else {
        if (mp_config.SetString("map_name", map_name.c_str()) == 0) {
            return true;
        }
    }

    return false;
}

/**
 * @brief 是否存在地图
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool isMapExist(const std::string &map_name) {
    if (map_name.empty()) {
        LOGD("Map file name is empty!");
        return false;
    }

    // 检测目录是否存在
    if (FileUtils::FileDirExists(MAP_FILE_DIR) == false) {
        LOGW("Failed to find directory: %s\n", MAP_FILE_DIR);
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    std::string map_config_file = map_name_loc + ".json";
    if (!std::filesystem::exists(map_config_file)) {
        return false;
    }

    return true;
}

/**
 * @brief 加载地图配置
 * @param {string} &map_config_file 配置文件名
 * @param {GridMapInfo} &map_info 地图信息
 * @return {bool} 是否成功
 */
bool loadMapConfig(const std::string &map_config_file, perception_map::GridMapInfo &map_info) {
    Json::Value config_json;

    if (!readFileToJson(map_config_file, config_json)) {
        LOGE("Failed to read file to json!");
        return false;
    }

    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("Map config: %s", config_str.c_str());

    // 加载保存参数
    map_info.stepLength_ = config_json["stepLength"].asFloat();
    map_info.width_ = config_json["width"].asInt();
    map_info.height_ = config_json["height"].asInt();
    map_info.maxsize_ = config_json["maxsize"].asInt();
    map_info.mapLeftTop_.x = config_json["mapLeftTop"]["x"].asFloat();
    map_info.mapLeftTop_.y = config_json["mapLeftTop"]["y"].asFloat();

    // 补全其他参数
    map_info.size_ = map_info.width_ * map_info.height_;
    map_info.widthMeter_ = map_info.width_ * map_info.stepLength_;
    map_info.heightMeter_ = map_info.height_ * map_info.stepLength_;

    return true;
}

/**
 * @brief 加载地图数据
 * @param {string} &map_data_file 地图文件名
 * @param {vector<perception_map::OccupancyGrid>} &map 地图数据
 * @return {bool} 是否成功
 */
bool loadMap(const std::string &map_data_file, std::vector<perception_map::OccupancyGrid> &map) {
    std::ifstream fin(map_data_file, std::ios::binary);

    if (!fin.is_open()) {
        LOGE("Failed to open file: %s", map_data_file.c_str());
        return false;
    }

    std::vector<perception_map::OccupancyGrid>().swap(map);
    perception_map::OccupancyGrid grid;
    while (1) {
        if (!fin.read((char *)&grid.obstacles_, sizeof(grid.obstacles_))) {
            break;
        }
        if (!fin.read((char *)&grid.slop_, sizeof(grid.slop_))) {
            break;
        }
        map.push_back(grid);
    }

    // 检查是否有读取错误
    if (!fin.eof()) {
        LOGI("Error reading file");
        return false;
    }

    fin.close();

    return true;
}

/**
 * @brief 加载地图配置和地图数据
 * @param {string} &map_name 地图名
 * @param {GridMapInfo} &map_info 地图信息
 * @param {vector<perception_map::OccupancyGrid>} &map 地图数据
 * @return {bool} 是否成功
 */
bool loadMapFromFile(const std::string &map_name, perception_map::GridMapInfo &map_info, std::vector<perception_map::OccupancyGrid> &map) {
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't load!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 加载地图配置
    std::string map_config_file = map_name_loc + ".json";
    LOGD("Loading map config: %s", map_config_file.c_str());

    if (!loadMapConfig(map_config_file, map_info)) {
        LOGE("Failed to parse map config loaded from file: %s", map_config_file.c_str());
        return false;
    }

    // 加载地图
    std::string map_data_file = map_name_loc + ".map";
    LOGD("Loading map: %s", map_data_file.c_str());

    if (!loadMap(map_data_file, map)) {
        LOGE("Failed to load map file: %s", map_data_file.c_str());
        return false;
    }

    return true;
}

/**
 * @brief 保存配置文件
 * @param {string} &map_config_file 配置文件名
 * @param {GridMapInfo} &map_info 地图信息
 * @return {bool} 是否成功
 */
bool writeConfigToFile(const std::string &map_config_file, const perception_map::GridMapInfo &map_info) {
    LOGD("Saving map config: %s", map_config_file.c_str());

    Json::Value config_json;
    readFileToJson(map_config_file, config_json); // 先读取当前配置

    config_json["stepLength"] = map_info.stepLength_;
    config_json["width"] = map_info.width_;
    config_json["height"] = map_info.height_;
    config_json["maxsize"] = map_info.maxsize_;
    Json::Value map_left_top_json;
    map_left_top_json["x"] = map_info.mapLeftTop_.x;
    map_left_top_json["y"] = map_info.mapLeftTop_.y;
    config_json["mapLeftTop"] = map_left_top_json;

    std::ofstream fout;
    fout.open(map_config_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_config_file.c_str());
        return false;
    }
    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("save size: %d", config_str.size());
    LOGD("save config: %s", config_str.c_str());
    fout.write(config_str.c_str(), config_str.size());

    return true;
}

/**
 * @brief 保存地图数据到地图文件
 * @param {string} &map_data_file 地图文件名
 * @param {vector<perception_map::OccupancyGrid>} map 地图数据
 * @return {bool} 是否成功
 */
bool writeMapToFile(const std::string &map_data_file, const std::vector<perception_map::OccupancyGrid> &map) {
    LOGD("Saving map: %s", map_data_file.c_str());

    // 检测目录是否存在
    if (FileUtils::FileDirExists(MAP_FILE_DIR) == false) {
        if (FileUtils::CreateDir(MAP_FILE_DIR) == false) {
            LOGE("%s mkdir fail!\n", MAP_FILE_DIR);
        }
    }

    std::ofstream fout(map_data_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_data_file.c_str());
        return false;
    }

    for (const auto &iter : map) {
        fout.write((char *)&iter.obstacles_, sizeof(iter.obstacles_));
        fout.write((char *)&iter.slop_, sizeof(iter.obstacles_));
    }

    if (!fout) {
        LOGE("Failed to write map data to file!");
        return false;
    }

    fout.close();
    return true;
}

/**
 * @brief 保存地图到地图文件和配置文件
 * @param {string} &map_name 地图名
 * @param {GridMapInfo} &map_info 地图信息
 * @param {vector<perception_map::OccupancyGrid>} &map 地图数据
 * @return {bool} 是否成功
 */
bool saveMapToFile(const std::string &map_name, const perception_map::GridMapInfo &map_info, const std::vector<perception_map::OccupancyGrid> &map) {
    std::string map_name_loc = map_name;

    // 检查地图名称
    if (map_name_loc == "") {
        struct tm *local_time = GetSystemLocalTime();
        std::stringstream ss;
        ss << std::put_time(local_time, "%Y-%m-%d_%H-%M-%S"); // 格式为 "年-月-日_时-分-秒"
        map_name_loc = ss.str();
    }

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 写地图文件
    std::string map_data_file = map_name_loc + ".map";
    if (!writeMapToFile(map_data_file, map)) {
        LOGE("Failed to write map to file!");
        return false;
    }

    // 写地图配置文件
    std::string map_config_file = map_name_loc + ".json";
    if (!writeConfigToFile(map_config_file, map_info)) {
        LOGE("Failed to write config file!");
        return false;
    }

    return true;
}

/**
 * @brief 删除地图文件和配置文件
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool deleteMapFromFile(const std::string &map_name) {
    LOGD("Deleting map: %s", map_name.c_str());

    if (map_name == "") {
        LOGE("File name is empty, can't delete!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 删除导航地图
    std::string map_config_file = map_name_loc + ".json";
    Json::Value config_json;
    readFileToJson(map_config_file, config_json);
    std::string navi_map_data_file = config_json["navi_map"]["map"].asString();
    LOGD("Deleting navi map: %s", navi_map_data_file.c_str());

    if (std::filesystem::exists(navi_map_data_file)) {
        if (!std::filesystem::remove_all(navi_map_data_file)) {
            LOGE("Delete navi map failed!");
            return false;
        }
    }

    // 删除地图
    std::string map_data_file = map_name_loc + ".map";
    LOGD("Deleting map: %s", map_data_file.c_str());

    if (std::filesystem::exists(map_data_file)) {
        if (!std::filesystem::remove_all(map_data_file)) {
            LOGE("Delete map failed!");
            return false;
        }
    }

    // 删除地图配置文件
    LOGD("Deleting map config: %s", map_config_file.c_str());

    if (std::filesystem::exists(map_config_file)) {
        if (!std::filesystem::remove_all(map_config_file)) {
            LOGE("Delete map config failed!");
            return false;
        }
    }

    return true;
}

/**
 * @brief 从配置文件中删除配置
 * @param {string} &map_config_file 配置
 * @param {MapParam} &obj_name 对象名
 * @return {bool} 是否成功
 */
bool deleteConfigFromFile(const std::string &map_config_file, const std::string &obj_name) {
    LOGD("deleting config: %s", obj_name.c_str());

    Json::Value config_json;
    readFileToJson(map_config_file, config_json); // 先读取当前配置

    Json::Value empty_obj;
    config_json[obj_name] = empty_obj;

    std::ofstream fout;
    fout.open(map_config_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_config_file.c_str());
        return false;
    }
    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("save size: %d", config_str.size());
    LOGD("save config: %s", config_str.c_str());
    fout.write(config_str.c_str(), config_str.size());

    return true;
}

/**
 * @brief 加载导航地图配置
 * @param {string} &config_file_name 配置文件名
 * @param {string} &navi_map_file 导航地图文件名
 * @param {MapParam} &navi_map_info 导航地图信息
 * @return {bool} 是否成功
 */
bool loadNaviMapConfig(const std::string &config_file_name, std::string &navi_map_file, MapParam &navi_map_info) {
    Json::Value config_json;

    if (!readFileToJson(config_file_name, config_json)) {
        LOGE("Failed to read file to json!");
        return false;
    }

    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("Map config: %s", config_str.c_str());

    // 加载保存参数
    Json::Value navi_map_obj = config_json["navi_map"];
    navi_map_file = navi_map_obj["map"].asString();
    navi_map_info.width_ = navi_map_obj["width"].asInt();
    navi_map_info.height_ = navi_map_obj["height"].asInt();
    navi_map_info.resolution_ = navi_map_obj["resolution"].asFloat();
    navi_map_info.x_min_ = navi_map_obj["x_min"].asFloat();
    navi_map_info.y_min_ = navi_map_obj["y_min"].asFloat();
    navi_map_info.SetId(navi_map_obj["map_id"].asInt64());

    return true;
}

/**
 * @brief 加载导航地图数据
 * @param {string} &navi_map_file 导航地图文件名
 * @param {std::vector<uint8_t>} &navi map 导航地图数据
 * @return {bool} 是否成功
 */
bool loadNaviMap(const std::string &navi_map_file, std::vector<uint8_t> &navi_map) {
    std::ifstream fin(navi_map_file, std::ios::binary);

    if (!fin.is_open()) {
        LOGE("Failed to open file: %s", navi_map_file.c_str());
        return false;
    }

    std::vector<uint8_t>().swap(navi_map);
    uint8_t data;
    while (fin.read((char *)&data, sizeof(data))) {
        navi_map.push_back(data);
    }

    // 检查是否有读取错误
    if (!fin.eof()) {
        LOGI("Error reading file");
        return false;
    }

    fin.close();

    return true;
}

/**
 * @brief 加载导航地图配置和导航地图数据
 * @param {string} &map_name 地图名
 * @param {MapParam} &navi_map_info 导航地图信息
 * @param {std::vector<uint8_t>} &navi map 导航地图数据
 * @return {bool} 是否成功
 */
bool loadNaviMapFromFile(const std::string &map_name, MapParam &navi_map_info, std::vector<uint8_t> &navi_map) {
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't load!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 加载导航地图配置
    std::string map_config_file = map_name_loc + ".json";
    LOGD("Loading navi map config: %s", map_config_file.c_str());

    std::string navi_map_file;
    if (!loadNaviMapConfig(map_config_file, navi_map_file, navi_map_info)) {
        LOGE("Failed to parse navi map config loaded from file: %s", map_config_file.c_str());
        return false;
    }

    // 加载导航地图
    LOGD("Loading navi map: %s", navi_map_file.c_str());

    if (!loadNaviMap(navi_map_file, navi_map)) {
        LOGE("Failed to load navi map file: %s", navi_map_file.c_str());
        return false;
    }

    return true;
}

/**
 * @brief 保存配置文件
 * @param {string} &map_config_file 配置文件名
 * @param {string} &navi_map_file 导航地图文件名
 * @param {MapParam} &navi_map_info 导航地图信息
 * @return {bool} 是否成功
 */
bool writeNaviMapConfigToFile(const std::string &map_config_file, const std::string &navi_map_file, const MapParam &navi_map_info) {
    LOGD("Saving navi map config: %s", map_config_file.c_str());

    Json::Value config_json;
    readFileToJson(map_config_file, config_json); // 先读取当前配置

    config_json["navi_map"]["map"] = navi_map_file;
    config_json["navi_map"]["width"] = navi_map_info.width_;
    config_json["navi_map"]["height"] = navi_map_info.height_;
    config_json["navi_map"]["resolution"] = navi_map_info.resolution_;
    config_json["navi_map"]["x_min"] = navi_map_info.x_min_;
    config_json["navi_map"]["y_min"] = navi_map_info.y_min_;
    config_json["navi_map"]["map_id"] = navi_map_info.GetId();

    std::ofstream fout;
    fout.open(map_config_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_config_file.c_str());
        return false;
    }
    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("save size: %d", config_str.size());
    LOGD("save config: %s", config_str.c_str());
    fout.write(config_str.c_str(), config_str.size());

    return true;
}

/**
 * @brief 保存导航地图数据到导航地图文件
 * @param {string} &navi_map_file 导航地图文件名
 * @param {std::vector<uint8_t>} navi map 导航地图数据
 * @return {bool} 是否成功
 */
bool writeNaviMapToFile(const std::string &navi_map_file, const std::vector<uint8_t> &navi_map) {
    LOGD("Saving navi map: %s", navi_map_file.c_str());

    // 检测目录是否存在
    if (FileUtils::FileDirExists(MAP_FILE_DIR) == false) {
        if (FileUtils::CreateDir(MAP_FILE_DIR) == false) {
            LOGE("%s mkdir fail!\n", MAP_FILE_DIR);
        }
    }

    std::ofstream fout(navi_map_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", navi_map_file.c_str());
        return false;
    }

    for (const auto &iter : navi_map) {
        fout.write((char *)&iter, sizeof(iter));
    }

    if (!fout) {
        LOGE("Failed to write navi map data to file!");
        return false;
    }

    fout.close();
    return true;
}

/**
 * @brief 保存导航地图到导航地图文件和配置文件
 * @param {string} &map_name 地图名
 * @param {MapParam} &navi_map_info 导航地图信息
 * @param {std::vector<uint8_t>} &navi_map 导航地图数据
 * @return {bool} 是否成功
 */
bool saveNaviMapToFile(const std::string &map_name, const MapParam &navi_map_info, const std::vector<uint8_t> &navi_map) {
    std::string map_name_loc = map_name;

    // 检查导航地图名称
    if (map_name_loc == "") {
        struct tm *local_time = GetSystemLocalTime();
        std::stringstream ss;
        ss << std::put_time(local_time, "%Y-%m-%d_%H-%M-%S"); // 格式为 "年-月-日_时-分-秒"
        map_name_loc = ss.str();
    }

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 写导航地图文件
    std::string navi_map_data_file = map_name_loc + "_navi.map";
    if (!writeNaviMapToFile(navi_map_data_file, navi_map)) {
        LOGE("Failed to write navi map to file!");
        return false;
    }

    // 写导航地图配置文件
    Json::Value config_json;
    std::string map_config_file = map_name_loc + ".json";
    if (!writeNaviMapConfigToFile(map_config_file, navi_map_data_file, navi_map_info)) {
        LOGE("Failed to write config file!");
        return false;
    }

    return true;
}

/**
 * @brief 删除导航地图文件和配置文件
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool deleteNaviMapFromFile(const std::string &map_name) {
    LOGD("Deleting navi map config: %s", map_name.c_str());

    if (map_name == "") {
        LOGE("File name is empty, can't delete!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 删除导航地图
    std::string map_config_file = map_name_loc + ".json";
    Json::Value config_json;
    readFileToJson(map_config_file, config_json); // 先读取当前配置
    std::string navi_map_data_file = config_json["navi_map"]["map"].asString();
    LOGD("Deleting navi map: %s", navi_map_data_file.c_str());

    if (std::filesystem::exists(navi_map_data_file)) {
        if (!std::filesystem::remove_all(navi_map_data_file)) {
            LOGE("Delete navi map failed!");
            return false;
        }
    }

    // 删除导航地图配置
    if (!deleteConfigFromFile(map_config_file, "navi_map")) {
        LOGE("Delete navi map config failed!");
    }

    return true;
}

/**
 * @brief 保存电子桥到文件
 * @param {string} &map_name 电子桥文件名
 * @return {bool} 是否成功
 */
bool saveElecBridgeToFile(const std::string &file_name, std::map<int, std::vector<std::pair<int32_t, int32_t>>> elec_bridges) {
    std::string file_name_loc = file_name;
    LOGD("Saving elec bridge: %d", elec_bridges.size());

    // 检查导航地图名称
    if (file_name_loc == "") {
        struct tm *local_time = GetSystemLocalTime();
        std::stringstream ss;
        ss << std::put_time(local_time, "%Y-%m-%d_%H-%M-%S"); // 格式为 "年-月-日_时-分-秒"
        file_name_loc = ss.str();
    }

    // 检查路径
    if (file_name_loc[0] != '/') {
        file_name_loc = std::string(MAP_FILE_DIR) + '/' + file_name_loc;
    }

    filterBadElecBridgePoint(elec_bridges);

    // 写导航地图配置文件
    Json::Value all_bridges_json;
    for (const auto& oneBridge : elec_bridges) {
        Json::Value bridge;
        bridge["id"] = oneBridge.first;
        
        Json::Value points_array;
        for (const auto& ele : oneBridge.second) {
            Json::Value point;
            point["x"] = ele.first;
            point["y"] = ele.second;
            points_array.append(point);
        }
        bridge["points"] = points_array;
        all_bridges_json.append(bridge);
    }

    Json::Value elec_bridges_json;
    elec_bridges_json["elec_bridges"] = all_bridges_json;

    file_name_loc += ".json";
    LOGD("Saving elec bridge file: %s", file_name_loc.c_str());
    std::ofstream fout;
    fout.open(file_name_loc, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", file_name_loc.c_str());
        return false;
    }
    std::string bridge_str;
    JsoncppParseRead::ParseJsonToString(bridge_str, elec_bridges_json);
    LOGD("save size: %d", bridge_str.size());
    //LOGD("save config: %s", bridge_str.c_str());
    fout.write(bridge_str.c_str(), bridge_str.size());
    fout.close();

    return true;
}

bool loadElecBridgeFromFile(const std::string &file_name,
                           std::map<int, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges) {
    std::string file_name_loc = file_name;

    // 路径处理
    if (file_name_loc[0] != '/') {
        file_name_loc = std::string(MAP_FILE_DIR) + '/' + file_name_loc;
    }

    // 添加.json扩展名
    if (file_name_loc.substr(file_name_loc.find_last_of('.') + 1) != "json") {
        file_name_loc += ".json";
    }

    LOGD("Loading elec bridge: %s", file_name_loc.c_str());
    Json::Value elec_bridge_json;
    if (!readFileToJson(file_name_loc, elec_bridge_json)) {
        LOGE("Failed to read file to json!");
        return false;
    }

    // 检查电子桥节点是否存在
    if (!elec_bridge_json.isMember("elec_bridges")) {
        LOGE("Missing elec_bridges node in config");
        return false;
    }

    std::map<int, std::vector<std::pair<int32_t, int32_t>>> raw_bridges;
    Json::Value bridges_array = elec_bridge_json["elec_bridges"];
    for (const auto& bridge : bridges_array) {
        // 解析电子桥ID
        if (!bridge.isMember("id") || !bridge.isMember("points")) {
            LOGE("Invalid bridge structure");
            continue;
        }
        
        int bridge_id = bridge["id"].asInt();
        std::vector<std::pair<int32_t, int32_t>> points;
        for (const auto& point : bridge["points"]) {
            if (point.isMember("x") && point.isMember("y")) {
                points.emplace_back(point["x"].asInt(), point["y"].asInt());
            }
        }
        raw_bridges[bridge_id] = points;
    }

    filterBadElecBridgePoint(raw_bridges);
    elec_bridges = raw_bridges;

    return true;
}

void filterBadElecBridgePoint(std::map<int, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges) {
    for (auto& oneBridge : elec_bridges) {
        LOGD("filter one elec bridge, id: %d, raw point size:%d", oneBridge.first, oneBridge.second.size());
        std::vector<std::pair<int32_t, int32_t>>& points = oneBridge.second;
        if ((int)points.size() <= 2) {
            for (auto iter = points.begin(); iter!= points.end();) {
                if (iter->first >= 1e6 || iter->second >= 1e6) {
                    LOGD("delete elec bridge point:[%d, %d]", iter->first, iter->second);
                    iter = points.erase(iter);
                } else {
                    iter++;
                }
            }
        } else {
            for (auto iter = points.begin(); iter != points.end();) {
                float minDist = 2000;
                for (auto iter2 = points.begin(); iter2!= points.end(); iter2++) {
                    if (iter != iter2) {
                        float dist = std::sqrt((iter->first - iter2->first) * (iter->first - iter2->first) 
                            + (iter->second - iter2->second) * (iter->second - iter2->second));
                        minDist = std::min(minDist, dist);
                    }
                }

                if (minDist > 1000) {
                    LOGD("filter one elec bridge, delete one point:[%d, %d]", iter->first, iter->second);
                    iter = points.erase(iter);
                } else {
                    iter++;
                }
            }
        } 
        LOGD("filter one elec bridge, id: %d, after point size:%d", oneBridge.first, oneBridge.second.size());
    }
}

// bool deleteElecBridgeFromFile(const std::string &file_name) {
//     return true;
// }

/**
 * @brief 加载区域配置
 * @param {string} &config_file_name 配置文件名
 * @param {vector<Area>} &area_info 区域信息
 * @return {bool} 是否成功
 */
bool loadAreaConfig(const std::string &config_file_name, std::vector<Area> &area_info) {
    Json::Value config_json;
    if (!readFileToJson(config_file_name, config_json)) {
        LOGE("Failed to read file to json!");
        return false;
    }

    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("Map config: %s", config_str.c_str());

    // 加载保存参数
    Json::Value areas_obj = config_json["areas"];
    std::vector<Area>().swap(area_info);
    for (const auto &area_obj : areas_obj) {
        Area area;
        area.area_type = (AreaType)area_obj["area_type"].asInt();
        area.area_id = area_obj["area_id"].asInt();
        area.clean_times = area_obj["clean_times"].asInt();
        area.mow_heading = area_obj["mow_heading"].asInt();
        area.zigzag_gap = area_obj["zigzag_gap"].asInt();
        area.zigzag_max_line_speed = area_obj["zigzag_max_line_speed"].asInt();
        area.zigzag_max_angle_speed = area_obj["zigzag_max_angle_speed"].asInt();

        Json::Value pionts_obj = area_obj["points"];
        for (const auto &piont_obj : pionts_obj) {
            area.points.push_back(std::pair<int32_t, int32_t>(piont_obj[0].asInt(), piont_obj[1].asInt()));
        }
        area_info.push_back(area);
    }

    return true;
}

/**
 * @brief 加载区域信息
 * @param {string} &map_name 地图名
 * @param {vector<Area>} &area_info 区域信息
 * @return {bool} 是否成功
 */
bool loadAreaFromFile(const std::string &map_name, std::vector<Area> &area_info) {
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't load!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 加载区域信息
    std::string map_config_file = map_name_loc + ".json";
    LOGD("Loading area config: %s", map_config_file.c_str());

    if (!loadAreaConfig(map_config_file, area_info)) {
        LOGE("Failed to parse area config loaded from file: %s", map_config_file.c_str());
        return false;
    }

    return true;
}

/**
 * @brief 保存区域配置到配置文件
 * @param {string} &map_config_file 配置文件名
 * @param {vector<Area>} &area_info 区域信息
 * @return {bool} 是否成功
 */
bool writeAreaToFile(const std::string &map_config_file, const std::vector<Area> &area_info) {
    LOGD("Saving area config: %s", map_config_file.c_str());

    Json::Value config_json;
    if (!readFileToJson(map_config_file, config_json)) { // 先读取当前配置
        LOGE("Failed to read file to json!");
        return false;
    }

    Json::Value areas_obj;
    for (unsigned int i = 0; i < area_info.size(); i++) {
        areas_obj[i]["area_type"] = area_info[i].area_type;
        areas_obj[i]["area_id"] = area_info[i].area_id;
        areas_obj[i]["clean_times"] = area_info[i].clean_times;
        areas_obj[i]["mow_heading"] = area_info[i].mow_heading;
        areas_obj[i]["zigzag_gap"] = area_info[i].zigzag_gap;
        areas_obj[i]["zigzag_max_line_speed"] = area_info[i].zigzag_max_line_speed;
        areas_obj[i]["zigzag_max_angle_speed"] = area_info[i].zigzag_max_angle_speed;

        Json::Value pionts_obj;
        for (unsigned int j = 0; j < area_info[i].points.size(); j++) {
            pionts_obj[j][0] = area_info[i].points[j].first;
            pionts_obj[j][1] = area_info[i].points[j].second;
        }
        areas_obj[i]["points"] = pionts_obj;
    }
    config_json["areas"] = areas_obj;

    std::ofstream fout;
    fout.open(map_config_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_config_file.c_str());
        return false;
    }
    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("save size: %d", config_str.size());
    LOGD("save config: %s", config_str.c_str());
    fout.write(config_str.c_str(), config_str.size());

    return true;
}

/**
 * @brief 保存区域信息到配置文件
 * @param {string} &map_name 地图名
 * @param {vector<Area>} &area_info 区域信息
 * @return {bool} 是否成功
 */
bool saveAreaToFile(const std::string &map_name, const std::vector<Area> &area_info) {
    std::string map_name_loc = map_name;

    // 检查地图名称
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't save!");
        return false;
    }

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    std::string map_config_file = map_name_loc + ".json";
    if (!writeAreaToFile(map_config_file, area_info)) {
        LOGE("Failed to Write area!");
        return false;
    }

    return true;
}

/**
 * @brief 删除区域信息
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool deleteAreaFromFile(const std::string &map_name) {
    LOGD("Deleting area: %s", map_name.c_str());

    if (map_name == "") {
        LOGE("File name is empty, can't delete!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 删除区域信息
    std::string map_config_file = map_name_loc + ".json";
    if (!deleteConfigFromFile(map_config_file, "areas")) {
        LOGE("Delete area failed!");
    }

    return true;
}

/**
 * @brief 加载电子桥配置
 * @param {string} &config_file_name 配置文件名
 * @param {vector<ElectronicBridge>} &elec_bridge_info 电子桥信息
 * @return {bool} 是否成功
 */
bool loadElecBridgeConfig(const std::string &config_file_name, std::vector<ElectronicBridge> &elec_bridge_info) {
    Json::Value config_json;
    if (!readFileToJson(config_file_name, config_json)) {
        LOGE("Failed to read file to json!");
        return false;
    }

    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("Map config: %s", config_str.c_str());

    // 加载保存参数
    Json::Value ElecBridges_obj = config_json["elec_bridges"];
    std::vector<ElectronicBridge>().swap(elec_bridge_info);
    for (const auto &ElecBridge_obj : ElecBridges_obj) {
        ElectronicBridge elec_bridge;
        elec_bridge.is_closed = ElecBridge_obj["is_closed"].asBool();
        elec_bridge.path_len = ElecBridge_obj["path_len"].asInt();
        elec_bridge.length = ElecBridge_obj["length"].asFloat();

        Json::Value paths_obj = ElecBridge_obj["path"];
        Point2D point;
        for (const auto &path_obj : paths_obj) {
            point.x = path_obj["x"].asInt();
            point.y = path_obj["y"].asInt();
            point.phi = path_obj["phi"].asInt();
            // point.type = path_obj["type"].asInt();
            elec_bridge.path.push_back(point);
        }
        elec_bridge_info.push_back(elec_bridge);
    }

    return true;
}

/**
 * @brief 加载电子桥信息
 * @param {string} &map_name 地图名
 * @param {vector<ElectronicBridge>} &elec_bridge_info 电子桥信息
 * @return {bool} 是否成功
 */
bool loadElecBridgeFromFile(const std::string &map_name, std::vector<ElectronicBridge> &elec_bridge_info) {
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't load!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 加载电子桥信息
    std::string map_config_file = map_name_loc + ".json";
    LOGD("Loading ElectronicBridge config: %s", map_config_file.c_str());

    if (!loadElecBridgeConfig(map_config_file, elec_bridge_info)) {
        LOGE("Failed to parse ElectronicBridge config loaded from file: %s", map_config_file.c_str());
        return false;
    }

    return true;
}

/**
 * @brief 保存电子桥配置到配置文件
 * @param {string} &map_config_file 配置文件名
 * @param {vector<ElectronicBridge>} &elec_bridge_info 电子桥信息
 * @return {bool} 是否成功
 */
bool writeElecBridgeToFile(const std::string &map_config_file, const std::vector<ElectronicBridge> &elec_bridge_info) {
    LOGD("Saving ElectronicBridge config: %s", map_config_file.c_str());

    Json::Value config_json;
    if (!readFileToJson(map_config_file, config_json)) { // 先读取当前配置
        LOGE("Failed to read file to json!");
        return false;
    }

    Json::Value ElecBridges_obj;
    for (unsigned int i = 0; i < elec_bridge_info.size(); i++) {
        ElecBridges_obj[i]["is_closed"] = elec_bridge_info[i].is_closed;
        ElecBridges_obj[i]["path_len"] = elec_bridge_info[i].path_len;
        ElecBridges_obj[i]["length"] = elec_bridge_info[i].length;

        Json::Value paths_obj;
        for (unsigned int j = 0; j < elec_bridge_info[i].path.size(); j++) {
            paths_obj[j]["x"] = elec_bridge_info[i].path[j].x;
            paths_obj[j]["y"] = elec_bridge_info[i].path[j].y;
            paths_obj[j]["phi"] = elec_bridge_info[i].path[j].phi;
            paths_obj[j]["type"] = elec_bridge_info[i].path[j].type;
        }
        ElecBridges_obj[i]["path"] = paths_obj;
    }
    config_json["elec_bridges"] = ElecBridges_obj;

    std::ofstream fout;
    fout.open(map_config_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_config_file.c_str());
        return false;
    }
    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("save size: %d", config_str.size());
    LOGD("save config: %s", config_str.c_str());
    fout.write(config_str.c_str(), config_str.size());

    return true;
}

/**
 * @brief 保存电子桥信息到配置文件
 * @param {string} &map_name 地图名
 * @param {vector<ElectronicBridge>} &elec_bridge_info 电子桥信息
 * @return {bool} 是否成功
 */
bool saveElecBridgeToFile(const std::string &map_name, const std::vector<ElectronicBridge> &elec_bridge_info) {
    std::string map_name_loc = map_name;

    // 检查地图名称
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't save!");
        return false;
    }

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    std::string map_config_file = map_name_loc + ".json";
    if (!writeElecBridgeToFile(map_config_file, elec_bridge_info)) {
        LOGE("Failed to Write ElectronicBridge!");
        return false;
    }

    return true;
}

/**
 * @brief 删除电子桥信息
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool deleteElecBridgeFromFile(const std::string &map_name) {
    LOGD("Deleting ElectronicBridge: %s", map_name.c_str());

    if (map_name == "") {
        LOGE("File name is empty, can't delete!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 删除电子桥信息
    std::string map_config_file = map_name_loc + ".json";
    if (!deleteConfigFromFile(map_config_file, "elec_bridges")) {
        LOGE("Delete ElectronicBridge failed!");
    }

    return true;
}

/**
 * @brief 加载下桩点配置
 * @param {string} &config_file_name 配置文件名
 * @param {Point2D} &charger_point_info 下桩点信息
 * @return {bool} 是否成功
 */
bool loadChargerPointConfig(const std::string &config_file_name, Point2D &charger_point_info) {
    Json::Value config_json;
    if (!readFileToJson(config_file_name, config_json)) {
        LOGE("Failed to read file to json!");
        return false;
    }

    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("Map config: %s", config_str.c_str());

    // 加载保存参数
    Json::Value charger_point_obj = config_json["charger_point"];
    charger_point_info.x = charger_point_obj["x"].asInt();
    charger_point_info.y = charger_point_obj["y"].asInt();
    charger_point_info.phi = charger_point_obj["phi"].asInt();
    charger_point_info.type = static_cast<ShowPoseType>(charger_point_obj["type"].asInt());

    return true;
}

/**
 * @brief 加载下桩点信息
 * @param {string} &map_name 地图名
 * @param {Point2D} &charger_point_info 下桩点信息
 * @return {bool} 是否成功
 */
bool loadChargerPointFromFile(const std::string &map_name, Point2D &charger_point_info) {
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't load!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 加载下桩点信息
    std::string map_config_file = map_name_loc + ".json";
    LOGD("Loading charger point config: %s", map_config_file.c_str());

    if (!loadChargerPointConfig(map_config_file, charger_point_info)) {
        LOGE("Failed to parse charger point config loaded from file: %s", map_config_file.c_str());
        return false;
    }

    return true;
}

/**
 * @brief 保存下桩点配置到配置文件
 * @param {string} &map_config_file 配置文件名
 * @param {Point2D} &charger_point_info 下桩点信息
 * @return {bool} 是否成功
 */
bool writeChargerPointToFile(const std::string &map_config_file, const Point2D &charger_point_info) {
    LOGD("Saving charger point config: %s", map_config_file.c_str());

    Json::Value config_json;
    if (!readFileToJson(map_config_file, config_json)) { // 先读取当前配置
        LOGE("Failed to read file to json!");
        return false;
    }

    Json::Value charger_point_obj;
    charger_point_obj["x"] = charger_point_info.x;
    charger_point_obj["y"] = charger_point_info.y;
    charger_point_obj["phi"] = charger_point_info.phi;
    charger_point_obj["type"] = charger_point_info.type;
    config_json["charger_point"] = charger_point_obj;

    std::ofstream fout;
    fout.open(map_config_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_config_file.c_str());
        return false;
    }
    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    LOGD("save size: %d", config_str.size());
    LOGD("save config: %s", config_str.c_str());
    fout.write(config_str.c_str(), config_str.size());

    return true;
}

/**
 * @brief 保存下桩点信息到配置文件
 * @param {string} &map_name 地图名
 * @param {Point2D} &charger_point_info 下桩点信息
 * @return {bool} 是否成功
 */
bool saveChargerPointToFile(const std::string &map_name, const Point2D &charger_point_info) {
    std::string map_name_loc = map_name;

    // 检查地图名称
    if (map_name.empty()) {
        LOGE("Map file name is empty, can't save!");
        return false;
    }

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    std::string map_config_file = map_name_loc + ".json";
    if (!writeChargerPointToFile(map_config_file, charger_point_info)) {
        LOGE("Failed to Write charger point!");
        return false;
    }

    return true;
}

/**
 * @brief 删除下桩点信息
 * @param {string} &map_name 地图名
 * @return {bool} 是否成功
 */
bool deleteChargerPointFromFile(const std::string &map_name) {
    LOGD("Deleting charger point: %s", map_name.c_str());

    if (map_name == "") {
        LOGE("File name is empty, can't delete!");
        return false;
    }

    std::string map_name_loc = map_name;

    // 检查路径
    if (map_name_loc[0] != '/') {
        map_name_loc = std::string(MAP_FILE_DIR) + '/' + map_name_loc;
    }

    // 删除下桩点信息
    std::string map_config_file = map_name_loc + ".json";
    if (!deleteConfigFromFile(map_config_file, "charger_point")) {
        LOGE("Delete charger point failed!");
    }

    return true;
}

} // namespace NaviNaviNaviNaviNavinavi_map_manager
