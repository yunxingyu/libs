/**
 * @file erode_dilate.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#include "erode_dilate.h"

#include <stdio.h>
#include <string.h>

namespace LDCV {

void erode(uint8_t* data, const int w, const int h, const int operate_size) {
    uint8_t* copy_data = new uint8_t[w * h];
    memcpy(copy_data, data, w * h);
    for (int j = 0; j < h; j++) {
        uint8_t* pt = copy_data + j * w;
        for (int i = 0; i < w; i++) {
            if (*(pt + i) == 0) {
                for (int m = j - operate_size; m <= j + operate_size; m++) {
                    if (m >= 0 && m < h) {
                        for (int n = i - operate_size; n <= i + operate_size; n++) {
                            if (n >= 0 && n < w) {
                                data[m * w + n] = 0;
                            }
                        }
                    }
                }
            }
        }
    }
    delete[] copy_data;
}

void dilate(uint8_t* data, const int w, const int h, const int operate_size) {
    uint8_t* copy_data = new uint8_t[w * h];
    memcpy(copy_data, data, w * h);
    for (int j = 0; j < h; j++) {
        uint8_t* pt = copy_data + j * w;
        for (int i = 0; i < w; i++) {
            if (*(pt + i) == 255) {
                for (int m = j - operate_size; m <= j + operate_size; m++) {
                    if (m >= 0 && m < h) {
                        for (int n = i - operate_size; n <= i + operate_size; n++) {
                            if (n >= 0 && n < w) {
                                data[m * w + n] = 255;
                            }
                        }
                    }
                }
            }
        }
    }
    delete[] copy_data;
}

}   // namespace LDCV
