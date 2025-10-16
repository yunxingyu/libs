#ifndef NETWORK_INIT_H
#define NETWORK_INIT_H

#include "npulib.h"
#include "model_config.h"
#include <vector>
#include <string>
#include <memory>
#include <opencv2/core/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

// #include "yolov5_post.h"

struct Object
{
    cv::Rect_<float> rect;
    int label;
    float prob;
};
class Yolov5Network {
public:
    Yolov5Network(std::string model_path, unsigned int malloc_mbyte = 10);
    ~Yolov5Network();
    std::vector<uint8_t> runOnImageData(std::vector<uint8_t>);
    bool isInitialized() const;
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};




#endif // NETWORK_INIT_H
