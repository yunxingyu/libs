
/**
 * @file math_table.h
 * @author TanHuan (th@ldrobot.com)
 * @brief sin/cos 查表类
 * @version 0.1
 * @date 2021-05-08
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

/**
 * @brief Get the Sin object
 * @param m_phi  单位:弧度
 * @return float 
 */
float SinLut(float m_phi);

/**
 * @brief Get the Cos object
 * @param m_phi  单位:弧度
 * @return float 
 */
float CosLut(float m_phi);



