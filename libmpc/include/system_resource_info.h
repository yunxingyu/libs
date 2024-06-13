#ifndef _SYSTEM_RESOURCE_INFO_H_
#define _SYSTEM_RESOURCE_INFO_H_

#include "shm_mod.h"
#include "data_common.h"

class SystemResInfo {
public:
    SystemResInfo(/* args */);
    ~SystemResInfo();
    bool UpdataSystemResInfo(bool node_res_info,bool net_info);
    bool UpdataSystemResInfo(void);

private:
    bool CommandExecution(const std::string &command, const std::string &modes, std::string &exec_result);
    bool GetMowpackNodeMemInfo(void);
    bool GetMowpackNodeCpuInfo(void);
    bool GetMowpackNodeNetInfo(void);

private:
    ShmMod shm_mod_;
    SystemResInfo_S sys_res_inf_old_;
    SystemResInfo_S sys_res_inf_new_;
    /* data */
};

#endif //_SYSTEM_RESOURCE_INFO_H_
