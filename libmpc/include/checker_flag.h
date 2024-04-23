/**
 * @file checker_flag.h
 * @author wh (wh@ldrobot.com)
 * @brief 计时器
 * @version 0.1
 * @date 2021-06-29
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <inttypes.h>
#include <mutex>

class CheckerFlag {
 public:
    CheckerFlag();

    /**
     * @brief return true only once when sum of interval >= total
     *
     * @param total
     * @param interval add to mTime
     * @return true Once mTime >= total
     * @return false
     */
    bool Check(const int32_t &total, const int32_t &interval);

    /**
     * @brief Status of mFlag
     *
     * @return true Check() has returned true
     * @return false
     */
    bool Status();

    /**
     * @brief Reset mFalg
     *
     */
    void Reset();

    /**
     * @brief Set mFlag
     *
     */
    void Set();

    /**
     * @brief Value of mTime
     *
     * @return mTime
     */
    int32_t Get();

 private:
    int32_t mTime;
    bool mFlag;
    std::mutex lock_;
};

