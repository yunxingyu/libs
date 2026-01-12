#ifndef _SYSTEM_RESOURCE_INFO_H_
#define _SYSTEM_RESOURCE_INFO_H_

#include "data_common.h"
#include "shm_mod.h"
#include "shm_cfg.h"

class SystemResInfo {
public:

    // 默认不操作4G模块，因为串口是独占的。
    // 除iot节点外，不操作4G模块（不调用Use4GFd）
    SystemResInfo();

    ~SystemResInfo();
    bool UpdataSystemResInfo(void);
    bool UpdataMowNetInfo(void);
    bool UpdataSysTempInfo(void);

    void Set4GRSSI(int rssi); // iot节点调用。
    bool UpdataRssiInfo(void);

    // 下面三个函数在2025.9月后可以删除。后期只在iot节点操作串口。这个类的和4G相关的接口可以删除。
    bool Open4gFd(bool bOpen);
    bool Get4gFdIsOpen(void);
    void Use4GFd(); // 这个一般只需要调用一次。只在iot中调用。

    /**
     * @brief 检测CPU异常
     * @return true表示检测到异常，false表示正常
     * 
     * 检测CPU使用率是否持续>95%超过1分钟
     */
    bool CheckCpuAnomaly(void);

    /**
     * @brief 检测内存/磁盘空间异常
     * @return true表示检测到异常，false表示正常
     * 
     * 检测/oem、/userdata、/tmp空间是否被写满
     */
    bool CheckMemoryAnomaly(void);

    /**
     * @brief 获取指定路径的磁盘空间是否写满
     * @param path 要检查的路径 ("/oem", "/userdata", "/tmp")
     * @return true表示空间已写满，false表示空间充足
     */
    bool IsDiskSpaceFull(const std::string &path) const;

    /**
     * @brief 获取/oem空间是否写满
     * @return true表示已写满，false表示空间充足
     */
    bool IsOemSpaceFull(void) const;

    /**
     * @brief 获取/userdata空间是否写满
     * @return true表示已写满，false表示空间充足
     */
    bool IsUserdataSpaceFull(void) const;

    /**
     * @brief 获取/tmp空间是否写满
     * @return true表示已写满，false表示空间充足
     */
    bool IsTmpSpaceFull(void) const;

private:
    bool CommandExecution(const std::string &command, const std::string &modes, std::string &exec_result);
    bool GetMowpackNodeMemInfo(void);
    bool GetMowpackNodeCpuInfo(void);
    bool GetSysTempInfo(void);
    bool GetMowpackNodeNetInfo(void);
    bool GetWifiRssi(void);
    bool FourGStart(void);
    bool FourGStop(void);
    int SerialBaudRateToBits(uint32_t baudrate);
    int16_t FourGConvertRssi(int16_t input);
    bool Get4GRssi(void);

    /**
     * @brief 检查指定路径的磁盘空间
     * @param path 要检查的路径
     * @param threshold_bytes 阈值，单位字节，可用空间小于此值认为写满
     * @return true表示空间不足（被写满），false表示空间充足
     */
    bool CheckDiskSpace(const std::string &path, uint64_t threshold_bytes);
private:
    ShmMod shm_mod_;
    ShmCfg mp_cfg_;
    SystemInfo_S sys_inf_old_;
    SystemInfo_S sys_inf_new_;
    int four_g_fd_ = 0;

    int four_g_rssi_ = 0;
    bool m_opt4g_ = false; // 是否需要操作4G模块
    bool m_4gfd_open_ = false; // 4G模块文件描述符是否打开

    // CPU异常检测相关
    uint64_t cpu_high_start_time_ms_ = 0;                       // CPU使用率开始超过95%的时间
    bool cpu_anomaly_detected_ = false;                         // 是否已检测到CPU异常
    static constexpr uint8_t CPU_HIGH_THRESHOLD = 95;           // CPU使用率阈值(默认)
    static constexpr uint64_t CPU_HIGH_DURATION_MS = 60 * 1000; // 持续1分钟

    // 内存异常检测相关
    bool memory_anomaly_detected_ = false;                                  // 是否已检测到内存异常
    static constexpr uint32_t DISK_SPACE_THRESHOLD_OEM_KB = 1;              // /oem空间阈值1KB(默认)
    static constexpr uint32_t DISK_SPACE_THRESHOLD_USERDATA_KB = 1024;      // /userdata空间阈值1024KB(默认)
    static constexpr uint32_t DISK_SPACE_THRESHOLD_TMP_KB = 1024;           // /tmp空间阈值1024KB(默认)
    
    // 各个路径的磁盘空间状态（单独统计）
    bool oem_space_full_ = false;        // /oem空间是否写满,true表示写满，false表示空间充足
    bool userdata_space_full_ = false;   // /userdata空间是否写满
    bool tmp_space_full_ = false;        // /tmp空间是否写满
};

#endif //_SYSTEM_RESOURCE_INFO_H_
