#ifndef FMT_LOG_H
#define FMT_LOG_H
#include "core.h"
#include "ld_log.h"

#define fmt_loge(...) LOGE("%s", fmt::format(__VA_ARGS__).c_str())
#define fmt_logi(...) LOGI("%s", fmt::format(__VA_ARGS__).c_str())
#define fmt_logd(...) LOGD("%s", fmt::format(__VA_ARGS__).c_str())
#define fmt_logw(...) LOGW("%s", fmt::format(__VA_ARGS__).c_str())

#endif // FMT_LOG_H


