/**
 * @file fit_line.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#include "fit_line.h"

#include <math.h>

using std::sqrt;
using std::vector;
using std::pair;

namespace LDCV {

bool LineParamEstimator::LeastSquaresEstimate(const vector<pair<float, float>>& pts, LineParam& param) {
    double mean_x, mean_y, nx, ny, norm;
    double covMat11, covMat12, covMat21, covMat22;   // The entries of the symmetric covarinace matrix
    int i, dataSize = pts.size();

    if (pts.size() < 2)
        return false;

    mean_x = mean_y = 0.0;
    covMat11 = covMat12 = covMat21 = covMat22 = 0;
    for (i = 0; i < dataSize; i++) {
        mean_x += pts[i].first;
        mean_y += pts[i].second;

        covMat11 += pts[i].first * pts[i].first;
        covMat12 += pts[i].first * pts[i].second;
        covMat22 += pts[i].second * pts[i].second;
    }

    mean_x /= dataSize;
    mean_y /= dataSize;

    covMat11 -= dataSize * mean_x * mean_x;
    covMat12 -= dataSize * mean_x * mean_y;
    covMat22 -= dataSize * mean_y * mean_y;
    covMat21 = covMat12;

    if (covMat11 < 1e-12) {
        nx = 1.0;
        ny = 0.0;
    } else {
        double lamda1 =
                (covMat11 + covMat22 + sqrt((covMat11 - covMat22) * (covMat11 - covMat22) + 4 * covMat12 * covMat12)) /
                2.0;
        nx   = -covMat12;
        ny   = lamda1 - covMat22;
        norm = sqrt(nx * nx + ny * ny);
        nx /= norm;
        ny /= norm;
    }

    param.meanX = mean_x;
    param.meanY = mean_y;
    param.nX    = nx;
    param.nY    = ny;
    return true;
}

}   // namespace LDCV
