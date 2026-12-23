#include "system_resource_info.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <termios.h>
#include <unordered_map>

#include "date_time.h"
#include "default_config.h"
#include <sys/statvfs.h>
#include <unistd.h>
#include <vector>

const static std::unordered_map<std::string, bool> node_name_map = {
    {"carrier", true}, {"vslam", true}, {"sensor_node", true}, {"mpnav", true}, {"mpmt", true}, {"iot", true}, {"zhub", true}, {"fusionP", true}, {"mptask", true}, {"ui", true}, {"./mpm", true}};

SystemResInfo::SystemResInfo(){
    //FourGStart();
}

SystemResInfo::~SystemResInfo() {
    //FourGStop();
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
                for (i = 0; i < sys_inf_old_.sys_res_info.mow_node_res_info.node_conut; i++) {
                    if (cmdline == sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].node_name) {
                        if (sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.rss_max > node_rss_max) {
                            node_rss_max = sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.rss_max;
                        }
                        if (sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.rss_min < node_rss_min) {
                            node_rss_min = sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.rss_min;
                        }
                        if (sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.uss_max > node_uss_max) {
                            node_uss_max = sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.uss_max;
                        }
                        if (sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.uss_min < node_uss_min) {
                            node_uss_min = sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].mem_info.uss_min;
                        }
                        break;
                    }
                }
                size_t cpy_size = sizeof(sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[node_id].node_name);
                if (cpy_size < cmdline.size()) {
                    cpy_size = cmdline.size();
                }

                memcpy(sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].node_name, cmdline.c_str(), cpy_size);
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].node_pid = node_pid;
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].mem_info.rss = node_rss;
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].mem_info.uss = node_uss;
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].mem_info.rss_max = node_rss_max;
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].mem_info.rss_min = node_rss_min;
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].mem_info.uss_max = node_uss_max;
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[node_id].mem_info.uss_min = node_uss_min;
                node_id++;
                // LOGD("node_rss:%d node_uss:%d cmdline:%s rss:%s", node_rss, node_uss, cmdline.c_str(), rss.c_str());
            }

        } else {
            // LOGD("total line:%s", line.c_str());
            std::istringstream line_iss(line);
            std::string RAM, totalStr, freeStr, buffers, cached, shmem, slab;
            // RAM: 2023536K total, 1583016K free, 30848K buffers, 225844K cached, 54160K shmem, 59124K slab
            line_iss >> RAM >> totalStr >> freeStr >> freeStr >> buffers >> buffers >> cached >> cached >> shmem >> shmem >> slab >> slab;
            sys_inf_new_.sys_res_info.sys_mem_info.total = std::stol(totalStr);
            sys_inf_new_.sys_res_info.sys_mem_info.free = std::stol(freeStr);
            sys_inf_new_.sys_res_info.sys_mem_info.buffers = std::stol(buffers);
            sys_inf_new_.sys_res_info.sys_mem_info.cached = std::stol(cached);
            sys_inf_new_.sys_res_info.sys_mem_info.shmem = std::stol(shmem);
            sys_inf_new_.sys_res_info.sys_mem_info.slab = std::stol(slab);
        }
    }
    sys_inf_new_.sys_res_info.mow_node_res_info.node_conut = node_id;
    // LOGD("sys_inf_new_.sys_res_info.mow_node_res_info.node_conut:%d", sys_inf_new_.sys_res_info.mow_node_res_info.node_conut);
    return true;
}

bool SystemResInfo::GetMowpackNodeCpuInfo(void) {
    std::string exec_result;
    // -b批量模式：procps top不带-b时输出含ANSI转义码，会破坏文本解析
    bool ret = CommandExecution("top -bn1", "r", exec_result);
    if (!ret) {
        LOGE("top command execution failed");
        return ret;
    }
    LOGD("exec_result:%ld\n%s \n", exec_result.size(), exec_result.c_str());



#if defined(PLATFORM_rk3576)

    // rk3576 板端 top 为 procps：汇总行 `%Cpu(s): X us, Y sy, ..., Z id`；
    // 同时兼容旧格式逐核行 `%CpuN : usr/sys`。进程表按表头列位置解析。
    SystemCpuInfo *sys_cpu = &sys_inf_new_.sys_res_info.sys_cpu_info;
    bool sys_cpu_matched = false;
    static const std::regex agg_re(R"(^%Cpu\(s\)\s*:\s*([0-9.]+)\s*us,\s*([0-9.]+)\s*sy,\s*[0-9.]+\s*ni,\s*([0-9.]+)\s*id)");
    static const std::regex per_core_re(R"(%Cpu\d+\s*:\s*([0-9.]+)/([0-9.]+))");
    float total_usr = 0, total_sys = 0;
    int cpu_core_count = 0;
    std::istringstream exec_iss(exec_result);
    std::string line;
    std::string header_line;
    while (std::getline(exec_iss, line)) {
        if (line.find("PID") != std::string::npos && line.find("COMMAND") != std::string::npos) {
            header_line = line;
            break;  // 到达进程表头，停止
        }
        std::smatch m;
        if (std::regex_search(line, m, agg_re)) {
            sys_cpu->usr_cpu = static_cast<uint8_t>(std::stof(m[1].str()));
            sys_cpu->sys_cpu = static_cast<uint8_t>(std::stof(m[2].str()));
            sys_cpu->idle_cpu = static_cast<uint8_t>(std::stof(m[3].str()));
            sys_cpu->nic_cpu = 0;
            sys_cpu->io_cpu = 0;
            sys_cpu->irq_cpu = 0;
            sys_cpu->sirq_cpu = 0;
            sys_cpu_matched = true;
            continue;
        }
        auto it = std::sregex_iterator(line.begin(), line.end(), per_core_re);
        for (; it != std::sregex_iterator(); ++it) {
            total_usr += std::stof((*it)[1].str());
            total_sys += std::stof((*it)[2].str());
            cpu_core_count++;
        }
    }
    if (!sys_cpu_matched && cpu_core_count > 0) {
        sys_cpu->usr_cpu = static_cast<uint8_t>(total_usr / cpu_core_count);
        sys_cpu->sys_cpu = static_cast<uint8_t>(total_sys / cpu_core_count);
        uint16_t used = sys_cpu->usr_cpu + sys_cpu->sys_cpu;
        sys_cpu->idle_cpu = (used < 100) ? static_cast<uint8_t>(100 - used) : 0;
        sys_cpu->nic_cpu = 0;
        sys_cpu->io_cpu = 0;
        sys_cpu->irq_cpu = 0;
        sys_cpu->sirq_cpu = 0;
        sys_cpu_matched = true;
    }
    if (!sys_cpu_matched) {
        LOGW("cpu_monitor: parse system CPU usage from top failed");
    }

    // 进程表格式 (COMMAND 列可能带树形前缀如 "`- "):
    // PID USER  PR  NI  VIRT  RES  SHR S  %CPU  %MEM   TIME+ COMMAND
    // 1138 root  20   0  218.9m  24.6m  10m S   5.9   0.6   0:00.53 ./mpmt
    int cpu_col = -1;
    int cmd_col = -1;
    if (!header_line.empty()) {
        std::istringstream hss(header_line);
        std::string tok;
        int idx = 0;
        while (hss >> tok) {
            if (tok == "%CPU" && cpu_col < 0) cpu_col = idx;
            if (tok.find("COMMAND") != std::string::npos) {
                cmd_col = idx;
                break;
            }
            idx++;
        }
    }
    if (cpu_col < 0 || cmd_col < 0) {
        LOGW("cpu_monitor: unrecognized top process header: %s", header_line.c_str());
        return true;
    }

    // top 的进程 %CPU 以单核为 100%，除以核心数换算为整机口径（与 %Cpu(s) 一致）
    long core_count = sysconf(_SC_NPROCESSORS_ONLN);
    if (core_count <= 0) core_count = 1;

    MowNodeResInfo &node_res = sys_inf_new_.sys_res_info.mow_node_res_info;
    while (std::getline(exec_iss, line)) {
        if (line.empty()) continue;
        std::istringstream line_iss(line);
        std::vector<std::string> toks;
        std::string tok;
        for (int k = 0; k < cmd_col && (line_iss >> tok); ++k) toks.push_back(tok);
        if (static_cast<int>(toks.size()) < cmd_col || cpu_col >= static_cast<int>(toks.size())) continue;
        std::string cmdline;
        std::getline(line_iss, cmdline);
        // 去前导空格、树形前缀（`- / |- / +-）、截断 '+' / 命令行参数 / 路径
        size_t b = cmdline.find_first_not_of(" \t");
        if (b == std::string::npos) continue;
        cmdline = cmdline.substr(b);
        if (cmdline.rfind("`- ", 0) == 0 || cmdline.rfind("|- ", 0) == 0 || cmdline.rfind("+- ", 0) == 0) {
            cmdline = cmdline.substr(3);
        }
        if (!cmdline.empty() && cmdline.back() == '+') cmdline.pop_back();
        std::string cmd = cmdline;
        size_t sp = cmd.find(' ');
        if (sp != std::string::npos) cmd = cmd.substr(0, sp);
        if (node_name_map.count(cmd) == 0) {
            // 路径前缀取 basename；保留 ./mpm 原样匹配
            size_t slash = cmd.rfind('/');
            if (slash != std::string::npos && slash + 1 < cmd.size()) {
                std::string base = cmd.substr(slash + 1);
                if (node_name_map.count(base) > 0) cmd = base;
            }
        }
        if (node_name_map.count(cmd) == 0) continue;

        int node_cpu = 0;
        try {
            node_cpu = static_cast<int>(std::stof(toks[cpu_col]) / core_count + 0.5f);
        } catch (...) {
            continue;
        }
        if (node_cpu < 0) node_cpu = 0;
        if (node_cpu > 255) node_cpu = 255;

        for (uint8_t i = 0; i < node_res.node_conut && i < NODE_COUNT; ++i) {
            if (cmd != node_res.node_res_info[i].node_name) continue;
            uint8_t node_cpu_max = static_cast<uint8_t>(node_cpu);
            for (uint8_t j = 0; j < sys_inf_old_.sys_res_info.mow_node_res_info.node_conut &&
                                j < NODE_COUNT; ++j) {
                const NodeResInfo &old_node = sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[j];
                if (cmd == old_node.node_name) {
                    if (old_node.cpu_info.cpu_percent_max > node_cpu_max) {
                        node_cpu_max = old_node.cpu_info.cpu_percent_max;
                    }
                    break;
                }
            }
            node_res.node_res_info[i].cpu_info.cpu_percent = static_cast<uint8_t>(node_cpu);
            node_res.node_res_info[i].cpu_info.cpu_percent_max = node_cpu_max;
            break;
        }
    }

#else
    // busybox top 输出格式:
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
        sys_inf_new_.sys_res_info.sys_cpu_info.usr_cpu = std::stol(usr_value);
        sys_inf_new_.sys_res_info.sys_cpu_info.sys_cpu = std::stol(sys_value);
        sys_inf_new_.sys_res_info.sys_cpu_info.nic_cpu = std::stol(nic_value);
        sys_inf_new_.sys_res_info.sys_cpu_info.idle_cpu = std::stol(idle_value);
        sys_inf_new_.sys_res_info.sys_cpu_info.io_cpu = std::stol(io_value);
        sys_inf_new_.sys_res_info.sys_cpu_info.irq_cpu = std::stol(irq_value);
        sys_inf_new_.sys_res_info.sys_cpu_info.sirq_cpu = std::stol(sirq_value);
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
            for (i = 0; i < sys_inf_old_.sys_res_info.mow_node_res_info.node_conut; i++) {
                if (cmdline == sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].node_name) {
                    if (sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent_max > node_cpu_max) {
                        node_cpu_max = sys_inf_old_.sys_res_info.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent_max;
                    }
                    break;
                }
            }
            for (i = 0; i < sys_inf_new_.sys_res_info.mow_node_res_info.node_conut; i++) {
                if (cmdline == sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[i].node_name) {
                    sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent_max = node_cpu_max;
                    sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[i].cpu_info.cpu_percent = node_cpu;
                    break;
                }
            }
            if (i >= sys_inf_new_.sys_res_info.mow_node_res_info.node_conut) {
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[i + add_node].cpu_info.cpu_percent_max = node_cpu_max;
                sys_inf_new_.sys_res_info.mow_node_res_info.node_res_info[i + add_node].cpu_info.cpu_percent = node_cpu;
                add_node++;
            }
            // LOGD("CPU %s:%d ", cmdline.c_str(), node_cpu);
        }
    }

#endif
    return true;
}

// thermal_zone 编号与器件对应关系，两个平台的 zone 排列不同，按平台取表
// （名称来自各平台 /sys/class/thermal/thermal_zoneN/type，去 -thermal 后缀）
#if defined(PLATFORM_rk3576)
// rk3576: 0 soc，1 bigcore，2 little-core，3 ddr，4 npu，5 gpu（zone 共 6 个）
static const char *kThermalZoneName[THERMAL_COUNT] = {"soc", "bigcore", "little-core", "ddr", "npu", "gpu"};
#else
// mr527（SigmaStar）: 0/1 CPU，2 GPU，3 NPU，4 DDR，5 PMU
static const char *kThermalZoneName[THERMAL_COUNT] = {"cpul", "cpub", "gpu", "npu", "ddr", "pmu"};
#endif

bool SystemResInfo::GetSysTempInfo(void) {
    // 逐条 LOGD 会因 LdLog 的"同长度且间隔<500ms 即丢弃"策略（ld_log.cpp）只剩第一条，
    // 这里拼成一条日志输出，保证各 zone 都能落到日志里。
    char temps_summary[256] = {0};
    int32_t summary_len = 0;

    for (int i = 0; i < THERMAL_COUNT; i++) {
        std::string command = "cat /sys/class/thermal/thermal_zone" + std::to_string(i) + "/temp";
        FILE *fp = popen(command.c_str(), "r");
        if (fp == NULL) {
            LOGE("popen failed");
            return false;
        }

        char buffer[128];
        if (fgets(buffer, sizeof(buffer), fp) != NULL) {
            size_t len = strlen(buffer);
            if (len > 0 && buffer[len - 1] == '\n') {
                buffer[len - 1] = '\0';
            }

            sys_inf_new_.sys_temp_info.thermal_zone[i] = std::stoi(buffer) / 1000;
            if (summary_len >= 0 && summary_len < (int32_t)sizeof(temps_summary)) {
                const char *zone_name = kThermalZoneName[i] ? kThermalZoneName[i] : "unknown";
                summary_len += snprintf(temps_summary + summary_len, sizeof(temps_summary) - summary_len, "%s%s=%d",
                                        (i == 0) ? "" : " ", zone_name, sys_inf_new_.sys_temp_info.thermal_zone[i]);
            }
        } else {
            LOGE("Failed to read thermal_zone%d, temps:[%s]", i, temps_summary);
            pclose(fp);
            return false;
        }

        pclose(fp);
    }

    LOGD("thermal zone temps: %s", temps_summary);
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
            memcpy(sys_inf_new_.mow_net_info.net_info[0].net_name, "wlan0", 5);
            sys_inf_new_.mow_net_info.net_info[0].tx = txBytes;
            sys_inf_new_.mow_net_info.net_info[0].rx = rxBytes;
            uint32_t time = (current_time_ms - sys_inf_old_.mow_net_info.net_info[0].count_time) / 1000;
            sys_inf_new_.mow_net_info.net_info[0].average_tx = (txBytes - sys_inf_old_.mow_net_info.net_info[0].tx) / time;
            sys_inf_new_.mow_net_info.net_info[0].average_rx = (rxBytes - sys_inf_old_.mow_net_info.net_info[0].rx) / time;
            sys_inf_new_.mow_net_info.net_info[0].count_time = current_time_ms;
        } else if (ignore == interface_usb0) {
            int rxBytes, txBytes;
            // 读取 RX 和 TX 字节数据
            iss >> rxBytes >> ignore >> ignore >> ignore >> ignore >> ignore >> ignore >> ignore >> txBytes;
            // LOGD("Interface %s RX bytes:%d TX bytes:%d", interface_usb0.c_str(), rxBytes, txBytes);
            memcpy(sys_inf_new_.mow_net_info.net_info[1].net_name, "usb0", 4);
            sys_inf_new_.mow_net_info.net_info[1].tx = txBytes;
            sys_inf_new_.mow_net_info.net_info[1].rx = rxBytes;
            uint32_t time = (current_time_ms - sys_inf_old_.mow_net_info.net_info[1].count_time) / 1000;
            sys_inf_new_.mow_net_info.net_info[1].average_tx = (txBytes - sys_inf_old_.mow_net_info.net_info[1].tx) / time;
            sys_inf_new_.mow_net_info.net_info[1].average_rx = (rxBytes - sys_inf_old_.mow_net_info.net_info[1].rx) / time;
            sys_inf_new_.mow_net_info.net_info[1].count_time = current_time_ms;
        }
    }

    procNetDev.close();
    return true;
}

bool SystemResInfo::GetWifiRssi(void) {
    std::string cmd = "iw dev wlan0 link";
    std::regex regex("signal: -(\\d+) dBm");
    FILE *fp;
    char buf[128];

    fp = popen(cmd.c_str(), "r");
    if (fp == nullptr) {
        LOGE("wlan0 popen failed");
        return false;
    }

    while (fgets(buf, sizeof(buf), fp) != nullptr) {
        std::string line(buf);
        std::smatch iw_match;
        if (std::regex_search(line, iw_match, regex) && iw_match.size() > 1) {
            sys_inf_new_.rssi_info.wifi_rssi = -(std::stoi(iw_match[1].str()));
            // LOGI("wifi rssi: %d", sys_inf_new_.rssi_info.wifi_rssi);
            pclose(fp);
            return true;
        }
    }

    pclose(fp);
    return false;
}

bool SystemResInfo::FourGStart(void) {
    four_g_fd_ = open(LTE_SERIAL_PORT, O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (four_g_fd_ < 0) {
        LOGE("Open %s failed", LTE_SERIAL_PORT);
        return false;
    }

    int baud_rate = SerialBaudRateToBits(LTE_SERIAL_BAUDRATE);
    if (baud_rate < 0) {
        LOGE("4G baud rate not support");
        return false;
    }

    struct termios options;
    cfmakeraw(&options);
    cfsetispeed(&options, baud_rate); // 设置输入波特率
    cfsetospeed(&options, baud_rate); // 设置输出波特率

    options.c_cflag &= ~PARENB; // 无校验
    options.c_cflag &= ~CSTOPB; // 1 个停止位
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8; // 8 个数据位

    if (tcsetattr(four_g_fd_, TCSANOW, &options) != 0) {
        LOGE("Setting serial error");
    }
    m_4gfd_open_ = true;
    return true;
}

bool SystemResInfo::FourGStop(void) {
    if (four_g_fd_ != 0) {
        close(four_g_fd_);
        four_g_fd_ = 0;
    }
    m_4gfd_open_ = false;
    return true;
}

int SystemResInfo::SerialBaudRateToBits(uint32_t baudrate) {
    switch (baudrate) {
    case 50: return B50;
    case 75: return B75;
    case 110: return B110;
    case 134: return B134;
    case 150: return B150;
    case 200: return B200;
    case 300: return B300;
    case 600: return B600;
    case 1200: return B1200;
    case 1800: return B1800;
    case 2400: return B2400;
    case 4800: return B4800;
    case 9600: return B9600;
    case 19200: return B19200;
    case 38400: return B38400;
    case 57600: return B57600;
    case 115200: return B115200;
    case 230400: return B230400;
    case 460800: return B460800;
    case 500000: return B500000;
    case 576000: return B576000;
    case 921600: return B921600;
    case 1000000: return B1000000;
    case 1152000: return B1152000;
    case 1500000: return B1500000;
    case 2000000: return B2000000;
    default: return -1;
    }
}

int16_t SystemResInfo::FourGConvertRssi(int16_t input) {
    if (input == 0) {
        return -113;
    } else if (input == 1) {
        return -111;
    } else if (input >= 2 && input <= 30) {
        return -109 + (input - 2) * 2;
    } else if (input == 31) {
        return -51;
    } else if (input == 100) {
        return -116;
    } else if (input <= 101) {
        return -115;
    } else if (input >= 102 && input <= 190) {
        return -114 + (input - 102) * 2;
    } else if (input == 191) {
        return -25;
    } else {
        return -199;
    }
}

bool SystemResInfo::Get4GRssi(void) {
    std::string cmd = "AT+CSQ\r\n";
    if (write(four_g_fd_, cmd.c_str(), strlen(cmd.c_str())) < 0) {
        LOGE("Write 4G serial error: %s", strerror(errno));
        return false;
    }

    char buffer[128] = {0};
    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 1000;
    size_t bytes_read = 0;

    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(four_g_fd_, &readfds);

        int ret = select(four_g_fd_ + 1, &readfds, NULL, NULL, &timeout);
        if (ret == -1) {
            LOGE("Select error: %s", strerror(errno));
            break;
        } else if (ret == 0) {
            // LOGD("Timeout occurred");
            break;
        } else {
            if (FD_ISSET(four_g_fd_, &readfds)) {
                ssize_t n = read(four_g_fd_, buffer + bytes_read, sizeof(buffer) - bytes_read);
                if (n == -1) {
                    LOGE("Read error: %s", strerror(errno));
                    break;
                } else if (n == 0) {
                    LOGE("End of file");
                    break;
                } else {
                    bytes_read += n;
                }
            }
        }
    }

    if (bytes_read > 0) {
        std::string data(buffer, buffer + bytes_read);
        std::regex regex("\\+CSQ: (\\d+),(\\d+)");
        std::smatch match;

        // LOGD("data: %s, len: %d", data.c_str(), bytes_read);
        if (std::regex_search(data, match, regex) && match.size() > 1) {
            int16_t value = std::stoi(match[1].str());
            sys_inf_new_.rssi_info.four_g_rssi = FourGConvertRssi(value);
            // LOGI("4G rssi: %d", sys_inf_new_.rssi_info.four_g_rssi);
            return true;
        }
    }

    return false;
}

bool SystemResInfo::UpdataSystemResInfo(void) {
    bool ret = false;

    sys_inf_old_.sys_res_info = sys_inf_new_.sys_res_info;
    memset((void *)&sys_inf_new_.sys_res_info, 0, sizeof(sys_inf_new_.sys_res_info));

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

    SystemCpuInfo *p_sys_cpu_info = &sys_inf_new_.sys_res_info.sys_cpu_info;
    MowNodeResInfo *p_mow_node_res_info = &sys_inf_new_.sys_res_info.mow_node_res_info;
    SystemMemInfo *p_sys_mem_info = &sys_inf_new_.sys_res_info.sys_mem_info;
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

    shm_mod_.SetModByID(MOD_ID_SYSTEM_INFO, &sys_inf_new_);
    return ret;
}

bool SystemResInfo::UpdataMowNetInfo(void) {
    bool ret = false;

    sys_inf_old_.mow_net_info = sys_inf_new_.mow_net_info;
    memset((void *)&sys_inf_new_.mow_net_info, 0, sizeof(sys_inf_new_.mow_net_info));

    ret = GetMowpackNodeNetInfo();
    if (!ret) {
        LOGE("GetMowpackNodeNetInfo failed");
        return ret;
    }
    size_t i = 0;
    MowNetInfo *p_mow_net_info = &sys_inf_new_.mow_net_info;
    for (i = 0; i < NET_COUNT; i++) {
        LOGD("name:%s rx:%d average_rx:%d tx:%d average_tx:%d", p_mow_net_info->net_info[i].net_name, p_mow_net_info->net_info[i].rx, p_mow_net_info->net_info[i].average_rx, p_mow_net_info->net_info[i].tx, p_mow_net_info->net_info[i].average_tx);
    }

    shm_mod_.SetModByID(MOD_ID_SYSTEM_INFO, &sys_inf_new_);
    return ret;
}

bool SystemResInfo::UpdataSysTempInfo(void) {
    bool ret = false;

    memset((void *)&sys_inf_new_.sys_temp_info, 0, sizeof(sys_inf_new_.sys_temp_info));

    ret = GetSysTempInfo();
    if (!ret) {
        LOGE("UpdataSysTempInfo failed");
        return ret;
    }

    shm_mod_.SetModByID(MOD_ID_SYSTEM_INFO, &sys_inf_new_);
    return ret;
}

bool SystemResInfo::UpdataRssiInfo(void) {
    bool ret = false;

    memset((void *)&sys_inf_new_.rssi_info, 0, sizeof(sys_inf_new_.rssi_info));

    ret = GetWifiRssi();
    if (!ret) {
        LOGE("GetWifiRssi failed");
    }

    // iot会调用 Set4GSSID来设置4G信号强度

    // if (Get4gFdIsOpen()) {
    //     ret = Get4GRssi();
    //     if (!ret) {
    //         LOGE("Get4GRssi failed");
    //     }
    // }
    sys_inf_new_.rssi_info.four_g_rssi = four_g_rssi_;
    shm_mod_.SetModByID(MOD_ID_SYSTEM_INFO, &sys_inf_new_);
    return ret;
}

void SystemResInfo::Set4GRSSI(int rssi){
    four_g_rssi_ = rssi;   
}

bool SystemResInfo::Open4gFd(bool bOpen) {
    if (!m_opt4g_) {
        LOGI("SystemResInfo. m_opt4g_ is false .... ");
        return false;
    }
    if (bOpen) {
        LOGI("SystemResInfo. open 4g fd");
        return FourGStart();
    } else {
        LOGI("SystemResInfo. close 4g fd");
        return FourGStop();
    }
}

bool SystemResInfo::Get4gFdIsOpen(void) {
    if (m_opt4g_) {
        return false;
    }
    return m_4gfd_open_;
}

void SystemResInfo::Use4GFd(){
    m_opt4g_ = true;
}

bool SystemResInfo::CheckDiskSpace(const std::string &path, uint64_t threshold_bytes) {
    struct statvfs buf;
    if (statvfs(path.c_str(), &buf) != 0) {
        LOGE("Failed to get filesystem statistics for path: %s", path.c_str());
        return false;
    }

    // 计算可用空间（单位：字节）
    unsigned long long available_bytes = (unsigned long long)buf.f_bavail * buf.f_bsize;

    if (available_bytes < threshold_bytes) {
        uint32_t available_mb = available_bytes / (1024 * 1024);
        LOGE("Disk space low: %s, available: %u MB, threshold: %llu bytes", 
             path.c_str(), available_mb, threshold_bytes);
        return true;  // 空间不足（被写满）
    }

    return false;  // 空间充足
}

bool SystemResInfo::CheckCpuAnomaly(void) {
    uint64_t current_time_ms = GetSystemTickMs();
    
    // 计算系统总CPU使用率（排除idle）
    SystemCpuInfo *p_sys_cpu_info = &sys_inf_new_.sys_res_info.sys_cpu_info;
    uint8_t total_cpu_usage = 100 - p_sys_cpu_info->idle_cpu;
    
    int32_t cpu_usage_threshold = mp_cfg_.GetInt("cpu_usage_threshold", CPU_HIGH_THRESHOLD);
    if (total_cpu_usage > cpu_usage_threshold) {
        // CPU使用率超过阈值(默认95%)
        if (cpu_high_start_time_ms_ == 0) {
            // 第一次检测到高CPU使用率，记录开始时间
            cpu_high_start_time_ms_ = current_time_ms;
            LOGW("CPU usage high detected: %d%%, start monitoring...", total_cpu_usage);
        } else {
            // 检查是否持续超过1分钟
            uint64_t duration_ms = current_time_ms - cpu_high_start_time_ms_;
            if (duration_ms >= CPU_HIGH_DURATION_MS && !cpu_anomaly_detected_) {
                // 持续超过1分钟，触发异常
                cpu_anomaly_detected_ = true;
                LOGI("CPU usage high detected: %d%%, start monitoring...", total_cpu_usage);
                return true;
            }
        }
    } else {
        // CPU使用率恢复正常
        if (cpu_high_start_time_ms_ != 0) {
            LOGI("CPU usage returned to normal: %d%%, duration was: %llu ms", 
                 total_cpu_usage, current_time_ms - cpu_high_start_time_ms_);
            cpu_high_start_time_ms_ = 0;
            cpu_anomaly_detected_ = false;  // 重置异常标志
        }
    }
    
    return false;
}

bool SystemResInfo::CheckMemoryAnomaly(void) {
    bool anomaly_detected = false;
    
    // 单独检查/oem路径（阈值1KB）
    int32_t oem_space_threshold = mp_cfg_.GetInt("oem_space_threshold", DISK_SPACE_THRESHOLD_OEM_KB);
    bool oem_full = CheckDiskSpace("/oem", oem_space_threshold * 1024);
    if (oem_full != oem_space_full_) {
        oem_space_full_ = oem_full;
        if (oem_full) {
            LOGI("Memory usage high detected: /oem, start monitoring...");
        } else {
            LOGI("Memory usage returned to normal: /oem");
        }
    }
    if (oem_full) {
        anomaly_detected = true;
    }
    
    // 单独检查/userdata路径（阈值1MB）
    int32_t userdata_space_threshold = mp_cfg_.GetInt("userdata_space_threshold", DISK_SPACE_THRESHOLD_USERDATA_KB);
    bool userdata_full = CheckDiskSpace("/userdata", userdata_space_threshold * 1024);
    if (userdata_full != userdata_space_full_) {
        userdata_space_full_ = userdata_full;
        if (userdata_full) {
            LOGI("Memory usage high detected: /userdata, start monitoring...");
        } else {
            LOGI("Memory usage returned to normal: /userdata");
        }
    }
    if (userdata_full) {
        anomaly_detected = true;
    }
    
    // 单独检查/tmp路径（阈值1MB）
    int32_t tmp_space_threshold = mp_cfg_.GetInt("tmp_space_threshold", DISK_SPACE_THRESHOLD_TMP_KB);
    bool tmp_full = CheckDiskSpace("/tmp", tmp_space_threshold * 1024);
    if (tmp_full != tmp_space_full_) {
        tmp_space_full_ = tmp_full;
        if (tmp_full) {
            LOGI("Memory usage high detected: /tmp, start monitoring...");
        } else {
            LOGI("Memory usage returned to normal: /tmp");
        }
    }
    if (tmp_full) {
        anomaly_detected = true;
    }
    
    if (anomaly_detected) {
        memory_anomaly_detected_ = true;
        return true;
    } else {
        if (memory_anomaly_detected_) {
            LOGI("Memory/Disk space returned to normal");
            memory_anomaly_detected_ = false;
        }
        return false;
    }
}
bool SystemResInfo::IsDiskSpaceFull(const std::string &path) const {
    if (path == "/oem") {
        return oem_space_full_;
    } else if (path == "/userdata") {
        return userdata_space_full_;
    } else if (path == "/tmp") {
        return tmp_space_full_;
    }
    return false;
}

bool SystemResInfo::IsOemSpaceFull(void) const {
    return oem_space_full_;
}

bool SystemResInfo::IsUserdataSpaceFull(void) const {
    return userdata_space_full_;
}

bool SystemResInfo::IsTmpSpaceFull(void) const {
    return tmp_space_full_;
}