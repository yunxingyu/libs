#include "shm_path.h"

#include "date_time.h"
#include "default_config.h"
#include "file_utils.h"
#include "ld_log.h"

#define FORBID_PATH_MAX_SIZE 1000 * std::ceil(1 / (DEFAULT_RESOLUTION)) // 禁区预留1000m
#define PATH_MAX_SIZE EXTEND_MAX_AREA * std::ceil(1 / (DEFAULT_RESOLUTION * 3 * DEFAULT_RESOLUTION)) //< 弓字间距为3倍栅格宽度
// OFFSET_OF(MowPath, path_points) 为MowPath 前两个path_len、path_id成员的长度和
static const uint32_t share_mem_size_ = 
                sizeof(std::atomic_bool) + sizeof(MowRecordInfo) + 
                OFFSET_OF(MowPath, path_points) + (PATH_MAX_SIZE + FORBID_PATH_MAX_SIZE) * sizeof(Point2D);

ShmPath::ShmPath() {
    shm_ = new SharedMemory(SHM_PATH_FILE, share_mem_size_);
    if (shm_ == nullptr) {
        LOGE("creat path sharememory failed \n");
        mow_record_info_ptr_ = NULL;
        return;
    }
    uint32_t total_size = shm_->GetShareMemroySize();
    if (share_mem_size_ != total_size) {
        LOGE("creat path sharememory size failed\n");
        mow_record_info_ptr_ = NULL;
        delete shm_;
        shm_ = nullptr;
        return;
    }

    spin_lock_ = new SpinLock(shm_->Ptr<std::atomic_bool>());
    size_t offset = sizeof(std::atomic_bool);

    mow_record_info_ptr_ = shm_->Ptr<MowRecordInfo>(offset);
    offset += sizeof(MowRecordInfo);

    mow_path_ptr_ = shm_->Ptr<MowPath>(offset);
    offset += OFFSET_OF(MowPath, path_points);

    forbid_path_ptr_ = shm_->Ptr<MowPath>(offset);
    offset += OFFSET_OF(MowPath, path_points);

    forbid_path_point_ptr_ = shm_->Ptr<Point2D>(offset);
    offset += FORBID_PATH_MAX_SIZE * sizeof(Point2D);

    path_point_ptr_ = shm_->Ptr<Point2D>(offset);
    path_capacity_ = (share_mem_size_ - offset) / sizeof(Point2D);
    LOGD("offset:%d path_capacity_:%d share_mem_size_:%d", offset, path_capacity_, share_mem_size_);
}

ShmPath::~ShmPath() {
    if (nullptr != shm_) {
        LOGE("creat path sharememory failed \n");
        delete shm_;
    }
}

ShmPath *ShmPath::GetInstance() {
    static ShmPath shm_path;
    return &shm_path;
}

bool ShmPath::RestPath(void) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    mow_record_info_ptr_->mow_time = 0;
    mow_record_info_ptr_->mow_area = 0;
    mow_record_info_ptr_->recharge_times = 0;
    mow_record_info_ptr_->end_reason = 0;
    mow_record_info_ptr_->start_time = GetSystemTickMs();
    mow_record_info_ptr_->end_time = 0;

    mow_path_ptr_->path_len = 0;
    mow_path_ptr_->path_id = mow_record_info_ptr_->start_time;
    spin_lock_->unlock();

    return true;
}

bool ShmPath::GetMowRecordInfo(MowRecordInfo &mow_record_info) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    mow_record_info.mow_time = mow_record_info_ptr_->mow_time;
    mow_record_info.mow_area = mow_record_info_ptr_->mow_area;
    mow_record_info.recharge_times = mow_record_info_ptr_->recharge_times;
    mow_record_info.end_reason = mow_record_info_ptr_->end_reason;
    mow_record_info.start_time = mow_record_info_ptr_->start_time;
    mow_record_info.end_time = mow_record_info_ptr_->end_time;
    spin_lock_->unlock();
    return true;
}




bool ShmPath::UpdateMowTime(uint32_t mow_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    mow_record_info_ptr_->mow_time = mow_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetMowTime(uint32_t &mow_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    mow_time = mow_record_info_ptr_->mow_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::UpdatePointMowTime(uint32_t mow_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    mow_record_info_ptr_->point_mow_time = mow_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetPointMowTime(uint32_t &mow_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    mow_time = mow_record_info_ptr_->point_mow_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::UpdateRechargeTime(uint16_t recharge_times) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    mow_record_info_ptr_->recharge_times = recharge_times;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetRechargeTime(uint16_t &recharge_times) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    recharge_times = mow_record_info_ptr_->recharge_times;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::SetEndReason(uint16_t end_reason) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    mow_record_info_ptr_->end_reason = end_reason;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetEndReason(uint16_t &end_reason) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    end_reason = mow_record_info_ptr_->end_reason;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::SetEndMowTime(uint64_t end_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    mow_record_info_ptr_->end_time = end_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetEndMowTime(uint64_t &end_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    end_time = mow_record_info_ptr_->end_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::SetStartMowTime(uint64_t start_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    mow_record_info_ptr_->start_time = start_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetStartMowTime(uint64_t &start_time) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    start_time = mow_record_info_ptr_->start_time;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::UpdateMowArea(uint16_t mow_area) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    mow_record_info_ptr_->mow_area = mow_area;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetMowArea(uint16_t &mow_area) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    spin_lock_->lock();
    mow_area = mow_record_info_ptr_->mow_area;
    spin_lock_->unlock();
    return true;
}

bool ShmPath::AddPathPoint(const std::vector<Point2D> &path_points, bool all_reset) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    /*计算空间是否能够存储*/
    spin_lock_->lock();
    uint32_t input_path_len = path_points.size();
    if (all_reset) {
        if (input_path_len > path_capacity_) {
            memcpy((path_point_ptr_), path_points.data(), path_capacity_ * sizeof(Point2D));
            mow_path_ptr_->path_len = path_capacity_;
            LOGE("input:%d paths but memroy insufficient only store %d paths ", input_path_len, path_capacity_);
        } else {
            memcpy((path_point_ptr_), path_points.data(), input_path_len * sizeof(Point2D));
            mow_path_ptr_->path_len = input_path_len;
        }
    } else {
        if (mow_path_ptr_->path_len == path_capacity_) {
            LOGE("input:%d paths but memroy insufficient already store %d paths ", input_path_len, mow_path_ptr_->path_len);
            spin_lock_->unlock();
            return false;
        }

        if ((input_path_len + mow_path_ptr_->path_len) > path_capacity_) {
            int path_len = path_capacity_ - mow_path_ptr_->path_len;
            memcpy((path_point_ptr_ + mow_path_ptr_->path_len), path_points.data(), path_len * sizeof(Point2D));
            mow_path_ptr_->path_len += path_len;
            LOGE("input:%d paths but memroy insufficient only store %d paths ", input_path_len, path_len);
        } else {
            memcpy((path_point_ptr_ + mow_path_ptr_->path_len), path_points.data(), input_path_len * sizeof(Point2D));
            mow_path_ptr_->path_len += input_path_len;
        }
    }
    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetPathPoint(uint32_t path_num, MowPath &mow_path) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();

    if (path_num == 0 || path_num > mow_path_ptr_->path_len) {
        path_num = mow_path_ptr_->path_len;
    }

    uint32_t path_offset = mow_path_ptr_->path_len - path_num;

    if (mow_path.path_id == mow_path_ptr_->path_id) {
        if (path_offset >= mow_path_ptr_->path_len) {
            spin_lock_->unlock();
            // LOGE("get path offset out of bounds");
            return false;
        }

        mow_path.path_points.resize(path_num);
        memcpy(mow_path.path_points.data(), (path_point_ptr_ + path_offset), path_num * sizeof(Point2D));
    } else { // path id change
        path_num = mow_path_ptr_->path_len;
        mow_path.path_points.resize(path_num);
        memcpy(mow_path.path_points.data(), path_point_ptr_, path_num * sizeof(Point2D));
        mow_path.path_id = mow_path_ptr_->path_id;
    }
    mow_path.path_len = path_num;

    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetForbidPathPoint(MowPath &forbid_path) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    int path_num = forbid_path_ptr_->path_len;
    forbid_path.path_points.resize(path_num);
    memcpy(forbid_path.path_points.data(), forbid_path_point_ptr_, path_num * sizeof(Point2D));
    forbid_path.path_id = forbid_path_ptr_->path_id;
    forbid_path.path_len = path_num;

    spin_lock_->unlock();
    return true;
}

bool ShmPath::AddForbidPathPoint(MowPath &forbid_path) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    int path_num = forbid_path.path_len;
    if (path_num > FORBID_PATH_MAX_SIZE) {
        path_num = FORBID_PATH_MAX_SIZE;
    }
    forbid_path_ptr_->path_len = path_num;
    forbid_path_ptr_->path_id = forbid_path.path_id;
    memcpy(forbid_path_point_ptr_, forbid_path.path_points.data(), path_num * sizeof(Point2D));

    spin_lock_->unlock();
    return true;
}

bool ShmPath::GetAllPathPoint(MowPath &mow_path) {
    return GetPathPoint(0, mow_path);
}

bool ShmPath::GetCurPathType(ShowPoseType &path_type) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }
    if (mow_path_ptr_ == nullptr || path_point_ptr_ == nullptr) {
        return false;
    }
    spin_lock_->lock();
    if (mow_path_ptr_->path_len < 1) {
        spin_lock_->unlock();
        return false;
    } else {
        path_type = (path_point_ptr_ + mow_path_ptr_->path_len - 1)->type;
    }

    spin_lock_->unlock();
    return true;
}


bool ShmPath::SetPathIdAndLen(uint32_t path_len, uint64_t path_id) {
    if (nullptr == shm_) {
        LOGE("creat path sharememory failed \n");
        return false;
    }

    spin_lock_->lock();
    mow_path_ptr_->path_len = path_len;
    mow_path_ptr_->path_id = path_id;

    spin_lock_->unlock();
    return true;
}