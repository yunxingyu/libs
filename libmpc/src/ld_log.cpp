#include "ld_log.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "date_time.h"
#include "default_config.h"
#include "file_utils.h"
#include "zmq.h"

#define COLOR_NONE "\e[0m"
#define BLACK "\e[0;30m"
#define RED "\e[0;31m"
#define GREEN "\e[0;32m"
#define BROWN "\e[0;33m"
#define YELLOW "\e[0;33m"
#define BLUE "\e[0;34m"
#define PURPLE "\e[0;35m"
#define CYAN "\e[0;36m"
#define GRAY "\e[0;37m"
#define WHITE "\e[1;37m"

static const char LOG_COLOR[LdLog::L_MAX][10] = {COLOR_NONE, GREEN, YELLOW, RED};

#ifndef LOG_LEVEL_DEF
#define LOG_LEVEL_DEF L_DEBUG
#endif
#define EXPECT_TRUE_FILE_NAME "/tmp/expectTrue"

const char LevelChar[] = {'D', 'I', 'W', 'E'};

int32_t LdLog::enable_send_to_bus_ = 1;
int32_t LdLog::last_send_time_ms_ = 0;
int32_t LdLog::last_send_len_ = 0;
LdLog::LogLevel LdLog::global_level_ = (LdLog::LogLevel)LOG_LEVEL_DEF;
LdLog::ZmqLog LdLog::zmq_log_;
std::atomic_bool LdLog::locker_;

void LdLog::EnableSendToBus(int32_t enable) {
    enable_send_to_bus_ = enable;
}

void LdLog::SetLevel(LdLog::LogLevel level) {
    global_level_ = level;
}

int32_t LdLog::TerminalFormatPrint(LogLevel level, const char *full_file_name, int32_t line, const char *format, ...) {

    if (level < global_level_) return 0;

    char log_buffer[4096];

    // get filename
    const char *ptr = full_file_name;
    const char *filename = ptr;
    while (*ptr) {
        if (*ptr == '\\' || *ptr == '/')
            filename = ptr + 1;
        ptr++;
    }
    uint64_t now = GetSystemTick();
    struct tm *local = GetSystemLocalTime(now);
    uint32_t milli = (now % 1000000) / 1000;

    // save 4 bytes for event id
    char *log_string = log_buffer + 4;
    int32_t log_str_buf_len = sizeof(log_buffer) - 4;

    // pre text: app file:line@timestamp
    int32_t pre_pos = snprintf(log_string, log_str_buf_len, "[%d/%d/%d %02d:%02d:%02d.%03u](%c)[%s %s:%d] ", local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
                               local->tm_hour, local->tm_min, local->tm_sec, milli, LevelChar[level], FileUtils::GetCurAppName(), filename, (int)line);

    va_list args;
    va_start(args, format);
    int32_t last_pos = vsnprintf(log_string + pre_pos, log_str_buf_len - pre_pos, format, args) + pre_pos;
    va_end(args);

    printf("%s", LOG_COLOR[level]);
    printf("%s%s\n", log_string, COLOR_NONE);
    return last_pos;
}

int32_t LdLog::FormatPrint(LogLevel level, const char *full_file_name, int32_t line, const char *format, ...) {
    if (level < global_level_) return 0;

    char log_buffer[4096];
    // get filename
    const char *ptr = full_file_name;
    const char *filename = ptr;
    while (*ptr) {
        if (*ptr == '\\' || *ptr == '/')
            filename = ptr + 1;
        ptr++;
    }
    uint64_t now = GetSystemTick();
    struct tm *local = GetSystemLocalTime(now);
    uint32_t milli = (now % 1000000) / 1000;

    // save 4 bytes for event id
    char *log_string = log_buffer + 4;
    int32_t log_str_buf_len = sizeof(log_buffer) - 4;

    // pre text: app file:line@timestamp
    int32_t pre_pos = snprintf(log_string, log_str_buf_len, "[%d/%d/%d %02d:%02d:%02d.%03u](%c)[%s %s:%d] ", local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
                               local->tm_hour, local->tm_min, local->tm_sec, milli, LevelChar[level], FileUtils::GetCurAppName(), filename, (int)line);

    va_list args;
    va_start(args, format);
    //此处超大小会返回原字符大小
    int32_t last_pos = vsnprintf(log_string + pre_pos, log_str_buf_len - pre_pos, format, args);
    last_pos         = last_pos > (log_str_buf_len - pre_pos) ? log_str_buf_len - pre_pos : last_pos;
    last_pos += pre_pos;
    va_end(args);

    printf("%s", LOG_COLOR[level]);
    printf("%s%s\n", log_string, COLOR_NONE);

    // send log data to event bus
    if (enable_send_to_bus_) {
        int32_t current_time_ms = NowMs();
        // 对于长度相同，并且时间间隔小于0.2秒的日志，将进行丢弃
        if ((last_send_len_ == last_pos) && (current_time_ms - last_send_time_ms_ < 500)) {
            return last_pos;
        }

        last_send_len_ = last_pos;
        //加换行符
        if(last_pos < log_str_buf_len) {
            last_pos += snprintf(log_string + last_pos, log_str_buf_len - last_pos, "\n");
        } else {
            log_string[log_str_buf_len - 1] = '\n';
        }
        
        // 计算字符串长度，需要考虑截断的情况。
        last_pos = (last_pos < log_str_buf_len) ? last_pos + 1 : log_str_buf_len;

        // spin_locker_.lock();
        int32_t time_out = 10;
        while (locker_.exchange(true)) {
            if (time_out-- <= 0) {
                printf("lock time_out:%d xxxxxxxxxxxxxxxxxx\n",time_out);
                return -1;
            } else{
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
        
        int ret = zmq_log_.SendLog(log_string, last_pos);
        if (ret != last_pos) {
            printf("log send fail ret:%d last_pos:%d XXXXXXXXXXXXXXXXX \n", ret, last_pos);
        }
        locker_.store(false);
        last_send_time_ms_ = current_time_ms;
    }

    return last_pos;
}

// static void PrintAscii(uint8_t *data, int len) {
//     unsigned char *pTmp = (unsigned char *)data;
//     for (int i = 0; i < len; i++) {
//         printf("%c", *pTmp);
//         pTmp++;
//     }
// }

void LdLog::HexDump(const void *data, uint32_t len) {
    unsigned char *pTmp = (unsigned char *)data;
    unsigned int i;
    // uint8_t asc_data[16];
    uint32_t asc_len = 0;
    for (i = 0; i < len; i++) {
        if (i % 16 == 0) {
            if (asc_len > 0) {
                printf(" | ");
                // PrintAscii(asc_data, asc_len);
            }
            // printf("\n");
            asc_len = 0;
        }
        if (i % 32 == 0) {
            printf("\n");
        }
        unsigned char cTmp = *pTmp;
        // asc_data[asc_len] = cTmp;
        printf("%02x ", cTmp);
        pTmp++;
        asc_len++;
    }

    if (asc_len > 0) {
        int space = 16 - asc_len;
        while (space > 0) {
            printf("   ");
            space--;
        }
        printf(" | ");
        // PrintAscii(asc_data, asc_len);
    }
    printf("\n");
    printf("\n");
}

void LdLog::ExpectTrue(const char *mesg) {
    FILE *fp;
    fp = fopen(EXPECT_TRUE_FILE_NAME, "a+");
    fprintf(fp, "----%ld:%s--------assertion failed\n", time(NULL), mesg);
    printf("%ld:%s\n", time(NULL), mesg);
    fclose(fp);
    abort();
}

LdLog::ZmqLog::ZmqLog() {
    zmq_context_ = zmq_ctx_new();
    zmq_push_socket_ = zmq_socket(zmq_context_, ZMQ_PUSH);
    int32_t ret = zmq_connect(zmq_push_socket_, ZMQ_LOG_PUSH_URL);
    if (ret != 0) {
        printf("connect to %s failed\n", ZMQ_LOG_PUSH_URL);
    }
    int linger = 10;
    zmq_setsockopt(zmq_push_socket_, ZMQ_LINGER, &linger, sizeof(linger));
}

LdLog::ZmqLog::~ZmqLog() {
    if (zmq_push_socket_ != NULL) {
        zmq_close(zmq_push_socket_);
        zmq_push_socket_ = NULL;
    }
    zmq_ctx_destroy(zmq_context_);
}

int32_t LdLog::ZmqLog::SendLog(const char *log_string, int32_t log_len) {
    if (zmq_push_socket_ == NULL) return -1;
    return zmq_send(zmq_push_socket_, log_string, log_len, ZMQ_DONTWAIT);
}

int32_t LdLog::ZmqLog::SendLog(const char *log_string) {
    if (zmq_push_socket_ == NULL) return -1;
    return SendLog(log_string, strlen(log_string));
}