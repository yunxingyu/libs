#ifndef _SYSTEM_RESOURCE_INFO_H_
#define _SYSTEM_RESOURCE_INFO_H_

#include "data_common.h"
#include "shm_mod.h"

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

private:
    ShmMod shm_mod_;
    SystemInfo_S sys_inf_old_;
    SystemInfo_S sys_inf_new_;
    int four_g_fd_ = 0;

    int four_g_rssi_ = 0;
    bool m_opt4g_ = false; // 是否需要操作4G模块
    bool m_4gfd_open_ = false; // 4G模块文件描述符是否打开
    /* data */
};

#endif //_SYSTEM_RESOURCE_INFO_H_
