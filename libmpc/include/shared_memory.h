#pragma once

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <spin_lock.h>
#include "ld_log.h"

class SharedMemory {
 public:
    explicit SharedMemory(size_t size);
    SharedMemory(const char *filepath, size_t size);
    virtual ~SharedMemory();
    SharedMemory(const SharedMemory &SharedMemory) = delete;
    SharedMemory &operator=(const SharedMemory &p_shared_memory) = delete;

    operator bool() const;

    template <class T>
    T *Ptr() const {
        return *this ? reinterpret_cast<T *>(data_ptr_) : NULL;
    }

    template <class T>
    T *Ptr(size_t offset) const {
        return reinterpret_cast<T *>(Ptr<char>() + offset);
    }

    bool MmapShareMemory(const char *filepath, size_t size);
    size_t GetShareMemroySize() const;
    bool IsOpenExist();
    void Clear();
    bool ExpendSize(int32_t new_size);
    int32_t MemGet(void *dst, int32_t offset, int32_t size);
    int32_t MemSet(const void *src, int32_t offset, int32_t size);

    int32_t MemSet(void *dst, int32_t size);
    int32_t MemGet(const void *src, int32_t size);
    int32_t GetDataUseLen();
    uint64_t GetDataWriteTime();
    SpinLock *GetSpinLock() const { return spin_lock_; }

 private:
    void MunmapShareMemory();
 protected:
    SpinLock *spin_lock_;
    void* data_ptr_;                // 实际data使用指针
    uint8_t* share_ptr_;            // 共享内存映射指针
    int32_t data_size_{0};          // 对外可以使用内存大小
    int32_t share_size_{0};         // 开辟共享内存大小
    int32_t *data_use_len_;         // 已使用的内存大小
    uint64_t *data_write_time_;     // 写入数据的时间
    bool exists_flag_{false};       // 是否已经创建标志
    std::string file_path_;         // 创建共享内存的文件
    bool mmap_flag_{false};         // 完成映射标记
};
