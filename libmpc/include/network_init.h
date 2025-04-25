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

    bool runOnSubImages(const std::vector<std::vector<uchar>>& sub_image_data,
                            const std::vector<int>& black_indices,
                            const std::vector<uchar>& original_image_data,
                            std::vector<uchar>& final_result_data);

    // Updated function signature to accept std::vector<uchar> for sub-image data and final result
    std::vector<uchar> runOnImageData(std::vector<uchar>);

private:
    void* input_buffer_ptr_;
    unsigned int input_buffer_size_;
    float** output_data_;
    unsigned int output_cnt_;
    
    class NetworkItem* yolov5_;
    bool initialized_;
};

// Utility functions for conversion between cv::Mat and std::vector<uchar>
std::vector<uchar> mat_to_vector(const cv::Mat& img);
cv::Mat vector_to_mat(const std::vector<uchar>& img_vec);

// Function to extract sub-images from the vector representation of the image
std::vector<std::vector<uchar>> extract_sub_images_from_vector(const std::vector<uchar>& img_vec, const std::vector<int>& black_indices);

#endif // NETWORK_INIT_H
