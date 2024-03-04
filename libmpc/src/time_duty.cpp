#include "time_duty.h"

#include "date_time.h"

TimeDuty::TimeDuty(uint32_t duty, std::function<void(void *param)> cb, void *param) {
    duty_           = duty;
    cb_             = cb;
    param_          = param;
    last_duty_time_ = GetSystemTickMs();
}

TimeDuty::~TimeDuty() {}

bool TimeDuty::OnDuty() {
    uint64_t curTime = GetSystemTickMs();
    if (curTime - last_duty_time_ >= duty_) {
        last_duty_time_ = curTime;
        cb_(param_);
        return true;
    }
    return false;
}
