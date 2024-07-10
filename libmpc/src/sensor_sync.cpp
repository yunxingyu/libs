#include "sensor_sync.h"
#include "date_time.h"
#include "ld_log.h"
#include <functional>

SensorSync::SensorSync() {
}

SensorSync::~SensorSync() {

}

int32_t SensorSync::PushImuData(const ModSyncImuFb *data) {
    static uint32_t last_sync_count = 0;
    // 相同的数据不处理
    if (data->sync_count == last_sync_count) {
        return 0;
    }
    LOGD("count:%d", data->sync_count);
    last_sync_count = data->sync_count;
    SyncData sync_data;
    sync_data.pulse_count = data->sync_count;
    sync_data.pulse_time  = data->sync_start_time;

    // if (imu_odo_data_queue_.size() >= 10) {
    //     imu_odo_data_queue_.pop();
    // }
    // imu_odo_data_queue_.push(sync_data);

    if (imu_camera_data_queue_.size() >= 10) {
        imu_camera_data_queue_.pop();
    }
    imu_camera_data_queue_.push(sync_data);

    return 0;
}

int32_t SensorSync::PushEncodeData(const ModSyncChassisPosFb *data) {
    std::lock_guard<std::mutex> lock(encoder_queue_mutex_);
    static uint32_t last_sync_count = 0;
    //相同count的数据，不需要
    if (data->sync_count == last_sync_count) {
        return 0;
    }
    last_sync_count = data->sync_count;
    SyncData sync_data;
    sync_data.pulse_count = data->sync_count;
    sync_data.pulse_time  = data->time_stamp;

    if(encoder_data_queue_.size() >= 10) {
        encoder_data_queue_.pop();
    }
    encoder_data_queue_.push(sync_data);
    return 0;
}



void SensorSync::FilterEncoderPulseTime(int32_t delta_t) { 
    static uint8_t filter_count = 0;
    static int32_t last_delta_t = 0;
    //平台时间差不应大幅波动，TODO,小幅波动
    if(delta_t - last_delta_t > 100) {
        filter_count++;
    }

    if(filter_count > 5) {
        filter_count  = 0;
        encoder_delta_us_ = delta_t;
        last_delta_t  = delta_t;
    }
}

SensorSync *SensorSync::GetInstance() {
   static SensorSync instance;
   return &instance;
}

int32_t SensorSync::GetEncoderTimeOffset(int32_t &time_offset) { 
    std::lock_guard<std::mutex> lock(encoder_queue_mutex_);
    int32_t ret = -1;
    if(!is_get_encoder_sync_time_) {
        return ret;
    }

    time_offset = encoder_delta_us_;
    ret         = 0;
    return ret;
}

int32_t SensorSync::GetCameraTimeStamp(uint32_t count, uint64_t& time_stamp) {
    //队列查找
    int32_t ret = -1;
    while(imu_camera_data_queue_.size() > 0) {
            SyncData imu_sync_data = imu_camera_data_queue_.front();
            LOGD(">>>%d", imu_sync_data.pulse_count);
            //找到对应的count的帧
            uint32_t imu_sync_count = imu_sync_data.pulse_count;
            if (imu_sync_count == count) {
                time_stamp = imu_sync_data.pulse_time;
                imu_camera_data_queue_.pop();
                ret        = 0;
                break;
            } else if(imu_sync_count > count) { //错过了，取下一帧摄像头数据
                break;
            } else {
                // 继续取下一个
                imu_camera_data_queue_.pop();
                continue;
            }
    }
    return ret;
}

int32_t SensorSync::UpdateEncoderSyncTime(uint32_t count, uint64_t imu_sync_time_stamp) {
    std::lock_guard<std::mutex> lock(encoder_queue_mutex_);
    //队列查找
    int32_t ret = -1;
    while(encoder_data_queue_.size() > 0) {
            SyncData encoder_sync_data = encoder_data_queue_.front();
            LOGD(">>>%d", encoder_sync_data.pulse_count);
            //找到对应的count的帧
            uint32_t encoder_sync_count = encoder_sync_data.pulse_count;
            if (encoder_sync_count == count) {
                int32_t  delta_encoder = imu_sync_time_stamp - encoder_sync_data.pulse_time;
                FilterEncoderPulseTime(delta_encoder);
                encoder_data_queue_.pop();
                ret        = 0;
                break;
            } else if(encoder_sync_count > count) { //错过了，取下一帧摄像头数据
                break;
            } else {
                // 继续取下一个
                encoder_data_queue_.pop();
                continue;
            }
    }
    return ret;
}


// void SensorSync::UpdateOdoTimeOffset() {
//     if (odo_sync_data_queue_.size() > 0) {
//         if(is_find_sync_imu_done_) {
//             odo_sync_data_ = odo_sync_data_queue_.front();
//             //TODO:不同线程，是否需要线程安全处理
//             odo_sync_data_queue_.pop();
//             is_find_sync_odo_done_ = false;
//         }

//         if(imu_odo_data_queue_.size() > 0) {
//             SyncData imu_sync_data = imu_odo_data_queue_.front();
//             odo_sync_data_queue_.pop();
//             //找到对应的count的帧
//             if (odo_sync_data_.pulse_count == imu_sync_data.pulse_count) {
//                 int32_t delta_odo = odo_sync_data_.pulse_time - imu_sync_data.pulse_time;
//                 FilterOdoPulseTime(delta_odo);
//                 is_find_sync_odo_done_ = true;
//             } else if(odo_sync_data_.pulse_count < imu_sync_data.pulse_count) { //错过了，取下一帧摄像头数据
//                 is_find_sync_odo_done_ = true;
//             } else {
//                 //继续取下一个odo数据
//                 return;
//             }
//         }
//     }
// }

// void SensorSync::SyncTimeThread(void) {
//     while(sync_work_flag_) {
//         UpdateOdoTimeOffset();
//         SleepMs(3);
//     }  
// }


// int32_t SensorSync::GetImuSyncTime()

// int32_t SensorSync::PushCameraSyncData(uint8_t size, const uint8_t *buf, uint32_t len) {
//     int32_t ret = 0;
//     SyncData camera_sync_data;
//     camera_sync_data.pulse_count = ((CameraFrameHead *)buf)->sys_count;
//     camera_sync_data.pulse_time  = ((CameraFrameHead *)buf)->time_stamp;
//     if (imu_camera_sync_data_queue_.size() >= 128) {
//         imu_camera_sync_data_queue_.pop();
//     }
//     imu_camera_sync_data_queue_.push(camera_sync_data);

//     if(odo_camera_sync_data_queue_.size() >= 128) {
//         odo_camera_sync_data_queue_.pop();
//     }
//     odo_camera_sync_data_queue_.push(camera_sync_data);
//     return ret;
// }


// void SensorSync::FilterImuPulseTime(int32_t delta_t) { 
//     static uint8_t filter_count = 0;
//     static int32_t last_delta_t = 0;
//     //平台时间差不应大幅波动，TODO,小幅波动
//     if(delta_t - last_delta_t > 100) {
//         filter_count++;
//     }

//     if(filter_count > 5) {
//         filter_count  = 0;
//         imu_delta_us_ = delta_t;
//         last_delta_t  = delta_t;
//     }
// }


// int32_t SensorSync::GetImuSyncTime() { 
//     return imu_delta_us_; 
// }

// int32_t SensorSync::GetOdoSyncTime() {
//     return odo_delta_us_;
// }


// void SensorSync::UpdateImuSyncTime() {
//     if (imu_camera_sync_data_queue_.size() > 0) {
//         if(is_find_sync_imu_done_) {
//             imu_camera_sync_data_ = imu_camera_sync_data_queue_.front();
//             //TODO:不同线程，是否需要线程安全处理
//             camera_sync_data_queue_.pop();
//             is_find_imu_done = false;
//         }

//         if(imu_sync_data_queue_.size() > 0) {
//             SyncData imu_sync_data = imu_sync_data_queue_.front();
//             imu_sync_data_queue_.pop();
//             //找到对应的count的帧
//             if (imu_sync_data.pulse_count == imu_camera_sync_data_.pulse_count) {
//                 int32_t delta_imu = imu_camera_sync_data_.pulse_time - imu_sync_data.pulse_time;
//                 FilterImuPulseTime(delta_imu);
//                 is_find_sync_imu_done_ = true;
//             } else if(imu_sync_data.pulse_count > imu_camera_sync_data_.pulse_count) { //错过了，取下一帧摄像头数据
//                 is_find_sync_imu_done_ = true;
//             } else {
//                 //继续取下一个imu数据
//                 continue;
//             }
//         }
//     }
// }

// void SensorSync::UpdateOdoSyncTime() {
//     if (odo_camera_sync_data_queue_.size() > 0) {
//         if(is_find_sync_odo_done_) {
//             odo_camera_sync_data_ = odo_camera_sync_data_queue_.front();
//             //TODO:不同线程，是否需要线程安全处理
//             odo_camera_sync_data_queue_.pop();
//             is_find_sync_odo_done_ = false;
//         }

//         if(odo_camera_sync_data_queue_.size() > 0) {
//             SyncData odo_sync_data = odo_sync_data_queue_.front();
//             odo_sync_data_queue_.pop();
//             //找到对应的count的帧
//             if (odo_sync_data.pulse_count == odo_camera_sync_data_.pulse_count) {
//                 int32_t delta_odo = odo_camera_sync_data_.pulse_time - odo_sync_data.pulse_time;
//                 FilterOdoPulseTime(delta_odo);
//                 is_find_sync_odo_done_ = true;
//             } else if(odo_sync_data.pulse_count > odo_camera_sync_data_.pulse_count) { //错过了，取下一帧摄像头数据
//                 is_find_sync_odo_done_ = true;
//             } else {
//                 //继续取下一个odo数据
//                 continue;
//             }
//         }
//     }
// }

// void SensorSync::UpdateOdoSyncTime() {
//     if (odo_sync_data_queue_.size() > 0) {
//         if(is_find_sync_imu_done_) {
//             odo_sync_data_ = odo_sync_data_queue_.front();
//             //TODO:不同线程，是否需要线程安全处理
//             odo_sync_data_queue_.pop();
//             is_find_sync_imu_done_ = false;
//         }

//         if(imu_odo_data_queue_.size() > 0) {
//             SyncData imu_sync_data = imu_odo_data_queue_.front();
//             imu_odo_data_queue_.pop();
//             //找到对应的count的帧
//             if (odo_sync_data_.pulse_count == imu_sync_data.pulse_count) {
//                 int32_t delta_odo = imu_sync_data.pulse_time - odo_sync_data_.pulse_time;
//                 FilterOdoPulseTime(delta_odo);
//                 is_find_sync_odo_done_ = true;
//             } else if(odo_sync_data_.pulse_count > imu_sync_data.pulse_count) { //错过了，取下一帧摄像头数据
//                 is_find_sync_odo_done_ = true;
//             } else {
//                 //继续取下一个odo数据
//                 return;
//             }
//         }
//     }
// }

// bool SensorSync::Start() {
//    if (!sync_work_flag_) {
//         sync_work_flag_ = true;
//         sync_time_cal_thread_        = std::thread(std::bind(&SensorSync::SyncTimeThread, this));
//     }
//     return true;
// }
