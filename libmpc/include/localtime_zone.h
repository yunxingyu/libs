/**
 * @file localtime_zone.h
 * @author 陈世桓 (csh@ldrobot.com)
 * @brief 设置本地时区的接口，调用本接口设置后，即可使用localtime()函数获取正确的时区
 * @version 0.1
 * @date 2022-10-27
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#pragma once

#include <inttypes.h>
#include <string>
#include <chrono>

#include "file_utils.h"
#include "ld_log.h"

class LocalTimeZone {
public:
    LocalTimeZone();
    ~LocalTimeZone();

    static bool SetLocalTimeByGMT(int8_t ZoneGMT);
    static bool SetLocalTimeByCity(std::string city);
    static bool SetEnvTimeByGMT(int8_t ZoneGMT);

    static time_t mktime(struct tm tm, int8_t time_zone, int8_t time_zone_min = 0);
    static struct tm localtime_r(int8_t time_zone, int8_t time_zone_min = 0);
    static struct tm localtime_r(time_t timep, int8_t time_zone, int8_t time_zone_min = 0);
    static int RoundToNearest15(int num);
};
