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
#include <functional>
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
     * @brief Get the Battery Level object
     * @return uint8_t
     */
    static uint8_t GetBatteryLevel();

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

    // 打边复位序列的发送回调：参数为 打边刀盘转速/伸缩电机转速/目标伸缩长度。
    // 返回 false 表示发送失败/升级中，复位序列会立即中止。
    using EdgeCtrlSender = std::function<bool(int16_t edge_speed, int16_t flexible_speed, int16_t tar_flexible_length)>;

    /**
     * @brief 确保打边模块复位：停打边刀盘 → 等刀盘转速下降 → 收回摆臂 → 等摆臂收回到位
     *        顺序保证"刀盘停止在收回摆臂之前"；等收回到位期间按固定间隔持续下发收回命令
     *        （打边固件需要持续接收命令才会连续动作）；刀盘转速超时未下降则直接返回失败，不执行收摆臂
     * @param spindown_timeout_ms 等刀盘转速下降的超时（默认 2000ms，超时则复位失败、不再收摆臂）
     * @param retract_timeout_ms  等摆臂收回到位的超时（默认 5000ms）
     * @param send  自定义发送（carrier 直发 CAN 用）；为空则走默认事件通道（SetEdgeCutter/SetEdgeCutterArm）
     * @return true=已确认收回到位；false=超时或发送失败（含升级中断）
     */
    static bool EnsureEdgeModuleReset(uint32_t spindown_timeout_ms = 2000,
                                      uint32_t retract_timeout_ms  = 5000,
                                      const EdgeCtrlSender &send   = nullptr);

private:
    static ShmMod *shm_mod_;
};