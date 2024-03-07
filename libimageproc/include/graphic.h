/**
 * @file graphic.h
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#ifndef LDCV_GRAPHIC_H_
#define LDCV_GRAPHIC_H_

#include <inttypes.h>

#include <vector>

#include "contour_finder.h"

namespace LDCV {

class Graphic {
 public:
    Graphic() {
        data_  = NULL;
        width_ = height_ = 0;
        channel_num_     = 1;
    }
    Graphic(uint8_t* data, int32_t w, int32_t h, int32_t channel_num = 1) {
        data_  = data;
        width_ = w, height_ = h;
        channel_num_ = channel_num;
    }
    /**
     * @brief 可选择实心是否 涂抹多边形
     * 
     * @param polygon_points 多边形轮廓点
     * @param color 涂抹的像素值
     * @param fill_flag 是否要实心涂抹
     */
    void DrawPolygon(const std::vector<PointI32>& polygon_points, uint8_t color, bool fill_flag);
    /**
     * @brief 实心涂抹多边形
     * 
     * @param polygon_points 多边形轮廓点
     * @param color 涂抹的像素值
     */
    void DrawHandleArea(const std::vector<PointI32>& polygon_points, uint8_t color);
    /**
     * @brief 画直线
     * 
     * @param pt1 直线的第一个点
     * @param pt2 直线的第二个点
     * @param color 涂抹的像素值
     */
    void DrawLine(PointI32 pt1, PointI32 pt2, uint8_t color);
    /**
     * @brief 画直线，只在像素值大于0的地方画
     * 
     * @param pt1 直线的第一个点
     * @param pt2 直线的第二个点
     * @param color 涂抹的像素值
     */
    void DrawHandleLine(PointI32 pt1, PointI32 pt2, uint8_t color);
    /**
     * @brief 画圆
     * 
     * @param center 涂抹的圆心
     * @param radius 涂抹的半径
     * @param color 涂抹的像素值
     * @param fill_flag 是否要实心涂抹
     */
    void DrawCircle(PointI32 center, int32_t radius, uint8_t color, bool fill_flag);
    /**
     * @brief Set the Graph object
     * 
     * @param data 输入的图像
     * @param w 输入图像的宽
     * @param h 输入图像的高
     * @param channel_num 通道数
     */
    void SetGraph(uint8_t* data, int32_t w, int32_t h, int32_t channel_num = 1);
    /**
     * @brief Get the Size object
     * 
     * @param x 图像的宽
     * @param y 图像的高
     * @return int32_t 图像面积
     */
    int32_t GetSize(int32_t* x, int32_t* y);

    /**
     * @brief 返回非零点个数
     *
     * @return int32_t 区域中像素值大于0的像素个数
     */
    int32_t GetArea();

 private:
    struct PolyEdge {
        PolyEdge() : y0(0), y1(0), x(0), dx(0), next(0) {}
        // PolyEdge(int _y0, int _y1, int _x, int _dx) : y0(_y0), y1(_y1), x(_x), dx(_dx) {}

        int y0, y1;
        int x, dx;
        PolyEdge* next;

        struct CmpEdges {
            bool operator()(const PolyEdge& e1, const PolyEdge& e2) {
                return e1.y0 - e2.y0 ? e1.y0 < e2.y0 : e1.x - e2.x ? e1.x < e2.x : e1.dx < e2.dx;
            }
        };
    };

    class LineIterator {
     public:
        LineIterator(Graphic* g, PointI32& pt1, PointI32& pt2);
        inline uint8_t* operator*() { return ptr; }
        inline LineIterator& operator++() {
            int mask = err < 0 ? -1 : 0;
            err += minusDelta + (plusDelta & mask);
            ptr += minusStep + (plusStep & mask);
            return *this;
        }
        inline LineIterator operator++(int) {
            LineIterator it = *this;
            ++(*this);
            return it;
        }
        PointI32 pos() const {
            PointI32 p;
            p.y = static_cast<int>((ptr - ptr0) / step);
            p.x = static_cast<int>(((ptr - ptr0) - p.y * step) / elemSize);
            return p;
        }
        uint8_t* ptr;
        const uint8_t* ptr0;
        int step, elemSize;
        int err, count;
        int minusDelta, plusDelta;
        int minusStep, plusStep;
    };

    void CollectEdges(const std::vector<PointI32>& polygon_points, std::vector<PolyEdge>& edges, uint8_t color);

    void CollectHandleEdge(const std::vector<PointI32>& polygon_points, std::vector<PolyEdge>& edges, uint8_t color);

    void FillEdgeCollection(std::vector<PolyEdge>& edges, uint8_t color);

    void FillHandleCollection(std::vector<PolyEdge>& edges, uint8_t color);

    bool ClipLine(PointI32& pt1, PointI32& pt2);

    uint8_t* data_       = nullptr;
    int32_t channel_num_ = 0;
    int32_t width_       = 0;
    int32_t height_      = 0;
};

}   // namespace LDCV

#endif   // LDCV_GRAPHIC_H_
