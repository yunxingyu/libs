
#pragma once

template <typename T>
class ValueMonitor {
public:
    ValueMonitor(T default_value) {
        value_ = default_value;
        has_changed_ = false;
    }
    operator T() { return value_; }

    T operator=(T value) {
        value_ = value;
        has_changed_ = true;
        return value;
    }

    void Reset() {
        has_changed_ = false;
    }

    bool HasChanged() { return has_changed_; }
    T GetValue() { return value_; }

private:
    T value_;
    bool has_changed_;
};