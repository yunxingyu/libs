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
#include <vector>

#include "data_protocol.h"
#include "shm_mpmc_frame.h"
#include "default_config.h"
typedef enum {
    IMU_SENSOR = 0,
    RTK_SENSOR,
    ENCODER_SENSOR,
    CAMERA_SENSOR,
} SENSOR_TYPE;

#define IMAGE_RESIZE_ORIGIN  0
#define IMAGE_RESIZE_HALF    1
#define IMAGE_RESIZE_QUARTER 2

#pragma pack(push, 1)
struct CameraFrameHead {
    uint64_t time_stamp{0};
    uint32_t sys_count{0};
    uint16_t width{0};
    uint16_t height{0};
    uint8_t capture_flag; //bit 0:左；bit 1:左中；bit 2:右中；bit 3:右， 1：采集成功， 2：采集不成功
    uint8_t rotate_flag;  //bit 0:左；bit 1:左中；bit 2:右中；bit 3:右， 1：旋转， 2：未旋转
    uint32_t len{0};
};

struct CameraFrame {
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
     * @param size resize size
     * @param buf camera data
     * @param len camera data length
     * @return int32_t >0 :success  <=0 fail
     */
    int32_t PushAllCameraData(uint8_t size, const uint8_t *buf, uint32_t len);

    int32_t PushRtkData(const ModRTKFB *data);

    int32_t PushImuData(const ModSyncImuFb *data);

    int32_t PushEncodeData(const ModSyncChassisPosFb *data);

    int32_t PopAllCameraData(uint8_t resize_type, CameraFrame &frame);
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

#define LIDAR_QUEUE_SIZE 5
#define MAX_LIDAR_DATA_SIZE 1240000

#pragma pack(push, 1)
struct LidarPointDataXYZI {
    float x;
    float y;
    float z;
    uint8_t intensity;
};

struct LidarPointDataXYZIT : public LidarPointDataXYZI {
    uint64_t timestamp;
};
typedef struct {
    uint8_t line_no;
    uint16_t points_size;
    LidarPointDataXYZIT points[600];
} LidarSingleLineData;
typedef struct {
    LidarSingleLineData multi_line_data[12];
} LidarMultiLineData;

typedef struct {
    uint64_t time_stamp;
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
} LidarImuData;

#pragma pack(pop)
class ShmLidarQueue {
public:
    ShmLidarQueue() {
        lidar_shm_ = new ShmMpmcFrame(SHM_LIDAR_QUEUE, LIDAR_QUEUE_SIZE * sizeof(LidarMultiLineData));
        if (lidar_shm_ == nullptr) {
            LOGE("lidar shm create failed");
        }
    }

    int32_t PushLidarPack(LidarMultiLineData &lidar_multi_line_data) {
        int32_t ret = -1;
        if (lidar_shm_ == nullptr) {
            return -1;
        }
        ShmMpmcFrame::Frame frame;
        frame.head.len = sizeof(LidarMultiLineData);
        frame.buffer = (uint8_t *)(&lidar_multi_line_data);
        frame.buffer_len = frame.head.len;
        ret = lidar_shm_->PushFrame(frame, 1);
        return ret;
    }

    int32_t PopLidarPack(LidarMultiLineData &lidar_multi_line_data) {
        if (lidar_shm_ == nullptr) {
            LOGE("Invalid arguments: null shared memory or message pointer");
            return -1; // E_INVALID_ARG
        }

        ShmMpmcFrame::Frame frame;
        frame.buffer = (uint8_t *)(&lidar_multi_line_data);
        frame.buffer_len = sizeof(LidarMultiLineData);
        if (!lidar_shm_->PopFrame(frame)) {
            // LOGE("Failed to pop frame from shared memory");
            return -3;
        }
        return 0;
    }

    ~ShmLidarQueue() {
        if (lidar_shm_ != nullptr) {
            delete lidar_shm_;
        }
    }

private:
    ShmMpmcFrame *lidar_shm_;
};

#define LIDAR_IMU_QUEUE_SIZE 1000
class ShmLidarImuQueue {
public:
    ShmLidarImuQueue() {
        lidar_imu_shm_ = new ShmMpmcFrame(SHM_LIDAR_IMU_QUEUE, LIDAR_IMU_QUEUE_SIZE * sizeof(LidarImuData));
        if (lidar_imu_shm_ == nullptr) {
            LOGE("lidar imu shm create failed");
        }
    }

    int32_t PushLidarImuData(LidarImuData &lidar_imu_data) {
        int32_t ret = -1;
        if (lidar_imu_shm_ == nullptr) {
            return -1;
        }
        ShmMpmcFrame::Frame frame;
        frame.head.len = sizeof(LidarImuData);
        frame.buffer = (uint8_t *)(&lidar_imu_data);
        frame.buffer_len = frame.head.len;
        ret = lidar_imu_shm_->PushFrame(frame, 1);
        return ret;
    }

    int32_t PopLidarImuData(LidarImuData &lidar_imu_data) {
        if (lidar_imu_shm_ == nullptr) {
            LOGE("Invalid arguments: null shared memory or message pointer");
            return -1; // E_INVALID_ARG
        }

        ShmMpmcFrame::Frame frame;
        frame.buffer = (uint8_t *)(&lidar_imu_data);
        frame.buffer_len = sizeof(LidarImuData);
        if (!lidar_imu_shm_->PopFrame(frame)) {
            // LOGE("Failed to pop frame from shared memory");
            return -3;
        }
        return 0;
    }

    ~ShmLidarImuQueue() {
        if (lidar_imu_shm_ != nullptr) {
            delete lidar_imu_shm_;
        }
    }

private:
    ShmMpmcFrame *lidar_imu_shm_;
};
