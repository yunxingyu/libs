
#pragma once

template <typename T>
class ValueMonitor {
public:
    ValueMonitor(const ValueMonitor&) = delete;
    ValueMonitor& operator=(const ValueMonitor&) = delete;

    explicit ValueMonitor(T default_value) : value_(default_value), has_changed_(false) {}

    operator T() const { 
        return value_;
    }

    // 赋值操作符
    T operator=(T value) {
        value_ = value;
        has_changed_ = true;
        return value;
    }

    // 重置has_changed_标志
    void Reset() {
        has_changed_ = false;
    }

    // 检查值是否已更改
    bool HasChanged() const { 
        return has_changed_;
    }

    // 获取当前值
    T GetValue() const { 
        return value_;
    }

private:
    T value_;                           // 存储值的变量
    std::atomic<bool> has_changed_;     // 值是否被更改的标志
};
