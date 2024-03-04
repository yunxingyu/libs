
/**
 * @file time_duty.h
 * @author TanHuan (th@ldrobot.com)
 * @brief 定时任务
 * @version 0.1
 * @date 2021-05-08
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <inttypes.h>

#include <functional>
class TimeDuty {
 public:
    TimeDuty(uint32_t duty, std::function<void(void *param)> cb, void *param);
    ~TimeDuty();

    /**
     * @brief 需要线程调用，当时间满足要求时，触发回调
     * @return true 
     * @return false 
     */
    bool OnDuty();

 private:
    uint32_t duty_           = 0;
    uint64_t last_duty_time_ = 0;
    std::function<void(void *param)> cb_;
    void *param_;
};

