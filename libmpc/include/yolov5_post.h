#ifndef YOLOV5_POST_H
#define YOLOV5_POST_H

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <vector>

struct Object
{
    cv::Rect_<float> rect;
    int label;
    float prob;
};

// Utility functions
static inline float sigmoid(float x);
static inline float desigmoid(float x);
static inline float intersection_area(const Object& a, const Object& b);

// Sorting and NMS functions
static void qsort_descent_inplace(std::vector<Object>& objects, int left, int right);
static void qsort_descent_inplace(std::vector<Object>& objects);
static void nms_sorted_bboxes(const std::vector<Object>& objects, std::vector<int>& picked, float nms_threshold, bool agnostic = false);

// Proposal generation
static void generate_proposals_rt(int stride, const float* feat, float prob_threshold, std::vector<Object>& objects,
                               int letterbox_cols, int letterbox_rows);

// Detection functions
static int detect_yolov5_rt(const cv::Mat& bgr, std::vector<Object>& objects, float **output);

// Visualization functions
// static void draw_objects(const cv::Mat& bgr, const std::vector<Object>& objects);
static cv::Mat mask_objects(const cv::Mat& bgr, const std::vector<Object>& objects);

// Main postprocessing function
int yolov5_postprocess(const char *imagepath, float **output, std::vector<unsigned char>& out_image);

#endif // YOLOV5_POSTPROCESS_H