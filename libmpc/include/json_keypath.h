
#pragma once

#include "inttypes.h"
#include "cJSON.h"

class JsonKeyPath
{
public:
    JsonKeyPath();
    JsonKeyPath(cJSON *node);
    const char *GetString(const char *key_path);
    bool Get(const char *key_path, char *value, int32_t value_len);
    bool Get(const char *key_path, int32_t *value);
    bool Get(const char *key_path, double *value);
    bool Get(const char *key_path, bool *value);
    bool Get(const char *key_path, cJSON **value);

    bool Set(const char *key_path, const char *value);
    bool Set(const char *key_path, int32_t value);
    bool Set(const char *key_path, double value);
    bool Set(const char *key_path, bool value);
    bool Set(const char *key_path, const char *key, cJSON* value);

protected:
    cJSON *json_root_;

private:
    const char *GetLastKey(const char *key_path);
    bool IsNumber(const char *str);
    cJSON *GetJsonNodeFromKeyPath(const char *key_path, cJSON **parent_node);
};
