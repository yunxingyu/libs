#include "privacyai/network_init.h"
#include "privacyai/model_config.h"
#include "privacyai/npulib.h"

#include <algorithm> // for std::find
#include <iostream>  // for std::cerr
#include <opencv2/highgui.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <vector>

#include <opencv2/core/core.hpp>
using uchar = uint8_t;
extern int yolov5_preprocess_no_copy(const char *imagepath, void *buff_ptr, unsigned int buff_size);
extern int yolov5_postprocess(const char *imagepath, float **output, cv::Mat &out_image,std::vector<Object>& objects);
// Utility functions for conversion between cv::Mat and std::vector<uchar>
std::vector<uchar> mat_to_vector(const cv::Mat &img);
// cv::Mat vector_to_mat(const std::vector<uchar> &img_vec);



std::vector<uchar> mat_to_vector(const cv::Mat &img) {
    std::vector<uchar> buf;
    std::vector<int> params = {cv::IMWRITE_JPEG_QUALITY, 95};
    cv::imencode(".jpg", img, buf, params);
    return buf;
}

// cv::Mat vector_to_mat(const std::vector<uchar> &img_vec) {
//     return cv::imdecode(img_vec, cv::IMREAD_COLOR);
// }

// Function to extract sub-images from the vector representation of the image
std::vector<cv::Mat> extract_sub_images_from_vector(const std::vector<uchar>& img_vec, const std::vector<int>& black_indices, cv::Mat& ori_img) {

    uint32_t offset = 0; 

    // 安全检查 1：确保长度足够读出 4 字节的 len_jpg
    if (offset + 4 > img_vec.size()) {
        std::cerr << "[Error] img_vec is too small to contain jpg length." << std::endl;
        return {};
    }

    // 读取 4 字节的 JPG 长度
    uint32_t len_jpg = 0;
    std::memcpy(&len_jpg, img_vec.data() + offset, 4);
    offset += 4;

    // 安全检查 2：确保存储的 jpg 长度没有越界
    if (offset + len_jpg > img_vec.size()) {
        std::cerr << "[Error] Out of bounds! Parsed len_jpg: " << len_jpg 
                  << ", but remaining img_vec size is only: " << img_vec.size() - offset << std::endl;
        return {};
    }

    // 利用 std::vector 的迭代器，快速提取纯正的 JPG 字节流
    std::vector<uchar> pure_jpg_vec(img_vec.begin() + offset, img_vec.begin() + offset + len_jpg);


    cv::Mat img = cv::imdecode(pure_jpg_vec, cv::IMREAD_COLOR);

    ori_img = img.clone(); // 将原始图像保存到 ori_img 输出参数中

    if (img.empty()) {
        std::cerr << "[Error] Can not decode image from pure jpg vector. Check if data is corrupted." << std::endl;
        return {};
    }

    const int sub_width = 320;
    const int sub_height = 272;

    std::vector<cv::Mat> sub_images;

    for (int idx : black_indices) {
        int x_start = (idx - 1) * sub_width;
        if (x_start >= 0 && x_start + sub_width <= img.cols) {
            cv::Rect roi(x_start, 0, sub_width, sub_height);
            sub_images.push_back(img(roi).clone());
        } else {
            std::cerr << "[Warning] ROI out of bounds for idx: " << idx << std::endl;
        }
    }

    return sub_images;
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

    bool runOnSubImages(const std::vector<cv::Mat>& sub_images,
                                    const std::vector<int>& black_indices,
                                    cv::Mat& ori_img,
                                    cv::Mat& final_result
                                ) {
        if (!initialized_ || sub_images.empty()) return false;

        std::vector<cv::Mat> result_images(9);

        std::vector<Object> objects;
        std::vector<Object> objects_all;
        objects_all.clear();

        for (size_t i = 0; i < sub_images.size(); ++i) {
            std::string temp_img = "temp_sub_image.jpg";
            cv::imwrite(temp_img, sub_images[i]);

            // std::cout << "Preprocessing sub-image " << i << "...\n";
            yolov5_preprocess_no_copy(temp_img.c_str(), input_buffer_ptr_, input_buffer_size_);
            // std::cout << "Preprocessing done for sub-image " << i << ".\n";

            if (yolov5_->network_input_output_set() != 0 ||
                yolov5_->network_run() != 0) {
                std::cout << "Error in YOLOv5 network input/output setup or run.\n";
                return false;
            }

            yolov5_->get_output(output_data_);
            
            cv::Mat sub_result;
            // std::cout << "Postprocessing sub-image " << i << "...\n";
            yolov5_postprocess(temp_img.c_str(), output_data_, sub_result , objects);
            std::printf("runOnSubImages yolov5_postprocess done. \n");
            std::printf("objects size: %d \n", int(objects.size()));

            if(objects.size()>0){
                objects_all.insert(objects_all.end(),objects.begin(),objects.end());
                objects.clear();
            }
            // std::cout << "Postprocessing done for sub-image " << i << ".\n";

            result_images[black_indices[i] - 1] = sub_result.clone();
            remove(temp_img.c_str());
        }

        if(objects_all.size()>0){
            std::printf("come to draw the objects_all in runOnSubImages\n");
            //把objects_all里的矩形以填充黑色的矩形的形式画到前三张图中
            for(size_t i=0;i<3 && i<result_images.size();i++){
                if(result_images[i].empty()) continue;
                for(auto &obj:objects_all){
                    cv::rectangle(result_images[i], obj.rect, cv::Scalar(0,0,0), -1);
                }
            }
            objects = objects_all;
            objects_all.clear();
        }

        // 合成最终图像
        cv::Mat origin = ori_img;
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

        // std::cout << "Concatenating final parts...\n";
        cv::hconcat(final_parts, final_result);
        // std::cout << "Concatenation done. Final result ready.\n";

        return true;
    }


    // Updated function signature to accept std::vector<uchar> for sub-image data and final result
    std::vector<uint8_t> runOnImageData(std::vector<uint8_t> img_vec) {
        // 1. Check if input image data is empty
        if (img_vec.empty()) {
            std::cerr << "[Error] Input image data is empty.\n";
            return {};
        }

        // // 测试输入的图像数据是否能正确解码
        // std::cerr << "can not : img_vec.data and img_vec.size() " << img_vec.data() << "  " << img_vec.size() << std::endl;

        // 2. Define black indices for sub-image extraction (adjust as needed)
        std::vector<int> black_indices = {1, 2, 3, 4};

        cv::Mat ori_mat;
        // 3. Extract sub-images from the original image
        std::vector<cv::Mat> sub_images = extract_sub_images_from_vector(img_vec, black_indices,ori_mat);
        if (sub_images.empty()) {
            std::cerr << "[Error] Failed to extract sub-images.\n";
            return {};
        }

       
        if (!isInitialized()) {
            std::cerr << "Failed to initialize YOLOv5 network.\n";
            return {};
        }

        // 5. Run inference on sub-images
        cv::Mat final_result_data;

        if (!runOnSubImages(sub_images, black_indices, ori_mat, final_result_data)) {
            std::cerr << "[Error] YOLOv5 processing failed.\n";
            return {};
        }
        // cv::imwrite("runOnSubImages_output.jpg", final_result_data);
        // 6. Return the processed image data
        std::vector<uint8_t> final_output =  mat_to_vector(final_result_data);

        return final_output;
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