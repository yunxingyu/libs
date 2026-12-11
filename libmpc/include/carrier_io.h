/**
 * @file carrier_io.h
 * @author {lcg} (lcg@ldrobot.com)
 * @brief 地盘相关接口
 * @version 0.1
 * @date 2023-11-13
 * @copyright Copyright (c) {2022} 深圳乐动机器人版权所有
 */
#pragma once

#include <stdint.h>
#include "event_bus.h"
#include "shm_mod.h"

class CarrierIo {
public:
    CarrierIo();
    ~CarrierIo();
    /**
     * @brief 设置底盘速度
     * @param lineSpeed
     * @param angularSpeed
     * @param lineAcc
     * @param angularAcc
     * @return true
     * @return false
     */
    static bool SetSpeed(int16_t lineSpeed, int16_t angularSpeed, int16_t lineAcc = 0, int16_t angularAcc = 0, uint8_t work_enbale = 1);

    /**
     * @brief 底盘控制接口
     * @param mode
     * @param lineSpeed
     * @param angularSpeed
     * @param lineAcc
     * @param angularAcc
     * @return true
     * @return false
     */
    static bool SetChassis(uint8_t mode, int16_t lineSpeed, int16_t angularSpeed, int16_t lineAcc = 0, int16_t angularAcc = 0, uint8_t work_enbale = 1);
    /**
     * @brief 设置刀盘速度
     * @param speed
     * @return true
     * @return false
     */
    static bool SetCutter(int16_t speed);

    /**
     * @brief 刀盘电机控制接口
     * @param speed
     * @param work_mode
     * @return true
     * @return false
     */
    static bool SetCutter(int16_t speed, uint8_t work_mode);

    /**
     * @brief 设置刀盘升降
     * @param pwm
     * @param height
     * @return true
     * @return false
     */
    static bool SetCutterLift(int16_t pwm, uint8_t height);

    /**
     * @brief 抬起刀盘
     * @return true
     * @return false
     */
    static bool SetCutterLiftMax();

    /**
     * @brief 设置底盘空闲模式
     * @return true
     * @return false
     */
    static bool SetChassisIdle();

    /**
     * @brief 设置空闲模式，复位所有电机
     * @return true
     * @return false
     */
    static bool SetIdleMode();

    /**
     * @brief 设置集草框上升
     * @return true
     * @return false
     */
    static bool DumpUpCtrl();

    /**
     * @brief 设置集草框下降
     * @return true
     * @return false
     */
    static bool DumpDownCtrl();

    /**
     * @brief 判断机器是否在桩
     * @return true 在桩
     * @return false 不在桩
     */
    static bool IsOnCharger();

    /**
     * @brief 主动与充电桩通信并获取充电桩版本号
     *        流程参考 charge_task 的 CTSChgCom：握手 → 等主板进入通信态 → 读版本帧。
     *        用于桩板版本未获取到（共享内存中 app_version == 0）时主动补读，
     *        例如 OTA 升级流程中（充电任务未运行，桩板只在被查询时才上报版本）。
     * @param version 输出：充电桩 app_version（成功时）
     * @param timeout_ms 整体超时时间，默认 30000ms
     * @return true 成功读到版本号
     * @return false 超时/通信未建立/版本仍为 0
     */
    static bool GetChargerVersion(uint32_t *version, uint32_t timeout_ms = 30000);
    /**
     * @brief Get the Battery Level object
     * @note  统一口径：返回显示电量 battery_status（与 App/低电关机同源）。
     *        real_battery_level 是电量计瞬时值，充电时会被 OCV 回正拉低，仅作诊断。
     *        0 或 >100 视为无效（无电池/数据未就绪），此时返回上一次有效值；
     *        从未有效过则返回 0，调用方需用 IsBatteryLevelValid 判断。
     * @return uint8_t
     */
    static uint8_t GetBatteryLevel();

    /**
     * @brief 电量百分比是否有效：0 表示无电池/数据未就绪，>100 表示异常。
     *        UI/App/低电判定统一使用同一套有效性判断，避免把无效 0 当 0% 处理。
     */
    static bool IsBatteryLevelValid(uint8_t level);

    /**
     * @brief 读取主板错误状态槽（MOD_ID_ERROR_STATE_FB）并归一化为通用(MGA)布局
     * @note  槽位尺寸随机型变化（mod_table 的 AdjustModTableForMgs）：MGS 机型是
     *        ModErrorStateFbMGS，字段偏移与通用布局不同，必须按机型选结构体读取。
     *        本接口内部按 model_info::Series::kMgs 分支，并逐字段拷入通用布局；
     *        MGS 没有的字段（fleft/fright/cutter_b/edge 各字段/mga_lift）保持 0。
     * @param out 输出：通用布局的错误状态（读取失败时全 0）
     * @return GetModByID 的返回值，>=0 成功
     */
    static int32_t GetErrorState(ModErrorStateFb &out);

    /**
     * @brief Get the Camera Status object
     * @return uint8_t
     */
    static uint8_t GetCameraStatus();

    // /**
    //  * @brief 判断集草框是否在位置
    //  *
    //  * @return true
    //  * @return false
    //  */
    // static bool IsGrassBoxInPosition();

    /**
     * @brief 判断集草袋是否在位置
     *
     * @return true
     * @return false
     */
    static bool IsGrassBagInPosition();

    /**
     * @brief 判断挡草版是否在位置
     *
     * @return true
     * @return false
     */
    static bool IsGrassShieldInPosition();

    /**
     * @brief 激活或关闭激光雷达
     *
     * @param enable true:激活  false:关闭
     * @return true
     * @return false
     */
    static bool LidarCtrl(bool enable);

    /**
     * @brief 设置打边刀盘转速
     *
     * @param speed 刀盘转速,正负代表转向，0停止
     * @return true
     * @return false
     */
    static bool SetEdgeCutter(int16_t speed);
    /**
     * @brief 设置打边板灯光（运行时；经 EV_CTRL_EDGE_LED → carrier 转 CAN 0x02D，打边板无应答）
     * @param color RgbColorType（RGB_COLOR_RED / RGB_COLOR_GREEN 等），effect 固定常亮、bright 100、scene=RGB 直驱
     * @return true 事件下发成功；false 事件总线发送失败
     */
    static bool SetEdgeBoardLight(uint8_t color);
    /**
     * @brief 控制打边摆臂展开/收回
     * @param cmd 1=展开, 2=收回
     * @return bool 
     */
    static bool SetEdgeCutterArm(int16_t cmd);

    /**
     * @brief 获取打边摆臂状态
     * @return uint8_t
     * @retval 1 展开
     * @retval 2 收回
     * @retval 0 异常
     */
    static uint8_t GetEdgeCutterArmStatus();

    /**
     * @brief 获取打边刀盘当前转速（来自打边板状态帧 MOD_ID_EDGE_FB）
     * @return int16_t 当前转速，量纲同控制速度（10000=100%）；未收到状态帧时为 0
     */
    static int16_t GetEdgeCutterSpeedFb();

    /**
     * @brief 确保打边模块复位：停打边刀盘 → 等刀盘转速下降 → 收回摆臂 → 等摆臂收回到位
     *        命令走事件通道（SetEdgeCutter/SetEdgeCutterArm），由 carrier 透传到打边板；
     *        顺序保证"刀盘停止在收回摆臂之前"；等收回到位期间按固定间隔持续下发收回命令
     *        （打边固件需要持续接收命令才会连续动作）；刀盘转速超时未下降则直接返回失败，不执行收摆臂
     * @param spindown_timeout_ms 等刀盘转速下降的超时（默认 2000ms，超时则复位失败、不再收摆臂）
     * @param retract_timeout_ms  等摆臂收回到位的超时（默认 5000ms）
     * @return true=已确认收回到位；false=超时
     */
    static bool EnsureEdgeModuleReset(uint32_t spindown_timeout_ms = 2000,
                                      uint32_t retract_timeout_ms  = 5000);

private:
    static ShmMod *shm_mod_;
};