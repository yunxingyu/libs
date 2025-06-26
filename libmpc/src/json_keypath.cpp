
#include "json_keypath.h"
#include <string.h>
#include <stdlib.h>
#include "stdio.h"

JsonKeyPath::JsonKeyPath() {
    json_root_ = NULL;
}

JsonKeyPath::JsonKeyPath(cJSON *node) {
    json_root_ = node;
}

cJSON *JsonKeyPath::GetJsonNodeFromKeyPath(const char *key_path, cJSON **parent_node) {
    if(parent_node) *parent_node = NULL;
    if(json_root_ == NULL) return NULL;
    
    cJSON *node = json_root_;
    char path[128];
    strcpy(path, key_path);    
    if (key_path[0] != '/') return NULL;
    if (key_path[1] == '0') return node;
    char *p = path;
    char *q = path;
    while (*p) {
        if (*p == '/') {
            *p = 0;
            if (q != p) {
                if (node->type == cJSON_Object) {
                    if (parent_node) *parent_node = node;
                    node = cJSON_GetObjectItem(node, q);
                } else if (node->type == cJSON_Array) {
                    int32_t index = atoi(q);
                    if (parent_node) *parent_node = node;
                    node = cJSON_GetArrayItem(node, index);
                } else {
                    return NULL;
                }
                if (node == NULL) return NULL;
            }
            q = p + 1;
        }
        p++;
    }
    return node;
}

bool JsonKeyPath::IsNumber(const char *str) {
    if (str == NULL) return false;
    while (*str) {
        if (*str < '0' || *str > '9') return false;
        str++;
    }
    return true;
}

const char *JsonKeyPath::GetLastKey(const char *key_path) {
    int32_t len = strlen(key_path);
    const char *ptr = key_path + len - 1;
    while (*ptr != '/')
        ptr--;
    return ptr + 1;
}

const char *JsonKeyPath::GetString(const char *key_path) {
    cJSON *node = GetJsonNodeFromKeyPath(key_path, NULL);
    if (node == NULL) return 0;
    if (cJSON_IsString(node)) {
        return node->valuestring;
    }
    return nullptr;
}

bool JsonKeyPath::Get(const char *key_path, char *value, int32_t value_len) {
    const char *str = GetString(key_path);
    if (str == NULL) return false;
    if (value) {
        strncpy(value, str, value_len);
        value[value_len - 1] = 0;
    }
    return true;
}

bool JsonKeyPath::Get(const char *key_path, int32_t *value) {
    cJSON *node = GetJsonNodeFromKeyPath(key_path, NULL);
    if (node == NULL) return 0;
    if (cJSON_IsNumber(node)) {
        if (value) *value = node->valueint;
        return true;
    }
    return false;
}

bool JsonKeyPath::Get(const char *key_path, double *value) {
    cJSON *node = GetJsonNodeFromKeyPath(key_path, NULL);
    if (node == NULL) return 0;
    if (cJSON_IsNumber(node)) {
        if (value) *value = node->valuedouble;
        return true;
    }
    return false;
}

bool JsonKeyPath::Get(const char *key_path, bool *value) {
    cJSON *node = GetJsonNodeFromKeyPath(key_path, NULL);
    if (node == NULL) return false;
    if (cJSON_IsBool(node)) {
        if (value) *value = node->type == cJSON_True;
        return true;
    }
    return false;
}

bool JsonKeyPath::Get(const char *key_path, cJSON **value) {
    cJSON *node = GetJsonNodeFromKeyPath(key_path, NULL);
    if (node == NULL) return false;
    if (value) *value = node;
    return true;
}

bool JsonKeyPath::Set(const char *key_path, const char *value) {
    cJSON *parent_node = NULL;
    cJSON *node = GetJsonNodeFromKeyPath(key_path, &parent_node);
    if (node) {
        cJSON_SetValuestring(node, value);
    } else if (parent_node) {
        if (key_path[0] != '/') return false;
        const char *last_key = GetLastKey(key_path);
        if (last_key == key_path) return false;
        if (cJSON_IsArray(parent_node)) {
            if (!IsNumber(last_key)) return false;
            int32_t index = atoi(last_key);
            int32_t array_size = cJSON_GetArraySize(parent_node);
            if (index != array_size) return false;
            cJSON_AddItemToArray(parent_node, cJSON_CreateString(value));
        } else {
            cJSON_AddStringToObject(parent_node, last_key, value);
        }
        return true;
    }
    return false;
}

bool JsonKeyPath::Set(const char *key_path, int32_t value) {
    cJSON *parent_node = NULL;
    cJSON *node = GetJsonNodeFromKeyPath(key_path, &parent_node);
    if (node) {
        cJSON_SetIntValue(node, value);
    } else if (parent_node) {
        if (key_path[0] != '/') return false;
        const char *last_key = GetLastKey(key_path);
        if (last_key == key_path) return false;
        if (cJSON_IsArray(parent_node)) {
            if (!IsNumber(last_key)) return false;
            int32_t index = atoi(last_key);
            int32_t array_size = cJSON_GetArraySize(parent_node);
            if (index != array_size) return false;
            cJSON_AddItemToArray(parent_node, cJSON_CreateNumber(value));
        } else {
            cJSON_AddNumberToObject(parent_node, last_key, value);
        }
        return true;
    }
    return false;
}

bool JsonKeyPath::Set(const char *key_path, double value) {
    cJSON *parent_node = NULL;
    cJSON *node = GetJsonNodeFromKeyPath(key_path, &parent_node);
    if (node) {
        cJSON_SetNumberValue(node, value);
    } else if (parent_node) {
        if (key_path[0] != '/') return false;
        const char *last_key = GetLastKey(key_path);
        if (last_key == key_path) return false;
        if (cJSON_IsArray(parent_node)) {
            if (!IsNumber(last_key)) return false;
            int32_t index = atoi(last_key);
            int32_t array_size = cJSON_GetArraySize(parent_node);
            if (index != array_size) return false;
            cJSON_AddItemToArray(parent_node, cJSON_CreateNumber(value));
        } else {
            cJSON_AddNumberToObject(parent_node, last_key, value);
        }
        return true;
    }
    return false;
}

bool JsonKeyPath::Set(const char *key_path, bool value) {
    cJSON *parent_node = NULL;
    cJSON *node = GetJsonNodeFromKeyPath(key_path, &parent_node);
    if (node) {
        cJSON_SetBoolValue(node, value);
    } else if (parent_node) {
        if (key_path[0] != '/') return false;
        const char *last_key = GetLastKey(key_path);
        if (last_key == key_path) return false;
        if (cJSON_IsArray(parent_node)) {
            if (!IsNumber(last_key)) return false;
            int32_t index = atoi(last_key);
            int32_t array_size = cJSON_GetArraySize(parent_node);
            if (index != array_size) return false;
            cJSON_AddItemToArray(parent_node, cJSON_CreateBool(value));
        } else {
            cJSON_AddBoolToObject(parent_node, last_key, value);
        }
        return true;
    }
    return false;
}

bool JsonKeyPath::Set(const char *key_path, const char *key, cJSON *value) {
    cJSON *parent_node = NULL;
    cJSON *node = GetJsonNodeFromKeyPath(key_path, &parent_node);
    // char * str = cJSON_Print(node);
    // printf("%s\n",str);
    // str = cJSON_Print(parent_node);
    // printf("p:%s\n",str);
    if (node && key && value) {
        cJSON_ReplaceItemInObject(node, key, value);
    } else if (parent_node) {
        if (key_path[0] != '/') return false;
        const char *last_key = GetLastKey(key_path);
        if (last_key == key_path) return false;
        if (cJSON_IsArray(parent_node)) {
            if (!IsNumber(last_key)) return false;
            int32_t index = atoi(last_key);
            int32_t array_size = cJSON_GetArraySize(parent_node);
            if (index != array_size) return false;
            cJSON_AddItemToArray(parent_node, value);
        } else {
            cJSON_AddItemToObject(parent_node, last_key, value);
        }
        return true;
    }
    return false;
}
