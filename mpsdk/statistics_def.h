#pragma once

#include "inttypes.h"

enum StaHistogramID{
    STA_HIST_LEFT_MOTOR_SPEED = 0,
    STA_HIST_LEFT_MOTOR_CURRENT,
    STA_HIST_RIGHT_MOTOR_SPEED,
    STA_HIST_RIGHT_MOTOR_CURRENT,
    STA_HIST_CUTTER_MOTOR_SPEED,
    STA_HIST_CUTTER_MOTOR_CURRENT,
    STA_HIST_LIFT_MOTOR_POS,
    STA_HIST_IMU_ACC_X,
    STA_HIST_IMU_ACC_Y,
    STA_HIST_IMU_ACC_Z,
    STA_HIST_IMU_GYRO_X,
    STA_HIST_IMU_GYRO_Y,
    STA_HIST_IMU_GYRO_Z,
    STA_HIST_IMU_EULER_YAW,
    STA_HIST_IMU_EULER_PITCH,
    STA_HIST_IMU_EULER_ROLL,
    STA_HIST_LEFT_BUMPER,
    STA_HIST_RIGHT_BUMPER,
    STA_HIST_CARRER_COM_RX_SPEED,
    STA_HIST_CARRER_COM_TX_SPEED,
    STA_HIST_NETWORK_RX_SPEED,
    STA_HIST_NETWORK_TX_SPEED,
    STA_HIST_SYS_MEM_USED,
    STA_HIST_SYS_CPU_USAGE,
    STA_HIST_SYS_FLASH_USED,
    STA_HIST_MOW_BEGIN_TIME,
    STA_HIST_MOW_SPAN_TIME,
    STA_HIST_MOW_AREA,
    STA_HIST_MOW_POWER,
    STA_HIST_GO_CHARGE_DISTANCE,
    STA_HIST_GO_CHARGE_TIME,
    STA_HIST_CHARGE_TIME,
    STA_HIST_EVENT_CNT_SPEED,
    STA_HIST_EVENT_NUM_SPEED,
    STA_HIST_LOG_CNT_SPEED,
    STA_HIST_LOG_NUM_SPEED,
    STA_HIST_CNT
};

enum StaAccumulateID{
    STA_ACCU_MOW_CNT = 0,
    STA_ACCU_MOW_SUCCESS_CNT,
    STA_ACCU_MOW_TIME,
    STA_ACCU_MOW_AREA,
    STA_ACCU_CHARGE_CNT,
    STA_ACCU_CHARGE_PERSENT,
    STA_ACCU_CHARGE_TIME,
    STA_ACCU_GO_CHARGE_CNT,
    STA_ACCU_GO_CHARGE_SUCCESS_CNT,
    STA_ACCU_LAWN_AREA,
    STA_ACCU_LEFT_BUMP_CNT,
    STA_ACCU_RIGHT_BUMP_CNT,
    STA_ACCU_FRONT_BUMP_CNT,
    STA_ACCU_BACK_BUMP_CNT,
    STA_ACCU_LEFT_WHEEL_DISTANCE,
    STA_ACCU_RIGHT_WHEEL_DISTANCE,
    STA_ACCU_LOG_SIZE,
    STA_ACCU_ENUM_CNT
};

/*

    各错误事件的累计数量(通过错误和警告事件的参数区分）最多128种错误类型
    各日志发送者的累计次数(多个发送者，每个发送者都需要统计) 最多32种发送者
    各日志发送者的累计数量(多个发送者，每个发送者都需要统计) 最多32种发送者
    各事件的发送者累计次数(多个发送者，每个发送者都需要统计) 最多32种发送者
    各事件的发送者累计数量(多个发送者，每个发送者都需要统计) 最多32种发送者
    各事件的累计数量(有多个事件，每个事件都需要统计) 最多256种事件类型
    各事件的累计长度(有多个事件，每个事件都需要统计) 最多256种事件类型
*/

#define MAX_PROGRESS_SENDER_CNT 32
#define MAX_ERROR_CODE_CNT 128
#define MAX_EVENT_CODE_CNT 256
#define MAX_SENDER_NAME_SIZE 16
#define HISTOGRAM_COUNTER_SIZE 64

// Common Accumulators + 
// Error Code Accumulators + 
// Log Sender Count Accumulators + 
// Log Sender Size Accumulators +
// Event Sender Count Accumulators
// Event Sender Count Accumulators
// Event Code Count Accumulators + 
// Event Code Size Accumulators
#define STA_ACCU_CNT ((int32_t)STA_ACCU_ENUM_CNT + \
                      MAX_ERROR_CODE_CNT + \
                      MAX_PROGRESS_SENDER_CNT + \
                      MAX_PROGRESS_SENDER_CNT + \
                      MAX_PROGRESS_SENDER_CNT + \
                      MAX_PROGRESS_SENDER_CNT + \
                      MAX_EVENT_CODE_CNT + \
                      MAX_EVENT_CODE_CNT)


#pragma pack(push, 1)
struct StaHistogram{
    int32_t his_id;
    int32_t his_min;
    int32_t his_max;
    int32_t his_seg;
    int32_t value_count;
    int32_t value_min;
    int32_t value_max;
    int32_t value_avg;
    int64_t value_total;
    int32_t value_counter[HISTOGRAM_COUNTER_SIZE];
};

#pragma pack(pop)
