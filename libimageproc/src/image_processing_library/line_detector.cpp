/**
 * @file line_detector.cpp
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2022-01-17
 * 
 * @copyright Copyright (c) 2022 深圳乐动机器人版权所有
 * 
 */
//------------------------------------
#include <assert.h>
#include <string.h>
#include <math.h>
#include <algorithm>
//------------------------------------
#include "line_detector.h"

using namespace std;

namespace LDCV {

void LineDetector::MergeLines(LineSegment* seg1, LineSegment* seg2, LineSegment* seg_merged) {
    double xg = 0.0, yg = 0.0;
    double delta1x = 0.0, delta1y = 0.0, delta2x = 0.0, delta2y = 0.0;
    float ax = 0, bx = 0, cx = 0, dx = 0;
    float ay = 0, by = 0, cy = 0, dy = 0;
    double li = 0.0, lj = 0.0;
    double thi = 0.0, thj = 0.0, thr = 0.0;
    double axg = 0.0, bxg = 0.0, cxg = 0.0, dxg = 0.0, delta1xg = 0.0, delta2xg = 0.0;

    ax = seg1->x1;
    ay = seg1->y1;

    bx = seg1->x2;
    by = seg1->y2;
    cx = seg2->x1;
    cy = seg2->y1;

    dx = seg2->x2;
    dy = seg2->y2;

    float dlix = (bx - ax);
    float dliy = (by - ay);
    float dljx = (dx - cx);
    float dljy = (dy - cy);

    li = sqrt((double)(dlix * dlix) + (double)(dliy * dliy));
    lj = sqrt((double)(dljx * dljx) + (double)(dljy * dljy));

    xg = (li * (double)(ax + bx) + lj * (double)(cx + dx)) / (double)(2.0 * (li + lj));
    yg = (li * (double)(ay + by) + lj * (double)(cy + dy)) / (double)(2.0 * (li + lj));

    if (dlix == 0.0f)
        thi = M_PI / 2.0;
    else
        thi = atan(dliy / dlix);

    if (dljx == 0.0f)
        thj = M_PI / 2.0;
    else
        thj = atan(dljy / dljx);

    if (fabs(thi - thj) <= M_PI / 2.0) {
        thr = (li * thi + lj * thj) / (li + lj);
    } else {
        double tmp = thj - M_PI * (thj / fabs(thj));
        thr        = li * thi + lj * tmp;
        thr /= (li + lj);
    }

    axg = ((double)ay - yg) * sin(thr) + ((double)ax - xg) * cos(thr);

    bxg = ((double)by - yg) * sin(thr) + ((double)bx - xg) * cos(thr);

    cxg = ((double)cy - yg) * sin(thr) + ((double)cx - xg) * cos(thr);

    dxg = ((double)dy - yg) * sin(thr) + ((double)dx - xg) * cos(thr);

    delta1xg = min(axg, min(bxg, min(cxg, dxg)));
    delta2xg = max(axg, max(bxg, max(cxg, dxg)));

    delta1x = delta1xg * cos(thr) + xg;
    delta1y = delta1xg * sin(thr) + yg;
    delta2x = delta2xg * cos(thr) + xg;
    delta2y = delta2xg * sin(thr) + yg;

    seg_merged->x1 = (float)delta1x;
    seg_merged->y1 = (float)delta1y;
    seg_merged->x2 = (float)delta2x;
    seg_merged->y2 = (float)delta2y;
}

double LineDetector::DistPointLine(const Vector3d& p, Vector3d& l) {
    double x, y, w;

    x = l.x;
    y = l.y;

    w = sqrt(x * x + y * y);

    l.x = x / w;
    l.y = y / w;
    l.z = l.z / w;

    return l.dot(p);
}

bool LineDetector::MergeSegments(LineSegment* seg1, LineSegment* seg2, LineSegment* seg_merged) {
    Vector3d ori = Vector3d((seg2->x1 + seg2->x2) / 2.0, (seg2->y1 + seg2->y2) / 2.0, 1.0);
    Vector3d p1  = Vector3d(double(seg1->x1), double(seg1->y1), 1.0);
    Vector3d p2  = Vector3d(double(seg1->x2), double(seg1->y2), 1.0);
    Vector3d l1;

    l1 = p1.cross(p2);

    Point2f seg1mid, seg2mid;
    seg1mid.x = (seg1->x1 + seg1->x2) / 2.0f;
    seg1mid.y = (seg1->y1 + seg1->y2) / 2.0f;
    seg2mid.x = (seg2->x1 + seg2->x2) / 2.0f;
    seg2mid.y = (seg2->y1 + seg2->y2) / 2.0f;

    double seg1len, seg2len;
    seg1len = sqrt((seg1->x1 - seg1->x2) * (seg1->x1 - seg1->x2) + (seg1->y1 - seg1->y2) * (seg1->y1 - seg1->y2));
    seg2len = sqrt((seg2->x1 - seg2->x2) * (seg2->x1 - seg2->x2) + (seg2->y1 - seg2->y2) * (seg2->y1 - seg2->y2));

    double middist =
            sqrt((seg1mid.x - seg2mid.x) * (seg1mid.x - seg2mid.x) + (seg1mid.y - seg2mid.y) * (seg1mid.y - seg2mid.y));

    float angdiff = seg1->angle - seg2->angle;
    angdiff       = fabs(angdiff);

    double dist = DistPointLine(ori, l1);

    if (fabs(dist) <= threshold_length_ * 2.0 && middist <= seg1len / 2.0 + seg2len / 2.0 + 20.0 &&
        angdiff <= M_PI / 180.0f * 5.0f) {
        MergeLines(seg1, seg2, seg2);
        return true;
    } else {
        return false;
    }
}

template <class tType>
void LineDetector::IncidentPoint(tType* pt, Vector3d& l) {
    Vector3d xk = Vector3d((double)pt->x, (double)pt->y, 1.0);
    Vector3d lh = Vector3d(l.x, l.y, 1.0);
    Vector3d lk;

    lk = xk.cross(lh);
    xk = lk.cross(l);

    double s = 1.0 / xk.z;
    xk       = xk * s;

    pt->x = (float)xk.x < 0.0f ? 0.0f : (float)xk.x >= (image_width_ - 1.0f) ? (image_width_ - 1.0f) : (float)xk.x;
    pt->y = (float)xk.y < 0.0f ? 0.0f : (float)xk.y >= (image_height_ - 1.0f) ? (image_height_ - 1.0f) : (float)xk.y;
}

void LineDetector::ExtractSegments(vector<Point>* points, vector<LineSegment>* segments) {
    bool is_line;

    int i, j;
    LineSegment seg;
    Point ps, pe, pt;

    vector<Point> l_points;

    int total = points->size();

    for (i = 0; i + threshold_length_ < total; i++) {
        ps = points->at(i);
        pe = points->at(i + threshold_length_);

        Vector3d p1 = Vector3d((double)ps.x, (double)ps.y, 1);
        Vector3d p2 = Vector3d((double)pe.x, (double)pe.y, 1);
        Vector3d p, l;
        l = p1.cross(p2);

        is_line = true;

        l_points.clear();
        l_points.push_back(ps);

        for (j = 1; j < threshold_length_; j++) {
            pt.x = points->at(i + j).x;
            pt.y = points->at(i + j).y;

            p.x = (double)pt.x;
            p.y = (double)pt.y;
            p.z = 1.0;

            double dist = DistPointLine(p, l);

            if (fabs(dist) > threshold_length_) {
                is_line = false;
                break;
            }
            l_points.push_back(pt);
        }

        // Line check fail, test next point
        if (is_line == false)
            continue;

        l_points.push_back(pe);

        Vector4f line;
        FitLine(l_points, line, 0, 0.01, 0.01);

        p1 = Vector3d(line.z, line.w, 1);
        p2 = Vector3d(line.z + line.x, line.w + line.y, 1);

        l = p1.cross(p2);

        IncidentPoint(&ps, l);

        // Extending line
        for (j = threshold_length_ + 1; i + j < total; j++) {
            pt.x = points->at(i + j).x;
            pt.y = points->at(i + j).y;

            p.x = (double)pt.x;
            p.y = (double)pt.y;
            p.z = 1.0;

            double dist = DistPointLine(p, l);

            if (fabs(dist) > threshold_length_) {
                j--;
                break;
            }

            pe = pt;
            l_points.push_back(pt);
        }
        FitLine(l_points, line, 0, 0.01, 0.01);

        p1 = Vector3d(line.z, line.w, 1);
        p2 = Vector3d(line.z + line.x, line.w + line.y, 1);

        l = p1.cross(p2);

        Point2f e1, e2;
        e1.x = ps.x;
        e1.y = ps.y;
        e2.x = pe.x;
        e2.y = pe.y;

        IncidentPoint(&e1, l);
        IncidentPoint(&e2, l);
        seg.x1 = e1.x;
        seg.y1 = e1.y;
        seg.x2 = e2.x;
        seg.y2 = e2.y;

        segments->push_back(seg);
        i = i + j;
    }
}

void LineDetector::PointInboardTest(Point* pt) {
    pt->x = pt->x <= 5.0f ? 5.0f : pt->x >= image_width_ - 5.0f ? image_width_ - 5.0f : pt->x;
    pt->y = pt->y <= 5.0f ? 5.0f : pt->y >= image_height_ - 5.0f ? image_height_ - 5.0f : pt->y;
}

bool LineDetector::GetPointChain(const vector<unsigned char>& map, const Point pt, Point* chained_pt, int& direction,
                                 int step) {
    int ri, ci;
    int indices[8][2] = {{1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}, {0, 1}};

    for (int i = 0; i < 8; i++) {
        ci = pt.x + indices[i][1];
        ri = pt.y + indices[i][0];

        // 防止越界
        if (ri < 0 || ri == image_height_ || ci < 0 || ci == image_width_)
            continue;

        if (map[ri * image_width_ + ci] == 0)
            continue;

        if (step == 0) {
            chained_pt->x = ci;
            chained_pt->y = ri;
            direction     = i;
            return true;
        } else {
            if (abs(i - direction) <= 2 || abs(i - direction) >= 6) {
                chained_pt->x = ci;
                chained_pt->y = ri;
                direction     = i;
                return true;
            } else
                continue;
        }
    }
    return false;
}

/// 传入的map一定是细化后的地图
void LineDetector::LineDetection(unsigned char* map_in, int width, int height, vector<LineSegment>& segments_all,
                                 bool merge) {
#ifdef WINDOWS
    cv::Mat tmat = map_in.GetOpencvMat();
#endif   // WINDOWS

    int r, c;
    image_width_  = width;
    image_height_ = height;

    // 拷贝一份地图
    vector<unsigned char> map;
    map.clear();
    int size = width * height;
    for (int i = 0; i < size; i++) {
        map.push_back(map_in[i]);
    }
    // map.assign(map_in.map.begin(), map_in.map.end());

    vector<Point> points;
    vector<LineSegment> segments, segments_tmp, segments_tmp2;

    LineSegment seg, seg1, seg2;

    for (r = 0; r < image_height_; r++) {
        for (c = 0; c < image_width_; c++) {
            // Find seeds - skip for non-seeds
            if (map[r * image_width_ + c] == 0)
                continue;

            // Found seeds
            Point pt;
            pt.x = c;
            pt.y = r;

            points.push_back(pt);
            map[pt.y * image_width_ + pt.x] = 0;

            int direction = 0;
            int step      = 0;
            while (GetPointChain(map, pt, &pt, direction, step)) {
                points.push_back(pt);
                step++;
                map[pt.y * image_width_ + pt.x] = 0;
            }

            if (points.size() < (unsigned int)threshold_length_ + 1) {
                points.clear();
                continue;
            }

            ExtractSegments(&points, &segments);

            if (segments.size() == 0) {
                points.clear();
                continue;
            }
            for (int i = 0; i < (int)segments.size(); i++) {
                seg          = segments.at(i);
                float length = sqrt((seg.x1 - seg.x2) * (seg.x1 - seg.x2) + (seg.y1 - seg.y2) * (seg.y1 - seg.y2));
                if (length < threshold_length_)
                    continue;
                // if( (seg.x1 <= 5.0f && seg.x2 <= 5.0f)
                // 		|| (seg.y1 <= 5.0f && seg.y2 <= 5.0f)
                // 		|| (seg.x1 >= image_width_ - 5.0f && seg.x2 >= image_width_ - 5.0f)
                // 		|| (seg.y1 >= image_height_ - 5.0f && seg.y2 >= image_height_ - 5.0f) )
                // 	continue;

                AdditionalOperationsOnSegments(map, &seg);
                if (!merge) {
                    segments_all.push_back(seg);
                }
                segments_tmp.push_back(seg);
            }
            points.clear();
            segments.clear();
        }
    }
    if (!merge)
        return;

    if (segments_tmp.empty())
        return;

    bool is_merged = false;
    int ith        = segments_tmp.size() - 1;
    int jth        = ith - 1;
    if (ith < 0 || jth < 0)
        return;
    while (true) {
        if (ith == 1 && jth == 0) {
            break;
        }

        seg1      = segments_tmp[ith];
        seg2      = segments_tmp[jth];
        is_merged = MergeSegments(&seg1, &seg2, &seg2);
        if (is_merged == true) {
            AdditionalOperationsOnSegments(map, &seg2);
            vector<LineSegment>::iterator it = segments_tmp.begin() + ith;
            *it                          = seg2;
            segments_tmp.erase(segments_tmp.begin() + jth);
            ith--;
            jth = ith - 1;
        } else {
            jth--;
        }
        if (jth < 0) {
            ith--;
            jth = ith - 1;
        }
    }
    segments_all = segments_tmp;
}

void LineDetector::GetAngle(LineSegment* seg) {
    float dx   = (float)(seg->x2 - seg->x1);
    float dy   = (float)(seg->y2 - seg->y1);
    double ang = 0.0;

    if (dx == 0.0f) {
        if (dy > 0)
            ang = M_PI / 2.0;
        else
            ang = -1.0 * M_PI / 2.0;
    } else if (dy == 0.0f) {
        if (dx > 0)
            ang = 0.0;
        else
            ang = M_PI;
    } else if (dx < 0.0f && dy > 0.0f)
        ang = M_PI + atan(dy / dx);
    else if (dx > 0.0f && dy < 0.0f)
        ang = 2 * M_PI + atan(dy / dx);
    else if (dx < 0.0f && dy < 0.0f)
        ang = M_PI + atan(dy / dx);
    else
        ang = atan(dy / dx);

    if (ang > 2.0 * M_PI)
        ang -= 2.0 * M_PI;
    seg->angle = (float)ang;
}

void LineDetector::AdditionalOperationsOnSegments(const vector<unsigned char>& map, LineSegment* seg) {
    if (seg->x1 == 0.0f && seg->x2 == 0.0f && seg->y1 == 0.0f && seg->y2 == 0.0f)
        return;

    GetAngle(seg);
    double ang = (double)seg->angle;

    Point2f start = Point2f(seg->x1, seg->y1);
    Point2f end   = Point2f(seg->x2, seg->y2);

    double dx = 0.0, dy = 0.0;
    dx = (double)end.x - (double)start.x;
    dy = (double)end.y - (double)start.y;

    int num_points  = 10;
    Point2f* points = new Point2f[num_points];

    points[0]              = start;
    points[num_points - 1] = end;
    for (int i = 0; i < num_points; i++) {
        if (i == 0 || i == num_points - 1)
            continue;
        points[i].x = points[0].x + (dx / double(num_points - 1) * (double)i);
        points[i].y = points[0].y + (dy / double(num_points - 1) * (double)i);
    }

    Point* points_right = new Point[num_points];
    Point* points_left  = new Point[num_points];
    double gap          = 1.0;

    for (int i = 0; i < num_points; i++) {
        points_right[i].x = round(points[i].x + gap * cos(90.0 * M_PI / 180.0 + ang));
        points_right[i].y = round(points[i].y + gap * sin(90.0 * M_PI / 180.0 + ang));
        points_left[i].x  = round(points[i].x - gap * cos(90.0 * M_PI / 180.0 + ang));
        points_left[i].y  = round(points[i].y - gap * sin(90.0 * M_PI / 180.0 + ang));
        PointInboardTest(&points_right[i]);
        PointInboardTest(&points_left[i]);
    }

    int iR = 0, iL = 0;
    for (int i = 0; i < num_points; i++) {
        iR += map[points_right[i].y * image_width_ + points_right[i].x];
        iL += map[points_left[i].y * image_width_ + points_left[i].x];
    }

    if (iR > iL) {
        std::swap(seg->x1, seg->x2);
        std::swap(seg->y1, seg->y2);
        ang = ang + M_PI;
        if (ang >= 2.0 * M_PI)
            ang = ang - 2.0 * M_PI;
        seg->angle = (float)ang;
    }

    delete[] points;
    delete[] points_right;
    delete[] points_left;

    seg->label = init_label_++;
    return;
}

void LineDetector::FitLine2DWods(const vector<Point>& points, int count, float* weights, float* line) {
    assert(count > 0);
    double x = 0, y = 0, x2 = 0, y2 = 0, xy = 0, w = 0;
    double dx2, dy2, dxy;
    int i;
    float t;

    // Calculating the average of x and y...
    if (weights == 0) {
        for (i = 0; i < count; i += 1) {
            x += points[i].x;
            y += points[i].y;
            x2 += points[i].x * points[i].x;
            y2 += points[i].y * points[i].y;
            xy += points[i].x * points[i].y;
        }
        w = (float)count;
    } else {
        for (i = 0; i < count; i += 1) {
            x += weights[i] * points[i].x;
            y += weights[i] * points[i].y;
            x2 += weights[i] * points[i].x * points[i].x;
            y2 += weights[i] * points[i].y * points[i].y;
            xy += weights[i] * points[i].x * points[i].y;
            w += weights[i];
        }
    }

    x /= w;
    y /= w;
    x2 /= w;
    y2 /= w;
    xy /= w;

    dx2 = x2 - x * x;
    dy2 = y2 - y * y;
    dxy = xy - x * y;

    t       = (float)atan2(2 * dxy, dx2 - dy2) / 2;
    line[0] = (float)cos(t);
    line[1] = (float)sin(t);

    line[2] = (float)x;
    line[3] = (float)y;
}

/* Takes an array of 2D points, type of distance (including user-defined
 distance specified by callbacks, fills the array of four floats with line
 parameters A, B, C, D, where (A, B) is the normalized direction vector,
 (C, D) is the point that belongs to the line. */

void LineDetector::FitLine2D(const vector<Point>& points, int count, float _param, float reps, float aeps,
                             float* line) {
    memset(line, 0, 4 * sizeof(line[0]));

    return FitLine2DWods(points, count, 0, line);
}

void LineDetector::FitLine(const vector<Point>& points, Vector4f& line, double param, double reps, double aeps) {
    float linebuf[6] = {0.f};
    int count        = points.size();

    FitLine2D(points, count, (float)param, (float)reps, (float)aeps, linebuf);

    line = Vector4f(linebuf[0], linebuf[1], linebuf[2], linebuf[3]);
}

}  // namespace LDCV

// #endif