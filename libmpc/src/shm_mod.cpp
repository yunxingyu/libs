
#include "shm_mod.h"
#include "date_time.h"
#include "default_config.h"
#include "file_utils.h"

typedef struct {
    int16_t id;
    int16_t size;
    int32_t offset;
} ModHeaderItem;

// 按 mod id 在共享内存的表项数组中定位，返回数组下标；找不到返回 -1。
// MOD_ID 编号调整后，FB 区扩到 0x9F、MGA 调试 mod 也回到 FB 区，
// 不再依赖“FB/CTL 连续排列”或“0xE0~0xE7 固定在表尾”这两条假设，任何 id 都能按表项查到。
static int32_t FindModItem(const ModHeaderItem *items, int32_t count, int16_t id) {
    for (int32_t i = 0; i < count; ++i) {
        if (items[i].id == id) return i;
    }
    return -1;
}

ShmMod::ShmMod() {
    if (FileUtils::FileExist(SHM_MOD_FILE)) {
        shm_ = new SharedMemory(SHM_MOD_FILE, 0);
        if (nullptr == shm_) return;
        mod_data_ptr_ = shm_->Ptr<uint8_t>();
        mod_count_ = *((int32_t *)mod_data_ptr_);
        mod_data_ptr_ += sizeof(int32_t);
        total_size_ = *((int32_t *)mod_data_ptr_);
        mod_data_ptr_ += sizeof(int32_t);
        fb_mod_count_ = *((int32_t *)mod_data_ptr_);
        mod_data_ptr_ += sizeof(int32_t);
        mod_lock_ = (std::atomic_bool *)(mod_data_ptr_ + mod_count_ * sizeof(ModHeaderItem));
    } else {
        shm_ = NULL;
    }
}

ShmMod::~ShmMod() {
    if (shm_) delete shm_;
}

int32_t ShmMod::GetModByID(int16_t id, void *mod_data) {
    if (!shm_) {
        return -1;
    }
    ModHeaderItem *items = (ModHeaderItem *)mod_data_ptr_;
    int32_t index = FindModItem(items, mod_count_, id);
    if (index < 0) {
        LOGE("mod id 0x%02X not found, mod_count_:%d", id, mod_count_);
        return -2;
    }
    ModHeaderItem *item = items + index;
    if (item->size <= 0) {
        LOGE("item->size:%d item->id:0x%02X id:0x%02X", item->size, item->id, id);
        return -2;
    }
    if (mod_data) {
        std::atomic_bool *locker = mod_lock_ + index;
        SPIN_LOCK(locker);
        memcpy(mod_data, mod_data_ptr_ + item->offset, item->size);
        SPIN_UNLOCK(locker);
    }
    return item->size;
}

int32_t ShmMod::SetModByID(int16_t id, void *mod_data) {
    if (!shm_ || NULL == mod_data) {
        return -1;
    }
    ModHeaderItem *items = (ModHeaderItem *)mod_data_ptr_;
    int32_t index = FindModItem(items, mod_count_, id);
    if (index < 0) {
        LOGE("mod id 0x%02X not found, mod_count_:%d", id, mod_count_);
        return -2;
    }
    ModHeaderItem *item = items + index;
    if (item->size <= 0) {
        LOGE("item->size:%d item->id:0x%02X id:0x%02X", item->size, item->id, id);
        return -2;
    }
    std::atomic_bool *locker = mod_lock_ + index;
    SPIN_LOCK(locker);
    memcpy(mod_data_ptr_ + item->offset, mod_data, item->size);
    SPIN_UNLOCK(locker);
    return item->size;
}

int32_t ShmMod::SetModByID(int16_t id, void *mod_data, uint32_t len) {
    if (!shm_ || NULL == mod_data) {
        return -1;
    }
    ModHeaderItem *items = (ModHeaderItem *)mod_data_ptr_;
    int32_t index = FindModItem(items, mod_count_, id);
    if (index < 0) {
        LOGE("mod id 0x%02X not found, mod_count_:%d", id, mod_count_);
        return -2;
    }
    ModHeaderItem *item = items + index;
    if (item->size <= 0 || static_cast<uint32_t>(item->size) != len) {
        LOGE("item->size:%d item->id:0x%02X id:0x%02X, len:%d", item->size, item->id, id, len);
        return -2;
    }
    std::atomic_bool *locker = mod_lock_ + index;
    SPIN_LOCK(locker);
    memcpy(mod_data_ptr_ + item->offset, mod_data, item->size);
    SPIN_UNLOCK(locker);
    return item->size;
}

int32_t ShmMod::Copy(uint8_t *buffer, int32_t buffer_size) {
    if (nullptr == shm_ || NULL == buffer) {
        LOGE("shm_ or buffer nullptr");
        return -1;
    }
    if (buffer_size < total_size_) {
        LOGE("input buffer Insufficient buffer_size:%d but total_size_:%d ", buffer_size, total_size_);
        return 0;
    }
    return shm_->MemGet(buffer, 0, total_size_);
}
