#pragma once

#include <stdint.h>
#include <string>
#include <vector>

namespace MowDefaultConfig {
    bool IsConfigExit(void);
    bool GetValue(const char *key, bool defaultValue);
    int GetValue(const char *key, int defaultValue);
    double GetValue(const char *key, double defaultValue);
    std::string GetValue(const char *key, const char *defaultValue);
    bool SetValue(const char *key, bool value);
    bool SetValue(const char *key, int value);
    bool SetValue(const char *key, double value);
    bool SetValue(const char *key, const char *value);

} // namespace MowDefaultConfig