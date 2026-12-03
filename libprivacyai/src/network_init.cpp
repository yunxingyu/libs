#include "privacyai/network_init.h"
#include "privacyai/model_config.h"
#include "privacyai/npulib.h"

#include <algorithm> // for std::find
#include <cstddef>
#include <cstdint>
#include <iostream>  // for std::cerr
#include <limits>
#include <mutex>
#include <opencv2/highgui.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <utility>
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

namespace {

constexpr uint16_t kPcl2Version = 2;
constexpr uint32_t kPcl2SplitJpgFlag = 1u << 0;
constexpr uint32_t kMaxPcl2JpgCount = 16;
constexpr size_t kPcl2SanitizeJpgCount = 2;
constexpr uint32_t kMaxPcl2JpegBytes = 4u * 1024u * 1024u;
constexpr size_t kMaxPcl2PacketBytes = 640u * 544u * 3u * 4u; // perception shared-memory capacity
constexpr int kSubImageWidth = 320;
constexpr int kSubImageHeight = 272;
constexpr int kLegacyPaneCount = 9;

std::mutex g_privacy_inference_mutex;

#pragma pack(push, 1)
struct Pcl2Prefix {
    char magic[4];
    uint16_t version;
    uint16_t header_len;
    uint32_t flags;
    uint32_t reserved;
};

struct PerceiveHeadWire {
    uint8_t sys_count;
    uint8_t type;
    uint16_t padding;
    uint32_t len;
    uint64_t time_stamp;
};
#pragma pack(pop)

static_assert(sizeof(Pcl2Prefix) == 16, "unexpected PCL2 prefix size");
static_assert(sizeof(PerceiveHeadWire) == 16, "unexpected PerceiveHead size");

enum class Pcl2ParseResult {
    kNotPcl2,
    kSuccess,
    kError
};

struct Pcl2JpegSegment {
    size_t length_offset = 0;
    uint32_t length = 0;
};

struct Pcl2Layout {
    size_t body_offset = 0;
    std::vector<Pcl2JpegSegment> jpeg_segments;
    size_t tail_offset = 0;
};

bool has_pcl2_magic(const std::vector<uchar>& data, size_t offset)
{
    return offset <= data.size() && data.size() - offset >= 4 &&
           std::memcmp(data.data() + offset, "PCL2", 4) == 0;
}

bool read_u32(const std::vector<uchar>& data, size_t& offset, uint32_t& value)
{
    if (offset > data.size() || data.size() - offset < sizeof(value)) {
        return false;
    }
    std::memcpy(&value, data.data() + offset, sizeof(value));
    offset += sizeof(value);
    return true;
}

Pcl2ParseResult parse_pcl2_layout(const std::vector<uchar>& data,
                                   Pcl2Layout& layout, std::vector<cv::Mat>& images)
{
    size_t body_offset = 0;
    if (!has_pcl2_magic(data, 0)) {
        body_offset = sizeof(PerceiveHeadWire);
        if (!has_pcl2_magic(data, body_offset)) {
            return Pcl2ParseResult::kNotPcl2;
        }

        PerceiveHeadWire head{};
        std::memcpy(&head, data.data(), sizeof(head));
        if (head.len != data.size() - body_offset) {
            std::cerr << "[Error] Invalid PerceiveHead length for PCL2 payload: "
                      << head.len << ", actual body size: " << data.size() - body_offset << std::endl;
            return Pcl2ParseResult::kError;
        }
    }

    if (data.size() > kMaxPcl2PacketBytes ||
        data.size() - body_offset < sizeof(Pcl2Prefix)) {
        std::cerr << "[Error] Invalid PCL2 packet size." << std::endl;
        return Pcl2ParseResult::kError;
    }

    Pcl2Prefix prefix{};
    std::memcpy(&prefix, data.data() + body_offset, sizeof(prefix));
    if (std::memcmp(prefix.magic, "PCL2", 4) != 0 || prefix.version != kPcl2Version ||
        prefix.header_len < sizeof(Pcl2Prefix) ||
        prefix.header_len > data.size() - body_offset ||
        (prefix.flags & kPcl2SplitJpgFlag) == 0) {
        std::cerr << "[Error] Invalid PCL2 header." << std::endl;
        return Pcl2ParseResult::kError;
    }

    size_t offset = body_offset + prefix.header_len;
    uint32_t jpg_count = 0;
    if (!read_u32(data, offset, jpg_count) ||
        jpg_count < kPcl2SanitizeJpgCount || jpg_count > kMaxPcl2JpgCount) {
        std::cerr << "[Error] Invalid PCL2 jpg_count: " << jpg_count << std::endl;
        return Pcl2ParseResult::kError;
    }

    layout = {};
    layout.body_offset = body_offset;
    layout.jpeg_segments.reserve(jpg_count);
    images.clear();
    images.reserve(kPcl2SanitizeJpgCount);

    for (uint32_t i = 0; i < jpg_count; ++i) {
        const size_t length_offset = offset;
        uint32_t jpg_len = 0;
        if (!read_u32(data, offset, jpg_len) || jpg_len == 0 ||
            jpg_len > kMaxPcl2JpegBytes ||
            jpg_len > static_cast<uint32_t>(std::numeric_limits<int>::max()) ||
            offset > data.size() || jpg_len > data.size() - offset) {
            std::cerr << "[Error] Invalid PCL2 JPEG length at index " << i << std::endl;
            return Pcl2ParseResult::kError;
        }

        layout.jpeg_segments.push_back({length_offset, jpg_len});
        if (i < kPcl2SanitizeJpgCount) {
            cv::Mat encoded(1, static_cast<int>(jpg_len), CV_8UC1,
                            const_cast<uchar*>(data.data() + offset));
            cv::Mat image = cv::imdecode(encoded, cv::IMREAD_COLOR);
            if (image.empty() || image.type() != CV_8UC3 ||
                (!images.empty() && image.size() != images.front().size())) {
                std::cerr << "[Error] Invalid PCL2 image at index " << i << std::endl;
                return Pcl2ParseResult::kError;
            }
            images.push_back(std::move(image));
        }
        offset += jpg_len;
    }

    layout.tail_offset = offset;
    return Pcl2ParseResult::kSuccess;
}

bool encode_jpeg(const cv::Mat& image, std::vector<uchar>& encoded)
{
    const std::vector<int> params = {cv::IMWRITE_JPEG_QUALITY, 95};
    encoded.clear();
    return cv::imencode(".jpg", image, encoded, params) && !encoded.empty() &&
           encoded.size() <= kMaxPcl2JpegBytes &&
           encoded.size() <= std::numeric_limits<uint32_t>::max();
}

void append_u32(std::vector<uchar>& output, uint32_t value)
{
    const uchar* bytes = reinterpret_cast<const uchar*>(&value);
    output.insert(output.end(), bytes, bytes + sizeof(value));
}

bool append_range(std::vector<uchar>& output, const std::vector<uchar>& input,
                  size_t begin, size_t end)
{
    if (begin > end || end > input.size()) {
        return false;
    }
    output.insert(output.end(), input.begin() + begin, input.begin() + end);
    return true;
}

bool rebuild_pcl2_packet(const std::vector<uchar>& input, const Pcl2Layout& layout,
                         const std::vector<std::vector<uchar>>& sanitized_jpegs,
                         std::vector<uchar>& output)
{
    if (input.size() > kMaxPcl2PacketBytes ||
        sanitized_jpegs.size() != kPcl2SanitizeJpgCount ||
        layout.jpeg_segments.size() < sanitized_jpegs.size() ||
        layout.tail_offset > input.size()) {
        return false;
    }

    size_t rebuilt_size = input.size();
    for (size_t i = 0; i < sanitized_jpegs.size(); ++i) {
        const size_t old_size = layout.jpeg_segments[i].length;
        const size_t new_size = sanitized_jpegs[i].size();
        if (old_size > rebuilt_size) {
            return false;
        }
        rebuilt_size -= old_size;
        if (new_size > kMaxPcl2PacketBytes - rebuilt_size) {
            return false;
        }
        rebuilt_size += new_size;
    }
    if (rebuilt_size > kMaxPcl2PacketBytes || rebuilt_size < layout.body_offset ||
        rebuilt_size - layout.body_offset > std::numeric_limits<uint32_t>::max()) {
        return false;
    }

    output.clear();
    output.reserve(rebuilt_size);
    if (!append_range(output, input, 0, layout.jpeg_segments.front().length_offset)) {
        return false;
    }

    for (size_t i = 0; i < layout.jpeg_segments.size(); ++i) {
        const Pcl2JpegSegment& segment = layout.jpeg_segments[i];
        if (i < sanitized_jpegs.size()) {
            append_u32(output, static_cast<uint32_t>(sanitized_jpegs[i].size()));
            output.insert(output.end(), sanitized_jpegs[i].begin(), sanitized_jpegs[i].end());
        } else if (!append_range(output, input, segment.length_offset,
                                 segment.length_offset + sizeof(uint32_t) + segment.length)) {
            return false;
        }
    }

    if (!append_range(output, input, layout.tail_offset, input.size()) ||
        output.size() != rebuilt_size) {
        output.clear();
        return false;
    }

    if (layout.body_offset == sizeof(PerceiveHeadWire)) {
        const uint32_t body_size = static_cast<uint32_t>(output.size() - layout.body_offset);
        std::memcpy(output.data() + offsetof(PerceiveHeadWire, len), &body_size, sizeof(body_size));
    }
    return true;
}

std::vector<cv::Mat> extract_legacy_sub_images(const std::vector<uchar>& img_vec,
                                               const std::vector<int>& black_indices,
                                               cv::Mat& ori_img)
{
    size_t offset = 0;
    uint32_t len_jpg = 0;
    if (!read_u32(img_vec, offset, len_jpg)) {
        std::cerr << "[Error] img_vec is too small to contain jpg length." << std::endl;
        return {};
    }
    if (len_jpg == 0 || len_jpg > static_cast<uint32_t>(std::numeric_limits<int>::max()) ||
        offset > img_vec.size() || len_jpg > img_vec.size() - offset) {
        std::cerr << "[Error] Out of bounds! Parsed len_jpg: " << len_jpg
                  << ", but remaining img_vec size is only: " << img_vec.size() - offset << std::endl;
        return {};
    }

    cv::Mat encoded(1, static_cast<int>(len_jpg), CV_8UC1,
                    const_cast<uchar*>(img_vec.data() + offset));
    cv::Mat img = cv::imdecode(encoded, cv::IMREAD_COLOR);
    if (img.empty()) {
        std::cerr << "[Error] Can not decode image from pure jpg vector. Check if data is corrupted." << std::endl;
        return {};
    }
    if (img.rows < kSubImageHeight || img.cols < kLegacyPaneCount * kSubImageWidth) {
        std::cerr << "[Error] Legacy mosaic size is too small: "
                  << img.cols << "x" << img.rows << std::endl;
        return {};
    }

    ori_img = img.clone();
    std::vector<cv::Mat> sub_images;
    sub_images.reserve(black_indices.size());
    for (int idx : black_indices) {
        const int x_start = (idx - 1) * kSubImageWidth;
        if (idx <= 0 || x_start + kSubImageWidth > img.cols) {
            std::cerr << "[Error] ROI out of bounds for idx: " << idx << std::endl;
            return {};
        }
        sub_images.push_back(img(cv::Rect(x_start, 0, kSubImageWidth, kSubImageHeight)).clone());
    }
    return sub_images;
}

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

    bool runOnSingleImage(const cv::Mat& image, cv::Mat& result, std::vector<Object>& objects) {
        char temp_path[] = "/tmp/privacyai_XXXXXX.jpg";
        const int temp_fd = mkstemps(temp_path, 4);
        if (temp_fd < 0) {
            std::cerr << "[Error] Failed to create temporary privacy image." << std::endl;
            return false;
        }
        close(temp_fd);
        const std::string temp_img = temp_path;
        if (!cv::imwrite(temp_img, image)) {
            remove(temp_img.c_str());
            std::cerr << "[Error] Failed to write temporary privacy image." << std::endl;
            return false;
        }

        objects.clear();
        if (yolov5_preprocess_no_copy(temp_img.c_str(), input_buffer_ptr_, input_buffer_size_) != 0 ||
            yolov5_->network_input_output_set() != 0 ||
            yolov5_->network_run() != 0) {
            remove(temp_img.c_str());
            std::cerr << "[Error] YOLOv5 inference failed." << std::endl;
            return false;
        }

        yolov5_->get_output(output_data_);
        const int postprocess_result =
            yolov5_postprocess(temp_img.c_str(), output_data_, result, objects);
        remove(temp_img.c_str());
        return postprocess_result == 0 && !result.empty();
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
            cv::Mat sub_result;
            if (!runOnSingleImage(sub_images[i], sub_result, objects)) {
                return false;
            }
            std::printf("runOnSubImages yolov5_postprocess done. \n");
            std::printf("objects size: %d \n", int(objects.size()));

            if (!objects.empty()) {
                objects_all.insert(objects_all.end(), objects.begin(), objects.end());
            }
            result_images[black_indices[i] - 1] = sub_result.clone();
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

    bool runOnImages(const std::vector<cv::Mat>& images,
                     std::vector<std::vector<uchar>>& encoded_images) {
        if (!initialized_ || images.size() != kPcl2SanitizeJpgCount) {
            return false;
        }

        encoded_images.clear();
        encoded_images.resize(kPcl2SanitizeJpgCount);
        for (size_t i = 0; i < images.size(); ++i) {
            cv::Mat result;
            std::vector<Object> objects;
            if (!runOnSingleImage(images[i], result, objects) ||
                !encode_jpeg(result, encoded_images[i])) {
                std::cerr << "[Error] Failed to process PCL2 image at index " << i << std::endl;
                return false;
            }
        }
        return true;
    }

    std::vector<uint8_t> runOnImageData(const std::vector<uint8_t>& img_vec) {
        if (img_vec.empty()) {
            std::cerr << "[Error] Input image data is empty.\n";
            return {};
        }
        if (!isInitialized()) {
            std::cerr << "Failed to initialize YOLOv5 network.\n";
            return {};
        }

        std::lock_guard<std::mutex> inference_lock(g_privacy_inference_mutex);
        Pcl2Layout layout;
        std::vector<cv::Mat> images;
        const Pcl2ParseResult parse_result = parse_pcl2_layout(img_vec, layout, images);
        if (parse_result == Pcl2ParseResult::kError) {
            return {};
        }
        if (parse_result == Pcl2ParseResult::kSuccess) {
            std::vector<std::vector<uchar>> sanitized_jpegs;
            if (!runOnImages(images, sanitized_jpegs)) {
                std::cerr << "[Error] YOLOv5 PCL2 image processing failed.\n";
                return {};
            }

            std::vector<uchar> rebuilt_packet;
            if (!rebuild_pcl2_packet(img_vec, layout, sanitized_jpegs, rebuilt_packet)) {
                std::cerr << "[Error] Failed to rebuild PCL2 packet.\n";
                return {};
            }
            return rebuilt_packet;
        }

        const std::vector<int> black_indices = {1, 2, 3, 4};
        cv::Mat ori_mat;
        std::vector<cv::Mat> sub_images =
            extract_legacy_sub_images(img_vec, black_indices, ori_mat);
        if (sub_images.empty()) {
            std::cerr << "[Error] Failed to extract legacy sub-images.\n";
            return {};
        }

        cv::Mat final_result_data;
        if (!runOnSubImages(sub_images, black_indices, ori_mat, final_result_data)) {
            std::cerr << "[Error] YOLOv5 legacy processing failed.\n";
            return {};
        }
        return mat_to_vector(final_result_data);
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