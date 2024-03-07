/**
 * @file kernels_imgproc.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-26
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */
#ifndef LDCV_KERNELS_IMGPROC_H_
#define LDCV_KERNELS_IMGPROC_H_

#include <vector>

#include "type_def.h"

namespace LDCV {

/**
 * @brief 判定点是否在边界内（测试函数）
 * 
 * @param contour 边界的点
 * @param pt 需要判定的点
 * @param measure_dist 是否需要计算距离
 * @return double 只返回-1和1和0，0是在边界上，1是区域内，-1是区域外
 */
double pointPolygonTest(std::vector<Point2f> contour, Point2f pt, bool measure_dist);

/**
 * @brief 找到距离边界最近的点
 * 
 * @param contour 边界的点
 * @param pt 需要判定的点
 * @param indx 里pt最近的点在contour的index
 */
void GetNearestPointIndexInContour(std::vector<Point2f> contour, Point2f pt, unsigned int &indx);

}  // namespace LDCV

#endif  // LDCV_KERNELS_IMGPROC_H_
