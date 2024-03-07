/**
 * @file gtest_image_process.cpp
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-27
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */

#include <inttypes.h>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <opencv2/opencv.hpp>

#include "ldcv.h"

using cv::imwrite;
using cv::imread;

int main() {
    // while (true) {
    //    LDCV::Mat a(100, 100);
    //    LDCV::Mat c(100, 100);
    //    LDCV::Mat b = a;
    //    b = c;
    //    b = a.clone();
    //    int aaaa = 0;
    //}

    cv::Mat pic = imread("..//..//..//demo//test.bmp", 0);
    imwrite("OpencvGrap.bmp", pic);

    LDCV::Mat aa = LDCV::imread("OpencvGrap.bmp");
    cv::Mat aacv = cv::Mat(aa.rows, aa.cols, CV_8U, aa.data);

    LDCV::Mat mypic(pic.rows, pic.cols, pic.data);
    LDCV::imwrite("./aaa.bmp", mypic);

    return 0;
}
