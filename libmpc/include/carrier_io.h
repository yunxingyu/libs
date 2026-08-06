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
     * @brief 设置打边刀盘伸缩长度
     * @param length
     * @return true 伸出去
     * @return false 收回来
     */
    static bool SetEdgeCutterLength(int16_t length);

    /**
     * @brief 获取打边摆臂状态
     * @return uint8_t
     * @retval 1 展开
     * @retval 2 收回
     * @retval 0 异常
     */
    static uint8_t GetEdgeCutterArmStatus();

private:
    static ShmMod *shm_mod_;
};