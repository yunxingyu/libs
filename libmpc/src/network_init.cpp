#include "network_init.h"
#include <stdio.h>
#include "network_init.h"
#include "npulib.h"
#include "model_config.h"
#include <opencv2/highgui/highgui.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern int yolov5_preprocess_no_copy(const char* imagepath, void* buff_ptr, unsigned int buff_size);
extern int yolov5_postprocess(const char *imagepath, float **output, cv::Mat &out_image);

Yolov5Network::Yolov5Network(const char* model_path, unsigned int malloc_mbyte) {
    initialized_ = false;

    static NpuUint npu_uint;
    if (npu_uint.npu_init() != 0) return;

    yolov5_ = new NetworkItem();
    unsigned int network_id = 0;

    if (yolov5_->network_create(model_path, network_id) != 0 ||
        yolov5_->network_prepare() != 0) {
        delete yolov5_;
        yolov5_ = nullptr;
        return;
    }

    output_cnt_ = yolov5_->get_output_cnt();
    output_data_ = new float*[output_cnt_]();
    for (unsigned int i = 0; i < output_cnt_; ++i) {
        output_data_[i] = new float[yolov5_->m_output_data_len[i]];
    }

    yolov5_->get_network_input_buff_info(0, &input_buffer_ptr_, &input_buffer_size_);
    initialized_ = true;
}

Yolov5Network::~Yolov5Network() {
    if (initialized_) {
        yolov5_->network_finish();
        yolov5_->network_destroy();

        for (unsigned int i = 0; i < output_cnt_; ++i) {
            delete[] output_data_[i];
        }
        delete[] output_data_;
    }

    if (yolov5_) {
        delete yolov5_;
    }
}

bool Yolov5Network::isInitialized() const {
    return initialized_;
}

bool Yolov5Network::runOnSubImages(const std::vector<cv::Mat>& sub_images,
                                   const std::vector<int>& black_indices,
                                   const char* original_image_path,
                                   cv::Mat& final_result) {
    if (!initialized_ || sub_images.empty()) return false;

    std::vector<cv::Mat> result_images(9);

    for (size_t i = 0; i < sub_images.size(); ++i) {
        std::string temp_img = "temp_sub_image.jpg";
        cv::imwrite(temp_img, sub_images[i]);

        yolov5_preprocess_no_copy(temp_img.c_str(), input_buffer_ptr_, input_buffer_size_);

        if (yolov5_->network_input_output_set() != 0 ||
            yolov5_->network_run() != 0) {
            return false;
        }

        yolov5_->get_output(output_data_);

        cv::Mat sub_result;
        yolov5_postprocess(temp_img.c_str(), output_data_, sub_result);

        result_images[black_indices[i] - 1] = sub_result.clone();
        remove(temp_img.c_str());
    }

    // 合成最终图像
    cv::Mat origin = cv::imread(original_image_path);
    if (origin.empty()) return false;

    std::vector<cv::Mat> final_parts(9);
    for (int i = 0; i < 9; ++i) {
        if (std::find(black_indices.begin(), black_indices.end(), i + 1) != black_indices.end()) {
            final_parts[i] = result_images[i].clone();
        } else {
            cv::Rect roi(i * 320, 0, 320, 272);
            final_parts[i] = origin(roi).clone();
        }
    }

    cv::hconcat(final_parts, final_result);
    return true;
}
