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

// 转换角度为弧度
double deg_to_rad(double degrees) {
    return degrees * M_PI / 180.0;
}

// 转换弧度为角度
double rad_to_deg(double radians) {
    return radians * 180.0 / M_PI;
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


<<<<<<< HEAD
std::pair<int, int> caculate_sunset_time(int year, int month, int day, double lat)
=======
std::pair<int, int> caculate_sunset_time(int year, int month, int day, double lat, char lat_dir, char lon_dir)
>>>>>>> parent of 886c698 (日落时间代码回退)
{
    // 从1.1开始计算第t天
    int day_of_year_start = day_of_year(month, day);
    int start_day_of_year = day_of_year(1, 1);
    int t = day_of_year_start - start_day_of_year + 1;

    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
        // 闰年
        if (month > 2) {
            t += 1; // 补偿闰年
        }
    }

    // 固定太阳赤纬的最高度数23°26′转换为度
    // const double obliquity = 23 + 26.0 / 60.0;

    // 计算太阳赤纬角φ
    // double solar_declination = sin_deg(360.0 * t / 365.0) * sin_deg(obliquity);
    double solar_declination = -23.44 * cos(deg_to_rad(360.0 * (t + 10) / 365.0));
    // double phi = arcsin(solar_declination);
    // if (lat_dir == 'S')
    // {
    //     phi = -phi;
    // }

    // 计算经度差θ
    // int lat_degrees = static_cast<int>(lat) / 100;
    // int lat_minutes = lat - (lat_degrees * 100);
    // double theta = arcsin(tan_deg(lat_degrees + lat_minutes / 60) * tan_deg(phi));
    int lat_degrees = static_cast<int>(lat) / 100;      // 提取度数部分
    int lat_minutes = lat - (lat_degrees * 100);    // 提取分钟部分
    double latitude = lat_degrees + lat_minutes / 60.0; // 转换为十进制度数
    double theta = rad_to_deg(acos(-tan(deg_to_rad(latitude)) * tan(deg_to_rad(solar_declination))));
    // 计算日落时间
    // double T_sunset = (18.0 + (theta / 360.0) * 24.0);
    double T_sunset = 12.0 + theta / 15.0;
    double adjustment_factor = 1.0;
<<<<<<< HEAD
    // if (lat_dir == 'S')
    // {
    //     solar_declination = -solar_declination;  // 南半球倾斜角取反
    //     if (54.0 < latitude && latitude <= 55.0)
    //     {
    //         adjustment_factor *= (1 + latitude / 1250);  // 调整因子
    //     }
    //     else if( 50.0 <latitude && latitude <= 54.0)
    //     {
    //         adjustment_factor *= (1 + latitude / 950);  // 调整因子
    //     }
    //     else if (45.0 < latitude && latitude <= 50.0)
    //     {
    //         adjustment_factor *= (1 + latitude / 1250);
    //     }
    //     else if (25.0 < latitude && latitude <= 45.0)
    //     {
    //         adjustment_factor *= (1 + latitude / 500);
    //     }
            
    //     else if (10.0 < latitude && latitude <= 25.0)
    //     {
    //         adjustment_factor *= (1 + latitude / 800);
    //     }

    //     else if (latitude <= 10.0)
    //     {
    //         adjustment_factor *= (1 + latitude / 600);
    //     }
    // }
=======
    if (lat_dir == 'S' && lon_dir == 'E')
    {
        solar_declination = -solar_declination;  // 南半球倾斜角取反
        if (54.0 < latitude && latitude <= 55.0)
        {
            adjustment_factor *= (1 + latitude / 1250);  // 调整因子
        }
        else if( 50.0 <latitude && latitude <= 54.0)
        {
            adjustment_factor *= (1 + latitude / 950);  // 调整因子
        }
        else if (45.0 < latitude && latitude <= 50.0)
        {
            adjustment_factor *= (1 + latitude / 1250);
        }
        else if (35.0 < latitude && latitude <= 45.0)
        {
            adjustment_factor *= (1 + latitude / 500);
        }
        else if (32.0 < latitude && latitude <= 35.0)
        {
            adjustment_factor *= (1 + latitude / 600);
        }
        else if (30.0 < latitude && latitude <= 32.0)
        {
            adjustment_factor *= (1 + latitude / 750);
        }
        else if (10.0 < latitude && latitude <= 30.0)
        {
            adjustment_factor *= (1 + latitude / 800);
        }
        else if (latitude <= 10.0)
        {
            adjustment_factor *= (1 + latitude / 600);
        }
    }
    else if (lat_dir == 'S' && lon_dir == 'W')
    {
        solar_declination = -solar_declination;  // 南半球倾斜角取反
        if (54.0 < latitude && latitude <= 55.0)
        {
            adjustment_factor *= (1 + latitude / 1250);  // 调整因子
        }
        else if( 50.0 <latitude && latitude <= 54.0)
        {
            adjustment_factor *= (1 + latitude / 750);  // 调整因子
        }
        else if (45.0 < latitude && latitude <= 50.0)
        {
            adjustment_factor *= (1 + latitude / 1250);
        }
        else if (35.0 < latitude && latitude <= 45.0)
        {
            adjustment_factor *= (1 + latitude / 400);
        }
        else if (32.0 < latitude && latitude <= 35.0)
        {
            adjustment_factor *= (1 + latitude / 450);
        }
        else if (30.0 < latitude && latitude <= 32.0)
        {
            adjustment_factor *= (1 + latitude / 550);
        }
        else if (10.0 < latitude && latitude <= 30.0)
        {
            adjustment_factor *= (1 + latitude / 750);
        }
        else if (latitude <= 10.0)
        {
            adjustment_factor *= (1 + latitude / 500);
        }
    }
>>>>>>> parent of 886c698 (日落时间代码回退)
    T_sunset *= adjustment_factor;
    int sunset_hour = static_cast<int>(T_sunset);
    int sunset_minutes = static_cast<int>((T_sunset - sunset_hour) * 60);
    // std::cout << "wpy sunset: t: " << t << " phi: " << phi << " theta: " << theta << " sunset: " << sunset_hour << ":" << sunset_minutes << std::endl;
    // std::cout << "wpy sunset: t: " << t << " theta: " << theta << " sunset: " << sunset_hour << ":" << sunset_minutes << std::endl;
    return {sunset_hour, sunset_minutes};
}