/**
 * @file approx_poly.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-26
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */
#ifndef LDCV_APPROX_POLY_H_
#define LDCV_APPROX_POLY_H_

#include <vector>

#include "contour_finder.h"

using std::vector;

namespace LDCV {

class CApproxPoly {
 public:
    CApproxPoly();
    ~CApproxPoly();

    /**
     * @brief 轮廓点多线段拟合，将一段轮廓用多条连接的直线段近似拟合
     * 
     * @param contour 输入轮廓
     * @param epsilon 容差，距离小于容差即可拟合为一条直线段
     * @return vector<PointI32> 
     */
    static vector<PointI32> DoApproxPoly(vector<PointI32> contour, float epsilon);

    /**
     * @brief 计算点到直线的距离
     * 
     * @param pt0 输入点
     * @param pt1 输入线段端点
     * @param pt2 输入线段端点
     * @param cal_abs
     * @return float 距离
     */
    static float CalDistBetweenPtAndLine(PointI32 pt0, PointI32 pt1, PointI32 pt2, bool cal_abs = true);

 private:
};

}   // namespace LDCV

#endif  // LDCV_APPROX_POLY_H_
