#include "network_init.h"
#include "model_config.h"
#include "npulib.h"

#include <algorithm> // for std::find
#include <iostream>  // for std::cerr
#include <opencv2/highgui/highgui.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <vector>

#include <opencv2/core/core.hpp>
using uchar = uint8_t;
extern int yolov5_preprocess_no_copy(const char *imagepath, void *buff_ptr, unsigned int buff_size);
extern int yolov5_postprocess(const char *imagepath, float **output, std::vector<uchar> &out_image);
// Utility functions for conversion between cv::Mat and std::vector<uchar>
std::vector<uchar> mat_to_vector(const cv::Mat &img);
cv::Mat vector_to_mat(const std::vector<uchar> &img_vec);

// Function to extract sub-images from the vector representation of the image
std::vector<std::vector<uchar>> extract_sub_images_from_vector(const std::vector<uchar> &img_vec, const std::vector<int> &black_indices);


std::vector<uchar> mat_to_vector(const cv::Mat &img) {
    std::vector<uchar> buf;
    std::vector<int> params = {cv::IMWRITE_JPEG_QUALITY, 95};
    cv::imencode(".jpg", img, buf, params);
    return buf;
}

cv::Mat vector_to_mat(const std::vector<uchar> &img_vec) {
    return cv::imdecode(img_vec, cv::IMREAD_COLOR);
}

std::vector<std::vector<uchar>> extract_sub_images_from_vector(const std::vector<uchar> &img_vec, const std::vector<int> &black_indices) {
    cv::Mat img = cv::imdecode(img_vec, cv::IMREAD_COLOR);

    if (img.empty()) {
        std::cerr << "[Error] Cannot decode image from vector" << std::endl;
        return {};
    }

    const int sub_width = 320;
    const int sub_height = 272;

    std::vector<std::vector<uchar>> sub_images_bytes;
    for (int idx : black_indices) {
        int x_start = (idx - 1) * sub_width;
        if (x_start >= 0 && x_start + sub_width <= img.cols) {
            cv::Rect roi(x_start, 0, sub_width, sub_height);
            cv::Mat sub_img = img(roi).clone();

            // Convert the sub-image to a byte vector
            std::vector<uchar> sub_img_bytes;
            cv::imencode(".jpg", sub_img, sub_img_bytes); // or another format like ".png"
            sub_images_bytes.push_back(sub_img_bytes);
        }
    }

    return sub_images_bytes;
}

class Yolov5Network::Impl {
public:
    Impl(std::string model_path, unsigned int malloc_mbyte) {
        initialized_ = false;

        static NpuUint npu_uint;
        if (npu_uint.npu_init() != 0) return;

        yolov5_ = new NetworkItem();
        unsigned int network_id = 0;

        if (yolov5_->network_create((char *)model_path.c_str(), network_id) != 0 ||
            yolov5_->network_prepare() != 0) {
            delete yolov5_;
            yolov5_ = nullptr;
            return;
        }

        output_cnt_ = yolov5_->get_output_cnt();
        output_data_ = new float *[output_cnt_]();
        for (unsigned int i = 0; i < output_cnt_; ++i) {
            output_data_[i] = new float[yolov5_->m_output_data_len[i]];
        }

        yolov5_->get_network_input_buff_info(0, &input_buffer_ptr_, &input_buffer_size_);
        initialized_ = true;
    }

    ~Impl() {
        if (initialized_) {
            yolov5_->network_finish();
            yolov5_->network_destroy();

            for (unsigned int i = 0; i < output_cnt_; ++i) {
                delete[] output_data_[i];
            }
            delete[] output_data_;
        }

        delete yolov5_;
    }
    bool isInitialized() const {
        return initialized_;
    }

    bool runOnSubImages(const std::vector<std::vector<uint8_t>> &sub_image_data,
                        const std::vector<int> &black_indices,
                        const std::vector<uint8_t> &original_image_data,
                        std::vector<uint8_t> &final_result_data) {
        if (!initialized_ || sub_image_data.empty()) return false;

        std::vector<std::vector<uchar>> result_images(9);

        for (size_t i = 0; i < sub_image_data.size(); ++i) {
            // Convert vector<uchar> to cv::Mat (from byte vector to image)
            cv::Mat sub_image = cv::imdecode(sub_image_data[i], cv::IMREAD_COLOR);
            if (sub_image.empty()) {
                return false;
            }

            // Process the image
            std::string temp_img = "temp_sub_image.jpg";
            cv::imwrite(temp_img, sub_image);
            yolov5_preprocess_no_copy(temp_img.c_str(), input_buffer_ptr_, input_buffer_size_);

            if (yolov5_->network_input_output_set() != 0 || yolov5_->network_run() != 0) {
                remove(temp_img.c_str());
                return false;
            }

            yolov5_->get_output(output_data_);

            std::vector<uchar> sub_result;
            yolov5_postprocess(temp_img.c_str(), output_data_, sub_result);

            result_images[black_indices[i] - 1] = sub_result;
            remove(temp_img.c_str());
        }

        // Convert the original image data to cv::Mat
        cv::Mat origin = cv::imdecode(original_image_data, cv::IMREAD_COLOR);
        if (origin.empty()) return false;

        std::vector<std::vector<uchar>> final_parts(9);
        for (int i = 0; i < 9; ++i) {
            if (std::find(black_indices.begin(), black_indices.end(), i + 1) != black_indices.end()) {
                final_parts[i] = result_images[i];
            } else {
                cv::Rect roi(i * 320, 0, 320, 272);
                cv::Mat part = origin(roi).clone();
                final_parts[i] = mat_to_vector(part);
            }
        }

        // Concatenate the result (back to cv::Mat before encoding)
        cv::Mat final_result;
        cv::hconcat(final_parts, final_result);

        // Convert the final result cv::Mat back to std::vector<uchar>
        cv::imencode(".jpg", final_result, final_result_data); // Encoding final result into a vector<uchar>

        return true;
    }

    // Updated function signature to accept std::vector<uchar> for sub-image data and final result
    std::vector<uint8_t> runOnImageData(std::vector<uint8_t> img_vec) {
        // 1. Check if input image data is empty
        if (img_vec.empty()) {
            std::cerr << "[Error] Input image data is empty.\n";
            return {};
        }

        // 2. Define black indices for sub-image extraction (adjust as needed)
        std::vector<int> black_indices = {1, 2, 4, 5};

        // 3. Extract sub-images from the original image
        std::vector<std::vector<uchar>> sub_images = extract_sub_images_from_vector(img_vec, black_indices);
        if (sub_images.empty()) {
            std::cerr << "[Error] Failed to extract sub-images.\n";
            return {};
        }

        Yolov5Network network("/oem/mowpack/ai_model/data_masking.nb");
        if (!network.isInitialized()) {
            std::cerr << "Failed to initialize YOLOv5 network.\n";
            return {};
        }

        // 5. Run inference on sub-images
        std::vector<uchar> final_result_data;
        if (!network.runOnSubImages(sub_images, black_indices, img_vec, final_result_data)) {
            std::cerr << "[Error] YOLOv5 processing failed.\n";
            return {};
        }

        // 6. Return the processed image data
        return final_result_data;
    }
    void *input_buffer_ptr_;
    unsigned int input_buffer_size_;
    float **output_data_;
    unsigned int output_cnt_;

    class NetworkItem *yolov5_;
    bool initialized_;
};

// 外部类
Yolov5Network::Yolov5Network(std::string model_path, unsigned int malloc_mbyte) : impl_(std::make_unique<Impl>(model_path, malloc_mbyte)) {}
Yolov5Network::~Yolov5Network() = default;
bool Yolov5Network::isInitialized() const {
    return impl_->isInitialized();
}
std::vector<uint8_t> Yolov5Network::runOnImageData(std::vector<uint8_t> img_vec) {
    return impl_->runOnImageData(img_vec);
}