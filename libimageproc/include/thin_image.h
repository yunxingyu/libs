/**
 * @file thin_image.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-26
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */
#ifndef LDCV_THIN_IMAGE_H_
#define LDCV_THIN_IMAGE_H_

#include <vector>

#include "type_def.h"
namespace LDCV {

    /**
     * @brief 图像细化算法
     * 输入0 非零的值 的图片
     * 输出的图片像素值只有0 1两种(不是0 跟 255)
     * 
     * @param image 输入图像
     * @param width 输入图像的宽度
     * @param height 输入图像的高度
     * @param max_iter 最大迭代次数
     */
    void ThinImage(uint8_t* image, int width, int height, const int max_iter = -1);

}  // namespace LDCV

#endif  // LDCV_THIN_IMAGE_H_
