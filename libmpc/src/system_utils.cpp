#include "system_utils.h"

#include <stdio.h>
#include <string.h>

#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <net/if.h>
#include <arpa/inet.h>

#include <linux/wireless.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <sched.h>
#include <fcntl.h>
#include "ld_log.h"
#include "system_utils.h"
#include "default_config.h"
#include "rsaencdec.h"
#include "md5.h"
#include "base64.h"
#include <fstream>
#include "date_time.h"
#include "file_utils.h"

size_t SystemUtils::GetSelfProcessPath(char* processdir, char* processname, size_t len) {
    char* path_end;
    if (readlink("/proc/self/exe", processdir, len) <= 0)
        return -1;
    path_end = strrchr(processdir, '/');
    if (path_end == NULL)
        return -1;
    ++path_end;
    strcpy(processname, path_end);
    return (size_t)(path_end - processdir);
}

size_t SystemUtils::GetSelfProcessName(char* name, size_t len) {
    char path[1024];
    memset(path, 0, sizeof(path));
    if (readlink("/proc/self/exe", path, sizeof(path) - 1) <= 0) {
        return 0;
    }

    char* p_name = strrchr(path, '/');
    //合法性判断
    if (p_name != NULL && path + strlen(path) > p_name + 2) {
        //判断提供的空间是否足够
        if (strlen(p_name + 1) > len) {
            return 0;
        } else {
            strcpy(name, p_name + 1);
            return strlen(name);
        }
    } else {
        return 0;
    }
}

uint32_t SystemUtils::GetTid() {
    return (uint32_t)syscall(SYS_gettid);
}

uint32_t SystemUtils::GetPid() {
    return (uint32_t)syscall(SYS_getpid);
}

bool SystemUtils::AttachCPU(int cpu_id)
{
    // 获取当前在线的CPU数量
    int cpu_num = get_nprocs();
    cpu_set_t mask;

    if (cpu_id == 0 || cpu_id > cpu_num) {
        LOGE("cpu_id:%d illegal, cpu_num:%d", cpu_id, cpu_num);
        return false;
    }

    // 设置当前进程的CPU Affinity
    CPU_ZERO(&mask);
    CPU_SET(cpu_id, &mask);
    if (sched_setaffinity(0, sizeof(mask), &mask) == -1) {
        LOGE("Could not set cpu:%d affinity", cpu_id);
        return false;
    }

    // 检查当前进程的CPU Affinity
    cpu_set_t affinity;
    CPU_ZERO(&affinity);
    if (sched_getaffinity(0, sizeof(affinity), &affinity) == -1) {
        LOGE("Could not get Process affinity");
        return false;
    }
    for (int i = 0; i < cpu_num; i++) {
        //判断线程与哪个CPU有亲和力
        if (CPU_ISSET(i, &affinity) && (i == cpu_id)) {
            LOGI("Set Process affinity to cpu:%d success!", cpu_id);
            return true;
        }
    }
    return false;
}

unsigned long SystemUtils::GetCpuTotalOccupy(SystemUtils::SysCpuInfo &cpu_info)
{
    char buff[1024] = {0};
    FILE *fd = fopen("/proc/stat", "r");
    if (nullptr == fd) return 0;
        
    if(fgets(buff, sizeof(buff), fd) != NULL){
        char name[64] = {0};
        sscanf(buff, "%63s %u %u %u %u %u %u %u", name, &cpu_info.usr, &cpu_info.nic, &cpu_info.sys,
            &cpu_info.idle, &cpu_info.io, &cpu_info.irq, &cpu_info.sirq);
    }
    fclose(fd);
    return cpu_info.usr + cpu_info.nic + cpu_info.sys + cpu_info.idle;
}

bool SystemUtils::GetMac(char* mac, const char* if_name, uint32_t len)
{
    int32_t ret = -1;
    ifreq m_ifreq;
    int32_t sock = 0;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        return false;
    }

    strcpy(m_ifreq.ifr_name, if_name);

    ret = ioctl(sock, SIOCGIFHWADDR, &m_ifreq);
    if (ret < 0) {
        close(sock);
        return false;;
    }
    
    snprintf((char*)mac, len, "%02X%02X%02X%02X%02X%02X", 
        (uint8_t)m_ifreq.ifr_hwaddr.sa_data[0],
        (uint8_t)m_ifreq.ifr_hwaddr.sa_data[1],
        (uint8_t)m_ifreq.ifr_hwaddr.sa_data[2],
        (uint8_t)m_ifreq.ifr_hwaddr.sa_data[3],
        (uint8_t)m_ifreq.ifr_hwaddr.sa_data[4],
        (uint8_t)m_ifreq.ifr_hwaddr.sa_data[5]);

    close(sock);
    return true;
}

bool SystemUtils::GetIp(char* ip, const char* if_name, uint32_t len)
{
    int32_t ret = -1;
    ifreq m_ifreq;
    int32_t sock = 0;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        return false;
    }

    strcpy(m_ifreq.ifr_name, if_name);

    ret = ioctl(sock, SIOCGIFADDR, &m_ifreq);
    if (ret < 0) {
        close(sock);
        return false;;
    }

    snprintf((char*)ip, len, "%s", inet_ntoa(((sockaddr_in*)&(m_ifreq.ifr_addr))->sin_addr));

    close(sock);
    return true;
}

int32_t SystemUtils::GetWifiRssi(const char* if_name)
{
    int32_t ret = -1;
    ifreq m_ifreq;
    int32_t sock = 0;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        return -1;
    }

    strcpy(m_ifreq.ifr_name, if_name);

    ret = ioctl(sock, SIOCGIWAP, &m_ifreq);
    if (ret < 0) {
        close(sock);
        return -1;;
    }

    close(sock);
    return m_ifreq.ifr_qlen;
}

bool SystemUtils::CheckAppSingleton(const char* lock_file) {
    int fd = -1;
    pid_t pid;
    char buf[128];
    struct flock lock;
    fd = open(lock_file, O_RDWR | O_CREAT | O_CLOEXEC, 0666);
    if(fd < 0) {
        return false;
    }
    bzero(&lock, sizeof(lock));
    if(fcntl(fd, F_GETLK, &lock) < 0) {
        return false;
    }

    lock.l_type = F_WRLCK;
    lock.l_whence = SEEK_SET;
    if(fcntl(fd, F_SETLK, &lock) < 0) {
        return false;
    }

    pid = getpid();
    int len = snprintf(buf, 32, "%d\n", (int)pid);
    EXPECTTRUE(len > 0);
    len = write(fd, buf, len);
    EXPECTTRUE(len > 0);

    return true;
}

#define MASK_PUB_KEY "-----BEGIN PUBLIC KEY-----\n\
MIGfMA0GCSqGSIb3DQEBAQUAA4GNADCBiQKBgQCzowIPfoHhSZSxKmWiB8EW2Knv\n\
3ba9+YQxVAEcIxvsxX0ZuNu9SyZ1sXdXy3SN/y7ye5RbDcHbLYtUZAX9havG3p5G\n\
wznLhPmqKZyjIj4qr6ESNLT8/uQ+LNHV0XD99qh5A17HNsrek5cCioaDKVcHj8wG\n\
A7/PRCkAamfXD4Tp3QIDAQAB\n\
-----END PUBLIC KEY-----\n"
bool SystemUtils::CheckMaskId() {
#ifdef NATIVE_BUILD
    return true;
#else
    //get cpuid from file
    std::ifstream fin;
    fin.open(MARK_DATA_FILE, std::ios_base::in | std::ios_base::binary);
    if (fin.fail()) {
        //return true;//debug
        return false;
    }
    int fileSize = 0;
    fin.seekg(0, std::ios_base::end);
    fileSize = fin.tellg();
    ++fileSize;
    fin.seekg(0, std::ios_base::beg);

    char *encCpuId = new char[fileSize];
    memset(encCpuId, 0, fileSize);
    fin.read(encCpuId, fileSize);
    fin.close();

    //base64 decode
    uint8_t* base64DecCpuId = NULL;
    int decLen = base64Decode((char *)encCpuId, strlen(encCpuId), (unsigned char **)&base64DecCpuId);

    uint8_t *decCpuId = new uint8_t[fileSize]();
    RsaEncDec rsaDecObj;
    rsaDecObj.InitPubKeyFormString(MASK_PUB_KEY);
    if (rsaDecObj.DoDecryptWithPubKey(base64DecCpuId, decLen, decCpuId, fileSize) < 0) {
        if (base64DecCpuId)
            free(base64DecCpuId);
        delete[] encCpuId;
        delete[] decCpuId;
        return false;
    }
    if (base64DecCpuId)
        free(base64DecCpuId);

    //get cpuid from chip
    char realCpuId[128] = { 0 };
    FILE* fp = popen("cat /sys/class/sunxi_info/sys_info | grep \"serial\" | awk '{print $NF}'", "r");
    if (fp != NULL) {
        if (fgets(realCpuId, sizeof(realCpuId), fp) == NULL) {
            delete[] encCpuId;
            delete[] decCpuId;
            return false;
        }
        pclose(fp);
        fp = NULL;
    }

    if (strncmp(realCpuId, (const char *)decCpuId, 32)) {
        delete[] encCpuId;
        delete[] decCpuId;
        return false;
    }

    delete[] encCpuId;
    delete[] decCpuId;
    return true;
#endif
}

/**
 * @brief Get the Wifi State object
 * @return WiFiState 
 */
WiFiState SystemUtils::GetWifiState(void) {
    WiFiState ws = WIFI_STATE_NONE;
    FILE* fp;
    char state[32] = {0};
    fp             = fopen(WIFI_MODE, "r");
    if (fp != nullptr) {
        fgets(state, sizeof(state), fp);
        fclose(fp);
        if (strncmp(state, "sta", 3) == 0) {
            ws = WIFI_STATE_STA;
        } else if (strncmp(state, "ap", 2) == 0) {
            ws = WIFI_STATE_AP;
        }
    }
    return ws;
}

std::string SystemUtils::GetDirectory(const std::string &file_path) {
    size_t last_slash_pos = file_path.find_last_of("/\\");
    if (last_slash_pos != std::string::npos) {
        return file_path.substr(0, last_slash_pos);
    }
    return "";
}

void SystemUtils::TimeRecord(const char *str) {
    char log_buffer[1024] = {0};
    uint64_t now = GetSystemTick();
    struct tm *local = GetSystemLocalTime(now);
    uint32_t milli = (now % 1000000) / 1000;

    char *log_string = log_buffer;
    int32_t log_str_buf_len = sizeof(log_buffer);

    if (FileUtils::FileExist(TIME_RECORD_FILE) == false) {
        std::string time_record_dir = GetDirectory(TIME_RECORD_FILE);
        if (FileUtils::FileDirExists(time_record_dir.c_str()) == false) {
            if (FileUtils::CreateDir(time_record_dir) == false) {
                LOGE("%s mkdir fail", time_record_dir.c_str());
                return;
            }
        }
    }

    // pre text: app file:line@timestamp
    int32_t pre_pos = snprintf(log_string, log_str_buf_len, "[%d/%d/%d %02d:%02d:%02d.%03u] ", local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
                               local->tm_hour, local->tm_min, local->tm_sec, milli);
    int32_t last_pos = snprintf(log_string + pre_pos, log_str_buf_len - pre_pos, "%s\n", str);
    int write_len = pre_pos + last_pos;
    int32_t ret = FileUtils::AppendTextToFile(TIME_RECORD_FILE, log_string, write_len);
    if (ret != write_len) {
        LOGE("Error writting to file\n");
    }
    LOGI("%s", log_string + pre_pos);
}

int SystemUtils::system_cmd(const char* command)
{
    uint64_t startTick = GetCurrentTickMs();
    int result = system(command);
    LOGD("system_cmd cmd:[%s] result:[%d] error:[%s] runtime:[%d ms]", command, result, strerror(errno), GetCurrentTickMs() - startTick);
    return result;
}

namespace {

struct BootReasonSource {
    const char *path;                   // boot reason 文件路径
    SystemUtils::BootReasonFormat format;  // 文件内容编码
    const char *key;                    // 非空时从内容中提取 "<key>=<value>"（如 /proc/cmdline）
};

// 按优先级探测，命中第一个可读且非空的来源；新增平台在此追加一项即可
const BootReasonSource kBootReasonSources[] = {
    {"/sys/kernel/boot_mode", SystemUtils::BootReasonFormat::kString, nullptr},                                   // Rockchip(rk3576)
    {"/sys/devices/platform/soc@3000000/7090000.rtc/bootreason", SystemUtils::BootReasonFormat::kHex, nullptr},  // RV1126
    {"/proc/device-tree/chosen/bootreason", SystemUtils::BootReasonFormat::kString, nullptr},                     // 通用设备树
    {"/proc/cmdline", SystemUtils::BootReasonFormat::kString, "androidboot.bootreason"},                          // Android 风格内核
};

bool IsBlankChar(char ch) {
    return ch == '\0' || ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

std::string TrimBootReasonText(const std::string &text) {
    size_t begin = 0;
    size_t end = text.size();
    while (begin < end && IsBlankChar(text[begin])) {
        begin++;
    }
    while (end > begin && IsBlankChar(text[end - 1])) {
        end--;
    }
    return text.substr(begin, end - begin);
}

std::string ExtractKeyValue(const std::string &text, const char *key) {
    std::string token = std::string(key) + "=";
    size_t pos = text.find(token);
    if (pos == std::string::npos) {
        return "";
    }
    pos += token.size();
    size_t end = text.find_first_of(" \t\r\n", pos);
    if (end == std::string::npos) {
        end = text.size();
    }
    return text.substr(pos, end - pos);
}

}  // namespace

SystemUtils::BootReasonRaw SystemUtils::getBootReasonRaw() {
    BootReasonRaw result;
    for (const auto &source : kBootReasonSources) {
        std::ifstream file(source.path);
        if (!file.is_open()) {
            continue;
        }
        std::string content;
        std::getline(file, content);
        if (source.key != nullptr) {
            content = ExtractKeyValue(content, source.key);
        }
        std::string value = TrimBootReasonText(content);
        if (value.empty()) {
            continue;
        }
        result.value = value;
        result.source = source.path;
        result.format = source.format;
        LOGD("Boot reason source:%s raw:[%s]", source.path, value.c_str());
        return result;
    }
    LOGD("Boot reason: no known source available");
    return result;
}

std::string SystemUtils::getBootReason() {
    return getBootReasonRaw().value;
}

int SystemUtils::system_ex(const char * command)
{
#ifndef _WINDOWS
    FILE* fp;
    int res = -1;
    char buf[1024];
    LOGD("system_cmd cmd:[%s]", command);
    
    uint64_t startTick = GetCurrentTickMs();
    if(command == NULL) {
        LOGD("system_ex: command is NULL");
        return -1;
    }
    
    fp = popen(command, "r");
    if(fp == NULL) {
        perror("popen");
        LOGD("popen error: %s", strerror(errno));
        return -1;
    }
    else
    {
        while(fgets(buf, sizeof(buf), fp))
        {
            LOGD("%s", buf);
        }
        
        res = pclose(fp);
        LOGD("popen res is:%d", res);
        if(res != -1) {
            LOGD("system_ex cmd:[%s], result:[%d] runtime:[%d ms]", command, WEXITSTATUS(res), GetCurrentTickMs() - startTick); 
        }
    }
    return res;
#else
    return -1;
#endif
}
