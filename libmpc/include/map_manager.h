#pragma once

#include <stdint.h>
#include <string>
#include <vector>
#include "occupancy_msg.h"

namespace map_manager {

bool loadMapFromFile(const std::string &map_file_name, perception_map::GridMapInfo &map_info, std::vector<perception_map::OccupancyGrid> &map);
bool saveMapToFile(const std::string &map_file_name, const perception_map::GridMapInfo &map_info, const std::vector<perception_map::OccupancyGrid> &map);
bool deleteMapFromFile(const std::string &map_file_name);

} // namespace map_manager
