#include "checker_flag.h"

CheckerFlag::CheckerFlag() { Reset(); }

bool CheckerFlag::Check(const int32_t &total, const int32_t &interval) {
    lock_.lock();
    // true只会返回一次
    if (mFlag == false) {
        mTime += interval;
        if (mTime < 0) {
            mTime = 0;
            lock_.unlock();
            return false;
        }
        if (mTime >= total) {
            mFlag = true;
            lock_.unlock();
            return true;
        }
    }
    lock_.unlock();
    return false;
}

bool CheckerFlag::Status() { return mFlag; }

void CheckerFlag::Reset() {
    lock_.lock();
    mFlag = false;
    mTime = 0;
    lock_.unlock();
}

void CheckerFlag::Set() {
    lock_.lock();
    mFlag = true;
    lock_.unlock();
}

int32_t CheckerFlag::Get() { return mTime; }
