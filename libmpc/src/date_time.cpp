#include "date_time.h"
#include <time.h>
#include <chrono>
#include <cmath>

// Seconds since 1970-1-1 00:00:00
uint64_t GetSystemTickSec() {
    auto now = std::chrono::system_clock::now();
    auto sec = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    return sec;
}

// Milli seconds since 1970-1-1 00:00:00
uint64_t GetSystemTickMs() {
    auto now   = std::chrono::system_clock::now();
    auto milli = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return milli;
}

// Micro seconds since 1970-1-1 00:00:00
uint64_t GetSystemTick() {
    auto now   = std::chrono::system_clock::now();
    auto micro = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count();
    return micro;
}

// std::chrono::steady_clock
// 为了表示稳定的时间间隔，后一次调用now()得到的时间总是比前一次的值大
// 这句话的意思其实是，如果中途修改了系统时间，也不影响now()的结果
// 每次tick都保证过了稳定的时间间隔。
uint64_t GetCurrentTick() {
    auto tp       = std::chrono::steady_clock::now();
    auto cur_time = std::chrono::duration_cast<std::chrono::microseconds>(tp.time_since_epoch()).count();
    return cur_time;
}

uint32_t GetCurrentTickSec() {
    auto tp         = std::chrono::steady_clock::now();
    time_t cur_time = std::chrono::duration_cast<std::chrono::seconds>(tp.time_since_epoch()).count();
    return cur_time;
}

uint64_t GetCurrentTickMs() {
    auto tp              = std::chrono::steady_clock::now();
    uint64_t runningTime = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()).count();
    return runningTime;
}

// 获取东8区的时间
struct tm *GetE8Time(uint64_t microseconds) {
    time_t tt = microseconds / 1000000;
    tt += 8 * 3600;
    return gmtime(&tt);
}

// 获取系统时区的时间（时区设置参见localtime_zone）
struct tm * GetSystemLocalTime()
{
    return GetSystemLocalTime(GetSystemTick());
}

struct tm * GetSystemLocalTime(uint64_t microseconds)
{
    time_t tt = microseconds / 1000000;
    return localtime(&tt);
}

tm * GetCurTime(int32_t time_zone) {
    time_t tt = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) + time_zone*3600;
    tm *gmtm  = gmtime(&tt);
    return gmtm;
}

double sin_deg(double degrees)
{
    const double DEG_TO_RAD = M_PI / 180.0;
    return std::sin(degrees * DEG_TO_RAD);
}

double tan_deg(double degrees) {
    const double DEG_TO_RAD = M_PI / 180.0;
    return std::tan(degrees * DEG_TO_RAD);
}

double arcsin(double x) {
    const double RAD_TO_DEG = 180.0 / M_PI;
    return std::asin(x) * RAD_TO_DEG;
}

int day_of_year(int month, int day)
{
    static const int days_in_months[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int day_of_year = day;
    for (int i = 0; i < month -1; ++i){
        day_of_year += days_in_months[i];
    }
    return day_of_year;
}


std::pair<int, int> caculate_sunset_time(int year, int month, int day, double lat, double lon, char lat_dir, bool use_utc)
{
    // 从春分开始计算第t天
    int day_of_year_start = day_of_year(month, day);
    int start_day_of_year = day_of_year(3, 21);
    int t = day_of_year_start - start_day_of_year + 1;

    // 如果目标日期在春分之前，加上365天
    if (t == 0 || t < 0) {
        t += 365;
    }

    // 固定太阳赤纬的最高度数23°26′转换为度
    const double obliquity = 23 + 26.0 / 60.0;

    // 计算太阳赤纬角φ
    double solar_declination = sin_deg(360.0 * t / 365.0) * sin_deg(obliquity);
    double phi = arcsin(solar_declination);

    if (lat_dir == 'S')
    {
        phi = -phi;
    }

    // 计算经度差θ
    int lat_degrees = static_cast<int>(lat) / 100;
    int lat_minutes = lat - (lat_degrees * 100);
    double theta = arcsin(tan_deg(lat_degrees + lat_minutes / 60) * tan_deg(phi));

    // 计算日落时间
    if (use_utc)
    {
        int timeZone = static_cast<int>(std::round(lon / 1500));
        double T_sunset = (18.0 + (theta / 360.0) * 24.0) + timeZone;
    }else{
        double T_sunset = 18.0 + (theta / 360.0) * 24.0;
    }
    int sunset_hour = static_cast<int>(T_sunset);
    int sunset_minutes = static_cast<int>((T_sunset - sunset_hour) * 60);
    return {sunset_hour, sunset_minutes};
}