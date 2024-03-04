#include "localtime_zone.h"
#include "file_utils.h"

#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>


#include <chrono>

/**
 * @brief 根据城市设置时区，城市内容为标准的Linux城市时区列表，相对于/usr/share/zoneinfo的路径
 *        具体可以 ls /usr/share/zoneinfo 查看，部分城市是位于根目录的，更多的城市是位于大洲/地区文件夹下
 *        例如：
 *          1. 位于根目录的：Hongkong，London, 直接输入即可，指令输出为
 *              ln -s /usr/share/zoneinfo/Hongkong /var/Run/localtime
 *          2. 位于大洲/地区目录的：Asia/Shanghai, US/Central，输入 Asia/Shanghai, US/Central 指令输出为
 *              ln -s /usr/share/zoneinfo/Asia/Shanghai /var/Run/localtime
 * @param city 
 * @return true 
 * @return false 
 */
bool LocalTimeZone::SetLocalTimeByCity(std::string city) {
    if(system("mkdir -p /var/Run") < 0) {
        LOGW("mkdir fail");
        return false;
    }

    char localtime_cmd[64];
    sprintf(localtime_cmd, "ln -snf /usr/share/zoneinfo/%s /var/Run/localtime", city.c_str());
    LOGD("localtime_cmd %s", localtime_cmd);

    // 链接新的localtime
    if(system(localtime_cmd) < 0) {
        LOGW("set localtime fail");
        return false;
    }
    return true;
}

/**
 * @brief 根据GMT整时区设置时区，内容为GMT时区，相对于/usr/share/zoneinfo的路径
 *        具体可以 ls /usr/share/zoneinfo 查看，GMT时区是位于根目录的，更多的城市是位于大洲/地区文件夹下
 *        例如：GMT+8时区，GMT-10时区
 *              ln -s /usr/share/zoneinfo/GMT+8 /var/Run/localtime
 *              ln -s /usr/share/zoneinfo/GMT-10 /var/Run/localtime
 *        本函数为了更加方便使用，入参为整形，直接设置±12以内的数值即可
 * 
 * @note 值得注意的是，GMT时间的文件名称和实际的GMT时区是反过来的！，GMT-8文件时GMT+8h，也就是东八区时间！如果你要直接操作GMT时间链接的话务必注意这一点。
 * 
 * @param ZoneGMT 
 * @return true 
 * @return false 
 */
bool LocalTimeZone::SetLocalTimeByGMT(int8_t ZoneGMT) {
    if(!FileUtils::FileExist("/usr/share/zoneinfo")) {
        LOGD("No found zoneinfo! use default zone GMT-8.");
        return false;
    }

    if(system("mkdir -p /var/Run") < 0) {
        LOGW("mkdir fail");
        return false;
    }

    char localtime_cmd[64];
    LOGD("ZoneGMT : %d", ZoneGMT);
    if (ZoneGMT >= 0) { // 正数不带+号，需要补上
        sprintf(localtime_cmd, "ln -snf /usr/share/zoneinfo/GMT-%d /var/Run/localtime", ZoneGMT);
    } else { // 差一个负号，负数自带负号
        sprintf(localtime_cmd, "ln -snf /usr/share/zoneinfo/GMT+%d /var/Run/localtime", (int8_t)(0 - ZoneGMT));
    }
    LOGD("localtime_cmd %s", localtime_cmd);

    // 链接新的localtime
    if(system(localtime_cmd) < 0) {
        LOGW("set localtime fail");
        return false;
    }
    return true;
}

/**
 * @brief 本函数如需使用需要拷贝到对应的代码库里面去，环境变量跨库设置是不生效的！！！
 * 
 *        根据GMT整时区设置本程序运行环境的本时区，内容为参照localtime文件的GMT时区
 *        与SetLocalTimeByGMT函数不同的是，调用本函数，localtime文件不会被改变，其它节点获取的localtime也不会改变
 *        本函数为了更加方便使用，入参为整形，直接设置±12以内的数值即可
 * 
 * @note 值得注意的是，GMT时间的文件名称和实际的GMT时区是反过来的！，GMT-8文件时GMT+8h，也就是东八区时间！如果你要直接操作GMT时间链接的话务必注意这一点。
 * 
 * @param ZoneGMT 
 * @return true 
 * @return false 
 */
bool LocalTimeZone::SetEnvTimeByGMT(int8_t ZoneGMT) {
    char localtime_cmd[64];
    LOGD("ZoneGMT : %d", ZoneGMT);
    if (ZoneGMT >= 0) { // 正数不带+号，需要补上
        sprintf(localtime_cmd, "TZ=GMT-%d", ZoneGMT);
    } else { // 差一个负号，负数自带负号
        sprintf(localtime_cmd, "TZ=GMT+%d", (int8_t)(0 - ZoneGMT));
    }
    LOGD("localtime_cmd %s", localtime_cmd);

    putenv(localtime_cmd);
    return true;
}


/**
 * @brief 将指定的tm时间结构转为时间戳，支持半时区。
 * 
 * @param tm 被转换的时间结构 (本地时间)
 * @param time_zone 小时时区
 * @param time_zone_min 分钟半时区
 * @return time_t 
 */
time_t LocalTimeZone::mktime(struct tm tm, int8_t time_zone, int8_t time_zone_min) {
    // int型小时和分钟，允许负值或者超过23的正值，最终都会在计算秒数的时候被处理
    tm.tm_hour -= time_zone;
    tm.tm_min -= time_zone_min;

    time_t total_seconds = 	timegm(&tm); // 计算时间戳, 使用GMT函数计算，因为时区此前已处理过
    return total_seconds;
}

/**
 * @brief 返回本地当前时间，目的是拿到正确的年月日
 * 
 * @param time_zone 
 * @param time_zone_min 
 * @return struct tm 
 */
struct tm LocalTimeZone::localtime_r(int8_t time_zone, int8_t time_zone_min) {
    time_t timep;
    time(&timep);
    timep = timep + (time_zone * 3600) + (time_zone_min * 60);
    struct tm gmt_start_time;
    gmtime_r(&timep, &gmt_start_time);   // UTC + time_zone 后的时间，使用gmtime转换，得到本地时间

    LOGD("Local %d:%d TimeZone, day %d, hour %d, min %d", time_zone, time_zone_min,
         gmt_start_time.tm_mday, gmt_start_time.tm_hour, gmt_start_time.tm_min);
    return gmt_start_time;
}

/**
 * @brief 以指定的时间戳计算本地时间，目的是拿到正确的年月日
 * 
 * @param timep 被指定的时间戳
 * @param time_zone 
 * @param time_zone_min 
 * @return struct tm 
 */
struct tm LocalTimeZone::localtime_r(time_t timep, int8_t time_zone, int8_t time_zone_min) {
    timep = timep + (time_zone * 3600) + (time_zone_min * 60);
    struct tm gmt_start_time;
    gmtime_r(&timep, &gmt_start_time);   // UTC + time_zone 后的时间，使用gmtime转换，得到本地时间

    LOGD("Local %d:%d TimeZone, day %d, hour %d, min %d", time_zone, time_zone_min,
        gmt_start_time.tm_mday, gmt_start_time.tm_hour, gmt_start_time.tm_min);
    return gmt_start_time;
}

/**
 * @brief 返回最接近15的倍数，用于计算半时区
 * 
 * @param num 
 * @return int 
 */
int LocalTimeZone::RoundToNearest15(int num) {
    // 如果num是15的倍数，直接返回
    if (num % 15 == 0)
        return num;
    // 否则，加上7（15的一半加1），然后除以15，再乘以15
    return ((num + 7) / 15) * 15;
}
