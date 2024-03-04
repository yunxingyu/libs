#include "time_interval.h"

#include "date_time.h"

TimeInterval::TimeInterval() : mLastTime(0) { Tic(); }

TimeInterval::~TimeInterval() {}

uint64_t TimeInterval::Tic() {
    mLastTime = GetCurrentTick();
    return GetCurrentTick();
}

uint64_t TimeInterval::Tac() { return Update(); }

uint64_t TimeInterval::Update() {
    uint64_t last_time = mLastTime;
    uint64_t ct        = GetCurrentTick();
    uint64_t interval  = ct - last_time;
    mLastTime          = ct;
    return interval;
}
