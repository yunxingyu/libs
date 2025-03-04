
#pragma once

#include "data_protocol.h"
#include "inttypes.h"
#include "shared_memory.h"

// Use shared memory to store mod data and share mod to different processes
class ShmMod {
public:
    ShmMod();
    ~ShmMod();

    /**
     * @brief 通过id获取mod中id对应的数据
     * @return 返回值>=表示获取数据的长度，-1表示入参为空指针或者是共享内存映射失败，-2表示id不在mod中,
     *        如果mod_data == nullptr，表示只是获取数据长度
     */
    int32_t GetModByID(int16_t id, void *mod_data);

    /**
     * @brief 通过id更新mod中id对应的数据
     * @return 返回值>=表示更新数据的长度，-1表示入参为空指针或者是共享内存映射失败，-2表示id不在mod中
     */
    int32_t SetModByID(int16_t id, void *mod_data);

    /**
     * @brief 通过id更新mod中对应id的数据，同时校验长度
     * 
     * @param id 
     * @param mod_data 
     * @param len 
     * @return int32_t 
     */
    int32_t SetModByID(int16_t id, void *mod_data, uint32_t len);

    int32_t GetTotalSize() { return total_size_; }
    int32_t GetModCount() { return mod_count_; }
    int32_t Copy(uint8_t *buffer, int32_t buffer_size);

private:
    SharedMemory *shm_;
    std::atomic_bool *mod_lock_;
    uint8_t *mod_data_ptr_;
    int32_t mod_count_;
    int32_t total_size_;
    int32_t fb_mod_count_;
};
