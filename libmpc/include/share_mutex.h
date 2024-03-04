#ifndef __SHARE_MUTEX_H__
#define __SHARE_MUTEX_H__

#include "ld_log.h"
#include <atomic>
#include <chrono>
#include <stdlib.h>
#include <thread>


#include <stdio.h>
#include <unistd.h>

#define WRITE_LOCK_THRESHOLD 0x0100

class ShareMutex {
public:
    ShareMutex(std::atomic_uint16_t *lock) {
        locker = lock;
    }

    ~ShareMutex() {
    }

    ShareMutex &operator=(const ShareMutex &other) {
        if (this == &other) {
            return *this;
        }
        this->locker = other.locker;
        return *this;
    }

    /**
     * @brief
     * @return int 0:已lock
     */
    int read_lock() {
        while (locker->fetch_add(1) > WRITE_LOCK_THRESHOLD) { // 有写入操作
            locker->fetch_sub(1);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return 0;
    }

    int write_lock() {
        while (locker->fetch_add(WRITE_LOCK_THRESHOLD) >= WRITE_LOCK_THRESHOLD) { // 前面有读也有写操作
            locker->fetch_sub(WRITE_LOCK_THRESHOLD);
            std::this_thread::sleep_for(std::chrono::microseconds(1500));
        }

        while (locker->load() > WRITE_LOCK_THRESHOLD) { // 没有读也没有写
            std::this_thread::sleep_for(std::chrono::microseconds(800));
        }
        
        return 0;
    }
    void write_unlock() {
        locker->fetch_sub(WRITE_LOCK_THRESHOLD);
    }
    void read_unlock() {
        locker->fetch_sub(1);
    }

private:
    std::atomic_uint16_t *locker;
};

class ShareReadMutex : public ShareMutex {
public:
    ShareReadMutex(std::atomic_uint16_t *lock) : ShareMutex(lock) {
        ShareMutex::read_lock();
    };
    ~ShareReadMutex() {
        ShareMutex::read_unlock();
    };
};

class ShareWriteMutex : public ShareMutex {
public:
    ShareWriteMutex(std::atomic_uint16_t *lock) : ShareMutex(lock) {
        ShareMutex::write_lock();
    };
    ~ShareWriteMutex() {
        ShareMutex::write_unlock();
    };
};

#endif // __SHARE_MUTEX_H__