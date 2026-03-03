
#pragma once

#include "inttypes.h"
#include "shared_memory.h"

// Use shared memory to store mod data and share mod to different processes
class ShmCfg{
public:
enum class KeyType {
    INT,
    STRING,
    BOOL,
    FLOAT,
    UNDEFINEED,
};

public:
    ShmCfg();
    ~ShmCfg();

    bool GetBool(const char *key, bool default_value);
    int32_t SetBool(const char *key, bool value);
    int32_t GetInt(const char *key, int32_t default_value);
    int32_t SetInt(const char *key, int32_t value);
    double GetDouble(const char *key, double default_value);
    int32_t SetDouble(const char *key, double value);
    const char *GetString(const char *key, const char *default_value);
    int32_t SetString(const char *key, const char *value);
    KeyType GetKeyType(const char *key);
    int32_t ShmCfgToJsonFile();

private:
    SharedMemory *shm_;
    int32_t *write_flag_ptr_;
    char *key_ptr_;
    int32_t key_count_;

    char * GetKeyPtr(const char *key);
};

