/**
 * @file thin_image.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#include "thin_image.h"

namespace LDCV {

bool ThinStep(int mask_start_idx, std::vector<uint8_t*>& flag, uint8_t* dst, int width, int height) {
    // check idxs
    int check_idx_s1[3] = {(mask_start_idx - 1) % 8 + 1, (mask_start_idx + 1) % 8 + 1, (mask_start_idx + 3) % 8 + 1};
    int check_idx_s2[3] = {(mask_start_idx + 1) % 8 + 1, (mask_start_idx + 3) % 8 + 1, (mask_start_idx + 5) % 8 + 1};

    // thin step
    for (int i = 0; i < height; ++i) {
        uint8_t* p = &dst[i * width];
        for (int j = 0; j < width; ++j) {
            // mask
            //  p8 p1 p2
            //  p7 p0 p3
            //  p6 p5 p4
            uint8_t mask[9];
            mask[0] = p[j];
            if (mask[0] != 1)
                continue;
            mask[3]      = (j == width - 1) ? 0 : *(p + j + 1);
            mask[7]      = (j == 0) ? 0 : *(p + j - 1);
            mask[1]      = (i == 0) ? 0 : *(p - width + j);
            mask[2]      = (i == 0 || j == width - 1) ? 0 : *(p - width + j + 1);
            mask[8]      = (i == 0 || j == 0) ? 0 : *(p - width + j - 1);
            mask[4]      = (i == height - 1 || j == width - 1) ? 0 : *(p + width + j + 1);
            mask[5]      = (i == height - 1) ? 0 : *(p + width + j);
            mask[6]      = (i == height - 1 || j == 0) ? 0 : *(p + width + j - 1);
            int eightSum = mask[1] + mask[2] + mask[3] + mask[4] + mask[5] + mask[6] + mask[7] + mask[8];
            if (eightSum >= 2 && eightSum <= 6) {
                int ap = 0;
                if (mask[1] == 0 && mask[2] == 1)
                    ++ap;
                if (mask[2] == 0 && mask[3] == 1)
                    ++ap;
                if (mask[3] == 0 && mask[4] == 1)
                    ++ap;
                if (mask[4] == 0 && mask[5] == 1)
                    ++ap;
                if (mask[5] == 0 && mask[6] == 1)
                    ++ap;
                if (mask[6] == 0 && mask[7] == 1)
                    ++ap;
                if (mask[7] == 0 && mask[8] == 1)
                    ++ap;
                if (mask[8] == 0 && mask[1] == 1)
                    ++ap;

                // bool flag1 = mask[mask_start_idx]==0||mask][mask_start_idx+]
                if (ap == 1 && mask[check_idx_s1[0]] * mask[check_idx_s1[1]] * mask[check_idx_s1[2]] == 0 &&
                    mask[check_idx_s2[0]] * mask[check_idx_s2[1]] * mask[check_idx_s2[2]] == 0) {
                    // 标记
                    flag.push_back(p + j);
                }
            }
        }
    }

    // 将标记的点删除
    for (std::vector<uint8_t*>::iterator i = flag.begin(); i != flag.end(); ++i) {
        **i = 0;
    }

    // 直到没有点满足，算法结束
    if (flag.empty()) {
        return false;
    } else {
        std::vector<uint8_t*>().swap(flag);
    }
    return true;
}

void ThinImage(uint8_t* image, int width, int height, const int maxIterations) {
    int count = 0;   // 记录迭代次数

    // 处理一下 0 1图片
    for (int i = 0; i < width * height; i++) {
        if (image[i])
            image[i] = 1;
    }

    while (true) {
        count++;
        if (maxIterations != -1 && count > maxIterations)   // 限制次数并且迭代次数到达
            break;
        std::vector<uint8_t*> flag;   // 用于标记需要删除的点
        if (!ThinStep(3, flag, image, width, height)) {
            break;
        }
        if (!ThinStep(7, flag, image, width, height)) {
            break;
        }
    }
}

}   // namespace LDCV
