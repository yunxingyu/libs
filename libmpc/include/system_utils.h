
/**
 * @file string_utils.h
 * @author zzx (zzx@ldrobot.com)
 * @brief 系统工具类, 需要考虑跨平台实现，实现接口兼容
 * @version 0.1
 * @date 2022-05-22
 *
 * @copyright Copyright (c) 2021
 *
 */

#ifndef SYSTEM_UTILS_H
#define SYSTEM_UTILS_H  

#include <string>
#include <vector>
#include <cstdint>
#include <stdint.h>

enum WiFiState {
    WIFI_STATE_NONE = 0,
    WIFI_STATE_STA,
    WIFI_STATE_AP,
};

namespace SystemUtils {

struct SysCpuInfo {
    uint32_t usr  = 0;
    uint32_t nic  = 0;
    uint32_t sys  = 0;
    uint32_t idle = 0;
    uint32_t io   = 0;
    uint32_t irq  = 0;
    uint32_t sirq = 0;
};

/**
 * @brief 获取当前进程路径和名称
 * @param processdir
 * @param processname
 * @param len
 * @return size_t
 */
size_t GetSelfProcessPath(char* processdir, char* processname, size_t len);

/**
 * @brief 获取当前进程名称
 * @param name
 * @param len
 * @return size_t
 */
size_t GetSelfProcessName(char* name, size_t len);

/**
 * @brief 获取当前线程ID
 *
 * @param source
 * @return size_t
 */
uint32_t GetTid();

/**
 * @brief 获取当前进程PID
 *
 * @param source
 * @return size_t
 */
uint32_t GetPid();

/**
 * @brief 将进程绑定CPU运行
 * 
 * @param cpu_id 从1开始
 * @return true 
 * @return false 
 */
bool AttachCPU(int cpu_id);

/**
 * @brief 获取CPU整体使用率
 * @return unsigned long 
 */
unsigned long GetCpuTotalOccupy(SysCpuInfo &cpu_info);

/**
 * @brief 获取MAC地址
 * @return bool 
 */
bool GetMac(char* mac, const char* if_name, uint32_t len);

/**
 * @brief 获取IP地址
 * @return bool 
 */

bool GetIp(char* ip, const char* if_name, uint32_t len);

/**
 * @brief 获取WIFI信号强度
 * @return bool 
 */
int32_t GetWifiRssi(const char* if_name);

/**
 * @brief 检查程序单例运行
 * @param lock_file 
 * @return true 
 * @return false 
 */
bool CheckAppSingleton(const char* lock_file);

/**
 * @brief 检查markdata
 * @return true 
 * @return false 
 */
bool CheckMaskId();

/**
 * @brief Get the Wifi State object
 * @return WiFiState 
 */
WiFiState GetWifiState(void);

/**
 * @brief 获取所在目录
 * @param file_path
 * @return std::string
 */
std::string GetDirectory(const std::string &file_path);

/**
 * @brief 时间记录
 * @param str
 * @return void
 */
void TimeRecord(const char *str);

/**
 * @brief 
 * 
 * @param command 
 * @return int 
 */
int system_cmd(const char* command);

/**
 * @brief Get the Boot Reason object
 * 
 * @return std::string 
 */
std::string getBootReason();

/**
 * @brief 
 * 
 * @param command 
 * @return int 
 */
int system_ex(const char * command);

};   // namespace SystemUtils

#endif // SYSTEM_UTILS_H    