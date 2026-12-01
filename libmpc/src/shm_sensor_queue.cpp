#include "shm_sensor_queue.h"

#include "data_protocol.h"
#include "default_config.h"
#include "model_info.h"

// 每相机容量 = 3 帧环；每帧按实际分辨率 + 2.5% padding 余量（V4L2 stride 对齐）
#define CAMERA_HALF_FRAME       (544 * 640 * 3 / 2)
#define CAMERA_QUARTER_FRAME    (272 * 320 * 3 / 2)
#define CAMERA_HALF_SHM_SIZE    ((CAMERA_HALF_FRAME + CAMERA_HALF_FRAME / 40) * 3 + 100)
#define CAMERA_QUARTER_SHM_SIZE ((CAMERA_QUARTER_FRAME + CAMERA_QUARTER_FRAME / 40) * 3 + 100)
#define RTK_QUEUE_SIZE          (10)
#define IMU_QUEUE_SIZE          (1000)
#define ENCODE_QUEUE_SIZE       (100)

ShmSensorQueue::ShmSensorQueue() {
    uint8_t camera_count = model_info::CameraCount();
    if (camera_count == 0) {
        camera_count = 2;
    }
    const uint32_t camera_num = camera_count;
    camera_shm_queues_ = {
        //{CAMERA_SENSOR,   IMAGE_RESIZE_ORIGIN,    camera_num * CAMERA_ORIGIN_SHM_SIZE,   SHM_CAMERA_ORIGIN,     nullptr},
        {CAMERA_SENSOR,   IMAGE_RESIZE_HALF,      camera_num * static_cast<uint32_t>(CAMERA_HALF_SHM_SIZE),     SHM_CAMERA_HALF,       nullptr},
        {CAMERA_SENSOR,   IMAGE_RESIZE_QUARTER,   camera_num * static_cast<uint32_t>(CAMERA_QUARTER_SHM_SIZE),  SHM_CAMERA_QUARTER,    nullptr},
    };
    for (uint32_t i = 0; i < camera_shm_queues_.size(); i++) {
        camera_shm_queues_[i].shm = new ShmMpmcFrame(camera_shm_queues_[i].shm_name, camera_shm_queues_[i].shm_size);
        if (camera_shm_queues_[i].shm == nullptr) {
            LOGE("Camera %d, resize:%d, shm create failed!!!", camera_shm_queues_[i].type, camera_shm_queues_[i].resize);
        }
    }
    rtk_shm_ = new ShmMpmcFrame(SHM_RTK_QUEUE, RTK_QUEUE_SIZE * sizeof(ModRTKFB));
    if (rtk_shm_ == nullptr) {
        LOGE("Rtk shm create failed!!!");
    }
    imu_shm_ = new ShmMpmcFrame(SHM_IMU_QUEUE, IMU_QUEUE_SIZE * sizeof(ModSyncImuFb));
    if (imu_shm_ == nullptr) {
        LOGE("Imu shm create failed!!!");
    }
    encode_shm_ = new ShmMpmcFrame(SHM_ENCODE_QUEUE, ENCODE_QUEUE_SIZE * sizeof(ModSyncChassisPosFb));
    if (encode_shm_ == nullptr) {
        LOGE("Encode shm create failed");
    }
}

ShmSensorQueue::~ShmSensorQueue() {
    for (uint32_t i = 0; i < camera_shm_queues_.size(); i++) {
        if (camera_shm_queues_[i].shm != nullptr) {
            delete camera_shm_queues_[i].shm;
            camera_shm_queues_[i].shm = nullptr;
        }
    }

    if (rtk_shm_ != nullptr) {
        delete rtk_shm_;
        rtk_shm_ = nullptr;
    }

    if (imu_shm_ != nullptr) {
        delete imu_shm_;
        imu_shm_ = nullptr;
    }

    if (encode_shm_ != nullptr) {
        delete encode_shm_;
        encode_shm_ = nullptr;
    }
}

int32_t ShmSensorQueue::PushAllCameraData(uint8_t size, const uint8_t *buf, uint32_t len) {
    int32_t ret = -1;
    for (uint32_t i = 0; i < camera_shm_queues_.size(); i++) {
        if (camera_shm_queues_[i].type == CAMERA_SENSOR && camera_shm_queues_[i].resize == size) {
            ShmMpmcFrame *shm = camera_shm_queues_[i].shm;
            if (shm != nullptr) {
                ShmMpmcFrame::Frame frame;
                frame.head.len   = len;
                frame.buffer     = (uint8_t *)buf;
                frame.buffer_len = len;
                ret              = shm->PushFrame(frame, 1);
            }
        }
    }
    return ret;
}

int32_t ShmSensorQueue::PushRtkData(const void *data) {
    int32_t ret = -1;
    if (rtk_shm_ != nullptr) {
        // MGS 机型队列里是 MGS 布局，调用方需传入 ModRTKFBMGS
        const uint32_t len = (model_info::GetModelInfo().series == model_info::Series::kMgs)
                                 ? sizeof(ModRTKFBMGS)
                                 : sizeof(ModRTKFB);
        ShmMpmcFrame::Frame frame;
        frame.head.len   = len;
        frame.buffer     = (uint8_t *)data;
        frame.buffer_len = len;
        ret = rtk_shm_->PushFrame(frame, 1);
    }
    return ret;
}

int32_t ShmSensorQueue::PushImuData(const ModSyncImuFb *data) {
    int32_t ret = -1;
    if (imu_shm_ != nullptr) {
        ShmMpmcFrame::Frame frame;
        frame.head.len = sizeof(ModSyncImuFb);
        frame.buffer   = (uint8_t *)data;
        frame.buffer_len = sizeof(ModSyncImuFb);
        ret = imu_shm_->PushFrame(frame, 1);
    }
    return ret;
}

int32_t ShmSensorQueue::PushEncodeData(const void *data) {
    int32_t ret = -1;
    if (encode_shm_ != nullptr) {
        const uint32_t len = (model_info::GetModelInfo().series == model_info::Series::kMgs)
                                 ? sizeof(ModSyncChassisPosFbMGS)
                                 : sizeof(ModSyncChassisPosFb);
        ShmMpmcFrame::Frame frame;
        frame.head.len = len;
        frame.buffer   = (uint8_t *)data;
        frame.buffer_len = len;
        ret = encode_shm_->PushFrame(frame, 1);
    }
    return ret;
}

int32_t ShmSensorQueue::PopAllCameraData(uint8_t resize_type, CameraFrame &frame) {
    int32_t ret = -1;
    for (uint32_t i = 0; i < camera_shm_queues_.size(); i++) {
        if (camera_shm_queues_[i].type == CAMERA_SENSOR && camera_shm_queues_[i].resize == resize_type) {
            ShmMpmcFrame *shm = camera_shm_queues_[i].shm;
            if (shm != nullptr) {
                ShmMpmcFrame::Frame tmp_frame;
                tmp_frame.buffer     = frame.buf;
                tmp_frame.buffer_len = frame.max_len;
                int32_t ret_len      = shm->PopFrame(tmp_frame);
                if (ret_len < (int32_t)sizeof(CameraFrameHead)) {
                    //LOGE("Len less than head length, ret len:%d", ret_len);
                    return -1;
                }
                frame.head = *(CameraFrameHead *)(frame.buf);
            }
        }
    }
    ret = 0;
    return ret;
}

int32_t ShmSensorQueue::PopRtkData(void *data) {
    int32_t ret = -1;
    if (rtk_shm_ != nullptr) {
        // MGS 机型队列里是 MGS 布局，调用方需传入 ModRTKFBMGS
        const uint32_t len = (model_info::GetModelInfo().series == model_info::Series::kMgs)
                                 ? sizeof(ModRTKFBMGS)
                                 : sizeof(ModRTKFB);
        ShmMpmcFrame::Frame tmp_frame;
        tmp_frame.buffer     = (uint8_t*)data;
        tmp_frame.buffer_len = len;
        ret = rtk_shm_->PopFrame(tmp_frame);
    }
    return ret;
}

int32_t ShmSensorQueue::PopImuData(ModSyncImuFb *data) {
    int32_t ret = -1;
    if (imu_shm_ != nullptr) {
        ShmMpmcFrame::Frame tmp_frame;
        tmp_frame.buffer = (uint8_t*)data;
        tmp_frame.buffer_len = sizeof(ModSyncImuFb);
        ret = imu_shm_->PopFrame(tmp_frame);
    }
    return ret;
}

int32_t ShmSensorQueue::PopEncodeData(void *data) {
    int32_t ret = -1;
    if (encode_shm_ != nullptr) {
        // MGS 机型队列里是 MGS 布局，调用方需传入 ModSyncChassisPosFbMGS
        const uint32_t len = (model_info::GetModelInfo().series == model_info::Series::kMgs)
                                 ? sizeof(ModSyncChassisPosFbMGS)
                                 : sizeof(ModSyncChassisPosFb);
        ShmMpmcFrame::Frame tmp_frame;
        tmp_frame.buffer = (uint8_t*)data;
        tmp_frame.buffer_len = len;
        ret = encode_shm_->PopFrame(tmp_frame);
    }
    return ret;
}