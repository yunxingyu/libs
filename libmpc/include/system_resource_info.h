#ifndef _SYSTEM_RESOURCE_INFO_H_
#define _SYSTEM_RESOURCE_INFO_H_

#include "data_common.h"
#include "shm_mod.h"

class SystemResInfo {
public:
    SystemResInfo(/* args */);
    ~SystemResInfo();
    bool UpdataSystemResInfo(void);
    bool UpdataMowNetInfo(void);
    bool UpdataSysTempInfo(void);
    bool UpdataRssiInfo(void);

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
    /* data */
};

#endif //_SYSTEM_RESOURCE_INFO_H_
