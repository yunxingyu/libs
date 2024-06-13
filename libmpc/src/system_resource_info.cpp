#include "system_resource_info.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

#include "date_time.h"

const static std::unordered_map<std::string, bool> node_name_map = {
    {"carrier", true}, {"vslam", true}, {"sensor_node", true}, {"mpnav", true}, {"mpmt", true}, {"iot", true}, {"zhub", true}, {"fusionP", true}, {"mptask", true}, {"ui", true}, {"./mpm", true}};

SystemResInfo::SystemResInfo(/* args */) {
}

SystemResInfo::~SystemResInfo() {
}

bool SystemResInfo::CommandExecution(const std::string &command, const std::string &modes, std::string &exec_result) {
    FILE *fp = popen(command.c_str(), modes.c_str());
    if (!fp) {
        LOGE("Error: Could not execute command:%s modes:%s ", command.c_str(), modes.c_str());
        return false;
    }

    char buffer[256];
    // std::string output;
    while (fgets(buffer, sizeof(buffer), fp)) {
        exec_result += buffer;
    }

    pclose(fp);
    return true;
}

bool SystemResInfo::GetMowpackNodeMemInfo(void) {
    std::string exec_result;
    bool ret = CommandExecution("procrank", "r", exec_result);
    if (!ret) {
        LOGE("procrank command execution failed");
        return ret;
    }
    LOGD("exec_result:%ld\n%s \n", exec_result.size(), exec_result.c_str());
    std::istringstream exec_iss(exec_result);
    std::string line;
    uint16_t node_id = 0;
    while (std::getline(exec_iss, line)) {
        if (line.find("total") == std::string::npos) {
            // PID       Vss      Rss      Pss      Uss  cmdline
            // 14437   631656K   47784K   39449K   35712K  carrier
            // LOGD("%s\n", line.c_str());
            std::istringstream line_iss(line);
            std::string pid, vss, rss, pss, uss, cmdline;
            line_iss >> pid >> vss >> rss >> pss >> uss >> cmdline;
            if (node_name_map.count(cmdline) > 0) {
                uint32_t node_rss = std::stol(rss);
                uint32_t node_uss = std::stol(uss);
                uint32_t node_pid = std::stol(pid);
                uint32_t node_rss_min = node_rss;
                uint32_t node_rss_max = node_rss;
                uint32_t node_uss_min = node_uss;
                uint32_t node_uss_max = node_uss;
                // 查找历史极值
                size_t i = 0;
                for (i = 0; i < sys_res_inf_old_.mow_node_res_info.node_conut; i++) {
                    if (cmdline == sys_res_inf_old_.mow_node_res_info.node_res_info[i].node_name) {
                        if (sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.rss_max > node_rss_max) {
                            node_rss_max = sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.rss_max;
                        }
                        if (sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.rss_min < node_rss_min) {
                            node_rss_min = sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.rss_min;
                        }
                        if (sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.uss_max > node_uss_max) {
                            node_uss_max = sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.uss_max;
                        }
                        if (sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.uss_min < node_uss_min) {
                            node_uss_min = sys_res_inf_old_.mow_node_res_info.node_res_info[i].mem_info.uss_min;
                        }
                        break;
                    }
                }
                size_t cpy_size = sizeof(sys_res_inf_old_.mow_node_res_info.node_res_info[node_id].node_name);
                if (cpy_size < cmdline.size()) {
                    cpy_size = cmdline.size();
                }

                memcpy(sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].node_name, cmdline.c_str(), cpy_size);
                sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].node_pid = node_pid;
                sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].mem_info.rss = node_rss;
                sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].mem_info.uss = node_uss;
                sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].mem_info.rss_max = node_rss_max;
                sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].mem_info.rss_min = node_rss_min;
                sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].mem_info.uss_max = node_uss_max;
                sys_res_inf_new_.mow_node_res_info.node_res_info[node_id].mem_info.uss_min = node_uss_min;
                node_id++;
                // LOGD("node_rss:%d node_uss:%d cmdline:%s rss:%s", node_rss, node_uss, cmdline.c_str(), rss.c_str());
            }

        } else {
            // LOGD("total line:%s", line.c_str());
            std::istringstream line_iss(line);
            std::string RAM, totalStr, freeStr, buffers, cached, shmem, slab;
            // RAM: 2023536K total, 1583016K free, 30848K buffers, 225844K cached, 54160K shmem, 59124K slab
            line_iss >> RAM >> totalStr >> freeStr >> freeStr >> buffers >> buffers >> cached >> cached >> shmem >> shmem >> slab >> slab;
            sys_res_inf_new_.sys_mem_info.total = std::stol(totalStr);
            sys_res_inf_new_.sys_mem_info.free = std::stol(freeStr);
            sys_res_inf_new_.sys_mem_info.buffers = std::stol(buffers);
            sys_res_inf_new_.sys_mem_info.cached = std::stol(cached);
            sys_res_inf_new_.sys_mem_info.shmem = std::stol(shmem);
            sys_res_inf_new_.sys_mem_info.slab = std::stol(slab);
        }
    }
    sys_res_inf_new_.mow_node_res_info.node_conut = node_id;
    // LOGD("sys_res_inf_new_.mow_node_res_info.node_conut:%d", sys_res_inf_new_.mow_node_res_info.node_conut);
    return true;
}

bool SystemResInfo::GetMowpackNodeCpuInfo(void) {
    std::string exec_result;
    bool ret = CommandExecution("top -n 1", "r", exec_result);
    if (!ret) {
        LOGE("top command execution failed");
        return ret;
    }
    LOGD("exec_result:%ld\n%s \n", exec_result.size(), exec_result.c_str());
    //     	top
    // Mem: 581172K used, 1442364K free, 54788K shrd, 40528K buff, 351412K cached
    // CPU:   5% usr   3% sys   0% nic  87% idle   3% io   0% irq   0% sirq
    // Load average: 2.42 2.58 2.58 1/230 28271
    //   PID  PPID USER     STAT   VSZ %VSZ %CPU COMMAND
    // 14437 14404 root     S     616m  31%   2% carrier
    // 14452 14404 root     S     855m  43%   1% sensor_node
    std::istringstream exec_iss(exec_result);
    std::string line;
    if (std::getline(exec_iss, line)) {
        // Mem: 581172K used, 1442364K free, 54788K shrd, 40528K buff, 351412K cached
        // std::istringstream line_iss(line);
        // std::string Mem, used_name, free_name, shrd_name, buff_name, cached_name;
        // std::string used_value, free_value, shrd_value, buff_value, cached_value;
        // int used_mem, free_mem, shrd_mem, buff_mem, cached_mem;
        // line_iss >> Mem >> used_value >> used_name >> free_value >> free_name >> shrd_value >> shrd_name >> buff_value >> buff_name >> cached_value >> cached_name;
        // used_mem = std::stol(used_value);
        // free_mem = std::stol(free_value);
        // shrd_mem = std::stol(shrd_value);
        // buff_mem = std::stol(buff_value);
        // cached_mem = std::stol(cached_value);
        // LOGD("Mem:%s:%s %dM", used_name.c_str(), used_value.c_str(), used_mem / 1024);
        // LOGD("Mem:%s:%s %dM", free_name.c_str(), free_value.c_str(), free_mem / 1024);
        // LOGD("Mem:%s:%s %dM", shrd_name.c_str(), shrd_value.c_str(), shrd_mem / 1024);
        // LOGD("Mem:%s:%s %dM", buff_name.c_str(), buff_value.c_str(), buff_mem / 1024);
        // LOGD("Mem:%s:%s %dM", cached_name.c_str(), cached_value.c_str(), cached_mem / 1024);
    }

    if (std::getline(exec_iss, line)) {
        // CPU:   5% usr   3% sys   0% nic  87% idle   3% io   0% irq   0% sirq
        std::istringstream line_iss(line);
        std::string CPU, usr_name, sys_name, nic_name, idle_name, io_name, irq_name, sirq_name;
        std::string usr_value, sys_value, nic_value, idle_value, io_value, irq_value, sirq_value;
        // int usr_cpu, sys_cpu, nic_cpu, idle_cpu, io_cpu, irq_cpu, sirq_cpu;
        // CPU:   5% usr   3% sys   0% nic  87% idle   3% io   0% irq   0% sirq
        line_iss >> CPU >> usr_value >> usr_name >> sys_value >> sys_name >> nic_value >> nic_name >> idle_value >> idle_name >> io_value >> io_name >> irq_value >> irq_name >> sirq_value >> sirq_name;
        // usr_cpu = std::stol(usr_value);
        // sys_cpu = std::stol(sys_value);
        // nic_cpu = std::stol(nic_value);
        // idle_cpu = std::stol(idle_value);
        // io_cpu = std::stol(io_value);
        // irq_cpu = std::stol(irq_value);
        // sirq_cpu = std::stol(sirq_value);
        // LOGD("%s:%s %d", usr_name.c_str(), usr_value.c_str(), usr_cpu);
        // LOGD("%s:%s %d", sys_name.c_str(), sys_value.c_str(), sys_cpu);
        // LOGD("%s:%s %d", nic_name.c_str(), nic_value.c_str(), nic_cpu);
        // LOGD("%s:%s %d", idle_name.c_str(), idle_value.c_str(), idle_cpu);
        // LOGD("%s:%s %d", io_name.c_str(), io_value.c_str(), io_cpu);
        // LOGD("%s:%s %d", irq_name.c_str(), irq_value.c_str(), irq_cpu);
        // LOGD("%s:%s %d", sirq_name.c_str(), sirq_value.c_str(), sirq_cpu);
        sys_res_inf_new_.sys_cpu_info.usr_cpu = std::stol(usr_value);
        sys_res_inf_new_.sys_cpu_info.sys_cpu = std::stol(sys_value);
        sys_res_inf_new_.sys_cpu_info.nic_cpu = std::stol(nic_value);
        sys_res_inf_new_.sys_cpu_info.idle_cpu = std::stol(idle_value);
        sys_res_inf_new_.sys_cpu_info.io_cpu = std::stol(io_value);
        sys_res_inf_new_.sys_cpu_info.irq_cpu = std::stol(irq_value);
        sys_res_inf_new_.sys_cpu_info.sirq_cpu = std::stol(sirq_value);
    }
    uint16_t add_node = 0;
    while (std::getline(exec_iss, line)) {
        //  PID    PPID   USER    STAT   VSZ   %VSZ  %CPU  COMMAND
        // 14437  14404   root     S     616m  31%    2%   carrier
        std::istringstream line_iss(line);
        std::string pid, ppid, user, stat, vsz, VSZ, cpu, cmdline;
        line_iss >> pid >> ppid >> user >> stat >> vsz >> VSZ >> cpu >> cmdline;
        if (node_name_map.count(cmdline) > 0) {
            int node_cpu = std::stol(cpu);
            int node_cpu_max = node_cpu;
            // 查找历史极值
            size_t i = 0;
            for (i = 0; i < sys_res_inf_old_.mow_node_res_info.node_conut; i++) {
                if (cmdline == sys_res_inf_old_.mow_node_res_info.node_res_info[i].node_name) {
                    if (sys_res_inf_old_.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent_max > node_cpu_max) {
                        node_cpu_max = sys_res_inf_old_.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent_max;
                    }
                    break;
                }
            }
            for (i = 0; i < sys_res_inf_new_.mow_node_res_info.node_conut; i++) {
                if (cmdline == sys_res_inf_new_.mow_node_res_info.node_res_info[i].node_name) {
                    sys_res_inf_new_.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent_max = node_cpu_max;
                    sys_res_inf_new_.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent = node_cpu;
                    break;
                }
            }
            if (i >= sys_res_inf_new_.mow_node_res_info.node_conut) {
                sys_res_inf_new_.mow_node_res_info.node_res_info[i + add_node].cpu_info.cpu_percent_max = node_cpu_max;
                sys_res_inf_new_.mow_node_res_info.node_res_info[i + add_node].cpu_info.cpu_percent = node_cpu;
                add_node++;
            }
            // LOGD("CPU %s:%d ", cmdline.c_str(), node_cpu);
        }
    }
    return true;
}

bool SystemResInfo::GetMowpackNodeNetInfo(void) {
    std::string interface_wlan0 = "wlan0:"; // wifi
    std::string interface_usb0 = "usb0:";   // 4G
    std::ifstream procNetDev;
    procNetDev.open("/proc/net/dev");
    if (!procNetDev.is_open()) {
        // 文件打开失败
        LOGE("open /proc/net/dev failed ");
        return false;
    }
    std::string line;
    std::string header;
    
    uint64_t current_time_ms = NowMs();

    // cat /proc/net/dev
    // Inter-|   Receive                                                |  Transmit
    //  face |      bytes    packets 	errs  drop  fifo frame compressed multicast|    bytes     packets errs drop fifo colls carrier compressed
    //     lo:   166888921   1348914      0    0     0     0          0         0     166888921   1348914    0    0    0     0       0          0
    //   sit0:       0         0    	  0    0     0     0          0         0        0           0       0    0    0     0       0          0
    //   usb0:     59802      605         0    0     0     0          0         0       164018     1753      0    0    0     0       0          0
    //  wlan0:   28261101    33424        0  12246   0     0          0         0       985683     10524     0    0    0     0       0          0

    // 跳过标题行
    std::getline(procNetDev, header);

    // 读取每一行，直到找到接口
    while (std::getline(procNetDev, line)) {
        // LOGD(" line:%s", line.c_str());
        std::istringstream iss(line);
        std::string ignore;
        // 跳过接口名称前的空格
        iss >> ignore;

        // 检查是否是我们要找的接口
        if (ignore == interface_wlan0) {
            int rxBytes, txBytes;
            // 读取 RX 和 TX 字节数据
            iss >> rxBytes >> ignore >> ignore >> ignore >> ignore >> ignore >> ignore >> ignore >> txBytes;
            // LOGD("Interface %s RX bytes:%d TX bytes:%d", interface_wlan0.c_str(), rxBytes, txBytes);
            memcpy(sys_res_inf_new_.mow_net_info.net_info[0].net_name, "wlan0", 5);
            sys_res_inf_new_.mow_net_info.net_info[0].tx = txBytes;
            sys_res_inf_new_.mow_net_info.net_info[0].rx = rxBytes;
            uint32_t time = (current_time_ms - sys_res_inf_old_.mow_net_info.net_info[0].count_time)/1000;
            sys_res_inf_new_.mow_net_info.net_info[0].average_tx = (txBytes - sys_res_inf_old_.mow_net_info.net_info[0].tx) / time;
            sys_res_inf_new_.mow_net_info.net_info[0].average_rx = (rxBytes - sys_res_inf_old_.mow_net_info.net_info[0].rx) / time;
            sys_res_inf_new_.mow_net_info.net_info[0].count_time = current_time_ms;
        } else if (ignore == interface_usb0) {
            int rxBytes, txBytes;
            // 读取 RX 和 TX 字节数据
            iss >> rxBytes >> ignore >> ignore >> ignore >> ignore >> ignore >> ignore >> ignore >> txBytes;
            // LOGD("Interface %s RX bytes:%d TX bytes:%d", interface_usb0.c_str(), rxBytes, txBytes);
            memcpy(sys_res_inf_new_.mow_net_info.net_info[1].net_name, "usb0", 4);
            sys_res_inf_new_.mow_net_info.net_info[1].tx = txBytes;
            sys_res_inf_new_.mow_net_info.net_info[1].rx = rxBytes;
            uint32_t time = (current_time_ms - sys_res_inf_old_.mow_net_info.net_info[1].count_time)/1000;
            sys_res_inf_new_.mow_net_info.net_info[1].average_tx = (txBytes - sys_res_inf_old_.mow_net_info.net_info[1].tx) / time;
            sys_res_inf_new_.mow_net_info.net_info[1].average_rx = (rxBytes - sys_res_inf_old_.mow_net_info.net_info[1].rx) / time;
            sys_res_inf_new_.mow_net_info.net_info[1].count_time = current_time_ms;
        }
    }

    procNetDev.close();
    return true;
}

bool SystemResInfo::UpdataSystemResInfo(bool node_res_info, bool net_info) {
    if (!node_res_info && !net_info) {
        return false;
    }
    shm_mod_.GetModByID(MOD_ID_SYSTEM_RESOURCE_INFO, &sys_res_inf_old_);
    memset((void *)&sys_res_inf_new_, 0, sizeof(sys_res_inf_new_));

    bool ret = false;
    if (node_res_info) {
        ret = GetMowpackNodeMemInfo();
        if (!ret) {
            LOGE("GetMowpackNodeMemInfo failed");
            return ret;
        }

        ret = GetMowpackNodeCpuInfo();
        if (!ret) {
            LOGE("GetMowpackNodeCpuInfo failed");
            return ret;
        }
        SystemCpuInfo *p_sys_cpu_info = &sys_res_inf_new_.sys_cpu_info;
        MowNodeResInfo *p_mow_node_res_info = &sys_res_inf_new_.mow_node_res_info;
        SystemMemInfo *p_sys_mem_info = &sys_res_inf_new_.sys_mem_info;
        LOGD("usr_cpu:%d sys_cpu:%d nic_cpu:%d idle_cpu:%d io_cpu:%d irq_cpu:%d sirq_cpu:%d ", p_sys_cpu_info->usr_cpu, p_sys_cpu_info->sys_cpu, p_sys_cpu_info->nic_cpu, p_sys_cpu_info->idle_cpu, p_sys_cpu_info->io_cpu, p_sys_cpu_info->irq_cpu, p_sys_cpu_info->sirq_cpu);
        LOGD("total:%d free:%d buffers:%d cached:%d shemem:%d slab:%d ", p_sys_mem_info->total, p_sys_mem_info->free, p_sys_mem_info->buffers, p_sys_mem_info->cached, p_sys_mem_info->shmem, p_sys_mem_info->slab);

        uint8_t node_count = p_mow_node_res_info->node_conut;
        size_t i = 0;
        LOGD("node_count:%d", node_count);
        for (i = 0; i < node_count; i++) {
            NodeCpuInfo *p_cpu_info = &p_mow_node_res_info->node_res_info[i].cpu_info;
            NodeMemInfo *p_mem_info = &p_mow_node_res_info->node_res_info[i].mem_info;
            LOGD("pid:%d node_name:%s ", p_mow_node_res_info->node_res_info[i].node_pid, p_mow_node_res_info->node_res_info[i].node_name);
            LOGD("rss:%d rss_min:%d rss_max:%d ", p_mem_info->rss, p_mem_info->rss_min, p_mem_info->rss_max);
            LOGD("uss:%d uss_min:%d uss_max:%d ", p_mem_info->uss, p_mem_info->uss_min, p_mem_info->uss_max);
            LOGD("cpu_percent:%d cpu_percent_max:%d ", p_cpu_info->cpu_percent, p_cpu_info->cpu_percent_max);
        }
    } else {
        memcpy(&sys_res_inf_new_.mow_node_res_info, &sys_res_inf_old_.mow_node_res_info, sizeof(sys_res_inf_old_.mow_node_res_info));
        memcpy(&sys_res_inf_new_.sys_mem_info, &sys_res_inf_old_.sys_mem_info, sizeof(sys_res_inf_old_.sys_mem_info));
        memcpy(&sys_res_inf_new_.sys_cpu_info, &sys_res_inf_old_.sys_cpu_info, sizeof(sys_res_inf_old_.sys_cpu_info));
    }

    if (net_info) {
        ret = GetMowpackNodeNetInfo();
        if (!ret) {
            LOGE("GetMowpackNodeNetInfo failed");
            return ret;
        }
        size_t i = 0;
        MowNetInfo *p_mow_net_info = &sys_res_inf_new_.mow_net_info;
        for (i = 0; i < NET_COUNT; i++) {
            LOGD("name:%s rx:%d average_rx:%d tx:%d average_tx:%d", p_mow_net_info->net_info[i].net_name, p_mow_net_info->net_info[i].rx, p_mow_net_info->net_info[i].average_rx, p_mow_net_info->net_info[i].tx, p_mow_net_info->net_info[i].average_tx);
        }
    } else {
        memcpy(&sys_res_inf_new_.mow_net_info, &sys_res_inf_old_.mow_net_info, sizeof(sys_res_inf_old_.mow_net_info));
    }

    shm_mod_.SetModByID(MOD_ID_SYSTEM_RESOURCE_INFO, &sys_res_inf_new_);
    return ret;
}

bool SystemResInfo::UpdataSystemResInfo(void) {
    return UpdataSystemResInfo(true, true);
}
