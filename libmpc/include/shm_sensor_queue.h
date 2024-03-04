/**
 * @file shm_sensor_queue.h
 * @author {lcg} (lcg@ldrobot.com)
 * @brief
 * @version 0.1
 * @date 2023-12-08
 * @copyright Copyright (c) {2022} 深圳乐动机器人版权所有
 */
#pragma once

#include <stdint.h>

#include "data_protocol.h"
#include "shm_mpmc_frame.h"
typedef enum {
    IMU_SENSOR = 0,
    RTK_SENSOR,
    ENCODER_SENSOR,
    FISH_EYE_CAMERA_SENSOR,
    DOUBLE_CAMERA_SENSOR
} SENSOR_TYPE;

#define IMAGE_RESIZE_ORIGIN  0
#define IMAGE_RESIZE_HALF    1
#define IMAGE_RESIZE_QUARTER 2

#pragma pack(push, 1)
struct CameraFrameHead {
    uint64_t time_stamp{0};
    uint32_t sys_count{0};
    uint32_t len{0};
};
struct FishEyeFrame {
    CameraFrameHead head;
    uint32_t max_len{0};
    uint8_t *buf{nullptr};
};

struct DoubleEyeFrame {
    CameraFrameHead head;
    uint32_t max_len{0};
    uint8_t *buf{nullptr};
};
#pragma pack(pop)
class ShmSensorQueue {
 public:
    ShmSensorQueue();
    ~ShmSensorQueue();
    /**
     * @brief Push camera data
     * @param type camera type
     * @param size resize size
     * @param buf camera data
     * @param len camera data length
     * @return int32_t >0 :success  <=0 fail
     */
    int32_t PushCameraData(SENSOR_TYPE type, uint8_t size, const uint8_t *buf, uint32_t len);

    int32_t PushRtkData(const ModRTKFB *data);

    int32_t PushImuData(const ModSyncImuFb *data);

    int32_t PushEncodeData(const ModSyncChassisPosFb *data);

    int32_t PopFishEyeCameraData(uint8_t resize_type, FishEyeFrame &frame);

    int32_t PopDoubleEyeCameraData(uint8_t resize_type, DoubleEyeFrame &frame);
    /**
     * @brief 读取RTK数据
     * @param data
     * @return int32_t >0 :success  <=0 fail
     */
    int32_t PopRtkData(ModRTKFB *data);

    /**
     * @brief 读取IMU数据
     * @param data
     * @return int32_t >0 :success  <=0 fail
     */
    int32_t PopImuData(ModSyncImuFb *data);

    /**
     * @brief 读取编码器数局
     * @param data
     * @return int32_t >0 :success  <=0 fail
     */
    int32_t PopEncodeData(ModSyncChassisPosFb *data);

 private:
    struct CameraQueueShm {
        SENSOR_TYPE type;
        uint8_t resize;
        uint32_t shm_size;
        const char *shm_name;
        ShmMpmcFrame *shm;
    };
    std::vector<CameraQueueShm> camera_shm_queues_;
    ShmMpmcFrame *rtk_shm_;
    ShmMpmcFrame *imu_shm_;
    ShmMpmcFrame *encode_shm_;
};