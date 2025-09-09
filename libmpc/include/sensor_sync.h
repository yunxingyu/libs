#pragma once

#include "data_protocol.h"
#include <stdint.h>
#include <thread>
#include <queue>
#include <mutex>

class SensorSync {
 public:    
    struct SyncData {
        uint32_t pulse_count;
        uint64_t pulse_time;
    };
    static SensorSync *GetInstance();
    ~SensorSync();
    SensorSync(const SensorSync &sensor_sync) = delete;
    SensorSync &operator=(const SensorSync &sensor_sync) = delete;

    int32_t PushImuData(const ModSyncImuFb *data);
    int32_t PushEncodeData(const ModSyncChassisPosFb *data);
    int32_t GetCameraTimeStamp(uint32_t count, uint64_t &time_stamp);
    int32_t GetEncoderTimeOffset(int64_t &time_offset);
    int32_t UpdateEncoderSyncTime(uint32_t count, uint64_t imu_sync_time_stamp);
    int32_t GetUiTimeOffset(int64_t &time_offset);
    int32_t PushUiSyncData(const ModUiSyncSysTimeFb* data);

 private:
    SensorSync();
    void UpdateEncoderSyncTime();
    void FilterEncoderPulseTime(int64_t delta_t);
    void SyncTimeThread(void);
    void UpdateEncoderTimeOffset();
    void FilterUiPulseTime(int64_t delta_t);

 private:
    bool is_get_encoder_sync_time_{false};
    bool is_get_ui_sync_time_{false};
    int64_t encoder_delta_us_{0};
    int64_t ui_delta_us_{0};
    
    std::queue<SyncData> imu_camera_data_queue_;
    std::queue<SyncData> encoder_data_queue_;
    std::queue<SyncData> ui_sync_data_queue_;
    std::mutex encoder_queue_mutex_;
    std::mutex imu_queue_mutex_;
    std::mutex ui_sync_queue_mutex_;
};

#define SENSOR_SYNC SensorSync::GetInstance()