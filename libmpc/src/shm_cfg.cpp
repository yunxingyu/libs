
#include "shm_cfg.h"
#include "default_config.h"
#include "file_utils.h"
#include "ld_log.h"

// 4bytes for write flag
// 4bytes for count of keys

// 64bytes for each key
// 1byte for value type of each key: 0: int32_t, 1: string, 2: bool
// 1byte for value length of each key
// 2bytes for reserved
// 128bytes for each value

ShmCfg::ShmCfg() {
    if (FileUtils::FileExist(SHM_CFG_FILE)) {
        shm_ = new SharedMemory(SHM_CFG_FILE, 0);
        if (shm_ == NULL) {
            LOGE("Open shm cfg failed\n");
            return;
        }
        int32_t *i32_ptr = shm_->Ptr<int32_t>();
        write_flag_ptr_ = i32_ptr;
        i32_ptr++;
        key_count_ = *i32_ptr++;
        key_ptr_ = (char *)i32_ptr;
    } else {
        shm_ = NULL;
    }
}

ShmCfg::~ShmCfg() {
    if (shm_) {
        delete shm_;
    }
}

char *ShmCfg::GetKeyPtr(const char *key) {
    char *key_ptr = key_ptr_;
    for (int32_t i = 0; i < key_count_; i++) {
        if (strcmp(key_ptr, key) == 0)
            return key_ptr;
        key_ptr += (64 + 4 + 128);
    }
    return NULL;
}

bool ShmCfg::GetBool(const char *key, bool default_value) {
    if (shm_ == NULL) return default_value;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return default_value;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 2) return default_value;
    return *(int32_t *)(key_ptr + 64 + 4) ? true : false;
}

int32_t ShmCfg::SetBool(const char *key, bool value) {
    if (shm_ == NULL) return -1;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return -1;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 2) return -1;
    *(int32_t *)(key_ptr + 64 + 4) = value;
    *write_flag_ptr_ = 1;
    return 0;
}

int32_t ShmCfg::GetInt(const char *key, int32_t default_value) {
    if (shm_ == NULL) return default_value;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return default_value;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 0) return default_value;
    return *(int32_t *)(key_ptr + 64 + 4);
}

int32_t ShmCfg::SetInt(const char *key, int32_t value) {
    if (shm_ == NULL) return -1;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return -1;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 0) return -1;
    *(int32_t *)(key_ptr + 64 + 4) = value;
    *write_flag_ptr_ = 1;
    return 0;
}

double ShmCfg::GetDouble(const char *key, double default_value) {
    if (shm_ == NULL) return default_value;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return default_value;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 3) return default_value;
    return *(double *)(key_ptr + 64 + 4);
}

int32_t ShmCfg::SetDouble(const char *key, double value) {
    if (shm_ == NULL) return -1;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return -1;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 3) return -1;
    *(double *)(key_ptr + 64 + 4) = value;
    *write_flag_ptr_ = 1;
    return 0;
}

const char *ShmCfg::GetString(const char *key, const char *default_value) {
    if (shm_ == NULL) return default_value;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return default_value;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 1) return default_value;
    return (const char *)(key_ptr + 64 + 4);
}

int32_t ShmCfg::SetString(const char *key, const char *value) {
    if (shm_ == NULL) return -1;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return -1;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type != 1) return -1;
    strncpy((char *)(key_ptr + 64 + 4), value, 128);
    *(char *)(key_ptr + 64 + 4 + 127) = '\0';
    *write_flag_ptr_ = 1;
    return 0;
}

ShmCfg::KeyType ShmCfg::GetKeyType(const char *key) {
    if (shm_ == NULL) return KeyType::UNDEFINEED;
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr == NULL) return KeyType::UNDEFINEED;
    int8_t type = *(int8_t *)(key_ptr + 64);
    if (type < static_cast<int8_t>(KeyType::INT) || type > static_cast<int8_t>(KeyType::UNDEFINEED)) return KeyType::UNDEFINEED;
    return static_cast<KeyType>(type);
}

int32_t ShmCfg::ShmCfgToJsonFile() {
    if (FileUtils::FileExist(SHM_CFG_FILE) == false) {
        LOGE("Shm mod file not exist");
        return -1;
    }
    if(shm_ == NULL) {
        LOGE("Open ShmCfg failed");
        return -2;
    }
    int32_t write_flag = *write_flag_ptr_;
    char *key_ptr = key_ptr_;
    if(write_flag == 0) {
        LOGD("ShmCfg not updated");
        return -3;
    }
    // do not use cJSON, write to stream directly
    FILE *fp = fopen(JSON_CONFIG_NVS_FILE, "wb");
    if(fp == NULL) {
        LOGE("Open nvs config file failed");
        return -4;
    }
    fprintf(fp, "{\n");
    for(int32_t i = 0; i < key_count_; i++) {
        fprintf(fp, "    \"%s\": ", key_ptr);
        key_ptr += 64;
        int8_t type = *(int8_t *)key_ptr++;
        key_ptr += 3;
        // Write the value based on its type
        if (type == 0) {
            // Integer value
            fprintf(fp, "%d", *(int32_t *)key_ptr);
        } else if (type == 1) {
            // String value
            fprintf(fp, "\"%s\"", key_ptr);
        } else if (type == 2) {
            // Boolean value
            fprintf(fp, "%s", (*(int32_t *)key_ptr) ? "true" : "false");
        } else if (type == 3) {
            // Float value
            fprintf(fp, "%f", *(float *)key_ptr);
        } else {
            LOGW("Unknown type for key %s", key_ptr - 64);
            fprintf(fp, "null");
        }

        // Move key_ptr to the next key
        key_ptr += 128;

        // Check if it's the last element
        if (i < key_count_ - 1) {
            fprintf(fp, ",\n"); // Add a comma if it's not the last element
        } else {
            fprintf(fp, "\n"); // Otherwise, end the line without a comma
        }
    }
    fprintf(fp, "}\n");
    fclose(fp);
    return 0;
}
