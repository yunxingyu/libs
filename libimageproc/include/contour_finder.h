/**
 * @file contour_finder.h
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#ifndef LDCV_CONTOUR_FINDER_H_
#define LDCV_CONTOUR_FINDER_H_

#include <inttypes.h>
#include <stdlib.h>

#include <vector>

#include "type_def.h"

namespace LDCV {

class ContourFinder {
 public:
    ContourFinder();
    ~ContourFinder();

    /*
              v_prev
                 |
      h_prev -- self -- h_next
                 |
              v_next
    */

    struct Contour {
        uint32_t flag          = 0;
        int32_t index          = 0;
        int32_t other_index[4] = {-1};
        std::vector<PointI32> points;
        RectI32 rect;
        Contour *v_prev = NULL;
        Contour *v_next = NULL;
        Contour *h_prev = NULL;
        Contour *h_next = NULL;

        void Reset() {
            flag  = 0;
            index = 0;

            // other_index[4] = { 0 };
            other_index[0] = -1;
            other_index[1] = -1;
            other_index[2] = -1;
            other_index[3] = -1;

            points.clear();
            rect   = RectI32();
            v_prev = NULL;
            v_next = NULL;
            h_prev = NULL;
            h_next = NULL;
        }
    };

    /**
     * @brief 查找图片中的内外轮廓
     * 
     * @param img_data 图片数据
     * @param w 图片宽度
     * @param h 图片高度
     * @param stride 步长
     * @return int32_t 返回轮廓个数
     */
    int32_t Find(const uint8_t *img_data, int32_t w, int32_t h, int32_t stride);

    /**
     * @brief 获取对应索引的轮廓指针
     * 
     * @param index 轮廓索引
     * @return const Contour*  对应索引轮廓指针
     */
    const Contour *GetContour(int32_t index);

    /**
     * @brief Get the First Contour object
     * 
     * @return const Contour* 第一条轮廓指针
     */
    inline const Contour *GetFirstContour() { return GetContour(0); }

    /**
     * @brief 获取轮廓数量
     * 
     * @return int 轮廓数量
     */
    inline int GetConturCount() const { return contour_array_.size(); }

    /**
     * @brief 获取所有轮廓对象
     * 
     * @return const std::vector<Contour *>*  返回所有轮廓指针集合
     */
    inline const std::vector<Contour *> *GetContours() const { return &contour_array_; }

    /**
     * @brief 计算轮廓面积
     * 
     * @param _contours 轮廓点
     * @param oriented 默认false，取绝对值
     * @return double 轮廓面积
     */
    double CountContours(std::vector<PointI32> _contours, bool oriented = false);

    /**
     * @brief 填充轮廓内部
     * 
     * @param vp 输入轮廓点
     * @param img_data 图片数据
     * @param val 填充值
     * @param w 图片宽度
     * @param h 图片高度
     */
    void DrawContour_fill(const std::vector<PointI32> vp, unsigned char *img_data, unsigned char val, int w, int h);

    /**
     * @brief 画轮廓
     * 
     * @param vp 输入轮廓点
     * @param img_data 图片数据
     * @param val 涂抹值
     * @param w 图片宽度
     * @param h 图片高度
     */
    void DrawContour(const std::vector<PointI32> &vp, unsigned char *img_data, unsigned char val, int w, int h);

 private:
    struct ContourInfo {
        int flags;
        Contour *contour;
        struct ContourInfo *next;   /* next contour with the same mark value */
        struct ContourInfo *parent; /* information about parent contour */
        RectI32 rect;               /* bounding rectangle */
        PointI32 origin;            /* origin point (where the contour was traced from) */
        int is_hole;                /* hole flag */

        ContourInfo() {
            flags = 0;
            contour = nullptr;
            next = nullptr;
            parent = nullptr;
            rect = RectI32();
            origin = PointI32();
            is_hole = 0;
        }
    };
    struct PolyEdge {
        PolyEdge() : y0(0), y1(0), x(0), dx(0), next(0) {}
        // PolyEdge(int _y0, int _y1, int _x, int _dx) : y0(_y0), y1(_y1), x(_x), dx(_dx) {}

        int y0, y1;
        int64_t x, dx;
        PolyEdge *next;
    };
    struct CmpEdges {
        bool operator()(const PolyEdge &e1, const PolyEdge &e2) {
            return e1.y0 - e2.y0 ? e1.y0 < e2.y0 : e1.x - e2.x ? e1.x < e2.x : e1.dx < e2.dx;
        }
    };

    bool StartFind(const uint8_t *img_data, int32_t w, int32_t h, int32_t stride);
    Contour *FindNext();
    Contour *EndFind();
    void EndProcessContour();
    int TraceContour(int8_t *ptr, int step, int8_t *stop_ptr, int is_hole);
    void FetchContourEx(int8_t *ptr, int step, PointI32 pt, Contour *contour, int nbd, RectI32 *_rect);
    void Release();

    void FillEdgeCollection_(unsigned char *img, int w, int h, std::vector<PolyEdge> &edges, unsigned char color);

    void CollectPolyEdges(unsigned char *img, int w, int h, const std::vector<PointI32> &v,
                          std::vector<PolyEdge> &edges, const void *color = NULL, int line_type = 8, int shift = 0,
                          PointI32 offset = PointI32(0, 0));
    std::vector<PointI32> ConvertScatterContourToContinueContour(const std::vector<PointI32> &vp);

    int8_t *raw_img_, *img_;
    int32_t img_w_, img_h_, img_stride_;
    PointI32 point_, LNBD_, offset_;
    int32_t NBD_;
    int32_t img_buffer_size_;

    ContourInfo *last_contour_info_; /* information about latest approx. contour */
    ContourInfo frame_info_;         /* information about frame */
    Contour frame_;

    std::vector<ContourInfo *> contour_info_array_;
    std::vector<Contour *> contour_array_;
    ContourInfo *contour_info_table_[128];
};

}   // namespace LDCV

#endif   // LDCV_CONTOUR_FINDER_H_
