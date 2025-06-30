
#pragma once

#include "jsoncpp/json/json.h"
#include "jsoncpp/jsonparse.h"
#include <mutex>
#include <stdio.h>

#define MULTI_MAP_MANAGER MultipleMapManager::Instance()

struct PackMapInfo {
    int id = -1;
    uint64_t time_stamp = 0;
    std::string map_id;
    std::string map_file_name;
    std::string md5;
    PackMapInfo() {
    }
    PackMapInfo(const Json::Value & map_info_json) {
        id = map_info_json.get("id", -1).asInt();
        time_stamp = map_info_json.get("time_stamp", 0).asUInt64();
        map_id = map_info_json["map_id"].asString();
        map_file_name = map_info_json["map_file_name"].asString();
        md5 = map_info_json["md5"].asString();
    }
    Json::Value toJson() const {
        Json::Value json;
        json["id"] = id;
        json["time_stamp"] = static_cast<Json::UInt64>(time_stamp);
        json["map_id"] = map_id;
        json["map_file_name"] = map_file_name;
        json["md5"] = md5;
        return json;
    }
};

class MultipleMapManager
{
public:
    static MultipleMapManager* Instance();
    MultipleMapManager(const MultipleMapManager&) = delete;
    MultipleMapManager& operator=(const MultipleMapManager&) = delete;
    bool LoadMapsInfo(const std::string &path);
    void SaveMapsInfoToFile(const std::string path);
    bool ResetMaps(const std::string path);
    /**
     * @brief 获取本地多地图张数
     * 
     * @return uint8_t
     */
    uint8_t GetMapsCount();
    /**
     * @brief 
     * 
     * @param file 
     * @param id -1，保存新地图调用 
     * @return true 
     * @return false 
     */
    int PackCurrentMap(std::string &file, int id = -1);
    int SaveCurrentMap();
    int DeleteMap(uint8_t id);
    int LoadMap(uint8_t id);
    Json::Value GetMultipleMapInfo();

    /**
     * @brief 解析备份地图到临时目录
     * 
     * @param id 
     * @return int 
     */
    int ParaseMap(uint8_t id = 0);

    /**
     * @brief 校验当前map_id与还原map_id是否相同
     * 
     * @param id 
     * @return true 
     * @return false 
     */
    bool CheckMapId(uint8_t id = 0);
private:
    void UpdateMapsInfo();
    bool CheckMaps(std::string path);
private:
    static MultipleMapManager* mInstance;
    MultipleMapManager();
    ~MultipleMapManager();
    PackMapInfo pack_map_info_;
    std::map<int, PackMapInfo> maps_;
    std::string sn_str_;
    Json::Value maps_info_json_;
    std::mutex maps_info_mutex_;
};
