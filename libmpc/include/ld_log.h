/**
 * @file log.h
 * @author TanHuan (th@ldrobot.com)
 * @brief  LOGD / HEXDUMP 工具类
 * @version 0.1
 * @date 2021-05-08
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <inttypes.h>

#include <atomic>

#define FLOGD(args...) \
    LdLog::TerminalFormatPrint(LdLog::L_DEBUG, __FILE__, __LINE__, ##args)
#define FLOGI(args...) \
    LdLog::TerminalFormatPrint(LdLog::L_INFO, __FILE__, __LINE__, ##args)
#define FLOGW(args...) \
    LdLog::TerminalFormatPrint(LdLog::L_WARN, __FILE__, __LINE__, ##args)
#define FLOGE(args...) \
    LdLog::TerminalFormatPrint(LdLog::L_ERROR, __FILE__, __LINE__, ##args)

#define LOGD(args...) \
    LdLog::FormatPrint(LdLog::L_DEBUG, __FILE__, __LINE__, ##args)
#define LOGI(args...) \
    LdLog::FormatPrint(LdLog::L_INFO, __FILE__, __LINE__, ##args)
#define LOGW(args...) \
    LdLog::FormatPrint(LdLog::L_WARN, __FILE__, __LINE__, ##args)
#define LOGE(args...) \
    LdLog::FormatPrint(LdLog::L_ERROR, __FILE__, __LINE__, ##args)

#define HEXDUMP(DATA, LEN) LdLog::HexDump(DATA, LEN)
#define _STR(X) _VAL(X)
#define _VAL(X) #X
#define ENALBE_LOG_TO_EVBUS() LdLog::EnableSendToBus(1)
#define DISALBE_LOG_TO_EVBUS() LdLog::EnableSendToBus(0)
#define SET_LOG_LEVEL(level) LdLog::SetLevel(level)
#define EXPECTTRUE(test) \
    ((test) ? (void)0    \
            : LdLog::ExpectTrue(__FILE__ ":" _STR(__LINE__) " : " #test))

class LdLog {
public:
    enum LogLevel { L_DEBUG = 0,
                    L_INFO = 1,
                    L_WARN = 2,
                    L_ERROR = 3,
                    L_MAX };
    static int32_t TerminalFormatPrint(LogLevel level, const char *file, int line,
                                       const char *fmt, ...);
    static int32_t FormatPrint(LogLevel level, const char *file, int line,
                               const char *fmt, ...);
    static void HexDump(const void *data, uint32_t len);

    static void EnableSendToBus(int32_t enable);
    static void SetLevel(LdLog::LogLevel level);
    static void ExpectTrue(const char *mesg);

private:
    class ZmqLog {
    public:
        ZmqLog();
        ~ZmqLog();
        int32_t SendLog(const char *data, int32_t len);
        int32_t SendLog(const char *data);

    private:
        void *zmq_context_;
        void *zmq_push_socket_;
    };

    static int32_t enable_send_to_bus_;
    static LdLog::LogLevel global_level_;
    static ZmqLog zmq_log_;
    static int32_t last_send_time_ms_, last_send_len_;

    static std::atomic_bool locker_;
};
