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
    // mMapsInfoJson.clear();
    // mMapsJson.clear();
    // if (!FileDirectoryExists(CLEANPACK_RECORDS_MAPS_DIR)) {
    //     CreateFileDirectory(CLEANPACK_RECORDS_MAPS_DIR);
    // }
    LoadMapsInfo(MULTI_MAP_DIR);
    Json::Value sn_json; 
    if (JsoncppParseRead::ReadFileToJson(MACHINE_INFO_FILE, sn_json)) {
        LOGE("Parse Json file fail:%s", MACHINE_INFO_FILE);
    }
    if (sn_json.isMember("sn") && sn_json["sn"].isString()) {
        sn_str_ = sn_json["sn"].asString();
    }
    // CheckMaps();
}

MultipleMapManager::~MultipleMapManager()
{
    // mMapsInfoJson.clear();
    // mMapsJson.clear();
}

bool MultipleMapManager::LoadMapsInfo(const std::string path) {
    if (path.empty()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(maps_info_mutex_);

    Json::Value maps_info_json;
    std::string maps_info_file = path + "/map_list.json";
    bool result              = JsoncppParseRead::ReadFileToJson(maps_info_file, maps_info_json);
    if (!result) {
        return false;
    }
    LOGD("maps_info_json:%s", maps_info_json.toStyledString().c_str());

    ResetMapsInfoJson(maps_info_json);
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

void MultipleMapManager::ResetMapsInfoJson(Json::Value& inJson)
{
    if (inJson.isObject() == false) {
        LOGW("Input json is not a object");
        return;
    }

    maps_info_json_ = std::move(inJson);

}

bool MultipleMapManager::ResetMaps(const std::string path)
{
    if (path.empty()) {
        return false;
    }

    //std::lock_guard<std::mutex> lock(mMapsInfoJsonMutex);

    if (FileUtils::FileDirExists(path.c_str())) {
        std::string cmd = StringUtils::format("rm -r %s/*", path.c_str());
        LOGD("Excute cmd:%s", cmd.c_str());
        system(cmd.c_str());
    }
    //ZmqMgr->PostEvent(EID_I_LOCAL_MULTI_MAP_CHANGE, "local multi map change");
    std::string filePath = path + "/map_list.json";

    const char mapsJson[] = "{\"maps\":[]}";
    FileUtils::WriteBinaryFile(filePath.c_str(), mapsJson, strlen(mapsJson));

    Json::Value empty_json(Json::objectValue);
    ResetMapsInfoJson(empty_json);

    LOGD("Reset Maps Done.");
    return true;
}

bool MultipleMapManager::PackCurrentMap(std::string &file, int id) {
    bool ret = false;
    if (!SHM_NAVIMAP->ExistRemoteMap()) {
        LOGW("No map in machine");
        return ret;
    }
    uint8_t map_num = GetMapsNum();
    int pack_id = 1;
    if (id == -1) {
        pack_id = map_num;
    } else {
        if (id > (map_num -1)) {
            LOGD("Illegl map id, pack map id:%d > map num :%d", id, map_num -1);
            return ret;
        }
        pack_id = id;
    }
    pack_map_info_.id = pack_id;
    // 调用打包地图脚本
    std::string pack_cmd_map = StringUtils::format("sh %s  %s" SAVE_MULTI_MAP_FILE, PACK_MAP_DIR, );
    uint64_t save_start_time = NowMs();
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "sh %s", SAVE_MULTI_MAP_FILE);
    int pack_ret = system(cmd);
    LOGD("Do cmd:%s, cost time:%d", cmd, NowMs() - save_start_time);
    if (pack_ret == 0) {
        LOGD("map %d pack successfull!", pack_id);
        ret = true;
    } else {
        LOGD("map %d pack fail, pack ret:%d!", pack_id, pack_ret);
        ret = false;
    }
    return ret;
}


int MultipleMapManager::SaveCurrentMap() {
    std::lock_guard<std::mutex> lock(maps_info_mutex_);

    if (pack_map_info_.id == -1) {
        LOGE("No map packed!");
        return -1;
    }

    pack_map_info_.time_stamp = NowMs();

    std::string map_file_name = PACK_MAP_DIR + pack_map_info_.map_file_name;
    if (!FileUtils::FileExist(map_file_name)) {
        LOGE("Map file not exist:%s", map_file_name.c_str());
        return -2;
    }

    MD5 md5;
    char *md5out = md5.digestFile(map_file_name.c_str());
    pack_map_info_.md5 = md5out;
    std::string cmd = StringUtils::format("cp  %s %s && sync", map_file_name.c_str(), MULTI_MAP_DIR);
    int ret = system_ex(cmd.c_str());
    if (ret >= 0) {
        maps_[pack_map_info_.id] = pack_map_info_;
        UpdateMapsInfo();
        LOGD("Multiap %s save success", file_name.c_str());
        return 0;
    } else {
        LOGD("Multiap %s save fail file", file_name.c_str());
        return -3;
    }
    return 0;
}

int MultipleMapManager::DeleteMap(uint8_t id)
{
    uint8_t map_num = GetMapsNum();
    if (id > (map_num -1)) {
        LOGD("Illegl map id, delete map id:%d > map num :%d", id, map_num -1);
        return 1;
    }
    maps_.erase(id);
    UpdateMapsInfo();
    return 0;
}

bool MultipleMapManager::LoadMap(uint8_t id) const
{
    // std::lock_guard<std::mutex> lock(mMapsInfoJsonMutex);

    // if (mapId == 0) {
    //     GetCurrentMapId(mapId);
    // }

    // std::string dirPath = StringUtils::format("%s/%llu/", CLEANPACK_RECORDS_MAPS_DIR, mapId);

    // for (uint32_t index = 0; index < mMapsJson.size(); index++) {
    //     if (mMapsJson[index]["mapId"].asUInt64() == mapId) {
    //         //remove backmap
    //         if (FileDirectoryExists(dirPath)) {
    //             std::string cmd = StringUtils::format("rm -r %s", dirPath.c_str());
    //             system_ex(cmd.c_str());
    //         }

    //         // update MapsJson to MapsJson.json
    //         Json::Value deletaJson;
    //         mMapsJson.removeIndex(index, &deletaJson);
    //         LOGD("mMapsJson:%s", mMapsJson.toStyledString().c_str());
    //         SaveMapsInfoToFile();
    //         return true;
    //     }
    // }
    return false;
}



// bool MultipleMapManager::FindMapIsExistFromMapId(uint64_t mapId)
// {
//     std::lock_guard<std::mutex> lock(mMapsInfoJsonMutex);

//     for (uint32_t index = 0; index < mMapsJson.size(); index++) {
//         if (mMapsJson[index]["mapId"].asUInt64() == mapId) {
//             return true;
//         }
//     }
//     return false;
// }

uint8_t MultipleMapManager::GetMapsNum() {
    uint8_t map_num = 0;
    return map_num;
}

Json::Value MultipleMapManager::GetMultipleMapInfo() const
{
    // std::lock_guard<std::mutex> lock(mMapsInfoJsonMutex);
    // Json::Value mapsInfoJson;
    // mapsInfoJson["maps"] = Json::Value(Json::arrayValue);

    // for (uint32_t index = 0; index < mMapsJson.size(); index++) {
    //     Json::Value mapInfo;
    //     mapInfo["mapId"]      = mMapsJson[index]["mapId"];
    //     mapInfo["tag"]        = mMapsJson[index]["tag"];
    //     mapInfo["updateTime"] = mMapsJson[index]["updateTime"];
    //     mapInfo["usageCounter"] = mMapsJson[index]["usageCounter"];
    //     mapInfo["usageTime"]  = mMapsJson[index]["usageTime"];
    //     mapInfo["record"]     = mMapsJson[index]["record"];
    //     mapsInfoJson["maps"].append(mapInfo);
    // }

    return maps_info_json_;
}



/**
 * @brief 根据多地图信息检测当前未被索引的地图数据目录，并清除，调用该函数前请务必先调用LoadMapsFromFilePath()
 * 
 * @param path 
 * @return true 
 * @return false 
 */
// bool MultipleMapManager::CheckMaps(std::string path)
// {
//     if (path.empty()) {
//         return false;
//     }

//     std::string filePath = path + "/maps_info.json";

//     if (!FileDirectoryExists(path)) {
//         return true;
//     }

//     std::string mapidlist = "";
//     for (uint32_t index = 0; index < mMapsJson.size(); index++) {
//         if(mapidlist.size()==0) {
//             mapidlist = StringUtils::format("%llu", mMapsJson[index]["mapId"].asUInt());
//         } else {
//             mapidlist.append(StringUtils::format("|%llu", mMapsJson[index]["mapId"].asUInt()));
//         }
//     }

//     LOGD("mapid list:[%s]",mapidlist.c_str());

//     std::string cmd = StringUtils::format("find -type d -name \"[0-9]*\" | grep -v -E '%s' | xargs rm -rf", mapidlist.c_str());
//     system_ex(cmd.c_str());
    
//     LOGD("Check Maps Done. cmd:[%s]",cmd.c_str());
//     return true;
// }

void MultipleMapManager::UpdateMapsInfo() {
    Json::Value map_list(Json::arrayValue); // 使用数组存储所有地图
    int index = 0;
    for (const auto& [id, map_info] : maps_) {
        map_info.id = index++;
        Json::Value entry = map_info.toJson();
        map_list.append(entry);     // 添加到数组
    }
    maps_info_json_["map_list"] = map_list;
    SaveMapsInfoToFile(MULTI_MAP_DIR);
}