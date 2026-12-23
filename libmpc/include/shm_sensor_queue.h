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

    /**
     * @brief 写入 RTK 数据
     * @param data 通用机型传 ModRTKFB，MGS 系列传 ModRTKFBMGS（长度按机型选择）
     * @return int32_t >0 :success  <=0 fail
     */
    int32_t PushRtkData(const void *data);

    int32_t PushImuData(const ModSyncImuFb *data);

    int32_t PushEncodeData(const void *data);

    int32_t PopAllCameraData(uint8_t resize_type, CameraFrame &frame);
    /**
     * @brief 读取RTK数据
     * @param data
     * @return int32_t >0 :success  <=0 fail
     */
    int32_t PopRtkData(void *data);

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
    int32_t PopEncodeData(void *data);

    /**
     * @brief 获取指定 resize 摄像头队列的累计丢帧数
     *        （读者落后、生产者覆盖最旧帧时增长，用于观测采集侧丢帧）
     */
    int64_t GetCameraLossCount(uint8_t resize_type) {
        for (auto &q : camera_shm_queues_) {
            if (q.type == CAMERA_SENSOR && q.resize == resize_type && q.shm != nullptr) {
                return q.shm->GetLossCount();
            }
        }
        return 0;
    }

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


#define BACK_CAM_QUEUE_SIZE 5
#define BACK_CAM_MAX_DATA_SIZE (640 * 544 * 3 / 2)

class ShmBackCameraQueue {
public:
    ShmBackCameraQueue() {
        push_buf_.resize(sizeof(CameraFrameHead) + BACK_CAM_MAX_DATA_SIZE);
        shm_ = new ShmMpmcFrame(SHM_BACK_CAMERA_QUEUE,
                                BACK_CAM_QUEUE_SIZE * (sizeof(CameraFrameHead) + BACK_CAM_MAX_DATA_SIZE));
        if (shm_ == nullptr) {
            LOGE("back camera shm create failed");
        }
    }

    int32_t Push(const CameraFrameHead &head, const uint8_t *data, uint32_t data_len) {
        if (shm_ == nullptr || data == nullptr) {
            return -1;
        }
        if (data_len > BACK_CAM_MAX_DATA_SIZE) {
            LOGE("back camera data too large: %u", data_len);
            return -2;
        }
        memcpy(push_buf_.data(), &head, sizeof(CameraFrameHead));
        memcpy(push_buf_.data() + sizeof(CameraFrameHead), data, data_len);

        ShmMpmcFrame::Frame f;
        f.buffer     = push_buf_.data();
        f.buffer_len = sizeof(CameraFrameHead) + data_len;
        return shm_->PushFrame(f, 1);
    }

    int32_t Pop(CameraFrame &frame) {
        if (shm_ == nullptr) {
            return -1;
        }
        ShmMpmcFrame::Frame f;
        f.buffer     = frame.buf;
        f.buffer_len = frame.max_len;
        int32_t ret_len = shm_->PopFrame(f);
        if (ret_len < (int32_t)sizeof(CameraFrameHead)) {
            return -1;
        }
        frame.head = *(CameraFrameHead *)(frame.buf);
        return ret_len;
    }

    ~ShmBackCameraQueue() {
        if (shm_ != nullptr) {
            delete shm_;
            shm_ = nullptr;
        }
    }

private:
    ShmMpmcFrame *shm_;
    std::vector<uint8_t> push_buf_;
};

#define LIDAR_QUEUE_SIZE 5
#define MAX_LIDAR_DATA_SIZE 1240000

#define EDGE_LIDAR_QUEUE_SIZE 5
#define MAX_EDGE_LIDAR_DATA_SIZE (1024 * 64)

struct PointIRT
{
  float x;
  float y;
  float z;
  uint8_t intensity;
  uint16_t ring;
  double timestamp;
};
template <typename T_Point>
class PointCloudPacket
{
public:
  typedef T_Point PointT;
  typedef std::vector<PointT> VectorT;
  double timestamp = 0.0;
  uint32_t height = 0;    ///< Height of point cloud
  uint32_t width = 0;     ///< Width of point cloud
  
  uint32_t seq = 0;           ///< Sequence number of message
  int lidar_speed = 0;
  VectorT points;
};


#pragma pack(push, 1)
struct LidarPointDataXYZI {
    float x;
    float y;
    float z;
    uint8_t intensity;
};

struct LidarPointDataXYZIT : public LidarPointDataXYZI {
    double timestamp;
};

typedef struct {
    double time_stamp;  // Time in nanoseconds
    float orientation_x;
    float orientation_y;
    float orientation_z;
    float orientation_w;
    float angular_velocity_x;
    float angular_velocity_y;
    float angular_velocity_z;
    float linear_acceleration_x;
    float linear_acceleration_y;
    float linear_acceleration_z;
} LidarImuData;

#pragma pack(pop)
class ShmLidarQueue {
public:
    ShmLidarQueue(uint32_t max_lidar_pack_size = MAX_LIDAR_DATA_SIZE) : max_lidar_pack_size_(max_lidar_pack_size) {
        lidar_shm_ = new ShmMpmcFrame(SHM_LIDAR_QUEUE, LIDAR_QUEUE_SIZE * max_lidar_pack_size_);
        if (lidar_shm_ == nullptr) {
            LOGE("lidar shm create failed");
        }
    }

    int32_t PushLidarPack(PointCloudPacket<PointIRT> &pointcloud) {
        if (lidar_shm_ == nullptr) {
            return -1;
        }
        size_t points_bytes = pointcloud.points.size() * sizeof(PointIRT);
        size_t total_bytes = sizeof(pointcloud.timestamp) + sizeof(pointcloud.height) +
                            sizeof(pointcloud.width) + sizeof(pointcloud.seq) + points_bytes;
        if (total_bytes > MAX_LIDAR_DATA_SIZE) {
            LOGE("lidar data size is too large: %zu", total_bytes);
            return -2;
        }
        uint8_t serial_point_data[MAX_LIDAR_DATA_SIZE] = {0};
        int offset = 0;
        memcpy(serial_point_data + offset, &pointcloud.timestamp, sizeof(pointcloud.timestamp));
        offset += sizeof(pointcloud.timestamp);
        memcpy(serial_point_data + offset, &pointcloud.height, sizeof(pointcloud.height));
        offset += sizeof(pointcloud.height);
        memcpy(serial_point_data + offset, &pointcloud.width, sizeof(pointcloud.width));
        offset += sizeof(pointcloud.width);
        memcpy(serial_point_data + offset, &pointcloud.seq, sizeof(pointcloud.seq));
        offset += sizeof(pointcloud.seq);
        uint32_t point_size = pointcloud.points.size();
        memcpy(serial_point_data + offset, &point_size, sizeof(point_size));
        offset += sizeof(point_size);
        memcpy(serial_point_data + offset, pointcloud.points.data(), points_bytes);
        offset += points_bytes;

        ShmMpmcFrame::Frame frame;
        frame.head.len = offset;
        frame.buffer = serial_point_data;
        frame.buffer_len = frame.head.len;
        return lidar_shm_->PushFrame(frame, 1);
    }

    int32_t PopLidarPack(PointCloudPacket<PointIRT> &pointcloud) {
        if (lidar_shm_ == nullptr) {
            LOGE("Invalid arguments: null shared memory or message pointer");
            return -1; // E_INVALID_ARG
        }

        ShmMpmcFrame::Frame frame;
        uint8_t serial_point_data[MAX_LIDAR_DATA_SIZE] = {0};
        frame.buffer = serial_point_data;
        frame.buffer_len = MAX_LIDAR_DATA_SIZE;
        if (!lidar_shm_->PopFrame(frame)) {
            // LOGE("Failed to pop frame from shared memory");
            return -3;
        }
        int offset = 0;
        memcpy(&pointcloud.timestamp, serial_point_data + offset, sizeof(pointcloud.timestamp));
        offset += sizeof(pointcloud.timestamp);
        memcpy(&pointcloud.height, serial_point_data + offset, sizeof(pointcloud.height));
        offset += sizeof(pointcloud.height);
        memcpy(&pointcloud.width, serial_point_data + offset, sizeof(pointcloud.width));
        offset += sizeof(pointcloud.width);
        memcpy(&pointcloud.seq, serial_point_data + offset, sizeof(pointcloud.seq));
        offset += sizeof(pointcloud.seq);
        uint32_t points_size = 0;
        memcpy(&points_size, serial_point_data + offset, sizeof(points_size));
        offset += sizeof(points_size);
        pointcloud.points.resize(points_size);
        uint32_t points_bytes = points_size * sizeof(PointIRT);
        if (points_bytes + offset > static_cast<uint32_t>(frame.head.len)) {       
            LOGE("lidar data size is invalid: %u, %u", points_bytes + offset, frame.head.len);
            return -4;
        }
        memcpy(pointcloud.points.data(), serial_point_data + offset, points_bytes);
        offset += points_bytes;
        return 0;
    }

    ~ShmLidarQueue() {
        if (lidar_shm_ != nullptr) {
            delete lidar_shm_;
        }
    }

private:
    ShmMpmcFrame *lidar_shm_;
    uint32_t max_lidar_pack_size_;
};

// 沿边割草 2D 线激光雷达点云队列。
// 与 ShmLidarQueue 的序列化格式完全一致（PointCloudPacket<PointIRT>），
// 仅使用独立的共享内存键 SHM_EDGE_LIDAR_QUEUE，避免与 3D 雷达的 mp_lidar_queue 混淆。
class ShmEdgeLidarQueue {
public:
    ShmEdgeLidarQueue(uint32_t max_pack_size = MAX_EDGE_LIDAR_DATA_SIZE) : max_pack_size_(max_pack_size) {
        lidar_shm_ = new ShmMpmcFrame(SHM_EDGE_LIDAR_QUEUE, EDGE_LIDAR_QUEUE_SIZE * max_pack_size_);
        if (lidar_shm_ == nullptr) {
            LOGE("edge lidar shm create failed");
        }
    }

    int32_t PushLidarPack(PointCloudPacket<PointIRT> &pointcloud) {
        if (lidar_shm_ == nullptr) {
            return -1;
        }
        size_t points_bytes = pointcloud.points.size() * sizeof(PointIRT);
        size_t total_bytes = sizeof(pointcloud.timestamp) + sizeof(pointcloud.height) +
                            sizeof(pointcloud.width) + sizeof(pointcloud.seq) + points_bytes;
        if (total_bytes > MAX_EDGE_LIDAR_DATA_SIZE) {
            LOGE("edge lidar data size is too large: %zu", total_bytes);
            return -2;
        }
        uint8_t serial_point_data[MAX_EDGE_LIDAR_DATA_SIZE] = {0};
        int offset = 0;
        memcpy(serial_point_data + offset, &pointcloud.timestamp, sizeof(pointcloud.timestamp));
        offset += sizeof(pointcloud.timestamp);
        memcpy(serial_point_data + offset, &pointcloud.height, sizeof(pointcloud.height));
        offset += sizeof(pointcloud.height);
        memcpy(serial_point_data + offset, &pointcloud.width, sizeof(pointcloud.width));
        offset += sizeof(pointcloud.width);
        memcpy(serial_point_data + offset, &pointcloud.seq, sizeof(pointcloud.seq));
        offset += sizeof(pointcloud.seq);
        uint32_t point_size = pointcloud.points.size();
        memcpy(serial_point_data + offset, &point_size, sizeof(point_size));
        offset += sizeof(point_size);
        memcpy(serial_point_data + offset, pointcloud.points.data(), points_bytes);
        offset += points_bytes;

        ShmMpmcFrame::Frame frame;
        frame.head.len = offset;
        frame.buffer = serial_point_data;
        frame.buffer_len = frame.head.len;
        return lidar_shm_->PushFrame(frame, 1);
    }

    int32_t PopLidarPack(PointCloudPacket<PointIRT> &pointcloud) {
        if (lidar_shm_ == nullptr) {
            LOGE("Invalid arguments: null shared memory or message pointer");
            return -1; // E_INVALID_ARG
        }

        ShmMpmcFrame::Frame frame;
        uint8_t serial_point_data[MAX_EDGE_LIDAR_DATA_SIZE] = {0};
        frame.buffer = serial_point_data;
        frame.buffer_len = MAX_EDGE_LIDAR_DATA_SIZE;
        if (!lidar_shm_->PopFrame(frame)) {
            return -3;
        }
        int offset = 0;
        memcpy(&pointcloud.timestamp, serial_point_data + offset, sizeof(pointcloud.timestamp));
        offset += sizeof(pointcloud.timestamp);
        memcpy(&pointcloud.height, serial_point_data + offset, sizeof(pointcloud.height));
        offset += sizeof(pointcloud.height);
        memcpy(&pointcloud.width, serial_point_data + offset, sizeof(pointcloud.width));
        offset += sizeof(pointcloud.width);
        memcpy(&pointcloud.seq, serial_point_data + offset, sizeof(pointcloud.seq));
        offset += sizeof(pointcloud.seq);
        uint32_t points_size = 0;
        memcpy(&points_size, serial_point_data + offset, sizeof(points_size));
        offset += sizeof(points_size);
        pointcloud.points.resize(points_size);
        uint32_t points_bytes = points_size * sizeof(PointIRT);
        if (points_bytes + offset > static_cast<uint32_t>(frame.head.len)) {
            LOGE("edge lidar data size is invalid: %u, %u", points_bytes + offset, frame.head.len);
            return -4;
        }
        memcpy(pointcloud.points.data(), serial_point_data + offset, points_bytes);
        offset += points_bytes;
        return 0;
    }

    ~ShmEdgeLidarQueue() {
        if (lidar_shm_ != nullptr) {
            delete lidar_shm_;
        }
    }

private:
    ShmMpmcFrame *lidar_shm_;
    uint32_t max_pack_size_;
};

// ======================== 红外热成像队列 ========================

#define IR_IMG_QUEUE_SIZE 5
#define IR_IMG_MAX_WIDTH  32
#define IR_IMG_MAX_HEIGHT 32
// 按最大几何(32x32)分配，MLX90642 32x24 只用前 768 个，HTPA32x32d 32x32 用满 1024 个
#define IR_IMG_PIXEL_COUNT (IR_IMG_MAX_WIDTH * IR_IMG_MAX_HEIGHT)  // 1024

#pragma pack(push, 1)
/// @brief 红外热成像一帧数据（共享内存传输格式）
/// pixels 存最终解算后的摄氏度数据，有效区域为 width*height，行优先；
/// MLX90642 为 32x24，HTPA32x32d 为 32x32（硬件原始量在 carrier 内完成温度解算，不进共享内存）
struct IrImgFrame {
    uint64_t timestamp;                     // 接收时间戳（微秒，系统时间）
    uint32_t frame_no;                      // 帧序号（上电从 1 递增）
    uint16_t width;                         // 图像宽度 = 32
    uint16_t height;                        // 图像高度 = 24(MLX90642) / 32(HTPA32x32d)
    uint16_t ta;                            // 传感器温度值
    float    pixels[IR_IMG_PIXEL_COUNT];    // 1024 像素温度值（°C），行优先
};
#pragma pack(pop)

class ShmIrImgQueue {
public:
    ShmIrImgQueue() {
        shm_ = new ShmMpmcFrame(SHM_IR_IMG_QUEUE, IR_IMG_QUEUE_SIZE * sizeof(IrImgFrame));
        if (shm_ == nullptr) {
            LOGE("ir_img shm create failed");
        }
    }

    int32_t Push(IrImgFrame &frame) {
        if (shm_ == nullptr) {
            return -1;
        }
        ShmMpmcFrame::Frame f;
        f.head.len = sizeof(IrImgFrame);
        f.buffer = reinterpret_cast<uint8_t*>(&frame);
        f.buffer_len = sizeof(IrImgFrame);
        return shm_->PushFrame(f, 1);
    }

    int32_t Pop(IrImgFrame &frame) {
        if (shm_ == nullptr) {
            LOGE("Invalid arguments: null shared memory or message pointer");
            return -1;
        }
        ShmMpmcFrame::Frame f;
        f.buffer = reinterpret_cast<uint8_t*>(&frame);
        f.buffer_len = sizeof(IrImgFrame);
        if (!shm_->PopFrame(f)) {
            return -3;
        }
        return 0;
    }

    ~ShmIrImgQueue() {
        if (shm_ != nullptr) {
            delete shm_;
        }
    }

private:
    ShmMpmcFrame *shm_;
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
