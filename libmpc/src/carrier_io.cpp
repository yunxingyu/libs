#include "carrier_io.h"
#include "data_algorithm.h"
#include "data_common.h"
#include "data_protocol.h"
#include "default_config.h"
#include "event_bus.h"
#include "uart_comm_protocol/robot_comm_can_protocol.h"
#include <cstring>
#include <iostream>
#include "date_time.h"
#define FLEX_LEN_MAX 3100
#define FLEX_LEN_MIN -2000

// 打边复位序列（EnsureEdgeModuleReset）参数
#define EDGE_RESET_POLL_INTERVAL_MS 100          // 复位期间状态轮询间隔
#define EDGE_RESET_RETRACT_SEND_INTERVAL_MS 100  // 收回命令连续下发间隔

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

bool CarrierIo::SetEdgeCutterArm(int16_t cmd) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard)];
    event_buf[0] = MOD_ID_EDGE_CTL;
    CanCtrlEdgeBoard *edge_ctrl = (CanCtrlEdgeBoard *)(event_buf + sizeof(uint8_t));
    edge_ctrl->edge_motor_speed = 0;
    edge_ctrl->flexible_motor_speed = 0;
    edge_ctrl->tar_flexible_length = cmd;  // 固件命令:1=展开,2=收回
    mods.SetModByID(MOD_ID_EDGE_CTL, edge_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard));

    static int16_t last_cmd = 0;
    if (cmd != last_cmd) {
        last_cmd = cmd;
    }
    return 0;
}

int16_t CarrierIo::GetEdgeCutterSpeedFb() {
    CanStatusDataEdgeBoard edge_status = {};
    mods.GetModByID(MOD_ID_EDGE_FB, &edge_status);
    return edge_status.edge_cutter_motor.cur_speed;
}

// EnsureEdgeModuleReset 的默认发送：走事件通道，语义与 SetEdgeCutter/SetEdgeCutterArm 一致
static bool DefaultEdgeCtrlSend(int16_t edge_speed, int16_t flexible_speed, int16_t tar_flexible_length) {
    (void)flexible_speed; // 现有两个接口都不下发伸缩速度，固定为 0
    if (tar_flexible_length != 0) {
        CarrierIo::SetEdgeCutterArm(tar_flexible_length);
    } else {
        CarrierIo::SetEdgeCutter(edge_speed);
    }
    return true;
}

bool CarrierIo::EnsureEdgeModuleReset(uint32_t spindown_timeout_ms, uint32_t retract_timeout_ms,
                                      const EdgeCtrlSender &send) {
    EdgeCtrlSender sender = send;
    if (!sender) {
        sender = DefaultEdgeCtrlSend;
    }

    // 1) 先停打边刀盘：发停刀盘命令后等实际转速降下来，再收摆臂
    if (!sender(0, 0, 0)) {
        LOGW("edge reset: send stop cmd fail, abort");
        return false;
    }
    LOGI("edge reset: stop edge cutter, wait spindown");
    uint64_t start_ms = NowMs();
    bool stopped = false;
    while (NowMs() - start_ms < spindown_timeout_ms) {
        int16_t speed = GetEdgeCutterSpeedFb();
        // 刀盘停转判断：反馈转速为 0
        if (speed == 0) {
            stopped = true;
            break;
        }
        SleepMs(EDGE_RESET_POLL_INTERVAL_MS);
    }
    // 刀盘未确认停转时不收摆臂：带转收摆臂可能损坏机构，直接按复位失败返回
    if (!stopped) {
        LOGE("edge reset: cutter spindown timeout(%ums), reset failed, skip retract", spindown_timeout_ms);
        return false;
    }
    LOGI("edge reset: cutter stopped, cost %llums", NowMs() - start_ms);

    // 2) 收回摆臂并等收回到位。
    uint64_t retract_start_ms = NowMs();
    uint64_t last_send_ms = 0;
    uint32_t send_cnt = 0;
    uint64_t last_log_ms = 0;
    bool first_send = true;
    CanStatusDataEdgeBoard status = {};
    while (NowMs() - retract_start_ms < retract_timeout_ms) {
        mods.GetModByID(MOD_ID_EDGE_FB, &status);

        if (NowMs() - last_log_ms >= 500) {
            last_log_ms = NowMs();
            LOGD("edge reset: pos_fed=%d, len=%d, status=%d",
                 status.pos_fed, status.cur_flexible_length, GetEdgeCutterArmStatus());
        }

        if (last_send_ms == 0 || NowMs() - last_send_ms >= EDGE_RESET_RETRACT_SEND_INTERVAL_MS) {
            if (!sender(0, 0, 2)) { // 固件命令: 1=展开, 2=收回
                LOGW("edge reset: send retract cmd fail, abort");
                return false;
            }
            last_send_ms = NowMs();
            send_cnt++;
            if (first_send) {
                first_send = false;
                LOGI("edge reset: send retract cmd, then every %dms", EDGE_RESET_RETRACT_SEND_INTERVAL_MS);
            } else {
                LOGD("edge reset: resend retract cmd");
            }
        }
        if (GetEdgeCutterArmStatus() == 2) {
            LOGI("edge reset done, cost %llums, pos_fed=%d", NowMs() - start_ms, status.pos_fed);
            return true;
        }
        SleepMs(EDGE_RESET_POLL_INTERVAL_MS);
    }
    // 超时汇总：最终位置、发送次数（用于定位未收回原因）
    LOGW("edge reset timeout: pos_fed=%d, len=%d, sends:%u, timeout:%ums",
         status.pos_fed, status.cur_flexible_length, send_cnt, retract_timeout_ms);
    return false;
}

uint8_t CarrierIo::GetEdgeCutterArmStatus() {
    CanStatusDataEdgeBoard edge_arm_status;
    mods.GetModByID(MOD_ID_EDGE_FB, &edge_arm_status);
    if(edge_arm_status.pos_fed > FLEX_LEN_MAX){
        return 1; //展开
    }else if(edge_arm_status.pos_fed < FLEX_LEN_MIN){
        return 2; //收回
    }
    return 0; //异常 
}
