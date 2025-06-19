#include "multiple_map_manager.h"
#include "file_utils.h"
#include "system_utils.h"
#include "string_utils.h"
#include "ld_log.h"
#include "date_time.h"
#include "shm_navi_map.h"
#include "default_config.h"
#include <vector>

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
    uint8_t pack_id = 0;
    if (id == -1) {
        pack_id = map_num;
    } else {
        if (id > (map_num -1)) {
            LOGD("Illegl map id, pack map id:%d > map num :%d", id, map_num -1);
            return ret;
        }
        pack_id = id;
    }
    // 调用打包地图脚本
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


bool MultipleMapManager::SaveCurrentMap()
{
    // bool ExistRemoteMap() {return *has_remote_map_;}
    // uint64_t GetRemoteMapId() {return remote_map_param_ptr_->GetId();}
    // LOGD("Add CurrentMap To MultipleMap, mapId:%llu recordPath:%s recordName:%s isOnlyUpdate:%d",
    //      mapId, recordPath.c_str(), recordName.c_str(), isOnlyUpdate);

    // uint64_t outMapId = 0;
    // std::string cmd;

    // if (mapId != 0) {
    //     outMapId = mapId;
    // }
    // else {
    //     bool result;
    //     result = GetCurrentMapId(outMapId);

    //     if (!result) {
    //         LOGW("Add CurrentMap To MultipleMap Fail, result:%d", result);
    //         return false;
    //     }
    // }

    // bool mapIsExists = false;
    // for (uint32_t index = 0; index < mMapsJson.size(); index++) {
    //     if (mMapsJson[index]["mapId"].asUInt() == outMapId && !mapIsExists) {
    //         mMapsJson[index]["updateTime"]   = GetSystemTickSec();
    //         //添加地图时不需要更新使用次数和使用时间
    //         if(isOnlyUpdate) {
    //             mMapsJson[index]["usageCounter"] = mMapsJson[index]["usageCounter"].asUInt() + 1;
    //             mMapsJson[index]["usageTime"]    = mMapsJson[index]["usageTime"].asUInt() + cleanInfo.cleanTime; 
    //         }
    //         mMapsJson[index]["record"]       = recordName.c_str();
    //         mapIsExists                      = true;
    //         LOGD("update mMapsJson:%s", mMapsJson.toStyledString().c_str());
    //     }
    //     else if (mMapsJson[index]["mapId"].asUInt() == outMapId && mapIsExists) {
    //         Json::Value deletaJson;
    //         mMapsJson.removeIndex(index, &deletaJson);
    //     }
    // }

    // if (!mapIsExists && (mMapsJson.size() >= USE_SAVE_MULTI_MAPS_NUMBER)) {
    //     LOGW("Add CurrentMap To MultipleMap Fail, MapsJson Max size(%d) limit.", USE_SAVE_MULTI_MAPS_NUMBER);
    //     return false;
    // }

    // if(!mapIsExists && isOnlyUpdate) {
    //     LOGW("Add CurrentMap To MultipleMap Fail, map is no exists and OnlyUpdate");
    //     return false;
    // }

    // if (!mapIsExists && (isOnlyUpdate == false)) {
    //     Json::Value mapInfo;
    //     mapInfo["mapId"]        = outMapId;
    //     mapInfo["tag"]          = StringUtils::format("Map%llu", outMapId);
    //     mapInfo["updateTime"]   = GetSystemTickSec();
    //     mapInfo["usageCounter"] = 1;
    //     mapInfo["usageTime"]    = cleanInfo.cleanTime;
    //     mapInfo["record"]       = recordName.c_str();
    //     mMapsJson.append(mapInfo);
    //     LOGD("append mMapsJson:%s", mMapsJson.toStyledString().c_str());
    // }

    // if (mMapsJson.size() == 0) {
    //     LOGW("Add CurrentMap To MultipleMap Fail, MapsJson is null");
    //     return false;
    // }

    // std::string dirPath = StringUtils::format("%s/%llu", CLEANPACK_RECORDS_MAPS_DIR, outMapId);
    // if (FileDirectoryExists(dirPath)) {
    //     LOGD("dirPath is Exist:%s", dirPath.c_str());
    //     cmd = StringUtils::format("rm -rf %s/* && sync", dirPath.c_str());
    //     if(system_ex(cmd.c_str()) < 0) {
    //         system_ex(cmd.c_str());
    //     }
    // }
    
    // cmd = StringUtils::format("mkdir -p %s/map && sync", dirPath.c_str());
    // if(system_ex(cmd.c_str()) < 0) {
    //     system_ex(cmd.c_str());
    // }

    // cmd = StringUtils::format("mkdir -p %s/record && sync", dirPath.c_str());
    // if(system_ex(cmd.c_str()) < 0) {
    //     system_ex(cmd.c_str());
    // }

    // cmd = StringUtils::format("cp -r /tmp/Run/LastRecord/* %s/map && sync", dirPath.c_str());
    // if(system_ex(cmd.c_str()) < 0) {
    //     system_ex(cmd.c_str());
    // }

    // if (recordPath != "null" && recordName != "null") {
    //     cmd = StringUtils::format("cp %s/%s %s/record && sync", recordPath.c_str(), recordName.c_str(), dirPath.c_str());
    //     if(system_ex(cmd.c_str()) < 0) {
    //         system_ex(cmd.c_str());
    //     }
    // }
    // // 首先备份地图到/tmp目录
    // // 更新json

    // SaveMapsInfoToFile();
    // CheckMaps();

    return true;
}

bool MultipleMapManager::DeleteMap(uint8_t id)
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