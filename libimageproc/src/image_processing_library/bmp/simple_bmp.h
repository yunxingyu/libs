/**
 * @file simple_bmp.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2021-09-29
 * 
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 * 
 */
#ifndef _LDCV_SIMPLE_BMP_H_
#define _LDCV_SIMPLE_BMP_H_

#include <string.h>
#include <stdint.h>
#include <stdio.h>

#include <fstream>
#include <vector>

// BMP structure infomation : http://www.cnblogs.com/xiekeli/archive/2012/05/09/2491191.html

#pragma pack(1)   // For MSVC,disable struct Pack,or short will take 32bit mem as int32_t
typedef struct {
    uint16_t bfType      = 0x4d42;   // 文件标识
    uint32_t bfSize      = 0;        // 图位文件大小,以字节为单位
    uint16_t bfReserved1 = 0;        // 图位文件保留字1
    uint16_t bfReserved2 = 0;        // 图位文件保留字1
    uint32_t bfOffBits   = 1078;     // 文件开始到图位数据的偏移量,以字节为单位
} ClBitMapFileHeader;

typedef struct {
    uint32_t biSize   = 0x28;   // 图像描述信息块的大小，常为28H
    int32_t biWidth   = 0;      // 图像宽度（以像素为单位）
    int32_t biHeight  = 0;      // 图像高度（以像素为单位）
    uint16_t biPlanes = 1;      // 图像的plane总数（恒为1）

    // 记录颜色的位数取值有1（单色），4（16色），8（256色），16（64K色，高彩色），24（16M色，真彩色），32（4096M色，增强型真彩色）
    // 当biBitCount=1时，8个像素占1个字节;
    // 当biBitCount=4时，2个像素占1个字节;
    // 当biBitCount=8时，1个像素占1个字节;
    // 当biBitCount=24时,1个像素占3个字节;
    uint16_t biBitCount = 8;

    // 压缩说明：有0（不压缩），1（RLE 8，8位RLE压缩），2（RLE ),4(4位RLE压缩)，3（Bitfields，位域存放）
    uint32_t biCompression  = 0;
    uint32_t biSizeImage    = 0;   // 图像区数据的大少[数值=（≥位图宽度的最小的4的倍数）×位图高度×每个像素字节数]
    int32_t biXPelsPerMeter = 0;   // 水平每米有多少像素，在设备无关位图中，填写00H
    int32_t biYPelsPerMeter = 0;   // 垂直每米有多少像素，在设备无关位图中，填写00H
    uint32_t biClrUsed      = 0;   // 此图像所用的颜色数，不用，固定为0
    uint32_t biClrImportant = 0;   // 重要颜色数，不用，为0
} ClBitMapInfoHeader;

typedef struct {
    uint8_t rgbBlue;
    uint8_t rgbGreen;
    uint8_t rgbRed;
    uint8_t rgbReserved;
} ClrgbMap;

class ClImgBMP {
 public:
    inline bool LoadImage(const char *path, int &cols, int &rows, std::vector<uint8_t> &imgData);
    inline bool SaveImage(const char *path, uint8_t *img, int w, int h);
};
#pragma pack()   // reset to default

bool ClImgBMP::LoadImage(const char *path, int &cols, int &rows, std::vector<uint8_t> &imgData) {
    std::ifstream ifs;
    ifs.open(path, std::ios_base::in | std::ios_base::binary);

    if (!ifs.is_open()) {
        return false;
    }

    ClBitMapFileHeader bmpFileHeaderData;
    ClBitMapInfoHeader bmpInfoHeaderData;
    ClrgbMap colorMap[256];

    // Processing
    ifs.read(reinterpret_cast<char *>(&bmpFileHeaderData), sizeof(ClBitMapFileHeader));
    // Check is it an RGB file
    if (bmpFileHeaderData.bfType == 0x4D42) {
        std::vector<uint8_t> tmpdata;

        // Get Channel num of a pixel
        int channels = 0;
        ifs.read(reinterpret_cast<char *>(&bmpInfoHeaderData), sizeof(ClBitMapInfoHeader));
           // grayscale format
        if (bmpInfoHeaderData.biBitCount == 8) {
            channels = 1;
            ifs.read(reinterpret_cast<char *>(&colorMap), sizeof(ClrgbMap) * 256);
        // RGB format
        } else if (bmpInfoHeaderData.biBitCount == 24) {
            channels = 3;
        }
        // Get offset of every scanline,length(scanline)=length(pixel)+offset
        int offset     = 0;
        int linelength = bmpInfoHeaderData.biWidth * channels;
        offset         = linelength % 4;
        if (offset > 0) {
            offset = 4 - offset;
        }
        // Read Pixel
        uint8_t pixVal;
        for (int i = 0; i < bmpInfoHeaderData.biHeight; i++) {
            for (int j = 0; j < linelength; j++) {
                ifs.read(reinterpret_cast<char *>(&pixVal), sizeof(uint8_t));
                tmpdata.push_back(pixVal);
            }
            for (int k = 0; k < offset; k++) {
                ifs.read(reinterpret_cast<char *>(&pixVal), sizeof(uint8_t));
            }
        }

        // swap y
        std::vector<uint8_t>().swap(imgData);
        imgData.resize(tmpdata.size());
        for (int y = 0; y < bmpInfoHeaderData.biHeight; y++) {
            memcpy(&imgData[(bmpInfoHeaderData.biHeight - y - 1) * bmpInfoHeaderData.biWidth * channels],
                   &tmpdata[y * bmpInfoHeaderData.biWidth * channels], bmpInfoHeaderData.biWidth * channels);
        }

    } else {
        return false;
    }

    cols = bmpInfoHeaderData.biWidth;
    rows = bmpInfoHeaderData.biHeight;
    ifs.close();
    return true;
}

bool ClImgBMP::SaveImage(const char *path, uint8_t *data, int w, int h) {
    std::ofstream ofs;
    ofs.open(path, std::ios_base::out | std::ios_base::binary);

    if (!ofs.is_open()) {
        return 0;
    }

    ClBitMapFileHeader bmpFileHeaderData;
    ClBitMapInfoHeader bmpInfoHeaderData;
    ClrgbMap colorMap[256];

    bmpInfoHeaderData.biBitCount  = 8;
    bmpInfoHeaderData.biWidth     = w;
    bmpInfoHeaderData.biHeight    = h;
    bmpInfoHeaderData.biPlanes    = 1;
    bmpInfoHeaderData.biSizeImage = 0;

    // 对齐长度
    int alinLen = (w / 4) * 4 + ((w % 4) == 0 ? 0 : 4);
    bmpFileHeaderData.bfSize =
            sizeof(ClBitMapFileHeader) + sizeof(ClBitMapInfoHeader) + sizeof(ClrgbMap) * 256 + alinLen * h;

    // Processing
    ofs.write(reinterpret_cast<char *>(&bmpFileHeaderData), sizeof(ClBitMapFileHeader));
    ofs.write(reinterpret_cast<char *>(&bmpInfoHeaderData), sizeof(ClBitMapInfoHeader));

    // Get Channel num of a pixel
    int channels = 0;
    if (bmpInfoHeaderData.biBitCount == 8) {
        channels = 1;
        for (size_t i = 0; i < 256; i++) {
            colorMap[i].rgbBlue     = i;
            colorMap[i].rgbGreen    = i;
            colorMap[i].rgbRed      = i;
            colorMap[i].rgbReserved = 0;
        }
        ofs.write(reinterpret_cast<char *>(&colorMap), sizeof(ClrgbMap) * 256);
    } else if (bmpInfoHeaderData.biBitCount == 24) {
        channels = 3;
    }
    // Get offset of every scanline,length(scanline)=length(pixel)+offset
    int offset     = 0;
    int linelength = bmpInfoHeaderData.biWidth * channels;
    offset         = (channels * bmpInfoHeaderData.biWidth) % 4;
    if (offset > 0) {
        offset = 4 - offset;
    }

    // Write Pixel
    for (int i = 0; i < h; i++) {
        // 反向保存
        ofs.write(reinterpret_cast<char *>(&data[(h - i - 1) * w]), sizeof(uint8_t) * linelength);

        // 对齐
        uint8_t pixVal = 0;
        for (int k = 0; k < offset; k++) {
            ofs.write(reinterpret_cast<char *>(&pixVal), sizeof(uint8_t));
        }
    }

    ofs.close();
    return true;
}

#endif   // _LDCV_SIMPLE_BMP_H_