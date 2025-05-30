#pragma once

#include "map_data.h"
#include "navi_stat.h"
#include "occupancy_msg.h"
#include <stdint.h>
#include <string>
#include <vector>
#include <map>

namespace map_manager {

bool getMapList(std::vector<std::string> &map_files_list);
bool isMapExist(const std::string &map_name);
bool getDefaultMapName(std::string &map_name);
bool setDefaultMapName(const std::string &map_name);
bool loadMapFromFile(const std::string &map_file_name, perception_map::GridMapInfo &map_info, std::vector<perception_map::OccupancyGrid> &map);
bool saveMapToFile(const std::string &map_file_name, const perception_map::GridMapInfo &map_info, const std::vector<perception_map::OccupancyGrid> &map);
bool deleteMapFromFile(const std::string &map_file_name);
bool loadNaviMapFromFile(const std::string &map_file_name, MapParam &navi_map_info, std::vector<uint8_t> &navi_map);
bool saveNaviMapToFile(const std::string &map_file_name, const MapParam &navi_map_info, const std::vector<uint8_t> &navi_map);
bool deleteNaviMapFromFile(const std::string &map_file_name);
bool saveElecBridgeToFile(const std::string &file_name, std::map<int, std::vector<std::pair<int32_t, int32_t>>> elec_bridges);
bool loadElecBridgeFromFile(const std::string &file_name, std::map<int, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges);
void filterBadElecBridgePoint(std::map<int, std::vector<std::pair<int32_t, int32_t>>>& elec_bridges);
//bool deleteElecBridgeFromFile(const std::string &file_name);

bool loadAreaFromFile(const std::string &map_file_name, std::vector<Area> &area_info);
bool saveAreaToFile(const std::string &map_file_name, const std::vector<Area> &area_info);
bool deleteAreaFromFile(const std::string &map_file_name);
bool loadElecBridgeFromFile(const std::string &map_file_name, std::vector<ElectronicBridge> &elec_bridge_info);
bool saveElecBridgeToFile(const std::string &map_file_name, const std::vector<ElectronicBridge> &elec_bridge_info);
bool deleteElecBridgeFromFile(const std::string &map_file_name);
bool loadChargerPointFromFile(const std::string &map_name, Point2D &charger_point_info);
bool saveChargerPointToFile(const std::string &map_name, const Point2D &charger_point_info);
bool deleteChargerPointFromFile(const std::string &map_name);

} // namespace map_manager
