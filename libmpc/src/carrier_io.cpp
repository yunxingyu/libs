#include "carrier_io.h"
#include "data_algorithm.h"
#include "data_common.h"
#include "data_protocol.h"
#include "default_config.h"
#include "event_bus.h"
#include "uart_comm_protocol/robot_comm_can_protocol.h"
#include <cstring>
#include <iostream>
#define FLEX_LEN_MAX 4000
#define FLEX_LEN_MIN -2000

static ShmMod mods;
static EventBus evb;

CarrierIo::CarrierIo() {
}

CarrierIo::~CarrierIo() {
}

bool CarrierIo::SetSpeed(int16_t lineSpeed, int16_t angularSpeed, int16_t lineAcc, int16_t angularAcc, uint8_t work_enable) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModChassisCtl)];
    event_buf[0] = MOD_ID_CHASSIS_CTL;
    ModChassisCtl *speed_ctrl = (ModChassisCtl *)(event_buf + sizeof(uint8_t));
    speed_ctrl->mode                = 2;
    speed_ctrl->line_velocity       = lineSpeed;
    speed_ctrl->angular_velocity    = angularSpeed;
    speed_ctrl->Vacc                = lineAcc;
    speed_ctrl->Wacc                = angularAcc;
    speed_ctrl->work_or_not         = work_enable;
    mods.SetModByID(MOD_ID_CHASSIS_CTL, speed_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModChassisCtl));
    return 0;
}

bool CarrierIo::SetChassis(uint8_t mode, int16_t lineSpeed, int16_t angularSpeed, int16_t lineAcc, int16_t angularAcc, uint8_t work_enable) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModChassisCtl)];
    event_buf[0] = MOD_ID_CHASSIS_CTL;
    ModChassisCtl *speed_ctrl = (ModChassisCtl *)(event_buf + sizeof(uint8_t));
    speed_ctrl->mode                = mode;
    speed_ctrl->line_velocity       = lineSpeed;
    speed_ctrl->angular_velocity    = angularSpeed;
    speed_ctrl->Vacc                = lineAcc;
    speed_ctrl->Wacc                = angularAcc;
    speed_ctrl->work_or_not         = work_enable;
    mods.SetModByID(MOD_ID_CHASSIS_CTL, speed_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModChassisCtl));
    return 0;
}

bool CarrierIo::SetCutter(int16_t speed) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModMotorCutterCtl)];
    event_buf[0] = MOD_ID_MOTOR_CUTTER_CTL;
    ModMotorCutterCtl *cutter_ctrl = (ModMotorCutterCtl *)(event_buf + sizeof(uint8_t));
    cutter_ctrl->work_mode = 2;
    cutter_ctrl->speed     = speed;
    mods.SetModByID(MOD_ID_MOTOR_CUTTER_CTL, cutter_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModMotorCutterCtl));

    static int16_t last_speed = 0;
    if (speed != last_speed) {
        last_speed = speed;
        LOGD("cutter speed:%d", speed);
    }
    return 0;
}

bool CarrierIo::SetCutter(int16_t speed, uint8_t work_mode) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModMotorCutterCtl)];
    event_buf[0] = MOD_ID_MOTOR_CUTTER_CTL;
    ModMotorCutterCtl *cutter_ctrl = (ModMotorCutterCtl *)(event_buf + sizeof(uint8_t));
    cutter_ctrl->work_mode = work_mode;
    cutter_ctrl->speed     = speed;
    mods.SetModByID(MOD_ID_MOTOR_CUTTER_CTL, cutter_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModMotorCutterCtl));
    LOGD("cutter work_mode:%d, speed:%d ",cutter_ctrl->work_mode,cutter_ctrl->speed);
    return 0;
}

bool CarrierIo::SetCutterLift(int16_t pwm, uint8_t height) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModCutterLiftCtl)];
    event_buf[0] = MOD_ID_CUTTER_LIFT_CTL;
    ModCutterLiftCtl *cutter_lift_ctrl = (ModCutterLiftCtl *)(event_buf + sizeof(uint8_t));
    cutter_lift_ctrl->pwm    = pwm;
    cutter_lift_ctrl->height = height;
    mods.SetModByID(MOD_ID_CUTTER_LIFT_CTL, cutter_lift_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModCutterLiftCtl));
    LOGD("SetCutterLift height:%d, pwm:%d ",height,pwm);
    return 0;
}

bool CarrierIo::SetCutterLiftMax() {
    SetCutterLift(0, CUTTER_MAX_HEIGHT);
    return true;
}

bool CarrierIo::SetIdleMode() {
    SetChassisIdle();
    SetCutter(0, 0);
    SetCutterLift(0, CUTTER_MAX_HEIGHT);
    return 0;
}

bool CarrierIo::SetChassisIdle() {
    SetChassis(0, 0, 0, 0, 0, 0);
    return 0;
}

bool CarrierIo::DumpUpCtrl() {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModBoardCollectorSendtagetCtl)];
    event_buf[0] = MOD_ID_BOARD_COLLECTOR_CTL;
    ModBoardCollectorSendtagetCtl *collector_ctrl = (ModBoardCollectorSendtagetCtl *)(event_buf + sizeof(uint8_t));
    collector_ctrl->sendcmd = 1;
    collector_ctrl->pwm_set = 1;
    collector_ctrl->protect_curr_thres_set = 0;
    mods.SetModByID(MOD_ID_BOARD_COLLECTOR_CTL, collector_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModBoardCollectorSendtagetCtl));
    return 0;
}

bool CarrierIo::DumpDownCtrl() {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModBoardCollectorSendtagetCtl)];
    event_buf[0] = MOD_ID_BOARD_COLLECTOR_CTL;
    ModBoardCollectorSendtagetCtl *collector_ctrl = (ModBoardCollectorSendtagetCtl *)(event_buf + sizeof(uint8_t));
    collector_ctrl->sendcmd = -1;
    collector_ctrl->pwm_set = 1;
    collector_ctrl->protect_curr_thres_set = 0;
    mods.SetModByID(MOD_ID_BOARD_COLLECTOR_CTL, collector_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModBoardCollectorSendtagetCtl));
    return 0;
}

bool CarrierIo::IsOnCharger() {
    ModBatteryFb bat;
    mods.GetModByID(MOD_ID_BATTERY_FB, &bat);
    return bat.charge_IsOnPile;
}

uint8_t CarrierIo::GetBatteryLevel() {
    ModBatteryFb bat;
    mods.GetModByID(MOD_ID_BATTERY_FB, &bat);
    return bat.battery_status;
}

uint8_t CarrierIo::GetCameraStatus() {
    ModCameraStatusFb camera_status;
    mods.GetModByID(MOD_ID_CAMERA_STATUS_FB, &camera_status);
    return camera_status.camera_status;
}

// bool CarrierIo::IsGrassBoxInPosition() {
//     ModGrassCollectionHallFb grass_collection_hall;
//     mods.GetModByID(MOD_ID_GRASSCOLLECTION_HALL_FB, &grass_collection_hall);
//     return grass_collection_hall.state;
// }

bool CarrierIo::IsGrassBagInPosition() {
    ModgrassstateFb grass_state_fb;
    mods.GetModByID(MOD_ID_BOARD_COLLECT_STATE_FB, &grass_state_fb);
    return grass_state_fb.grass_box_check;
}

bool CarrierIo::IsGrassShieldInPosition() {
    ModgrassstateFb grass_state_fb;
    mods.GetModByID(MOD_ID_BOARD_COLLECT_STATE_FB, &grass_state_fb);
    return grass_state_fb.grass_deflector;
}

bool CarrierIo::LidarCtrl(bool enable) {
    LOGD("Lidar ctrl enable:%d", enable);
    uint8_t ctrl_value = 0;
    if (enable) {
        ctrl_value = 1;
    } else {
        ctrl_value = 2;
    }

    uint8_t event_buffer[sizeof(ModLidarCtl) + sizeof(uint8_t)] = {0};
    event_buffer[0]                                             = MOD_ID_LIDAR_CTL;
    ModLidarCtl* lidar_pow_ctrl                                 = (ModLidarCtl*)(event_buffer + sizeof(uint8_t));
    lidar_pow_ctrl-> cmd_id                                     = ctrl_value;
    evb.SendEvent(EV_UI_BOARD_CTRL_MOD, event_buffer, sizeof(event_buffer));
    return true;
}

bool CarrierIo::SetEdgeCutter(int16_t speed) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard)];
    event_buf[0] = MOD_ID_EDGE_CTL;
    CanCtrlEdgeBoard *edge_ctrl = (CanCtrlEdgeBoard *)(event_buf + sizeof(uint8_t));
    edge_ctrl->edge_motor_speed = speed;
    edge_ctrl->flexible_motor_speed = 0;
    edge_ctrl->tar_flexible_length = 0;
    mods.SetModByID(MOD_ID_EDGE_CTL, edge_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard));

    static int16_t last_speed = 0;
    if (speed != last_speed) {
        last_speed = speed;
        LOGD("edge cutter speed:%d", speed);
    }
    return 0;
}

bool CarrierIo::SetEdgeCutterLength(int16_t length) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard)];
    event_buf[0] = MOD_ID_EDGE_CTL;
    CanCtrlEdgeBoard *edge_ctrl = (CanCtrlEdgeBoard *)(event_buf + sizeof(uint8_t));
    edge_ctrl->edge_motor_speed = 0;
    edge_ctrl->flexible_motor_speed = 0;
    edge_ctrl->tar_flexible_length = length;
    mods.SetModByID(MOD_ID_EDGE_CTL, edge_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard));

    static int16_t last_length = 0;
    if (length != last_length) {
        last_length = length;
        LOGD("edge cutter length:%d", length);
    }
    return 0;
}

uint8_t CarrierIo::GetEdgeCutterArmStatus() {
    CanStatusDataEdgeBoard edge_arm_status;
    mods.GetModByID(MOD_ID_EDGE_FB, &edge_arm_status);
    LOGD("edge cutter arm pos_fed:%d", edge_arm_status.pos_fed);
    if(edge_arm_status.pos_fed > FLEX_LEN_MAX){
        return 1; //展开
    }else if(edge_arm_status.pos_fed < FLEX_LEN_MIN){
        return 2; //收回
    }
    return 0; //异常 
}
