/**
 * @file file_stream.cpp
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-26
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */
#include "file_stream.h"

#include "./bmp/simple_bmp.h"

namespace LDCV {

// 判断是否以xxx 为后缀
bool has_suffix(const std::string &str, const std::string &suffix) {
    return str.size() >= suffix.size() && str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// 只能保存与读写单通道图片
Mat imread(const std::string &filename) {
    if (has_suffix(filename, std::string(".bmp"))) {
        int cols = 0;
        int rows = 0;
        std::vector<uint8_t> img_data;
        ClImgBMP bmp_file;
        if (bmp_file.LoadImage(filename.c_str(), cols, rows, img_data)) {
            return Mat(rows, cols, &img_data[0]).clone();
        }
    } else {
        // 保存为自定义格式
    }

    return Mat();
}

// 只能保存与读写单通道图片
bool imwrite(const std::string &filename, const Mat &img) {
    // 保存bmp
    if (has_suffix(filename, std::string(".bmp"))) {
        ClImgBMP bmp_file;
        bmp_file.SaveImage(filename.c_str(), img.data, img.cols, img.rows);
        return true;
    } else {
        // 保存为自定义格式
    }
    return false;
}

}   // namespace LDCV
