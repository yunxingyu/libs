
#pragma once

#include <atomic>
#include <chrono>
#include <stdlib.h>
#include <thread>

#define SPIN_LOCK_WAIT_TIMEOUT 10

#define SIMPLE_SPIN_LOCK std::atomic_bool
#define SPIN_UNLOCK(locker) locker->exchange(false)
#define SPIN_LOCK(locker)                  \
    int32_t spin_lock_time_out = SPIN_LOCK_WAIT_TIMEOUT; \
    while (locker->exchange(true)) {       \
        if (spin_lock_time_out-- <= 0)               \
            break;                         \
        else                               \
            std::this_thread::sleep_for(std::chrono::milliseconds(1));                    \
    }

class SpinLock {
public:
    SpinLock(std::atomic_bool *lock) {
        locker = lock;
    }

    SpinLock &operator=(const SpinLock &other) {
        this->locker = other.locker;
        return *this;
    }

    int32_t lock() {
        int32_t time_out = SPIN_LOCK_WAIT_TIMEOUT;
        while (locker->exchange(true)) {
            if (time_out-- <= 0)
                return -1;
            else
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return 0;
    }

    int trylock() {
        if (!locker->exchange(true))
            return 0;
        else
            return -1;
    }

    void unlock() {
        locker->store(false);
    }

    bool isLocked() {
        return locker->load();
    }

private:
    std::atomic_bool *locker;
};