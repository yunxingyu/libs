
#include "shm_cfg.h"
#include "default_config.h"
#include "file_utils.h"
#include "ld_log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <utility>
#include <vector>

// Layout of the cfg shm file (single source of truth in this file).
// SharedMemory reserves its own 17-byte header at share_ptr_ (spin lock at
// offset 0, size / use-len / write-time after it); the region below starts
// at data_ptr_ (= share_ptr_ + 17), which is where write_flag_ptr_ points.
//
// |< SHM_CFG_HEAD_SIZE = 8 >|
// |<-- 4B --->|<-- 4B --->|
// +------------+------------+---------------------------------+
// | write_flag |  key_count | entry[0] | entry[1] | ......... |
// +------------+------------+---------------------------------+
// 0            4            8
//
// entry (SHM_CFG_ENTRY_SIZE = 196):
// |<-- SHM_CFG_KEY_SIZE = 64 -->|<- SHM_CFG_ENTRY_META_SIZE = 4 ->|<-- SHM_CFG_VALUE_SIZE = 128 -->|
// +------------------------------+-------+-------+---------+---------------------------------+
// |           key name           | type  |  len  | rsvd(2) |             value               |
// +------------------------------+-------+-------+---------+---------------------------------+
// 0                              64      65      66        68                                196
// |<------------ SHM_CFG_VALUE_OFFSET = 68 ------------>|
//
// type: 0 int32, 1 string, 2 bool, 3 double (see ShmCfg::KeyType)
//
// Cross-process mutual exclusion reuses the spin lock in the SharedMemory
// header (share_ptr_ + 0), so the data layout is unchanged. The lock is
// best-effort: on timeout (e.g. holder crashed while locked) access
// proceeds unlocked, same as SPIN_LOCK usage in shm_mod.
static constexpr int32_t SHM_CFG_HEAD_SIZE = 8;
static constexpr int32_t SHM_CFG_KEY_SIZE = 64;
static constexpr int32_t SHM_CFG_ENTRY_META_SIZE = 4;  // type(1) + len(1) + reserved(2)
static constexpr int32_t SHM_CFG_VALUE_SIZE = 128;
static constexpr int32_t SHM_CFG_ENTRY_SIZE = SHM_CFG_KEY_SIZE + SHM_CFG_ENTRY_META_SIZE + SHM_CFG_VALUE_SIZE;
static constexpr int32_t SHM_CFG_VALUE_OFFSET = SHM_CFG_KEY_SIZE + SHM_CFG_ENTRY_META_SIZE;

ShmCfg::ShmCfg() {
    if (FileUtils::FileExist(SHM_CFG_FILE)) {
        shm_ = new SharedMemory(SHM_CFG_FILE, 0);
        if (shm_ == NULL) {
            LOGE("Open shm cfg failed\n");
            return;
        }
        char *base = shm_->Ptr<char>();
        write_flag_ptr_ = (int32_t *)base;
        key_count_ = write_flag_ptr_[1];
        key_ptr_ = base + SHM_CFG_HEAD_SIZE;
    } else {
        shm_ = NULL;
    }
}

ShmCfg::~ShmCfg() {
    if (shm_) {
        delete shm_;
    }
}

// Type code for a user_config field: prefer the "type" metadata, fall back
// to inferring from the current "value".
static ShmCfg::KeyType JsonFieldType(const nlohmann::json &field) {
    auto tit = field.find("type");
    if (tit != field.end() && tit->is_string()) {
        const std::string t = tit->get<std::string>();
        if (t == "integer" || t == "int") return ShmCfg::KeyType::INT;
        if (t == "boolean" || t == "bool") return ShmCfg::KeyType::BOOL;
        if (t == "number" || t == "float" || t == "double") return ShmCfg::KeyType::FLOAT;
        return ShmCfg::KeyType::STRING;
    }
    auto vit = field.find("value");
    if (vit != field.end()) {
        if (vit->is_boolean()) return ShmCfg::KeyType::BOOL;
        if (vit->is_number_integer()) return ShmCfg::KeyType::INT;
        if (vit->is_number()) return ShmCfg::KeyType::FLOAT;
        return ShmCfg::KeyType::STRING;
    }
    return ShmCfg::KeyType::STRING;
}

bool ShmCfg::CreateSkeleton(const nlohmann::json &root) {
    if (!root.is_object()) return false;
    std::vector<std::pair<std::string, KeyType>> entries;
    for (auto it = root.begin(); it != root.end(); ++it) {
        if (it.key() == "_meta" || it.key().size() >= static_cast<size_t>(SHM_CFG_KEY_SIZE)) continue;
        if (!it.value().is_object()) continue;
        entries.emplace_back(it.key(), JsonFieldType(it.value()));
    }
    const int32_t count = static_cast<int32_t>(entries.size());
    const int32_t total = SHM_CFG_HEAD_SIZE + SHM_CFG_ENTRY_SIZE * count;
    LOGI("ShmCfg: create skeleton %s, %d keys, %d bytes", SHM_CFG_FILE, count, total);
    SharedMemory shm(SHM_CFG_FILE, total);  // new file, zero-filled
    if (!shm) {
        LOGE("ShmCfg: create %s failed", SHM_CFG_FILE);
        return false;
    }
    int32_t *header = shm.Ptr<int32_t>();
    char *base = shm.Ptr<char>(SHM_CFG_HEAD_SIZE);
    header[0] = 0;  // write_flag (Set* sets it to 1)
    header[1] = count;
    for (int32_t i = 0; i < count; i++) {
        char *entry = base + i * SHM_CFG_ENTRY_SIZE;
        strncpy(entry, entries[i].first.c_str(), SHM_CFG_KEY_SIZE - 1);
        entry[SHM_CFG_KEY_SIZE - 1] = '\0';
        entry[SHM_CFG_KEY_SIZE] = static_cast<char>(entries[i].second);
        entry[SHM_CFG_KEY_SIZE + 1] = 0;  // value length
    }
    return true;
}

char *ShmCfg::GetKeyPtr(const char *key) {
    char *key_ptr = key_ptr_;
    for (int32_t i = 0; i < key_count_; i++) {
        if (strcmp(key_ptr, key) == 0)
            return key_ptr;
        key_ptr += SHM_CFG_ENTRY_SIZE;
    }
    return NULL;
}

bool ShmCfg::GetBool(const char *key, bool default_value) {
    if (shm_ == NULL) return default_value;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return default_value;
    bool value = default_value;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::BOOL))
        value = *(int32_t *)(key_ptr + SHM_CFG_VALUE_OFFSET) ? true : false;
    locker->unlock();
    return value;
}

int32_t ShmCfg::SetBool(const char *key, bool value) {
    if (shm_ == NULL) return -1;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return -1;
    int32_t ret = -1;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::BOOL)) {
        *(int32_t *)(key_ptr + SHM_CFG_VALUE_OFFSET) = value;
        *write_flag_ptr_ = 1;
        ret = 0;
    }
    locker->unlock();
    return ret;
}

// 开关类配置读取：按槽位类型逐个尝试，兼容新格式（"type":"boolean" → BOOL）与
// 旧扁平格式（JSON 数字 1/0 → INT）。GetBool/GetInt 各自校验类型，类型不符直接返回
// 默认值且不报错，因此不能只调其中一个。键不存在 / 无 shm 时返回 default_value。
bool ShmCfg::GetSwitch(const char *key, bool default_value) {
    switch (GetKeyType(key)) {
        case KeyType::BOOL:
            return GetBool(key, default_value);
        case KeyType::INT:
            return GetInt(key, 0) != 0;
        default:
            return default_value;
    }
}

int32_t ShmCfg::GetInt(const char *key, int32_t default_value) {
    if (shm_ == NULL) return default_value;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return default_value;
    int32_t value = default_value;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::INT))
        value = *(int32_t *)(key_ptr + SHM_CFG_VALUE_OFFSET);
    locker->unlock();
    return value;
}

int32_t ShmCfg::SetInt(const char *key, int32_t value) {
    if (shm_ == NULL) return -1;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return -1;
    int32_t ret = -1;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::INT)) {
        *(int32_t *)(key_ptr + SHM_CFG_VALUE_OFFSET) = value;
        *write_flag_ptr_ = 1;
        ret = 0;
    }
    locker->unlock();
    return ret;
}

double ShmCfg::GetDouble(const char *key, double default_value) {
    if (shm_ == NULL) return default_value;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return default_value;
    double value = default_value;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::FLOAT))
        value = *(double *)(key_ptr + SHM_CFG_VALUE_OFFSET);
    locker->unlock();
    return value;
}

int32_t ShmCfg::SetDouble(const char *key, double value) {
    if (shm_ == NULL) return -1;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return -1;
    int32_t ret = -1;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::FLOAT)) {
        *(double *)(key_ptr + SHM_CFG_VALUE_OFFSET) = value;
        *write_flag_ptr_ = 1;
        ret = 0;
    }
    locker->unlock();
    return ret;
}

const char *ShmCfg::GetString(const char *key, const char *default_value) {
    if (shm_ == NULL) return default_value;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return default_value;
    const char *value = default_value;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::STRING))
        value = (const char *)(key_ptr + SHM_CFG_VALUE_OFFSET);
    locker->unlock();
    return value;
}

int32_t ShmCfg::SetString(const char *key, const char *value) {
    if (shm_ == NULL) return -1;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return -1;
    int32_t ret = -1;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::STRING)) {
        char *value_ptr = key_ptr + SHM_CFG_VALUE_OFFSET;
        strncpy(value_ptr, value, SHM_CFG_VALUE_SIZE);
        *(value_ptr + SHM_CFG_VALUE_SIZE - 1) = '\0';
        *write_flag_ptr_ = 1;
        ret = 0;
    }
    locker->unlock();
    return ret;
}

bool ShmCfg::GetString(const char *key, char *buf, int32_t buf_len) {
    if (shm_ == NULL || buf == NULL || buf_len <= 0) return false;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return false;
    bool found = false;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL && *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE) == static_cast<int8_t>(KeyType::STRING)) {
        // 值区末字节恒为 '\0'（SetString 强制），锁内完成拷贝，
        // 返回后 buf 与 shm 再无关联，不受并发写入影响
        strncpy(buf, key_ptr + SHM_CFG_VALUE_OFFSET, buf_len - 1);
        buf[buf_len - 1] = '\0';
        found = true;
    }
    locker->unlock();
    return found;
}

ShmCfg::KeyType ShmCfg::GetKeyType(const char *key) {
    if (shm_ == NULL) return KeyType::UNDEFINEED;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return KeyType::UNDEFINEED;
    KeyType type = KeyType::UNDEFINEED;
    locker->lock();
    char *key_ptr = GetKeyPtr(key);
    if (key_ptr != NULL) {
        int8_t raw = *(int8_t *)(key_ptr + SHM_CFG_KEY_SIZE);
        if (raw >= static_cast<int8_t>(KeyType::INT) && raw <= static_cast<int8_t>(KeyType::FLOAT))
            type = static_cast<KeyType>(raw);
    }
    locker->unlock();
    return type;
}

bool ShmCfg::IsWriteFlagSet() {
    if (shm_ == NULL) return false;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return false;
    bool dirty = false;
    locker->lock();
    dirty = (*write_flag_ptr_ != 0);
    locker->unlock();
    return dirty;
}

bool ShmCfg::TestAndClearWriteFlag() {
    if (shm_ == NULL) return false;
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return false;
    bool dirty = false;
    locker->lock();
    dirty = (*write_flag_ptr_ != 0);
    *write_flag_ptr_ = 0;
    locker->unlock();
    return dirty;
}

bool ShmCfg::ShmCfgToJsonFile() {
    if (shm_ == NULL) {
        LOGE("ShmCfgToJsonFile: not attached\n");
        return false;
    }
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return false;

    nlohmann::json root = nlohmann::json::object();
    locker->lock();
    for (int32_t i = 0; i < key_count_; i++) {
        char *entry = key_ptr_ + i * SHM_CFG_ENTRY_SIZE;
        const int8_t raw = *(int8_t *)(entry + SHM_CFG_KEY_SIZE);
        std::string key(entry);
        if (raw == static_cast<int8_t>(KeyType::INT)) {
            root[key] = *(int32_t *)(entry + SHM_CFG_VALUE_OFFSET);
        } else if (raw == static_cast<int8_t>(KeyType::BOOL)) {
            root[key] = *(int32_t *)(entry + SHM_CFG_VALUE_OFFSET) != 0;
        } else if (raw == static_cast<int8_t>(KeyType::FLOAT)) {
            root[key] = *(double *)(entry + SHM_CFG_VALUE_OFFSET);
        } else {
            root[key] = std::string(entry + SHM_CFG_VALUE_OFFSET);
        }
    }
    locker->unlock();

    const std::string path = CONFIG_MANAGER_USER_PATH;
    const std::string tmp = path + ".tmp";
    std::string content = root.dump(2);
    if (!FileUtils::WriteBinaryFile(tmp.c_str(), content.data(), static_cast<int32_t>(content.size()))) {
        LOGE("ShmCfgToJsonFile: write tmp failed: %s", tmp.c_str());
        return false;
    }
    if (!FileUtils::RenameFile(tmp.c_str(), path.c_str())) {
        LOGE("ShmCfgToJsonFile: rename failed");
        return false;
    }
    LOGI("ShmCfgToJsonFile: saved %d keys -> %s", key_count_, path.c_str());
    return true;
}

void ShmCfg::Dump() {
    if (shm_ == NULL) {
        printf("shm cfg: %s not attached\n", SHM_CFG_FILE);
        return;
    }
    SpinLock *locker = shm_->GetSpinLock();
    if (locker == NULL) return;
    static const char *type_names[] = {"INT", "STRING", "BOOL", "FLOAT", "UNDEF"};
    locker->lock();
    printf("shm cfg: %s key_count=%d write_flag=%d\n", SHM_CFG_FILE, key_count_,
           *write_flag_ptr_);
    for (int32_t i = 0; i < key_count_; i++) {
        char *entry = key_ptr_ + i * SHM_CFG_ENTRY_SIZE;
        const int8_t raw = *(int8_t *)(entry + SHM_CFG_KEY_SIZE);
        const char *tn = (raw >= 0 && raw <= 3) ? type_names[raw] : "?";
        if (raw == static_cast<int8_t>(KeyType::INT))
            printf("  [%d] %-30s %-6s = %d\n", i, entry, tn,
                   *(int32_t *)(entry + SHM_CFG_VALUE_OFFSET));
        else if (raw == static_cast<int8_t>(KeyType::BOOL))
            printf("  [%d] %-30s %-6s = %s\n", i, entry, tn,
                   *(int32_t *)(entry + SHM_CFG_VALUE_OFFSET) ? "true" : "false");
        else if (raw == static_cast<int8_t>(KeyType::FLOAT))
            printf("  [%d] %-30s %-6s = %g\n", i, entry, tn,
                   *(double *)(entry + SHM_CFG_VALUE_OFFSET));
        else
            printf("  [%d] %-30s %-6s = %s\n", i, entry, tn, entry + SHM_CFG_VALUE_OFFSET);
    }
    locker->unlock();
}
