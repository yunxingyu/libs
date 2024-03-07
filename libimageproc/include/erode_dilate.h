/**
 * @file erode_dilate.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-26
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */

#ifndef LDCV_ERODE_DILATE_H_
#define LDCV_ERODE_DILATE_H_

#include <inttypes.h>

namespace LDCV {

/**
 * @brief 腐蚀
 * 只针对二值图像
 * 如果一个白点周围有黑点，那么这个白点的值变为黑
 *
 * @param data 图片数据指针
 * @param w 图片宽度
 * @param h 图片高度
 * @param operate_size 模板大小
 */
void erode(uint8_t* data, const int w, const int h, const int operate_size);

/**
 * @brief 膨胀
 * 只针对二值图像
 * 如果一个黑点周围有白点，那么这个黑点的值变为白
 *
 * @param data 图片数据指针
 * @param w 图片宽度
 * @param h 图片高度
 * @param operate_size 模板大小
 */
void dilate(uint8_t* data, const int w, const int h, const int operate_size);

}   // namespace LDCV

#endif   // LDCV_ERODE_DILATE_H_
