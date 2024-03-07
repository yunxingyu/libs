/**
 * @file approx_poly.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#include "approx_poly.h"

#include <cmath>

namespace LDCV {

CApproxPoly::CApproxPoly() {}

CApproxPoly::~CApproxPoly() {}

vector<PointI32> CApproxPoly::DoApproxPoly(vector<PointI32> contour, float epsilon) {
    vector<PointI32> result_list;

    float max_dist = 0;
    int max_id     = 0;
    for (size_t i = 1; i < contour.size() - 1; i++) {
        float distance = CalDistBetweenPtAndLine(contour[i], contour.front(), contour.back(), false);
        if (distance > max_dist) {
            max_dist = distance;
            max_id   = i;
        }
    }

    if (max_dist > 0) {
        max_dist = CalDistBetweenPtAndLine(contour[max_id], contour.front(), contour.back(), true);
    }

    if (max_dist > epsilon) {
        vector<PointI32> list1, list2;

        list1.insert(list1.end(), contour.begin(), contour.begin() + max_id + 1);
        list2.insert(list2.end(), contour.begin() + max_id, contour.end());

        vector<PointI32> result_list1 = DoApproxPoly(list1, epsilon);
        vector<PointI32> result_list2 = DoApproxPoly(list2, epsilon);

        result_list.insert(result_list.end(), result_list1.begin(), result_list1.end() - 1);
        result_list.insert(result_list.end(), result_list2.begin(), result_list2.end());
    } else {
        result_list.push_back(contour.front());
        result_list.push_back(contour.back());
    }

    return result_list;
}

float CApproxPoly::CalDistBetweenPtAndLine(PointI32 pt0, PointI32 pt1, PointI32 pt2, bool cal_abs) {
    int pA = pt2.y - pt1.y;
    int pB = pt1.x - pt2.x;
    int pC = pt2.x * pt1.y - pt1.x * pt2.y;

    if (cal_abs == false) {
        return abs(pA * pt0.x + pB * pt0.y + pC);
    } else {
        return static_cast<float>(abs(pA * pt0.x + pB * pt0.y + pC)) / sqrt(pow(pA, 2) + pow(pB, 2));
    }
}

}   // namespace LDCV
