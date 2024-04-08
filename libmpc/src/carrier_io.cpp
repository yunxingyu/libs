#include <iostream>
#include <cstring>
#include "carrier_io.h"
#include "data_protocol.h"

static ShmMod mods ;

CarrierIo::CarrierIo() {
}

CarrierIo::~CarrierIo() {
}

bool CarrierIo::SetSpeed(int16_t lineSpeed, int16_t angularSpeed, int16_t lineAcc, int16_t angularAcc) {
    ModChassisCtl speed_ctrl;
    speed_ctrl.mode                = 2;
    speed_ctrl.line_velocity       = lineSpeed;
    speed_ctrl.angular_velocity    = angularSpeed;
    speed_ctrl.Vacc                = lineAcc;
    speed_ctrl.Wacc                = angularAcc;
    mods.SetModByID(MOD_ID_CHASSIS_CTL, &speed_ctrl);
    return 0;
}

bool CarrierIo::SetChassis(uint8_t mode, int16_t lineSpeed, int16_t angularSpeed, int16_t lineAcc, int16_t angularAcc) {
    ModChassisCtl speed_ctrl;
    speed_ctrl.mode                = mode;
    speed_ctrl.line_velocity       = lineSpeed;
    speed_ctrl.angular_velocity    = angularSpeed;
    speed_ctrl.Vacc                = lineAcc;
    speed_ctrl.Wacc                = angularAcc;
    mods.SetModByID(MOD_ID_CHASSIS_CTL, &speed_ctrl);
    return 0;
}

bool CarrierIo::SetCutter(int16_t speed) {
    ModMotorCutterCtl cutter_ctrl;
    cutter_ctrl.work_mode = 2;
    cutter_ctrl.speed     = speed;
    mods.SetModByID(MOD_ID_MOTOR_CUTTER_CTL, &cutter_ctrl);
    return 0;
}

bool CarrierIo::SetCutter(int16_t speed, uint8_t work_mode) {
    ModMotorCutterCtl cutter_ctrl;
    cutter_ctrl.work_mode = work_mode;
    cutter_ctrl.speed     = speed;
    mods.SetModByID(MOD_ID_MOTOR_CUTTER_CTL, &cutter_ctrl);
    return 0;
}

bool CarrierIo::SetCutterLift(int16_t pwm, uint8_t height) {
    ModCutterLiftCtl cutter_lift_ctrl;
    cutter_lift_ctrl.pwm    = pwm;
    cutter_lift_ctrl.height = height;
    mods.SetModByID(MOD_ID_CUTTER_LIFT_CTL, &cutter_lift_ctrl);
    return 0;
}

bool CarrierIo::SetIdleMode() {
    SetChassis(0, 0, 0);
    SetCutter(0, 0);
    SetCutterLift(0, 70);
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
    return bat.real_battery_level; 
}

uint8_t CarrierIo::GetCameraStatus() {
    ModCameraStatusFb camera_status;
    mods.GetModByID(MOD_ID_CAMERA_STATUS_FB, &camera_status);
    return camera_status.camera_status;
}
