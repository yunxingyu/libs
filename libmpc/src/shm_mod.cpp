
#include "shm_mod.h"
#include "date_time.h"
#include "default_config.h"
#include "file_utils.h"

// 驱动/刀盘电机调试 mod（MOD_ID_DRIVE_FL_STEER_MOTOR_FB ~ MOD_ID_DRIVE_CUTTER_MOTOR_B_FB，即 0xE0~0xE7）
// 在 FbModList 末尾连续排列，需与 mowpack_manager/src/mod_table.cpp 中 FbModList 末尾这段条目数保持一致
static constexpr int32_t DRIVE_DEBUG_MOD_COUNT = 8;

typedef struct {
    int16_t id;
    int16_t size;
    int32_t offset;
} ModHeaderItem;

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
    int32_t index = id;
    if (id >= MOD_ID_CHASSIS_CTL && id < MOD_ID_DRIVE_FL_STEER_MOTOR_FB) {
        index = id - MOD_ID_CHASSIS_CTL + fb_mod_count_;
    } else if (id >= MOD_ID_DRIVE_FL_STEER_MOTOR_FB && id < MOD_ID_DRIVE_FL_STEER_MOTOR_FB + DRIVE_DEBUG_MOD_COUNT) {
        // 驱动/刀盘电机调试 mod 位于 FbModList 末尾，按位置重映射到表尾
        index = mod_count_ - DRIVE_DEBUG_MOD_COUNT + (id - MOD_ID_DRIVE_FL_STEER_MOTOR_FB);
    }
    if (index < mod_count_) {
        // 因为在Mod表中的头，只在系统开机创建时才会被修改，所以这里不需要加锁，直接访问内存
        ModHeaderItem *item = (ModHeaderItem *)mod_data_ptr_;
        item += index;
        std::atomic_bool *locker = mod_lock_ + index;
        if ((item->id == id) && (item->size > 0)) {
            if (mod_data) {
                SPIN_LOCK(locker);
                memcpy(mod_data, mod_data_ptr_ + item->offset, item->size);
                SPIN_UNLOCK(locker);
            }
            return item->size;
        } else {
            LOGE("item->size:%d item->id:0x%02X id:0x%02X", item->size, item->id, id);
        }
    } else {
        LOGE("index:%d mod_count_:%d ", index, mod_count_);
    }
    return -2;
}

int32_t ShmMod::SetModByID(int16_t id, void *mod_data) {
    if (!shm_ || NULL == mod_data) {
        return -1;
    }
    int32_t index = id;
    if (id >= MOD_ID_CHASSIS_CTL && id < MOD_ID_DRIVE_FL_STEER_MOTOR_FB) {
        index = id - MOD_ID_CHASSIS_CTL + fb_mod_count_;
    } else if (id >= MOD_ID_DRIVE_FL_STEER_MOTOR_FB && id < MOD_ID_DRIVE_FL_STEER_MOTOR_FB + DRIVE_DEBUG_MOD_COUNT) {
        // 驱动/刀盘电机调试 mod 位于 FbModList 末尾，按位置重映射到表尾
        index = mod_count_ - DRIVE_DEBUG_MOD_COUNT + (id - MOD_ID_DRIVE_FL_STEER_MOTOR_FB);
    }
    if (index < mod_count_) {
        // 因为在Mod表中的头，只在系统开机创建时才会被修改，所以这里不需要加锁，直接访问内存
        ModHeaderItem *item = (ModHeaderItem *)mod_data_ptr_;
        item += index;
        std::atomic_bool *locker = mod_lock_ + index;
        if ((item->id == id) && (item->size > 0)) {
            SPIN_LOCK(locker);
            memcpy(mod_data_ptr_ + item->offset, mod_data, item->size);
            SPIN_UNLOCK(locker);
            return item->size;
        } else {
            LOGE("item->size:%d item->id:0x%02X id:0x%02X", item->size, item->id, id);
        }
    } else {
        LOGE("index:%d mod_count_:%d ", index, mod_count_);
    }
    return -2;
}

int32_t ShmMod::SetModByID(int16_t id, void *mod_data, uint32_t len) {
    if (!shm_ || NULL == mod_data) {
        return -1;
    }
    int32_t index = id;
    if (id >= MOD_ID_CHASSIS_CTL && index < 0xE0) {
        index = id - MOD_ID_CHASSIS_CTL + fb_mod_count_;
    } else if (id >= MOD_ID_DRIVE_FL_STEER_MOTOR_FB && id < MOD_ID_DRIVE_FL_STEER_MOTOR_FB + DRIVE_DEBUG_MOD_COUNT) {
        // 驱动/刀盘电机调试 mod 位于 FbModList 末尾，按位置重映射到表尾
        index = mod_count_ - DRIVE_DEBUG_MOD_COUNT + (id - MOD_ID_DRIVE_FL_STEER_MOTOR_FB);
    }
    
    if (index < mod_count_) {
        // 因为在Mod表中的头，只在系统开机创建时才会被修改，所以这里不需要加锁，直接访问内存
        ModHeaderItem *item = (ModHeaderItem *)mod_data_ptr_;
        item += index;
        std::atomic_bool *locker = mod_lock_ + index;
        if ((item->id == id) && (static_cast<uint32_t>(item->size) == len)) {
            SPIN_LOCK(locker);
            memcpy(mod_data_ptr_ + item->offset, mod_data, item->size);
            SPIN_UNLOCK(locker);
            return item->size;
        } else {
            LOGE("item->size:%d item->id:0x%02X id:0x%02X, len:%d", item->size, item->id, id, len);
        }
    } else {
        LOGE("index:%d mod_count_:%d ", index, mod_count_);
    }
    return -2;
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
