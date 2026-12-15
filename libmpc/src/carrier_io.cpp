#include "carrier_io.h"
#include "data_algorithm.h"
#include "data_common.h"
#include "data_protocol.h"
#include "default_config.h"
#include "event_bus.h"
#include "uart_comm_protocol/robot_comm_can_protocol.h"
#include <atomic>
#include <cstring>
#include <iostream>
#include "date_time.h"
#include "model_info.h"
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
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModChassisCtl)] = {0};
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
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModChassisCtl)] = {0};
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
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModMotorCutterCtl)] = {0};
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
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModMotorCutterCtl)] = {0};
    event_buf[0] = MOD_ID_MOTOR_CUTTER_CTL;
    ModMotorCutterCtl *cutter_ctrl = (ModMotorCutterCtl *)(event_buf + sizeof(uint8_t));
    cutter_ctrl->work_mode = work_mode;
    cutter_ctrl->speed     = speed;
    mods.SetModByID(MOD_ID_MOTOR_CUTTER_CTL, cutter_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModMotorCutterCtl));
    static int last_speed = -1;
    if (speed != last_speed) {
        LOGD("cutter work_mode:%d, speed:%d ", work_mode, speed);
        last_speed = speed;
    }
    return 0;
}

bool CarrierIo::SetCutterLift(int16_t pwm, uint8_t height) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModCutterLiftCtl)] = {0};
    event_buf[0] = MOD_ID_CUTTER_LIFT_CTL;
    ModCutterLiftCtl *cutter_lift_ctrl = (ModCutterLiftCtl *)(event_buf + sizeof(uint8_t));
    cutter_lift_ctrl->pwm    = pwm;
    cutter_lift_ctrl->height = height;
    mods.SetModByID(MOD_ID_CUTTER_LIFT_CTL, cutter_lift_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModCutterLiftCtl));
    
    static uint8_t last_height = 0xFF;
    if (height != last_height) {
        LOGD("SetCutterLift height:%d, pwm:%d ",height,pwm);
        last_height = height;
    }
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
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModBoardCollectorSendtagetCtl)] = {0};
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
    uint8_t event_buf[sizeof(uint8_t) + sizeof(ModBoardCollectorSendtagetCtl)] = {0};
    event_buf[0] = MOD_ID_BOARD_COLLECTOR_CTL;
    ModBoardCollectorSendtagetCtl *collector_ctrl = (ModBoardCollectorSendtagetCtl *)(event_buf + sizeof(uint8_t));
    collector_ctrl->sendcmd = -1;
    collector_ctrl->pwm_set = 1;
    collector_ctrl->protect_curr_thres_set = 0;
    mods.SetModByID(MOD_ID_BOARD_COLLECTOR_CTL, collector_ctrl);
    evb.SendEvent(EV_CARRIER_CTRL_MOD, event_buf, sizeof(uint8_t) + sizeof(ModBoardCollectorSendtagetCtl));
    return 0;
}

int32_t CarrierIo::GetErrorState(ModErrorStateFb &out) {
    // 槽位尺寸随机型变化：MGS 机型是 ModErrorStateFbMGS，字段偏移与通用布局不同，
    // 直接用 ModErrorStateFb 读会错位（反向读进 MGS 结构则会溢出，GetModByID 不校验容量）。
    // 这里按机型选结构体，再逐字段归一化到通用布局；MGS 没有的字段保持 0。
    ModErrorStateFb tmp{};
    int32_t ret;
    if (model_info::GetModelInfo().series == model_info::Series::kMgs) {
        ModErrorStateFbMGS mgs{};
        ret = mods.GetModByID(MOD_ID_ERROR_STATE_FB, &mgs);
        if (ret > 0) {
            tmp.error_flag          = mgs.error_flag;
            tmp.safety_trigger_flag = mgs.safety_trigger_flag;
            tmp.bat_error_data      = mgs.bat_error_data;
            tmp.left_error_data     = mgs.left_error_data;
            tmp.right_error_data    = mgs.right_error_data;
            tmp.cutter_error_data   = mgs.cutter_error_data;
            tmp.lift_error_data     = mgs.lift_error_data;
            tmp.mgs_lift_error_data = mgs.mgs_lift_error_data;
            tmp.peripheral_err_data = mgs.peripheral_err_data;
            tmp.event               = mgs.event;
        }
    } else {
        ret = mods.GetModByID(MOD_ID_ERROR_STATE_FB, &tmp);
    }
    out = tmp;
    return ret;
}

bool CarrierIo::IsOnCharger() {
    ModBatteryFb bat;
    mods.GetModByID(MOD_ID_BATTERY_FB, &bat);
    return bat.charge_IsOnPile;
}

bool CarrierIo::GetChargerVersion(uint32_t *version, uint32_t timeout_ms) {
    // 充电桩为应答式上报：只在收到握手查询时才回版本帧。
    // 交互流程与 charge_task 的 CTSChgCom 一致（握手 → 等主板 CHARGE_STOP_TO_COMMN → 读版本帧）。
    // {0} 清零：GetModByID 失败（shm 未就绪/mod 未注册）时不写输出缓冲，未清零会读到栈垃圾
    // （垃圾版本号可能被当真返回）；发送结构体未显式赋值的 ir_mode/tagetdata[1..2] 也依赖此清零
    ModChargeBaseSendtagetCtl chg_base_send_taget_ctl{0};
    ModBoardChargeBaseVerInfoFb chg_base_ver_info{0};
    ModBatteryFb battery_status{0};
    uint16_t send_cnt = 0;
    uint16_t last_pack_num = 0;
    uint64_t start_ms = GetSystemTickMs();
    uint64_t last_send_ms = 0;
    bool mainboard_ok = false;

    if (version == nullptr) {
        return false;
    }
    *version = 0;

    while (GetSystemTickMs() - start_ms < timeout_ms) {
        if (!mainboard_ok) {
            // 阶段1：周期发握手，等主板进入通信状态
            if (GetSystemTickMs() - last_send_ms >= 500) {
                last_send_ms = GetSystemTickMs();
                chg_base_send_taget_ctl.chargebase   = 0x12345678;
                chg_base_send_taget_ctl.basetaget_ID = 0; // CHGCTL_ID_HANDSHAKE（charge_task.h 的握手命令）
                chg_base_send_taget_ctl.pack_num    = send_cnt++;
                chg_base_send_taget_ctl.tagetdata[0] = 0;
                uint8_t event_buf[sizeof(uint8_t) + sizeof(ModChargeBaseSendtagetCtl)];
                event_buf[0] = MOD_ID_CHARGEBASE_SEND_TARGET_CTL;
                memcpy(event_buf + sizeof(uint8_t), &chg_base_send_taget_ctl, sizeof(ModChargeBaseSendtagetCtl));
                evb.SendEvent(EV_CARRIER_CHARGE_CTRL_MOD, event_buf, sizeof(event_buf));
            }
            mods.GetModByID(MOD_ID_BATTERY_FB, &battery_status);
            if (battery_status.charge_status == CHARGE_STOP_TO_COMMN) {
                mainboard_ok = true;
            }
        } else {
            // 阶段2：通信建立后周期读版本帧，版本非 0 且包序号在变化才算有效
            mods.GetModByID(MOD_ID_BOARD_CHARGEBASE_VERINFO_FB, &chg_base_ver_info);
            if ((chg_base_ver_info.app_version != 0) && (chg_base_ver_info.pack_num != last_pack_num)) {
                *version = chg_base_ver_info.app_version;
                return true;
            }
            last_pack_num = chg_base_ver_info.pack_num;
        }
        SleepMs(50);
    }
    return false;
}

// 0 表示无电池/数据未就绪，>100 表示异常；UI/App/低电判定统一用它，
// 避免把无效 0 当成 0% 电量（UI 误报低电、或电量平均值被拉低误触发回充）。
bool CarrierIo::IsBatteryLevelValid(uint8_t level) {
    return (level > 0u) && (level <= 100u);
}

// 用户可见电量与低电判定的统一口径：显示电量 battery_status。
// 不要改用 real_battery_level：它是电量计瞬时值，充电时会被 OCV 回正拉低（MGA02 实测），仅作诊断。
// 数据无效时返回上一次有效值，避免单帧 0/异常值打断低电消抖或误报低电；
// 进程启动后尚未收到有效数据时返回 0，调用方用 IsBatteryLevelValid 判断。
uint8_t CarrierIo::GetBatteryLevel() {
    static std::atomic<uint8_t> last_valid{0};
    ModBatteryFb bat;
    mods.GetModByID(MOD_ID_BATTERY_FB, &bat);
    if (IsBatteryLevelValid(bat.battery_status)) {
        last_valid.store(bat.battery_status);
    }
    return last_valid.load();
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
    uint8_t event_buf[sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard)] = {0};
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

bool CarrierIo::SetEdgeBoardLight(uint8_t color) {
    CanCtrlEdgeBoardLed led_ctl{};
    led_ctl.effect = 1;                       // 常亮
    led_ctl.color = color;                    // RgbColorType
    led_ctl.bright = 100;
    led_ctl.scene = CAN_EDGE_LED_SCENE_RGB;   // RGB 直驱
    return evb.SendEvent(EV_CTRL_EDGE_LED, &led_ctl, sizeof(led_ctl));
}

bool CarrierIo::SetEdgeCutterArm(int16_t cmd) {
    uint8_t event_buf[sizeof(uint8_t) + sizeof(CanCtrlEdgeBoard)] = {0};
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

bool CarrierIo::EnsureEdgeModuleReset(uint32_t spindown_timeout_ms, uint32_t retract_timeout_ms) {
    // 1) 先停打边刀盘：发停刀盘命令后等实际转速降下来，再收摆臂
    uint64_t start_ms = NowMs();
    bool stopped = false;
    while (NowMs() - start_ms < spindown_timeout_ms) {
        CarrierIo::SetEdgeCutter(0); // 返回值固定为 0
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
            CarrierIo::SetEdgeCutterArm(2); // 固件命令: 1=展开, 2=收回；返回值固定为 0，不以返回值判成败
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
