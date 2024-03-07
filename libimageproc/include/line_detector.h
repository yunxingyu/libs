/**
 * @file line_detector.h
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2022-01-17
 *
 * @copyright Copyright (c) 2022 深圳乐动机器人版权所有
 *
 */
#ifndef LDCV_LINE_DETECTOR_H_
#define LDCV_LINE_DETECTOR_H_

#include "type_def.h"

using namespace std;
namespace LDCV {

class LineDetector {
 public:
    LineDetector(int threshold_length, float threshold_dist)
        : threshold_length_(threshold_length),
          threshold_dist_(threshold_dist) {
        init_label_ = 0;
    }
    ~LineDetector(){};
    /**
     * @brief
     *
     * @param map_in
     * @param width
     * @param height
     * @param segs
     * @param merge
     */
    void LineDetection(unsigned char* map_in, int width, int height, vector<LineSegment>& segs, bool merge = true);

 private:
    /// 8邻域查找链接点
    bool GetPointChain(const vector<unsigned char>& map, const Point pt, Point* chained_pt, int& direction, int step);
    /// 点到直线的距离
    double DistPointLine(const Vector3d& p, Vector3d& l);
    template <class tType>
    void IncidentPoint(tType* pt, Vector3d& l);
    void ExtractSegments(vector<Point>* points, vector<LineSegment>* segs);
    void GetAngle(LineSegment* seg);
    void PointInboardTest(Point* pt);
    void AdditionalOperationsOnSegments(const vector<unsigned char>& map, LineSegment* seg);
    void MergeLines(LineSegment* seg1, LineSegment* seg2, LineSegment* seg_merged);
    bool MergeSegments(LineSegment* seg1, LineSegment* seg2, LineSegment* seg_merged);
    void FitLine2DWods(const vector<Point>& points, int count, float* weights, float* line);
    void FitLine2D(const vector<Point>& points, int count, float param, float reps, float aeps, float* line);
    void FitLine(const vector<Point>& points, Vector4f& line, double param, double reps, double aeps);

    int init_label_       = 0;
    int image_width_      = 0;
    int image_height_     = 0;
    int threshold_length_ = 0;   // line length threshold
    float threshold_dist_ = 0;   // line fitting distance threshold
};

}   // namespace LDCV

#endif   // LDCV_LINE_DETECTOR_H_
