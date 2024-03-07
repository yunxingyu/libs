/**
 * @file fit_line.h
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#ifndef LDCV_FIT_LINE_H_
#define LDCV_FIT_LINE_H_

#include <vector>

namespace LDCV {

typedef struct LineParam {
    float meanX = 0;
    float meanY = 0;
    float nX    = 1;
    float nY    = 0;
} LineParam;
class LineParamEstimator {
 public:
    LineParamEstimator() {}

    /**
     * @brief 最小二乘法拟合点
     *
     * @param pts 输入拟合数据点集合
     * @param param 输出线段终点和斜率
     * @return true 拟合成功
     * @return false 输入点小于2，拟合失败
     */
    bool LeastSquaresEstimate(const std::vector<std::pair<float, float>>& pts, LineParam& param);
};
}   // namespace LDCV

#endif   // LDCV_FIT_LINE_H_
