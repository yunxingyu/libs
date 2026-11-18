
/**
 * @file date_time.h
 * @author TanHuan (th@ldrobot.com)
 * @brief 系统时间、服务器时间
 * @version 0.1
 * @date 2021-05-08
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <inttypes.h>

#include <chrono>
#include <thread>
#include <vector>


#define SleepMs(X) std::this_thread::sleep_for(std::chrono::milliseconds((X)))
#define NowMs() GetCurrentTickMs()


typedef uint64_t TimeStamp;

/**
 * @brief Get the Current Tick object
 * 系统绝对时间戳 从系统开机开始计时 单位us
 * 建议用CurrentTick做时间差，可以保证稳定的时间间隔
 * @return uint64_t
 */
uint64_t GetCurrentTick();

/**
 * @brief Get the Current Tick Sec object
 * 系统绝对时间戳 从系统开机开始计时 单位s
 * @return uint32_t
 */
uint32_t GetCurrentTickSec();

/**
 * @brief Get the Current Tick Ms object
 * 系统绝对时间戳 从系统开机开始计时 单位 ms
 * @return uint64_t
 */
uint64_t GetCurrentTickMs();

/**
 * @brief Get the System Tick Sec object
 * 与服务器对时时间(会跳变) 单位s
 * 注意不要用SystemTick去做时间差，当系统时间变化的时候会跳跃
 * @return uint64_t
 */
uint64_t GetSystemTickSec();

/**
 * @brief Get the System Tick Ms object
 * 与服务器对时时间(会跳变) 单位 ms
 * @return uint64_t
 */
uint64_t GetSystemTickMs();

/**
 * @brief Get the System Tick object
 * 与服务器对时时间(会跳变) 单位us
 * @return uint64_t
 */
uint64_t GetSystemTick();

/**
 * @brief 获取东8区的时间
 * @param microseconds
 * @return struct tm*
 */
struct tm *GetE8Time(uint64_t microseconds);

/**
 * @brief 获取系统时区的时间（时区设置参见localtime_zone）
 * 
 * @return struct tm* 
 */
struct tm * GetSystemLocalTime();

/**
 * @brief 微秒转换系统时区的时间（时区设置参见localtime_zone）
 * 
 * @param microseconds 
 * @return struct tm* 
 */
struct tm * GetSystemLocalTime(uint64_t microseconds);

/**
 * @brief 获取机器开机时间 单位us
 * @return TimeStamp
 */
inline TimeStamp Now() { return GetCurrentTick(); }

/**
 * @brief 通过时区获取当地现在时间
 * 
 * @param time_zone 
 * @return tm*
 
 */
tm* GetCurTime(int32_t time_zone);

int day_of_year(int month, int day);
double GregorianToJD(int year, int month, int day, int hour, int minute );
void JDToGregorian(double jd, int &year, int &month, int &day, int &hour, int &minute);
std::vector<double> caculate_sunset_time(double JD, int time_zone, int local_year, int local_mon, int local_day, double rtk_lat, double rtk_lon);
