#include "shm_sta.h"
#include "default_config.h"

ShmSta::ShmSta() {
    total_size_ = GetDefTotalSize();
    shm_ = new SharedMemory(SHM_STA_FILE, total_size_);
    InitHeaders(shm_->Ptr<uint8_t>());
}

ShmSta::ShmSta(uint8_t *data_ptr) {
    shm_ = NULL;
    InitHeaders(data_ptr);
}
ShmSta::~ShmSta() {
    if (shm_) delete shm_;
}

void ShmSta::InitHeaders(uint8_t *data_ptr) {
    int32_t *i32_data_ptr = (int32_t *)data_ptr;
    sender_count_ptr_ = i32_data_ptr++; // first 4 bytes contain the count of all the senders
    name_ptr_ = (char *)i32_data_ptr;
    common_accu_ptr_ = (int32_t *)(name_ptr_ + MAX_PROGRESS_SENDER_CNT * MAX_SENDER_NAME_SIZE);
    error_accu_ptr_ = common_accu_ptr_ + STA_ACCU_ENUM_CNT;
    log_accu_sender_count_ptr_ = error_accu_ptr_ + MAX_ERROR_CODE_CNT;
    log_accu_sender_size_ptr_ = log_accu_sender_count_ptr_ + MAX_PROGRESS_SENDER_CNT;
    event_accu_sender_count_ptr_ = log_accu_sender_size_ptr_ + MAX_PROGRESS_SENDER_CNT;
    event_accu_sender_size_ptr_ = event_accu_sender_count_ptr_ + MAX_PROGRESS_SENDER_CNT;
    event_accu_count_ptr_ = event_accu_sender_size_ptr_ + MAX_PROGRESS_SENDER_CNT;
    event_accu_size_ptr_ = event_accu_count_ptr_ + MAX_EVENT_CODE_CNT;
    hist_ptr_ = (StaHistogram *)(event_accu_size_ptr_ + MAX_EVENT_CODE_CNT);
}

const StaHistogram *ShmSta::GetHistogram(StaHistogramID id) {
    if (id < STA_HIST_CNT) {
        return &hist_ptr_[id];
    }
    return NULL;
}

void ShmSta::AddHistogram(StaHistogramID id, int32_t value) {
    if (id < STA_HIST_CNT) {
        StaHistogram *hist = &hist_ptr_[id];
        if (id != hist->his_id) return;
        hist->value_count++;
        if (value < hist->value_min) hist->value_min = value;
        if (value > hist->value_max) hist->value_max = value;
        hist->value_total += value;
        hist->value_avg = hist->value_total / hist->value_count;
        int32_t index = (value - hist->his_min) / hist->his_seg;
        if (index < 0) index = 0;
        if (index >= HISTOGRAM_COUNTER_SIZE)
            index = HISTOGRAM_COUNTER_SIZE - 1;
        hist->value_counter[index]++;
    }
}
// Common Accumulators +
// Log Sender Accumulators +
// Error Code Accumulators +
// Event Code Count Accumulators +
// Event Code Size Accumulators +
// Event Sender Accumulators

int32_t ShmSta::AddCommonAccumulate(StaAccumulateID id, int32_t value) {
    if (id < STA_ACCU_ENUM_CNT) {
        common_accu_ptr_[id] += value;
        return common_accu_ptr_[id];
    }
    return -1;
}

int32_t ShmSta::AddEventSenderAccumulate(const char *sender, int32_t value) {
    if (sender) {
        int32_t index = GetSenderId(sender);
        if (index >= 0) {
            event_accu_sender_count_ptr_[index]++;
            event_accu_sender_size_ptr_[index] += value;
            return event_accu_sender_count_ptr_[index];
        }
    }
    return -1;
}

// add size and counter
int32_t ShmSta::AddEventAccumulate(EV_ID event_id, int32_t size) {
    if (event_id > 0 && event_id < MAX_EVENT_CODE_CNT) {
        event_accu_count_ptr_[event_id]++;
        event_accu_size_ptr_[event_id] += size;
        return event_accu_count_ptr_[event_id];
    }
    return -1;
}

int32_t ShmSta::AddLogSenderAccumulate(const char *sender, int32_t size) {
    if (sender) {
        int32_t index = GetSenderId(sender);
        if (index >= 0) {
            log_accu_sender_count_ptr_[index]++;
            log_accu_sender_size_ptr_[index] += size;
            return log_accu_sender_count_ptr_[index];
        }
    }
    return -1;
}

int32_t ShmSta::AddErrorAccumulate(int32_t error_id) {
    if (error_id > 0 && error_id < MAX_ERROR_CODE_CNT) {
        error_accu_ptr_[error_id]++;
        return error_accu_ptr_[error_id];
    }
    return -1;
}

bool ShmSta::IsOpenExist() {
    if (shm_) return shm_->IsOpenExist();
    return false;
}

int32_t ShmSta::GetDefTotalSize() {
    return MAX_PROGRESS_SENDER_CNT * MAX_SENDER_NAME_SIZE +
           sizeof(int32_t) * STA_ACCU_CNT +
           sizeof(StaHistogram) * STA_HIST_CNT;
}

int32_t ShmSta::Copy(uint8_t *data_ptr, int32_t size) {
    if (nullptr == shm_ || NULL == data_ptr) {
        LOGE("shm_ or data_ptr nullptr");
        return -1;
    }
    if (size < total_size_) {
        LOGE("input buffer Insufficient size:%d but total_size_:%d ", size, total_size_);
        return 0;
    }
    memcpy(data_ptr, shm_->Ptr<uint8_t>(), total_size_);
    return total_size_;
}

int32_t ShmSta::GetSenderId(const char *name) {
    // sender 字符串最大长度为16
    if (!name) return -1;

    // find the sender
    for (int32_t i = 0; i < *sender_count_ptr_; i++) {
        if (strncmp(name_ptr_ + i * MAX_SENDER_NAME_SIZE, name, MAX_SENDER_NAME_SIZE) == 0) {
            return i;
        }
    }

    // not find, add it
    if (*sender_count_ptr_ < MAX_PROGRESS_SENDER_CNT) {
        strncpy(name_ptr_ + *sender_count_ptr_ * MAX_SENDER_NAME_SIZE, name, MAX_SENDER_NAME_SIZE);
        (*sender_count_ptr_)++;
        return *sender_count_ptr_ - 1;
    }
    // not find and no space to add
    return -1;
}
