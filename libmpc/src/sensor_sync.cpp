#include "sensor_sync.h"
#include "date_time.h"
#include "ld_log.h"
#include "model_info.h"
#include <functional>

SensorSync::SensorSync() {
}

SensorSync::~SensorSync() {

}

int32_t SensorSync::PushImuData(const ModSyncImuFb *data) {
    std::lock_guard<std::mutex> lock(imu_queue_mutex_);
    static uint32_t last_sync_count = 0;
    // 相同的数据不处理
    if (data->sync_count == last_sync_count) {
        return 0;
    }
    last_sync_count = data->sync_count;
    SyncData sync_data;
    sync_data.pulse_count = data->sync_count;
    sync_data.pulse_time  = data->sync_start_time;

    if (imu_camera_data_queue_.size() >= 10) {
        imu_camera_data_queue_.pop();
    }
    imu_camera_data_queue_.push(sync_data);

    return 0;
}

int32_t SensorSync::PushEncodeData(const void *data) {
    SyncData sync_data;
    if (model_info::GetModelInfo().series == model_info::Series::kMgs) {
        const auto *mgs_data = static_cast<const ModSyncChassisPosFbMGS *>(data);
        sync_data.pulse_count = mgs_data->sync_count;
        sync_data.pulse_time  = mgs_data->sync_start_time;
    } else {
        const auto *com_data = static_cast<const ModSyncChassisPosFb *>(data);
        sync_data.pulse_count = com_data->sync_count;
        sync_data.pulse_time  = com_data->sync_start_time;
    }
    std::lock_guard<std::mutex> lock(encoder_queue_mutex_);
    static uint32_t last_sync_count = 0;
    //相同count的数据，不需要
    if (sync_data.pulse_count == last_sync_count) {
        return 0;
    }
    last_sync_count = sync_data.pulse_count;

    if(encoder_data_queue_.size() >= 10) {
        encoder_data_queue_.pop();
    }
    encoder_data_queue_.push(sync_data);
    return 0;
}

int32_t SensorSync::PushUiSyncData(const ModUiSyncSysTimeFb* data){
    std::lock_guard<std::mutex> lock(ui_sync_queue_mutex_);
    static uint32_t last_sync_count = 0;
    if (data->sync_count == last_sync_count) {
        return 0;
    }
    last_sync_count = data->sync_count;
    SyncData sync_data;
    sync_data.pulse_count = data->sync_count;
    sync_data.pulse_time  = data->sync_start_time;
    if (ui_sync_data_queue_.size() >= 10) {
        ui_sync_data_queue_.pop();
    }

    ui_sync_data_queue_.push(sync_data);
    return 0;
}




void SensorSync::FilterEncoderPulseTime(int64_t delta_t) { 
    static uint8_t filter_count = 0;
    static int64_t last_delta_t = 0;
    if(!is_get_encoder_sync_time_) {
        is_get_encoder_sync_time_ = true;
        encoder_delta_us_         = delta_t;
        last_delta_t              = delta_t;
    }
    //平台时间差不应大幅波动
    if(abs(delta_t - last_delta_t) > 100) {
        filter_count++;
    }

    // 这是脉冲周期，如果出掉漏脉冲，可能在收到复位信号前的时间戳都不准
    if(filter_count > 20) {
        filter_count  = 0;
        encoder_delta_us_ = delta_t;
        last_delta_t  = delta_t;
    }
}

void SensorSync::FilterUiPulseTime(int64_t delta_t) {
    static uint8_t filter_count = 0;
    static int64_t last_delta_t = 0;
    if (!is_get_ui_sync_time_) {
        is_get_ui_sync_time_ = true;
        ui_delta_us_         = delta_t;
        last_delta_t         = delta_t;
    }

    if(abs(delta_t - last_delta_t) > 100) {
        filter_count++;
    }

    if(filter_count > 20) {
        filter_count = 0;
        ui_delta_us_ = delta_t;
        last_delta_t = delta_t;
    }
}

SensorSync *SensorSync::GetInstance() {
   static SensorSync instance;
   return &instance;
}

int32_t SensorSync::GetEncoderTimeOffset(int64_t &time_offset) { 
    std::lock_guard<std::mutex> lock(encoder_queue_mutex_);
    int32_t ret = -1;
    if(!is_get_encoder_sync_time_) {
        return ret;
    }
    time_offset = encoder_delta_us_;
    ret         = 0;
    return ret;
}

int32_t SensorSync::GetUiTimeOffset(int64_t &time_offset) {
    std::lock_guard<std::mutex> lock(ui_sync_queue_mutex_);
    int32_t ret = -1;
    if (!is_get_ui_sync_time_) {
        return ret;
    }

    time_offset = ui_delta_us_;
    ret         = 0;
    return ret;
}

int32_t SensorSync::GetCameraTimeStamp(uint32_t count, uint64_t& time_stamp) {
    std::lock_guard<std::mutex> lock(imu_queue_mutex_);
    //队列查找
    int32_t ret = -1;
    while(imu_camera_data_queue_.size() > 0) {
            SyncData imu_sync_data = imu_camera_data_queue_.front();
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
                // 继续取下一个,小的可以丢掉
                imu_camera_data_queue_.pop();
                continue;
            }
    }
    return ret;
}

int32_t SensorSync::UpdateEncoderSyncTime(uint32_t count, uint64_t imu_sync_time_stamp) {
    int32_t ret = -1;
    {
        std::lock_guard<std::mutex> lock(encoder_queue_mutex_);
        //队列查找
        while(encoder_data_queue_.size() > 0) {
                
            SyncData encoder_sync_data = encoder_data_queue_.front();
            //找到对应的count的帧
            uint32_t encoder_sync_count = encoder_sync_data.pulse_count;
            if (encoder_sync_count == count) {
                int64_t  delta_time = imu_sync_time_stamp - encoder_sync_data.pulse_time;
                //LOGD("delat time:%lld, imu time stamp:%lu, encode time stamp:%lu", delta_time, imu_sync_time_stamp, encoder_sync_data.pulse_time);
                FilterEncoderPulseTime(delta_time);
                encoder_data_queue_.pop();
                ret        = 0;
                break;
            } else if(encoder_sync_count > count) { //错过了，取下一帧摄像头数据，encoder的数据继续保留
                break;
            } else {
                // 继续取下一个，太小的丢掉
                encoder_data_queue_.pop();
                continue;
            }
        }
    }
    {
        std::lock_guard<std::mutex> lock(ui_sync_queue_mutex_);
        while(ui_sync_data_queue_.size() > 0) {
            SyncData ui_sync_data = ui_sync_data_queue_.front();
            uint32_t ui_sync_count = ui_sync_data.pulse_count;
            if (ui_sync_count == count) {
                int64_t  delta_time = imu_sync_time_stamp - ui_sync_data.pulse_time;
                FilterUiPulseTime(delta_time);
                ui_sync_data_queue_.pop();
                ret = 0;
                break;
            } else if(ui_sync_count > count) {
                break;
            } else {
                ui_sync_data_queue_.pop();
                continue;
            }
        }
    }
    return ret;
}