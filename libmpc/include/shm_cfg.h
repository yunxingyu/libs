
#pragma once

#include "inttypes.h"
#include "shared_memory.h"
#include <nlohmann/json.hpp>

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
    // 开关类配置读取：兼容 BOOL / INT 两种槽位类型。
    // 同一语义的键在新配置格式里由 "type":"boolean" 落成 BOOL 槽位，在旧扁平格式
    // （如 mowpack_config.json 的 1/0）里落成 INT 槽位；GetBool/GetInt 都对存储类型
    // 做严格校验，选错接口只会静默返回默认值（webots_mode 曾因此一直被读成 0）。
    bool GetSwitch(const char *key, bool default_value);
    int32_t GetInt(const char *key, int32_t default_value);
    int32_t SetInt(const char *key, int32_t value);
    double GetDouble(const char *key, double default_value);
    int32_t SetDouble(const char *key, double value);
    const char *GetString(const char *key, const char *default_value);
    // 锁内拷贝到调用方缓冲：上面旧接口返回 shm 内部指针，unlock 后调用方才读内容，
    // 并发 SetString 会读到撕裂值。新代码请用本重载。
    // 返回 false：无 shm / 键不在键表 / 类型不是 STRING / 参数非法。
    bool GetString(const char *key, char *buf, int32_t buf_len);
    int32_t SetString(const char *key, const char *value);
    KeyType GetKeyType(const char *key);

    // 跨进程脏位：任一进程 Set* 后置 1，供 Owner 进程的 flush 判定。
    // TestAndClear 在自旋锁内读取并清零，消除"清零踩掉并发置位"的竞争：
    // 清零之后的新写入会重新置位，由下一轮 flush 兜底（flush 合并是全键扫描，幂等）。
    bool IsWriteFlagSet();
    bool TestAndClearWriteFlag();

    // 调试用：打印键表全部条目（key / 类型 / 当前值 / write_flag）。
    void Dump();

    // 把 shm 键表当前值导出为 JSON，写入 user_config.json（tmp+rename 原子写）。
    // 用于把共享内存中的配置数据落盘。失败返回 false。
    bool ShmCfgToJsonFile();

    // Create the cfg shm from a user_config-style JSON object: every
    // top-level object field (except "_meta" and over-long keys) becomes a
    // key, typed from its "type" metadata / "value". The key table is
    // static, values are zeroed, write_flag starts at 0. Layout writing
    // (incl. the 17-byte SharedMemory private header) stays private here.
    static bool CreateSkeleton(const nlohmann::json &root);

private:
    SharedMemory *shm_;
    int32_t *write_flag_ptr_;
    char *key_ptr_;
    int32_t key_count_;

    char * GetKeyPtr(const char *key);
};

