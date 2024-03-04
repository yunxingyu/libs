/**
 * @file map_param.h
 * @author TanHuan (th@ldrobot.com)
 * @brief
 * @version 0.1
 * @date 2022-03-10
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <inttypes.h>
#include <cmath>

#include "map_def.h"

#pragma pack(push, 1)

class MapParam {
 public:
    MapParam(int w, int h, float r, float x_min, float y_min);
    MapParam(float x_min, float y_min, int w, int h);
    MapParam(const MapParam& copy);
   
    MapParam();
    ~MapParam();
    MapParam& operator= (const MapParam &map_param);

    int x2idx(float x) const;
    int y2idx(float y) const;

    float idx2x(unsigned int cx) const;
    float idy2y(unsigned int cy) const;

    uint64_t GetId() const;
    void SetId(uint64_t id);

 public:
    int width_;
    int height_;
    float resolution_;
    float x_min_;
    float y_min_;

 private:
    uint64_t id_;
};

#pragma pack(pop)
