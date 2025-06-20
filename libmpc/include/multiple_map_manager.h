
#pragma once

#include "jsoncpp/json/json.h"
#include "jsoncpp/jsonparse.h"
#include <mutex>
#include <stdio.h>

#define MULTI_MAP_MANAGER MultipleMapManager::Instance()

struct PackMapInfo {
    int id;
    uint64_t time_stamp;
    std::string map_id;
    std::string map_file_name;
    std::string md5;
    PackMapInfo() {
        id = -1;
        time_stamp = 0;
    }
    
    Json::Value toJson() const {
        Json::Value Json;
        return Json;
    }
};

class MultipleMapManager
{
public:
    static MultipleMapManager* Instance();
    MultipleMapManager(const MultipleMapManager&) = delete;
    MultipleMapManager& operator=(const MultipleMapManager&) = delete;
    bool LoadMapsInfo(const std::string path);
    void SaveMapsInfoToFile(const std::string path);
    void ResetMapsInfoJson(Json::Value& inJson);
    bool ResetMaps(const std::string path);
    /**
     * @brief 获取本地多地图张数
     * 
     * @return uint8_t
     */
    uint8_t GetMapsNum();
    /**
     * @brief 
     * 
     * @param file 
     * @param id -1，保存新地图调用 
     * @return true 
     * @return false 
     */
    bool PackCurrentMap(std::string &file, int id = -1);
    int SaveCurrentMap();
    int DeleteMap(uint8_t id);
    bool LoadMap(uint8_t id) const;
    Json::Value GetMultipleMapInfo() const;
private:
    void UpdateMapsInfo();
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
