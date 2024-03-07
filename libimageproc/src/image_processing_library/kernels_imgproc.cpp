/**
 * @file kernels_imgproc.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#include "kernels_imgproc.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


namespace LDCV {

double pointPolygonTest(std::vector<Point2f> _contour, Point2f pt, bool measureDist) {
    double result         = 0;
    int i                 = 0;
    int total             = _contour.size();
    int counter           = 0;
    double min_dist_num   = FLT_MAX;
    double min_dist_denom = 1;

    const Point2f *cntf = &_contour[0];

    Point2f v0, v;
    Point iv;
    v = cntf[total - 1];

    // 只返回是否在区域内外标志位
    if (!measureDist) {
        for (i = 0; i < total; i++) {
            double dist;
            v0 = v;
            v  = cntf[i];

            if ((v0.y <= pt.y && v.y <= pt.y) || (v0.y > pt.y && v.y > pt.y) || (v0.x < pt.x && v.x < pt.x)) {
                if (pt.y == v.y &&
                    (pt.x == v.x || (pt.y == v0.y && ((v0.x <= pt.x && pt.x <= v.x) || (v.x <= pt.x && pt.x <= v0.x)))))
                    return 0;
                continue;
            }

            dist = static_cast<double>(pt.y - v0.y) * (v.x - v0.x) - static_cast<double>(pt.x - v0.x) * (v.y - v0.y);
            if (dist == 0)
                return 0;
            if (v.y < v0.y)
                dist = -dist;
            counter += dist > 0;
        }

        result = counter % 2 == 0 ? -1 : 1;
    } else {
        // 得到距离边界的值
        for (i = 0; i < total; i++) {
            double dx, dy, dx1, dy1, dx2, dy2, dist_num, dist_denom = 1;

            v0 = v;
            v  = cntf[i];

            dx  = v.x - v0.x;
            dy  = v.y - v0.y;
            dx1 = pt.x - v0.x;
            dy1 = pt.y - v0.y;
            dx2 = pt.x - v.x;
            dy2 = pt.y - v.y;

            if (dx1 * dx + dy1 * dy <= 0) {
                dist_num = dx1 * dx1 + dy1 * dy1;
            } else if (dx2 * dx + dy2 * dy >= 0) {
                dist_num = dx2 * dx2 + dy2 * dy2;
            } else {
                dist_num = (dy1 * dx - dx1 * dy);
                dist_num *= dist_num;
                dist_denom = dx * dx + dy * dy;
            }

            if (dist_num * min_dist_denom < min_dist_num * dist_denom) {
                min_dist_num   = dist_num;
                min_dist_denom = dist_denom;
                if (min_dist_num == 0)
                    break;
            }

            if ((v0.y <= pt.y && v.y <= pt.y) || (v0.y > pt.y && v.y > pt.y) || (v0.x < pt.x && v.x < pt.x))
                continue;

            dist_num = dy1 * dx - dx1 * dy;
            if (dy < 0)
                dist_num = -dist_num;
            counter += dist_num > 0;
        }

        result = sqrt(min_dist_num / min_dist_denom);
        if (counter % 2 == 0)
            result = -result;
    }

    return result;
}

// 找到距离边界最近的点
void GetNearestPointIndexInContour(std::vector<Point2f> _contour, Point2f pt, unsigned int &indx) {
    double min_dis = FLT_MAX;
    indx          = -1;
    size_t size   = _contour.size();
    for (size_t i = 0; i < size; i++) {
        size_t nexti = (i + 1) % size;

        Point2f a = _contour[i];
        Point2f b = _contour[nexti];
        float x1  = a.x - pt.x;
        float y1  = a.y - pt.y;
        float x2  = b.x - pt.x;
        float y2  = b.y - pt.y;
        float dis = abs(x1 * y2 - x2 * y1);
        if (min_dis > dis) {
            min_dis = dis;
            indx   = i;
        }
    }
}

}   // namespace LDCV
