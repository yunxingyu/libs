#include "date_time.h"
#include <time.h>
#include <chrono>
#include <cmath>
#include <vector>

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

double GregorianToJD(int year, int month, int day, int hour, int minute ) {
    if (month < 3) {
        year -= 1;
        month += 12;
    }

    int A = year / 100;
    int B = 2 - A + A / 4;

    double jd = static_cast<int>(365.25 * (year + 4716)) + static_cast<int>(30.6001 * (month + 1)) + day + B - 1524.5;

    // 添加时间部分
    double fractionalDay = (hour + (minute) / 60.0) / 24.0;
    jd += fractionalDay;

    return jd;
}

void JDToGregorian(double jd, int &year, int &month, int &day, int &hour, int &minute) {
    jd += 0.5;
    int Z = static_cast<int>(jd);
    double F = jd - Z;

    int A;
    if (Z < 2299161) {
        A = Z;
    } else {
        int alpha = static_cast<int>((Z - 1867216.25) / 36524.25);
        A = Z + 1 + alpha - alpha / 4;
    }

    int B = A + 1524;
    int C = static_cast<int>((B - 122.1) / 365.25);
    int D = static_cast<int>(365.25 * C);
    int E = static_cast<int>((B - D) / 30.6001);

    day = B - D - static_cast<int>(30.6001 * E);
    month = (E < 14) ? E - 1 : E - 13;
    year = (month > 2) ? C - 4716 : C - 4715;

    double fractionalDay = F;
    hour = static_cast<int>(fractionalDay * 24);
    double fractionalHour = fractionalDay * 24 - hour;
    minute = static_cast<int>(fractionalHour * 60);
    
}

std::vector<double> caculate_sunset_time(double JD, int time_zone, int local_year, int local_mon, int local_day, double rtk_lat, double rtk_lon)
{
    if (rtk_lat > 200 || rtk_lon > 200 ||rtk_lat < -200 || rtk_lon < -200){
        rtk_lat = rtk_lat/100;
        rtk_lon = rtk_lon/100;
    }

    // NOAA新的日落时间计算公式

    // double JD = GregorianToJD(year,mon,day);
    double JC = (JD - 2451545.0) / 36525.0;

    double L0 = fmod(280.46646 + JC * (36000.76983 + 0.0003032 * JC), 360.0);
    double M = fmod(357.52911 + JC * (35999.05029 - 0.0001537 * JC), 360.0);

    double e = 0.016708634 - JC * (0.000042037 + 0.0000001267 * JC);
    
    double C = (1.914602 - JC*(0.004817 + 0.000014 * JC)) * sin(deg_to_rad(M))
    + (0.019993 - 0.000101 * JC) * sin(deg_to_rad(2 * M))
    + 0.000289 * sin(deg_to_rad(3 * M));

    double sunTrueLong = L0 + C;
    
    // 2.6 太阳视黄经 λ，修正项
    double omega = 125.04 - 1934.136 * JC;
    double lambdaSun = sunTrueLong - 0.00569 - 0.00478 * sin(deg_to_rad(omega));
    
    // 3. 计算黄赤交角
    double epsilon0 = 23 + (26 + ((21.448 - JC*(46.815 + JC*(0.00059 - JC*0.001813)))/60.0)) / 60.0;
    double epsilon = epsilon0 + 0.00256 * cos(deg_to_rad(omega));
    
    // 4. 计算太阳赤纬 δ (度)
    double delta = rad_to_deg(asin(sin(deg_to_rad(epsilon)) * sin(deg_to_rad(lambdaSun))));
    
    // 5. 计算方程时差（Equation of Time），单位：分钟
    double y = tan(deg_to_rad(epsilon / 2));
    y = y * y;
    double EoT = 4 * rad_to_deg( y * sin(2 * deg_to_rad(L0)) 
                - 2 * e * sin(deg_to_rad(M)) 
                + 4 * e * y * sin(deg_to_rad(M)) * cos(2 * deg_to_rad(L0))
                - 0.5 * y * y * sin(4 * deg_to_rad(L0))
                - 1.25 * e * e * sin(2 * deg_to_rad(M)) );

    double latRad = deg_to_rad(rtk_lat);
    double deltaRad = deg_to_rad(delta);
    double cosH0 = (sin(deg_to_rad(-0.833)) - sin(latRad) * sin(deltaRad)) / (cos(latRad) * cos(deltaRad));
    // double cosH1 = (sin(deg_to_rad(-6)) - sin(latRad) * sin(deltaRad)) / (cos(latRad) * cos(deltaRad));

    if (cosH0 < -1 || cosH0 > 1) {
        // std::cout << "该日期/位置不存在正常的日落（可能是极昼或极夜情况）" << std::endl;
        return {-1, -1};
    }

    double H0 = rad_to_deg(acos(cosH0));   // 日落时刻的时角（度）
    double H0_hours = H0 / 15.0;           // 转换为小时
    
    // 7. 计算太阳正午时刻（UTC），公式（以分钟为单位）
    //    solarNoon = 720 - 4 * 经度 - EoT (单位：分钟)
    double solarNoonMin = 720 - 4 * rtk_lon - EoT;
    
    // 8. 计算日落时间（UTC）分钟数
    double sunsetMinUTC = solarNoonMin + H0_hours * 60.0;
    double sunriseMinUTC = solarNoonMin - H0_hours * 60.0;
    // double darktime = solarNoonMin + H1_hours * 60.0;

    int sunset_hour, sunset_min, sunrise_hour, sunrise_min;

    // 用调用方传入的本地日期作为基准,避免靠近日界时 JDnow 推断本地日期出错位
    int year = local_year;
    int mon  = local_mon;
    int day  = local_day;
    double JD_midnight = GregorianToJD(year, mon, day, 0, 0);

    // 用 UTC 分钟数构造 JD 候选(注意:JD_midnight 是 UTC 0:00 的 JD,
    // 必须用 UTC 分钟数,不能用 local 分钟数,否则 JDsunset 会偏晚 timeZone 小时)
    // sunsetMinUTC / sunriseMinUTC 可能为负或 >= 1440(跨日日出/日落),
    // ±1 天的三个候选保证覆盖未来最近一次事件

    // 日落与日出需要不同的选择策略:
    //   日落:固定选"今天"的 dZero(不论过去或未来),
    //         用于 SunSetTime 判断"今天是否已日落"
    //   日出:选"未来最近"的一次(dZero 如果今天还没日出,dPlus 如果今天已日出),
    //         用于 SunSetTime 判断"距下一次日出还有多久"
    auto pickSunset = [](double /*dMinus*/, double dZero, double /*dPlus*/) {
        return dZero;
    };
    auto pickSunrise = [JD](double /*dMinus*/, double dZero, double dPlus) {
        return (dZero >= JD) ? dZero : dPlus;
    };

    double JDsunset_candidates[3] = {
        JD_midnight - 1.0 + sunsetMinUTC  / 1440.0,
        JD_midnight        + sunsetMinUTC  / 1440.0,
        JD_midnight + 1.0 + sunsetMinUTC  / 1440.0,
    };
    double JDsunrise_candidates[3] = {
        JD_midnight - 1.0 + sunriseMinUTC / 1440.0,
        JD_midnight        + sunriseMinUTC / 1440.0,
        JD_midnight + 1.0 + sunriseMinUTC / 1440.0,
    };

    double JDsunset  = pickSunset(JDsunset_candidates[0],  JDsunset_candidates[1],  JDsunset_candidates[2]);
    double JDsunrise = pickSunrise(JDsunrise_candidates[0], JDsunrise_candidates[1], JDsunrise_candidates[2]);

    // 回填 hour/min 给日志显示:从 JD 本身转 UTC 时分,再加 timeZone 转本地
    // (与 SunSetTime 中 JDToGregorian(JDsunset)+timeZone 保持一致)
    JDToGregorian(JDsunset,  year, mon, day, sunset_hour,  sunset_min);
    JDToGregorian(JDsunrise, year, mon, day, sunrise_hour, sunrise_min);
    sunset_hour  = (sunset_hour  + time_zone + 24) % 24;
    sunrise_hour = (sunrise_hour + time_zone + 24) % 24;

    return {JDsunset, JDsunrise};

}