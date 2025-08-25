#include "multiple_map_manager.h"
#include "file_utils.h"
#include "system_utils.h"
#include "string_utils.h"
#include "ld_log.h"
#include "date_time.h"
#include "shm_navi_map.h"
#include "default_config.h"
#include "md5.h"
#include <vector>

#define PACK_MAP_DIR "/tmp/pack_map_tmp/"

MultipleMapManager* MultipleMapManager::mInstance = nullptr;

MultipleMapManager* MultipleMapManager::Instance()
{
    if (mInstance == nullptr) {
        mInstance = new MultipleMapManager();
    }
    return mInstance;
}

MultipleMapManager::MultipleMapManager()
{
    if (!FileUtils::FileDirExists(MULTI_MAP_DIR)) {
        FileUtils::CreateDir(MULTI_MAP_DIR);
    }

    Json::Value map_list(Json::arrayValue); // 使用数组存储所有地图
    maps_info_json_["map_list"] = map_list;

    LoadMapsInfo(MULTI_MAP_DIR);
    Json::Value sn_json; 
    if (!JsoncppParseRead::ReadFileToJson(MACHINE_INFO_FILE, sn_json)) {
        LOGE("Parse Json file fail:%s", MACHINE_INFO_FILE);
    }
    if (sn_json.isMember("sn") && sn_json["sn"].isString()) {
        sn_str_ = sn_json["sn"].asString();
    }
    CheckMaps(MULTI_MAP_DIR);
}

MultipleMapManager::~MultipleMapManager()
{
  
}

bool MultipleMapManager::LoadMapsInfo(const std::string& path) {
    if (path.empty()) {
        return false;
    }
    std::lock_guard<std::mutex> lock(maps_info_mutex_);

    std::string maps_info_file = path + "/map_list.json";
    Json::Value read_map_json;
    bool result              = JsoncppParseRead::ReadFileToJson(maps_info_file, read_map_json);
    if (!result) {
        return false;
    }

    LOGD("maps_info_json_:%s", read_map_json.toStyledString().c_str());
    if (!maps_info_json_.isMember("map_list") || !maps_info_json_["map_list"].isArray()) {
        LOGE("Invalid maps info file structure: %s", maps_info_file.c_str());
        return false;
    }
    maps_info_json_ = read_map_json;

    maps_.clear();
    for(uint32_t i = 0; i < maps_info_json_["map_list"].size(); i++) {
        // TODO,这里json的合法性
        PackMapInfo pack_map_info = PackMapInfo(maps_info_json_["map_list"][i]);
        if (pack_map_info.id < 0) {
            LOGW("wrong id");
            continue;
        }
        maps_[pack_map_info.id] = pack_map_info;
    }
    return true;
}

void MultipleMapManager::SaveMapsInfoToFile(const std::string path)
{
    if (path.empty()) {
        return;
    }

    std::string file_path = path + "/map_list.json";
    LOGD("Save maps info:%s", maps_info_json_.toStyledString().c_str());
    FileUtils::WriteBinaryFile(file_path.c_str(), maps_info_json_.toStyledString().c_str(), maps_info_json_.toStyledString().size());
    //ZmqMgr->PostEvent(EID_I_LOCAL_MULTI_MAP_CHANGE, "local multi map change");
}


bool MultipleMapManager::ResetMaps(const std::string path)
{
    if (path.empty()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(maps_info_mutex_);

    if (FileUtils::FileDirExists(path.c_str())) {
        std::string cmd = StringUtils::format("rm -r %s/*", path.c_str());
        LOGD("Excute cmd:%s", cmd.c_str());
        system(cmd.c_str());
    }
    //ZmqMgr->PostEvent(EID_I_LOCAL_MULTI_MAP_CHANGE, "local multi map change");
    std::string filePath = path + "/map_list.json";

    const char mapsJson[] = "{\"map_list\":[]}";
    FileUtils::WriteBinaryFile(filePath.c_str(), mapsJson, strlen(mapsJson));

    Json::Value empty_json(Json::objectValue);
    maps_info_json_ = empty_json;

    LOGD("Reset Maps Done.");
    return true;
}

int MultipleMapManager::PackCurrentMap(std::string &file_path, int id) {
    int ret = -1;
    if (!SHM_NAVIMAP->ExistRemoteMap()) {
        LOGW("Pack map no map in machine");
        return -1;
    }
    uint8_t map_count  = GetMapsCount();
    int target_id = id;
    if (target_id  == -1) {
        target_id  = map_count;
    } else {
        if (target_id >= map_count) {
            LOGD("Illegl map id, pack map id:%d >= map count :%d", target_id, map_count);
            return -2;
        }
    }
    pack_map_info_.id = target_id;

    std::ostringstream oss;
    oss << "map_" << sn_str_ << "_" << target_id;
    std::string map_file_name = oss.str();
    file_path = PACK_MAP_DIR + map_file_name;
    pack_map_info_.map_file_name = map_file_name;
    // 调用打包地图脚本
    std::string pack_map_cmd = StringUtils::format("sh %s %s  %s", SAVE_MULTI_MAP_FILE, PACK_MAP_DIR, map_file_name.c_str());
    int pack_ret = SystemUtils::system_ex(pack_map_cmd.c_str());
    if (pack_ret >= 0) {
        LOGD("map %d pack successfull!", target_id);
        ret = 0;
    } else {
        LOGD("map %d pack fail, pack ret:%d!", target_id, pack_ret);
        ret = -3;
    }
    return ret;
}


int MultipleMapManager::SaveCurrentMap() {
    std::lock_guard<std::mutex> lock(maps_info_mutex_);

    if (pack_map_info_.id == -1) {
        LOGE("No map packed!");
        return -1;
    }

    pack_map_info_.time_stamp = (int32_t)GetSystemTickSec();

    std::string map_file_name = PACK_MAP_DIR + pack_map_info_.map_file_name;
    if (!FileUtils::FileExist(map_file_name)) {
        LOGE("Map file not exist:%s", map_file_name.c_str());
        return -2;
    }

    pack_map_info_.map_id = std::to_string(SHM_NAVIMAP->GetRemoteMapId());

    MD5 md5;
    char *md5out = md5.digestFile(map_file_name.c_str());
    pack_map_info_.md5 = md5out;
    std::string cmd = StringUtils::format("cp  %s %s && sync", map_file_name.c_str(), MULTI_MAP_DIR);
    int ret = SystemUtils::system_ex(cmd.c_str());
    if (ret == 0) {
        maps_[pack_map_info_.id] = pack_map_info_;
        UpdateMapsInfo();
        LOGD("Multiap %s save success", map_file_name.c_str());
        return 0;
    } else {
        LOGD("Multiap %s save fail file", map_file_name.c_str());
        return -3;
    }
    return 0;
}

int MultipleMapManager::DeleteMap(uint8_t id)
{
    std::lock_guard<std::mutex> lock(maps_info_mutex_);
    
    // 检查地图 ID 是否存在
    if (maps_.find(id) == maps_.end()) {
        LOGW("Map ID %d not found!", id);
        return -1;
    }

    std::string map_file_name;
    map_file_name = maps_[id].map_file_name;
    std::string map_file_path = MULTI_MAP_DIR + map_file_name;
    if (!FileUtils::FileDirExists(map_file_path.c_str())) {
        LOGD("File not exist %s", map_file_path.c_str());
        return -2;
    }

    maps_.erase(id);
    UpdateMapsInfo();
    // 删除地图文件
    FileUtils::RemoveFile(map_file_path);
    return 0;
}

int MultipleMapManager::LoadMap(uint8_t id)
{
    int ret = -1;

    std::lock_guard<std::mutex> lock(maps_info_mutex_);
    // 检查地图 ID 是否存在
    if (maps_.find(id) == maps_.end()) {
        LOGW("Map ID %d not found!", id);
        return -1;
    }
    std::string map_file_name;
    map_file_name = maps_[id].map_file_name;
    std::string map_file_path = MULTI_MAP_DIR + map_file_name;
    if (!FileUtils::FileDirExists(map_file_path.c_str())) {
        LOGD("File not exist %s", map_file_path.c_str());
        return -2;
    }
    
    // 调用还原地图脚本
    std::string recover_map_cmd = StringUtils::format("sh %s %s", RECOVER_MAP_FILE, map_file_path.c_str());
    int recover_ret = SystemUtils::system_ex(recover_map_cmd.c_str());
    if (recover_ret == 0) {
        LOGD("map %s recover successfull!", map_file_path.c_str());
        ret = 0;
    } else {
        LOGD("map %s recover fail, recover ret:%d!", map_file_path.c_str(), recover_ret);
        ret = recover_ret;
    }
    return ret;
}

uint8_t MultipleMapManager::GetMapsCount() {
    return maps_.size();
}

Json::Value MultipleMapManager::GetMultipleMapInfo()
{
    std::lock_guard<std::mutex> lock(maps_info_mutex_);
    return maps_info_json_;
}



/**
 * @brief 根据多地图信息检测当前未被索引的地图数据目录，并清除，调用该函数前请务必先调用LoadMapsFromFilePath()
 * 
 * @param path 
 * @return true 
 * @return false 
 */
bool MultipleMapManager::CheckMaps(std::string path)
{
    if (path.empty()) {
        return false;
    }

    std::string filePath = path + "/map_list.json";
    return true;
}

void MultipleMapManager::UpdateMapsInfo() {
    Json::Value map_list(Json::arrayValue); // 使用数组存储所有地图
    int index = 0;
    std::map<int, PackMapInfo> new_maps;
    for (auto& [id, map_info] : maps_) {
        map_info.id  = index;
        new_maps[index] = map_info;
        index++;
        Json::Value entry = map_info.toJson();
        map_list.append(entry);     // 添加到数组
    }
    maps_ = new_maps;
    maps_info_json_["map_list"] = map_list;
    SaveMapsInfoToFile(MULTI_MAP_DIR);
}

int MultipleMapManager::ParaseMap(uint8_t id) {
    std::lock_guard<std::mutex> lock(maps_info_mutex_);
    // 检查地图 ID 是否存在
    if (maps_.find(id) == maps_.end()) {
        LOGW("Map ID %d not found!", id);
        return -1;
    }

    std::string map_file_name;
    map_file_name = maps_[id].map_file_name;
    std::string map_file_path = MULTI_MAP_DIR + map_file_name;
    if (!FileUtils::FileDirExists(map_file_path.c_str())) {
        LOGD("File not exist %s", map_file_path.c_str());
        return -2;
    }

    std::string map_temp_dir = "/tmp/unpack_map_tmp";
    if (FileUtils::FileDirExists(map_temp_dir.c_str()) == false) {
        if(FileUtils::CreateDir(map_temp_dir.c_str()) == false) {
            return -3;
        }
    }

    // 调用还原地图脚本
    char command[512] = {0};
    snprintf(command, sizeof(command), "cd %s && tar -zxvf %s -C %s", MULTI_MAP_DIR, map_file_path.c_str(), map_temp_dir.c_str());
    LOGD("%s", command);
    system(command);

    return 0;
}

bool MultipleMapManager::CheckMapId(uint8_t id) {
    std::lock_guard<std::mutex> lock(maps_info_mutex_);
    // 检查地图 ID 是否存在
    if (maps_.find(id) == maps_.end()) {
        LOGW("Map ID %d not found!", id);
        return false;
    }

    std::string back_map_id;
    back_map_id = maps_[id].map_id;

    if (SHM_NAVIMAP->ExistRemoteMap()) {
        // TODO:获取id之前判断地图是否存在，导航删图没有清除mapid
        uint64_t map_id = SHM_NAVIMAP->GetRemoteMapId();
        std::string map_id_str = std::to_string(map_id);
        LOGD("back_map_id:%s, map_id_str:%s", back_map_id.c_str(), map_id_str.c_str());

        if (back_map_id == map_id_str) {
            LOGD("same");
            return true;
        }
    }

    return false;
}