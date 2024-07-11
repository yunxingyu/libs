#include "shared_memory.h"
#include "date_time.h"
#include "file_utils.h"
#include "ld_log.h"
#include <atomic>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

SharedMemory::SharedMemory(size_t size) : SharedMemory(NULL, size) {
}

SharedMemory::SharedMemory(const char *filepath, size_t size) : data_ptr_(MAP_FAILED), data_size_(size) {
    MmapShareMemory(filepath, size);
}

bool SharedMemory::MmapShareMemory(const char *filepath, size_t size) {
    if (mmap_flag_) {
        LOGD("mmap_flag_, return");
        return mmap_flag_;
    }
    exists_flag_ = false;
    int32_t shm_head_size = sizeof(std::atomic_bool) + sizeof(int32_t) + sizeof(int32_t) + sizeof(uint64_t);
    data_size_ = size;
    share_size_ = data_size_ + shm_head_size;

    if (filepath != NULL) { // check and mkdir dir
        std::string dir = FileUtils::SplitNameFromFullPath(filepath);
        FileUtils::CreateDir(dir);
        int fd = open(filepath, O_CREAT | O_RDWR | O_EXCL, 0660);
        if ((fd == -1)) {
            if ((errno == EEXIST)) { // already exists
                fd = open(filepath, O_RDWR, 0660);
                exists_flag_ = true;
            } else {
                LOGE("Create share memory failure file:%s share_size_:%d", filepath, share_size_);
                return false;
            }
        }

        int32_t truncate_ret = 0;
        if (exists_flag_ == false) { // new created, resize to given share_size_.
            truncate_ret = ftruncate(fd, share_size_);
        } else {
            share_size_ = FileUtils::GetFileSize(filepath);
        }

        if (truncate_ret == 0) {
            share_ptr_ = (uint8_t *)mmap(NULL, share_size_, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
            LOGD("Create share memory file:%s share_size_:%d", filepath, share_size_);
        }
        close(fd);
    } else {
        LOGD("Create share memory anonymous share_size_:%d", share_size_);
        share_ptr_ = (uint8_t *)mmap(NULL, share_size_, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    }
    data_ptr_ = MAP_FAILED;
    if (share_ptr_ == MAP_FAILED) {
        LOGE("Create share memory failure file:%s share_size_:%d", filepath, share_size_);
        return false;
    }

    data_ptr_ = share_ptr_ + shm_head_size;
    if (exists_flag_ == false) {
        memset(share_ptr_, 0, share_size_); // if new created, set data to zero
        spin_lock_          = new SpinLock((std::atomic_bool *)share_ptr_);
        *((int32_t *)(share_ptr_ + sizeof(std::atomic_bool))) = share_size_;
        data_use_len_       = ((int32_t *)(share_ptr_ + sizeof(std::atomic_bool) + sizeof(int32_t)));
        data_write_time_    = ((uint64_t *)(share_ptr_ + sizeof(std::atomic_bool) + sizeof(int32_t) + sizeof(int32_t)));
        spin_lock_->unlock();
    } else {
        spin_lock_          = new SpinLock((std::atomic_bool *)share_ptr_);
        share_size_         = *((int32_t *)(share_ptr_ + sizeof(std::atomic_bool)));
        data_use_len_       = ((int32_t *)(share_ptr_ + sizeof(std::atomic_bool) + sizeof(int32_t)));
        data_write_time_    = ((uint64_t *)(share_ptr_ + sizeof(std::atomic_bool) + sizeof(int32_t) + sizeof(int32_t)));
        data_size_          = share_size_ - shm_head_size;
    }
    file_path_ = filepath;
    mmap_flag_ = true;
    return true;
}

void SharedMemory::MunmapShareMemory() {
    if (share_ptr_ != MAP_FAILED) {
        munmap(share_ptr_, share_size_);
        delete spin_lock_;
        mmap_flag_ = false;
    }
}

void SharedMemory::Clear() {
    if (data_ptr_ != MAP_FAILED) {
        spin_lock_->lock();
        memset(data_ptr_, 0, data_size_);
        spin_lock_->unlock();
    }
}

bool SharedMemory::ExpendSize(int32_t new_size) {
    // expand file size
    if (new_size <= data_size_) return true;
    // open file
    int fd = open(file_path_.c_str(), O_CREAT | O_RDWR | O_EXCL, 0660);
    if ((fd == -1)) {
        if ((errno == EEXIST)) { // already exists
            fd = open(file_path_.c_str(), O_RDWR, 0660);
            exists_flag_ = true;
        } else {
            return false;
        }
    }
    // expand file size
    int32_t truncate_ret = 0;
    if (exists_flag_ == false) { // new created, resize to given share_size_.
        truncate_ret = ftruncate(fd, new_size);
    }
    close(fd);
    return truncate_ret == 0;
}

int32_t SharedMemory::MemGet(void *dst, int32_t offset, int32_t size) {
    if (data_ptr_ != MAP_FAILED) {
        if (offset + size > data_size_) return 0;
        spin_lock_->lock();
        memcpy(dst, ((uint8_t *)data_ptr_) + offset, size);
        spin_lock_->unlock();
        return size;
    }
    return 0;
}

int32_t SharedMemory::MemSet(const void *src, int32_t offset, int32_t size) {
    if (data_ptr_ != MAP_FAILED) {
        if (offset + size > data_size_) return 0;
        spin_lock_->lock();
        memcpy(((uint8_t *)data_ptr_) + offset, src, size);
        spin_lock_->unlock();
        return size;
    }
    return 0;
}

int32_t SharedMemory::MemSet(void *dst, int32_t size) {
    if (size <= 0 || size > data_size_) {
        return 0;
    }
    if ((*data_use_len_ = MemSet((uint8_t *)dst, 0, size)) == 0) {
        return 0;
    }
    *data_write_time_ = NowMs();
    return *data_use_len_;
}

int32_t SharedMemory::MemGet(const void *src, int32_t size) {
    return MemGet((uint8_t *)src, 0, *data_use_len_);
}

SharedMemory::~SharedMemory() {
    MunmapShareMemory();
}

SharedMemory::operator bool() const { return data_ptr_ != MAP_FAILED; }
size_t SharedMemory::GetShareMemroySize() const { return data_size_; }
bool SharedMemory::IsOpenExist() { return exists_flag_; }
int32_t SharedMemory::GetDataUseLen() { return *data_use_len_; }
uint64_t SharedMemory::GetDataWriteTime() { return *data_write_time_; }
