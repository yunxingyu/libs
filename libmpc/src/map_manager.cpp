#include "map_manager.h"
#include "date_time.h"
#include "default_config.h"
#include "file_utils.h"
#include "jsoncpp/jsonparse.h"
#include "ld_log.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <stdio.h>
#include <string>
#include <vector>

namespace map_manager {

/**
 * @brief 加载地图配置
 * @param {string} &config_file_name 配置文件名
 * @param {GridMapInfo} &map_info 地图信息
 * @return {bool} 是否成功
 */
bool loadMapConfig(const std::string &config_file_name, perception_map::GridMapInfo &map_info) {
    std::ifstream fin(config_file_name, std::ios::binary);

    if (!fin.is_open()) {
        LOGE("Failed to open file: %s", config_file_name.c_str());
        return false;
    }

    std::stringstream buffer;
    buffer << fin.rdbuf();
    std::string json_str = buffer.str();
    fin.close();

    Json::Reader reader;
    Json::Value config_json;
    if (!reader.parse(json_str, config_json)) {
        LOGE("Failed to parse json: %s", reader.getFormatedErrorMessages());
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
 * @param {string} &map_file_name 地图文件名
 * @param {vector<perception_map::OccupancyGrid>} &map 地图数据
 * @return {bool} 是否成功
 */
bool loadMap(const std::string &map_file_name, std::vector<perception_map::OccupancyGrid> &map) {
    std::ifstream fin(map_file_name, std::ios::binary);

    if (!fin.is_open()) {
        LOGE("Failed to open file: %s", map_file_name.c_str());
        return false;
    }

    perception_map::OccupancyGrid grid;
    while (!fin.eof()) {
        fin.read((char *)&grid.obstacles_, sizeof(grid.obstacles_));
        fin.read((char *)&grid.slop_, sizeof(grid.slop_));
        map.push_back(grid);
    }

    fin.close();

    return true;
}

/**
 * @brief 加载地图配置和地图数据
 * @param {string} &map_file_name 地图文件名
 * @param {GridMapInfo} &map_info 地图信息
 * @param {vector<perception_map::OccupancyGrid>} &map 地图数据
 * @return {bool} 是否成功
 */
bool loadMapFromFile(const std::string &map_file_name, perception_map::GridMapInfo &map_info, std::vector<perception_map::OccupancyGrid> &map) {
    if (map_file_name.empty()) {
        LOGE("Config file name is empty, can't load!");
        return false;
    }

    std::string map_file_name_loc = map_file_name;

    // 检查路径
    if (map_file_name_loc[0] != '/') {
        map_file_name_loc = std::string(MAP_FILE_DIR) + '/' + map_file_name_loc;
    }
    
    // 加载地图配置
    std::string map_meta_data_file = map_file_name_loc + ".json";
    LOGD("Loading map config: %s", map_meta_data_file.c_str());

    if (!loadMapConfig(map_meta_data_file, map_info)) {
        LOGE("Failed to parse map config loaded from file: %s", map_meta_data_file.c_str());
        return false;
    }

    // 加载地图
    std::string map_data_file = map_file_name_loc + ".map";
    LOGD("Loading map: %s", map_data_file.c_str());

    if (!loadMap(map_data_file, map)) {
        LOGE("Failed to load map file: %s", map_data_file.c_str());
        return false;
    }

    return true;
}

/**
 * @brief 修改或者创建配置文件
 * @param {string} &map_file_name 地图文件名
 * @param {GridMapInfo} &map_info 地图信息
 * @return {bool} 是否成功
 */
bool modifyOrCreatConfigFile(const std::string &map_file_name, const perception_map::GridMapInfo &map_info) {
    Json::Value config_json;
    std::string map_meta_data_file = map_file_name + ".json";
    LOGD("Saving map config: %s", map_meta_data_file.c_str());

    JsoncppParseRead::ReadFileToJson(map_meta_data_file, config_json); // 先读取当前配置
    config_json["stepLength"] = map_info.stepLength_;
    config_json["width"] = map_info.width_;
    config_json["height"] = map_info.height_;
    config_json["maxsize"] = map_info.maxsize_;
    Json::Value map_left_top_json;
    map_left_top_json["x"] = map_info.mapLeftTop_.x;
    map_left_top_json["y"] = map_info.mapLeftTop_.y;
    config_json["mapLeftTop"] = map_left_top_json;

    std::ofstream fout;
    fout.open(map_meta_data_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_meta_data_file.c_str());
        return false;
    }
    std::string config_str;
    JsoncppParseRead::ParseJsonToString(config_str, config_json);
    fout.write(config_str.c_str(), config_str.size());

    return true;
}

/**
 * @brief 保存地图数据到地图文件
 * @param {string} &map_file_name 地图信息
 * @param {vector<perception_map::OccupancyGrid>} map 地图数据
 * @return {bool} 是否成功
 */
bool writeMapToFile(const std::string &map_file_name, const std::vector<perception_map::OccupancyGrid>& map) {
    // 检测目录是否存在
    if (FileUtils::FileDirExists(MAP_FILE_DIR) == false) {
        if (FileUtils::CreateDir(MAP_FILE_DIR) == false) {
            LOGE("%s mkdir fail!\n", MAP_FILE_DIR);
        }
    }

    std::string map_data_file = map_file_name + ".map";
    LOGD("Saving map: %s", map_data_file.c_str());

    std::ofstream fout(map_data_file, std::ios::binary);
    if (!fout.is_open()) {
        LOGE("Failed to open file: %s", map_data_file.c_str());
        return false;
    }

    for (auto iter: map)  {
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
 * @param {string} &map_file_name 地图文件名
 * @param {GridMapInfo} &map_info 地图信息
 * @param {vector<perception_map::OccupancyGrid>} &map 地图数据
 * @return {bool} 是否成功
 */
bool saveMapToFile(const std::string &map_file_name, const perception_map::GridMapInfo &map_info, const std::vector<perception_map::OccupancyGrid> &map) {
    std::string map_file_name_loc = map_file_name;

    // 检查地图名称
    if (map_file_name_loc == "") {
        struct tm *local_time = GetSystemLocalTime();
        std::stringstream ss;
        ss << std::put_time(local_time, "%Y-%m-%d_%H-%M-%S"); // 格式为 "年-月-日_时-分-秒"
        map_file_name_loc = "map_" + ss.str();
    }

    // 检查路径
    if (map_file_name_loc[0] != '/') {
        map_file_name_loc = std::string(MAP_FILE_DIR) + '/' + map_file_name_loc;
    }

    writeMapToFile(map_file_name_loc, map);
    modifyOrCreatConfigFile(map_file_name_loc, map_info);

    return true;
}

/**
 * @brief 删除地图文件和配置文件
 * @param {string} &map_file_name 地图文件名
 * @return {bool} 是否成功
 */
bool deleteMapFromFile(const std::string &map_file_name) {
    LOGD("Delete map: %s", map_file_name.c_str());

    if (map_file_name == "") {
        LOGE("File name is empty, can't delete!");
        return false;
    }

    std::string map_file_name_loc = map_file_name;

    // 检查路径
    if (map_file_name_loc[0] != '/') {
        map_file_name_loc = std::string(MAP_FILE_DIR) + '/' + map_file_name_loc;
    }

    std::string map_meta_data_file = map_file_name_loc + ".json";
    if (std::filesystem::exists(map_meta_data_file)) {
        if (!std::filesystem::remove_all(map_meta_data_file)) {
            LOGE("Delete map config failed!");
            return false;
        }
    }

    std::string map_data_file = map_file_name_loc + ".map";
    if (std::filesystem::exists(map_data_file)) {
        if (!std::filesystem::remove_all(map_data_file)) {
            LOGE("Delete map failed!");
            return false;
        }
    }

    return true;
}

} // namespace map_manager
