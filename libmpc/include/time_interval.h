
/**
 * @file time_interval.h
 * @author TanHuan (th@ldrobot.com)
 * @brief 相对时间测量工具
 * @version 0.1
 * @date 2021-05-08
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <inttypes.h>
class TimeInterval {
 public:
    TimeInterval();
    ~TimeInterval();

    /**
     * @brief 开始计时 实际上设置了mLastTime为当前时间
     * @return uint64_t
     */
    uint64_t Tic();

    /**
     * @brief 返回上次Start以来的时间差，实际上调用的是Update();
     * @return uint64_t 
     */
    uint64_t Tac();

 private:
    uint64_t mLastInterval;
    uint64_t mLastTime;

    // 更新当前时间，用上次更新的时间来计算间隔时间。
    // 返回与上次调用Update之间的时间间隔
    uint64_t Update();
};
