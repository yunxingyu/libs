/**
 * @file file_stream.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-26
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */
#ifndef LDCV_FILE_STREAM_H_
#define LDCV_FILE_STREAM_H_

#include <string>

#include "Mat.h"

namespace LDCV {

/**
 * @brief 读单通道图片
 *
 * @param filename 图片文件路径
 * @return Mat  图片数据矩阵
 */
Mat imread(const std::string &filename);

/**
 * @brief 写单通道图片
 *
 * @param filename 图片文件路径
 * @param img 图片数据矩阵
 * @return true 保存图片成功
 * @return false 保存图片失败
 */
bool imwrite(const std::string &filename, const Mat &img);
}   // namespace LDCV

#endif   // LDCV_FILE_STREAM_H_

