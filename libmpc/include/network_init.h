#ifndef NETWORK_INIT_H
#define NETWORK_INIT_H

#include "npulib.h"
#include "model_config.h"
#include <opencv2/core/core.hpp>
#include <vector>

class Yolov5Network {
public:
    Yolov5Network(const char* model_path, unsigned int malloc_mbyte = 10);
    ~Yolov5Network();

    bool isInitialized() const;

    bool runOnSubImages(const std::vector<cv::Mat>& sub_images,
                        const std::vector<int>& black_indices,
                        const char* original_image_path,
                        cv::Mat& final_result);

private:
    void* input_buffer_ptr_;
    unsigned int input_buffer_size_;
    float** output_data_;
    unsigned int output_cnt_;

    class NetworkItem* yolov5_;
    bool initialized_;
};

#endif // NETWORK_INIT_H
