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

    bool Start();
    void Stop(void);
    int32_t PushImuData(const ModSyncImuFb *data);
    int32_t PushEncodeData(const ModSyncChassisPosFb *data);
    //int32_t GetImuSyncTime();
    //int32_t GetOdoSyncTime();
    int32_t GetCameraTimeStamp(uint32_t count, uint64_t &time_stamp);
    int32_t GetEncoderTimeOffset(int32_t &time_offset);
    int32_t UpdateEncoderSyncTime(uint32_t count, uint64_t imu_sync_time_stamp);

 private:
    SensorSync();
    //void UpdateImuSyncTime();
    void UpdateEncoderSyncTime();
    //void FilterImuPulseTime(int32_t delta_t);
    void FilterEncoderPulseTime(int32_t delta_t);
    void SyncTimeThread(void);
    void UpdateEncoderTimeOffset();

 private:
    bool sync_work_flag_{false};
    bool is_find_sync_imu_done_{true};
    bool is_find_sync_odo_done_{true};
    bool is_get_encoder_sync_time_{false};
    int32_t imu_delta_us_{0};
    int32_t encoder_delta_us_{0};
    // SyncData imu_camera_sync_data_;
    // SyncData odo_camera_sync_data_;
    
    SyncData odo_sync_data_;
    std::queue<SyncData> imu_sync_data_queue_;
    std::queue<SyncData> imu_camera_sync_data_queue_;
    std::queue<SyncData> odo_camera_sync_data_queue_;
    std::queue<SyncData> odo_sync_data_queue_;
    std::queue<SyncData> imu_odo_data_queue_;
    std::queue<SyncData> imu_camera_data_queue_;
    std::queue<SyncData> encoder_data_queue_;
    std::thread sync_time_cal_thread_;
    std::mutex encoder_queue_mutex_;
    std::mutex imu_queue_mutex_;
};

#define SENSOR_SYNC SensorSync::GetInstance()