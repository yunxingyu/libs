#include "shm_area.h"

#include <stdint.h>

#include "default_config.h"
#include "jsoncpp/jsonparse.h"
#include "ld_log.h"

#define MAX_AREA_FILE_SIZE (32768)

ShmArea::ShmArea() {
    shm_ = new SharedMemory(SHM_AREA_FILE, MAX_AREA_FILE_SIZE);
    if (shm_ == NULL) {
        LOGE("Open shm map failed\n");
        return;
    }
}

ShmArea::~ShmArea() {
    if (shm_) {
        delete shm_;
    }
}
bool ShmArea::Get(Json::Value &area_json) {
    if (!shm_) {
        return false;
    }

    int32_t len = 0;
    if (shm_->MemGet((uint8_t *)&len, 0, sizeof(len)) != sizeof(len)) {
        LOGE("Shm read error");
        return false;
    }
    char *data_buf = new char[len]();
    if (data_buf == nullptr) {
        LOGE("malloc error!");
        return false;
    }

    if (shm_->MemGet((uint8_t *)data_buf, sizeof(len), len) != len) {
        LOGE("Shm read error");
        if (data_buf != nullptr) {
            delete[] data_buf;
        }
        return false;
    }

    if (len > 0) {
        std::string str = data_buf;
        JsoncppParseRead::ReadStringToJson(str, area_json);
    }
    if (data_buf != nullptr) {
        delete[] data_buf;
    }

    return true;
}
bool ShmArea::Set(const Json::Value &area_json) {
    if (!shm_) {
        return false;
    }

    std::string str;
    JsoncppParseRead::ParseJsonToString(str, area_json);
    int32_t len = str.size();

    if (len > (MAX_AREA_FILE_SIZE - 4)) {
        LOGE("Exceed the max memory size");
        return false;
    }

    if (shm_->MemSet((uint8_t *)&len, 0, sizeof(len)) != sizeof(len)) {
        LOGE("Shm write error");
        return false;
    }
    if (shm_->MemSet((uint8_t *)str.c_str(), sizeof(len), len) != len) {
        LOGE("Shm write error");
        return false;
    }
    return true;
}