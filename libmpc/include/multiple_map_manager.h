
#pragma once

#include "jsoncpp/json/json.h"
#include "jsoncpp/jsonparse.h"
#include <mutex>
#include <stdio.h>

#define MULTI_MAP_MANAGER MultipleMapManager::Instance()

class MultipleMapManager
{
public:
    static MultipleMapManager* Instance();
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
    bool SaveCurrentMap();
    bool DeleteMap(uint8_t id);
    bool LoadMap(uint8_t id) const;
    Json::Value GetMultipleMapInfo() const;
private:
    static MultipleMapManager* mInstance;
    MultipleMapManager();
    ~MultipleMapManager();
    Json::Value maps_info_json_;
    std::mutex maps_info_mutex_;
};
