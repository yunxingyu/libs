#include "shm_sensor_queue.h"

#include "data_protocol.h"
#include "default_config.h"

// 3 frame camer buffer,注意，尺寸有pad，并不一定跟实际分辨率算出来相等，多留一些
#define CAMERA_ORIGIN_SHM_SIZE  (6175132)   // 3*(sync_cont + YUV_len(1072*1280/3*2)) + 100(head)
#define CAMERA_HALF_SHM_SIZE    (1606000)   // 3*(sync_count + 1/4*YUV_len(1072*1280/3*2)) + 100(head)
#define CAMERA_QUARTER_SHM_SIZE (391792)    // 3*(sync_count + 1/16*YUV_len(1072*1280/3*2)) + 100(head)
#define RTK_QUEUE_SIZE          (10)
#define IMU_QUEUE_SIZE          (200)
#define ENCODE_QUEUE_SIZE       (100)

ShmSensorQueue::ShmSensorQueue() {
    camera_shm_queues_ = {
            {DOUBLE_CAMERA_SENSOR,   IMAGE_RESIZE_ORIGIN,    2 * CAMERA_ORIGIN_SHM_SIZE,      SHM_DOUBLE_CAMERA_ORIGIN,      nullptr},
            {DOUBLE_CAMERA_SENSOR,   IMAGE_RESIZE_HALF,      2 * CAMERA_HALF_SHM_SIZE,        SHM_DOUBLE_CAMERA_HALF,        nullptr},
            {DOUBLE_CAMERA_SENSOR,   IMAGE_RESIZE_QUARTER,   2 * CAMERA_QUARTER_SHM_SIZE,     SHM_DOUBLE_CAMERA_QUARTER,     nullptr},
            {FISH_EYE_CAMERA_SENSOR, IMAGE_RESIZE_ORIGIN,    CAMERA_ORIGIN_SHM_SIZE,          SHM_FISH_EYE_CAMERA_ORIGIN,    nullptr},
            {FISH_EYE_CAMERA_SENSOR, IMAGE_RESIZE_HALF,      CAMERA_HALF_SHM_SIZE,            SHM_FISH_EYE_CAMERA_HALF,      nullptr},
            {FISH_EYE_CAMERA_SENSOR, IMAGE_RESIZE_QUARTER,   CAMERA_QUARTER_SHM_SIZE,         SHM_FISH_EYE_CAMERA_QUARTER,   nullptr},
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

int32_t ShmSensorQueue::PushCameraData(SENSOR_TYPE type, uint8_t size, const uint8_t *buf, uint32_t len) {
    int32_t ret = -1;
    for (uint32_t i = 0; i < camera_shm_queues_.size(); i++) {
        if (camera_shm_queues_[i].type == type && camera_shm_queues_[i].resize == size) {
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

int32_t ShmSensorQueue::PushRtkData(const ModRTKFB *data) {
    int32_t ret = -1;
    if (rtk_shm_ != nullptr) {
        ShmMpmcFrame::Frame frame;
        frame.head.len   = sizeof(ModRTKFB);
        frame.buffer     = (uint8_t *)data;
        frame.buffer_len = sizeof(ModRTKFB);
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

int32_t ShmSensorQueue::PushEncodeData(const ModSyncChassisPosFb *data) {
    int32_t ret = -1;
    if (encode_shm_ != nullptr) {
        ShmMpmcFrame::Frame frame;
        frame.head.len = sizeof(ModSyncChassisPosFb);
        frame.buffer   = (uint8_t *)data;
        frame.buffer_len = sizeof(ModSyncChassisPosFb);
        ret = encode_shm_->PushFrame(frame, 1);
    }
    return ret;
}

int32_t ShmSensorQueue::PopFishEyeCameraData(uint8_t resize_type, FishEyeFrame &frame) {
    int32_t ret = -1;
    for (uint32_t i = 0; i < camera_shm_queues_.size(); i++) {
        if (camera_shm_queues_[i].type == FISH_EYE_CAMERA_SENSOR && camera_shm_queues_[i].resize == resize_type) {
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

int32_t ShmSensorQueue::PopDoubleEyeCameraData(uint8_t resize_type, DoubleEyeFrame &frame) {
    int32_t ret = -1;
    for (uint32_t i = 0; i < camera_shm_queues_.size(); i++) {
        if (camera_shm_queues_[i].type == DOUBLE_CAMERA_SENSOR && camera_shm_queues_[i].resize == resize_type) {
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

int32_t ShmSensorQueue::PopRtkData(ModRTKFB *data) {
    int32_t ret = -1;
    if (rtk_shm_ != nullptr) {
        ShmMpmcFrame::Frame tmp_frame;
        tmp_frame.buffer     = (uint8_t*)data;
        tmp_frame.buffer_len = sizeof(ModRTKFB);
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

int32_t ShmSensorQueue::PopEncodeData(ModSyncChassisPosFb *data) {
    int32_t ret = -1;
    if (encode_shm_ != nullptr) {
        ShmMpmcFrame::Frame tmp_frame;
        tmp_frame.buffer = (uint8_t*)data;
        tmp_frame.buffer_len = sizeof(ModSyncChassisPosFb);
        ret = encode_shm_->PopFrame(tmp_frame);
    }
    return ret;
}