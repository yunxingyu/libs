/**
 * @file contour_finder.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */

#include "contour_finder.h"

#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>

#define CV_SEQ_FLAG_HOLE 65536

#define CV_INIT_3X3_DELTAS(deltas, step, nch)                                                                  \
    ((deltas)[0] = (nch), (deltas)[1] = -(step) + (nch), (deltas)[2] = -(step), (deltas)[3] = -(step) - (nch), \
     (deltas)[4] = -(nch), (deltas)[5] = (step) - (nch), (deltas)[6] = (step), (deltas)[7] = (step) + (nch))

#define CV_IS_SEQ_HOLE(seq) (((seq)->flag & CV_SEQ_FLAG_HOLE) != 0)

#define XY_SHIFT 16
#define XY_ONE   (1 << XY_SHIFT)
#ifndef MIN
    #define MIN(a, b) ((a) > (b) ? (b) : (a))
#endif

#ifndef MAX
    #define MAX(a, b) ((a) < (b) ? (b) : (a))
#endif

namespace LDCV {

static const PointI32 CodeDeltas[8] = {PointI32(1, 0),  PointI32(1, -1), PointI32(0, -1), PointI32(-1, -1),
                                       PointI32(-1, 0), PointI32(-1, 1), PointI32(0, 1),  PointI32(1, 1)};

ContourFinder::ContourFinder() {
    raw_img_ = NULL;
    for (int i = 0; i < 128; i++) contour_info_table_[i] = NULL;
    img_               = NULL;
    last_contour_info_ = NULL;
    // memset(&frame_info_, 0, sizeof(frame_info_)); mr527编译不通过
    // 用memset 0 初始化带有vector 容器类的结构体会导致内存泄漏
    // memset(&frame_, 0, sizeof(frame_));
    frame_.Reset();

    img_stride_ = img_h_ = img_w_ = 0;
    img_buffer_size_              = 0;
    NBD_                          = 2;
}

ContourFinder::~ContourFinder() {
    Release();

    if (raw_img_)
        delete[] raw_img_;
    raw_img_ = NULL;
}

int32_t ContourFinder::Find(const uint8_t *img_data, int32_t w, int32_t h, int32_t stride) {
    int32_t count = -1;
    // Contour * find_ret = NULL;

    Release();

    StartFind(img_data, w, h, stride);

    while (FindNext()) {
    }

    EndFind();

    count = contour_array_.size();
    for (int i = 0; i < count; i++) contour_array_[i]->index = i;

    for (int i = 0; i < count; i++) {
        Contour *c        = contour_array_[i];
        c->other_index[0] = c->h_next ? (c->h_next)->index : -1;
        c->other_index[1] = c->h_prev ? (c->h_prev)->index : -1;
        c->other_index[2] = c->v_next ? (c->v_next)->index : -1;
        c->other_index[3] = c->v_prev ? (c->v_prev)->index : -1;
    }
    return count;
}

const ContourFinder::Contour *ContourFinder::GetContour(int32_t index) {
    if (contour_array_.size() <= (uint32_t)index)
        return NULL;

    return contour_array_[index];
}

bool ContourFinder::StartFind(const uint8_t *img_data, int32_t w, int32_t h, int32_t stride) {
    int32_t size = stride * h;

    // if buffer is not big enough, realloc new buffer
    if (size != img_buffer_size_) {
        if (raw_img_)
            delete[] raw_img_;
        raw_img_         = new int8_t[size];
        img_buffer_size_ = size;
    }

    img_        = raw_img_ + stride;
    img_w_      = w - 1;
    img_h_      = h - 1;
    img_stride_ = stride;
    point_.x = point_.y = 1;
    LNBD_.x             = 0;
    LNBD_.y             = 1;
    NBD_                = 2;
    offset_.x = offset_.y = 0;

    // 用memset 0 初始化带有vector 容器类的结构体会导致内存泄漏
    // memset(&frame_, 0, sizeof(frame_));
    frame_.Reset();

    frame_info_.is_hole = 1;
    frame_info_.contour = &frame_;
    frame_info_.next    = 0;
    frame_info_.parent  = 0;
    frame_info_.rect    = RectI32(0, 0, w, h);
    last_contour_info_  = 0;

    /* make zero borders */
    int8_t *ptr = raw_img_;
    memset(ptr, 0, w);
    memset(ptr + stride * (h - 1), 0, w);
    ptr += stride;
    for (int y = 1; y < h - 1; y++, ptr += stride) {
        ptr[0] = ptr[w - 1] = 0;
    }

    /* converts all pixels to 0 or 1 */
    ptr = raw_img_;
    // int8_t * v = raw_img_ + w;
    // const int8_t *img_ptr = img_data;
    for (int y = 1; y < h - 1; y++)
        for (int x = 1; x < w - 1; x++) ptr[y * w + x] = img_data[y * w + x] == 0 ? 0 : 1;
    return true;
}

ContourFinder::Contour *ContourFinder::FindNext() {
    EndProcessContour();

    int8_t *img0 = raw_img_;
    int8_t *img  = img_;
    int step     = img_stride_;
    // int step_i = step / sizeof(int);
    int x         = point_.x;
    int y         = point_.y;
    int width     = img_w_;
    int height    = img_h_;
    PointI32 lnbd = this->LNBD_;
    int nbd       = this->NBD_;
    int prev      = img[x - 1];
    int new_mask  = -2;
    Contour *seq  = NULL;
    int lval;
    for (; y < height; y++, img += step) {
        int p = 0;

        for (; x < width; x++) {
            for (; x < width && (p = img[x]) == prev; x++) {
            }

            if (x >= width)
                break;

            {
                ContourInfo *par_info = NULL;
                ContourInfo *l_cinfo  = NULL;
                int is_hole           = 0;
                PointI32 origin;

                /* if not external contour_ */
                if (!(prev == 0 && p == 1)) {
                    /* check hole */
                    if (p != 0 || prev < 1)
                        goto resume_scan;

                    if (prev & new_mask) {
                        lnbd.x = x - 1;
                    }
                    is_hole = 1;
                }

                origin.y = y;
                origin.x = x - is_hole;

                /* find contour_ parent */
                if (!is_hole || lnbd.x <= 0) {
                    par_info = &(frame_info_);
                } else {
                    // HH_PRINT("findnext step:%d,lnbd.y:%d,lnbd.x:%d\n", step, lnbd.y, lnbd.x); fflush(stdout);
                    int lval = (static_cast<int>(img0[lnbd.y * step + lnbd.x])) & 0x7f;

                    ContourInfo *cur = contour_info_table_[lval];
                    /* find the first bounding contour_ */
                    // bug 清扫结束后进入该循环出不来
                    // GK_PRINT("lval(%d) ContourInfo cur = %p", lval, cur);
                    while (cur) {
                        if ((unsigned)(lnbd.x - cur->rect.x) < (unsigned)cur->rect.w &&
                            (unsigned)(lnbd.y - cur->rect.y) < (unsigned)cur->rect.h) {
                            if (par_info && TraceContour(img0 + par_info->origin.y * step + par_info->origin.x, step,
                                                         img + lnbd.x, par_info->is_hole) > 0) {
                                break;
                            }
                            par_info = cur;
                        }
                        cur = cur->next;
                        // GK_PRINT("lval(%d) ContourInfo cur->next = %p", lval, cur);
                    }

                    /* if current contour_ is a hole and previous contour_ is a hole or
                    current contour_ is external and previous contour_ is external then
                    the parent of the contour_ is the parent of the previous contour_ else
                    the parent is the previous contour_ itself. */
                    if (par_info->is_hole == is_hole) {
                        par_info = par_info->parent;
                        /* every contour_ must have a parent
                        (at least, the frame of the image) */
                        if (!par_info)
                            par_info = &(frame_info_);
                    }

                    /* hole flag of the parent must differ from the flag of the contour_ */
                    if (par_info->contour == 0) /* removed contour_ */
                        goto resume_scan;
                }

                lnbd.x = x - is_hole;

                // create new seq
                seq = new Contour();
                contour_array_.push_back(seq);
                seq->flag = is_hole ? CV_SEQ_FLAG_HOLE : 0;

                // create new contour_ info
                l_cinfo = new ContourInfo();
                contour_info_array_.push_back(l_cinfo);

                lval = nbd;
                // change nbd
                nbd = (nbd + 1) & 127;
                nbd += nbd == 0 ? 3 : 0;
                FetchContourEx(img + x - is_hole, step, PointI32(origin.x + offset_.x, origin.y + offset_.y), seq, lval,
                               &(l_cinfo->rect));

                l_cinfo->rect.x -= offset_.x;
                l_cinfo->rect.y -= offset_.y;

                l_cinfo->next             = contour_info_table_[lval];
                contour_info_table_[lval] = l_cinfo;

                l_cinfo->is_hole         = is_hole;
                l_cinfo->contour         = seq;
                l_cinfo->origin          = origin;
                l_cinfo->parent          = par_info;
                l_cinfo->contour->v_prev = l_cinfo->parent->contour;

                if (par_info->contour == 0) {
                    l_cinfo->contour = 0;
                    p                = img[x];
                } else {
                    this->last_contour_info_ = l_cinfo;
                    this->point_.x           = x + 1;
                    this->point_.y           = y;
                    this->LNBD_              = lnbd;
                    this->img_               = img;
                    this->NBD_               = nbd;
                    return l_cinfo->contour;
                }

            resume_scan:

                prev = p;
                /* update lnbd */
                if (prev & -2) {
                    lnbd.x = x;
                }
            } /* end of prev != p */
        }     /* end of loop on x */

        lnbd.x = 0;
        lnbd.y = y + 1;
        x      = 1;
        prev   = 0;
    } /* end of loop on y */

    return NULL;
}

ContourFinder::Contour *ContourFinder::EndFind() {
    EndProcessContour();

    return frame_.v_next;
}

void ContourFinder::EndProcessContour() {
    if (last_contour_info_) {
        if (last_contour_info_->contour) {
            // cvInsertNodeIntoTree( l_cinfo->contour, l_cinfo->parent->contour, &(scanner->frame) );
            Contour *node   = last_contour_info_->contour;
            Contour *parent = last_contour_info_->parent->contour;
            node->v_prev    = parent != &frame_ ? parent : NULL;
            node->h_next    = parent->v_next;
            if (parent->v_next)
                parent->v_next->h_prev = node;
            parent->v_next = node;
        }
        last_contour_info_ = 0;
    }
}

void ContourFinder::FetchContourEx(int8_t *ptr, int step, PointI32 pt, Contour *contour, int nbd, RectI32 *_rect) {
    int deltas[16];
    int8_t *i0 = ptr, *i1, *i3, *i4;
    RectI32 rect;
    int prev_s = -1, s, s_end;
    /* initialize local state */
    CV_INIT_3X3_DELTAS(deltas, step, 1);
    memcpy(deltas + 8, deltas, 8 * sizeof(deltas[0]));

    rect.x = rect.w = pt.x;
    rect.y = rect.h = pt.y;

    s_end = s = CV_IS_SEQ_HOLE(contour) ? 0 : 4;

    do {
        s  = (s - 1) & 7;
        i1 = i0 + deltas[s];
        if (*i1 != 0)
            break;
    } while (s != s_end);

    /* single pixel domain */
    if (s == s_end) {
        *i0 = (int8_t)(nbd | 0x80);
        contour->points.push_back(pt);
    } else {
        i3 = i0;

        prev_s = s ^ 4;

        /* follow border */
        for (;;) {
            s_end = s;

            for (;;) {
                i4 = i3 + deltas[++s];
                if (*i4 != 0)
                    break;
            }
            s &= 7;

            /* check "right" bound */
            if ((unsigned)(s - 1) < (unsigned)s_end) {
                *i3 = (int8_t)(nbd | 0x80);
            } else if (*i3 == 1) {
                *i3 = (int8_t)nbd;
            }

            contour->points.push_back(pt);

            if (s != prev_s) {
                /* update bounds */
                if (pt.x < rect.x)
                    rect.x = pt.x;
                else if (pt.x > rect.w)
                    rect.w = pt.x;

                if (pt.y < rect.y)
                    rect.y = pt.y;
                else if (pt.y > rect.h)
                    rect.h = pt.y;
            }

            prev_s = s;
            pt.x += CodeDeltas[s].x;
            pt.y += CodeDeltas[s].y;

            if (i4 == i0 && i3 == i1)
                break;

            i3 = i4;
            s  = (s + 4) & 7;
        } /* end of border following loop */
    }

    rect.w -= rect.x - 1;
    rect.h -= rect.y - 1;

    contour->rect = rect;

    if (_rect)
        *_rect = rect;
}

void ContourFinder::Release() {
    for (uint32_t i = 0; i < contour_info_array_.size(); i++) {
        delete contour_info_array_[i];
        contour_info_array_[i] = NULL;
    }
    contour_info_array_.clear();

    for (uint32_t i = 0; i < contour_array_.size(); i++) {
        delete contour_array_[i];
        contour_array_[i] = NULL;
    }
    contour_array_.clear();

    for (uint32_t i = 0; i < 128; i++) {
        contour_info_table_[i] = NULL;
    }
}

int ContourFinder::TraceContour(int8_t *ptr, int step, int8_t *stop_ptr, int is_hole) {
    int deltas[16];
    int8_t *i0 = ptr, *i1, *i3, *i4;
    int s, s_end;

    /* initialize local state */
    CV_INIT_3X3_DELTAS(deltas, step, 1);
    memcpy(deltas + 8, deltas, 8 * sizeof(deltas[0]));

    s_end = s = is_hole ? 0 : 4;

    do {
        s  = (s - 1) & 7;
        i1 = i0 + deltas[s];
        if (*i1 != 0)
            break;
    } while (s != s_end);

    i3 = i0;

    /* check single pixel domain */
    if (s != s_end) {
        /* follow border */
        for (;;) {
            s_end = s;

            for (;;) {
                i4 = i3 + deltas[++s];
                if (*i4 != 0)
                    break;
            }

            if (i3 == stop_ptr || (i4 == i0 && i3 == i1))
                break;

            i3 = i4;
            s  = (s + 4) & 7;
        } /* end of border following loop */
    }
    return i3 == stop_ptr;
}

double ContourFinder::CountContours(std::vector<PointI32> _contours, bool oriented) {
    int npoints = _contours.size();

    if (npoints == 0)
        return 0.;

    double a00    = 0;
    PointI32 prev = _contours[_contours.size() - 1];

    for (int i = 0; i < npoints; i++) {
        PointI32 p = _contours[i];
        a00 += static_cast<double>(prev.x) * p.y - static_cast<double>(prev.y) * p.x;
        prev = p;
    }

    a00 *= 0.5;
    if (!oriented)
        a00 = fabs(a00);

    return a00;
}

void ContourFinder::DrawContour(const std::vector<PointI32> &vp, unsigned char *img_data, unsigned char val, int w,
                                int h) {
    std::vector<PointI32> vpc = ConvertScatterContourToContinueContour(vp);

    // if (w != img_w_ + 1 || h != img_h_ + 1)return;
    // 注意的是vp可能不是连通域的所有点
    for (uint32_t i = 0; i < vpc.size(); i++) {
        img_data[vpc[i].y * w + vpc[i].x] = val;
    }
}

void ContourFinder::FillEdgeCollection_(unsigned char *img, int w, int h, std::vector<PolyEdge> &edges,
                                        unsigned char color) {
    PolyEdge tmp;
    int i, y, total = static_cast<int>(edges.size());
    PolyEdge *e;
    int y_max = INT_MIN, y_min = INT_MAX;
    int64_t x_max = 0xFFFFFFFFFFFFFFFF, x_min = 0x7FFFFFFFFFFFFFFF;
    // int pix_size = 1;//单通道

    if (total < 2)
        return;

    for (i = 0; i < total; i++) {
        PolyEdge &e1 = edges[i];
        assert(e1.y0 < e1.y1);
        // Determine x-coordinate of the end of the edge.
        // (This is not necessary x-coordinate of any vertex in the array.)
        int64_t x1 = e1.x + (e1.y1 - e1.y0) * e1.dx;
        y_min      = std::min(y_min, e1.y0);
        y_max      = std::max(y_max, e1.y1);
        x_min      = std::min(x_min, e1.x);
        x_max      = std::max(x_max, e1.x);
        x_min      = std::min(x_min, x1);
        x_max      = std::max(x_max, x1);
    }

    if (y_max < 0 || y_min >= h || x_max < 0 || x_min >= (w << XY_SHIFT))
        return;

    std::sort(edges.begin(), edges.end(), CmpEdges());

    // start drawing
    tmp.y0 = INT_MAX;
    edges.push_back(tmp);   // after this point we do not add
                            // any elements to edges, thus we can use pointers
    i        = 0;
    tmp.next = 0;
    e        = &edges[i];
    y_max    = MIN(y_max, h);

    // 这个循环是绘制图像中的一行
    for (y = e->y0; y < y_max; y++) {
        PolyEdge *last, *prelast, *keep_prelast;
        int sort_flag = 0;
        int draw      = 0;
        int clipline  = y < 0;

        prelast = &tmp;
        last    = tmp.next;

        // 这个循环是绘制图像一行中的各个部分
        while (last || e->y0 == y) {
            if (last && last->y1 == y) {
                // exclude edge if y reaches its lower point
                prelast->next = last->next;
                last          = last->next;
                continue;
            }
            keep_prelast = prelast;
            if (last && (e->y0 > y || last->x < e->x)) {
                // go to the next edge in active list
                prelast = last;
                last    = last->next;
            } else if (i < total) {
                // insert new edge into active list if y reaches its upper point
                prelast->next = e;
                e->next       = last;
                prelast       = e;
                e             = &edges[++i];
            } else {
                break;
            }

            if (draw) {
                if (!clipline) {
                    // convert x's from fixed-point to image coordinates
                    uint8_t *timg = img + y * w;
                    int x1, x2;

                    if (keep_prelast->x > prelast->x) {
                        x1 = static_cast<int>((prelast->x + XY_ONE - 1) >> XY_SHIFT);
                        x2 = static_cast<int>(keep_prelast->x >> XY_SHIFT);
                    } else {
                        x1 = static_cast<int>((keep_prelast->x + XY_ONE - 1) >> XY_SHIFT);
                        x2 = static_cast<int>(prelast->x >> XY_SHIFT);
                    }

                    // clip and draw the line
                    if (x1 < w && x2 >= 0) {
                        if (x1 < 0)
                            x1 = 0;
                        if (x2 >= w)
                            x2 = w - 1;
                        // ICV_HLINE(timg, x1, x2, color, pix_size);//opencv org
                        memset(timg + x1, color, (x2 - x1));
                    }
                }
                keep_prelast->x += keep_prelast->dx;
                prelast->x += prelast->dx;
            }
            draw ^= 1;
        }

        // sort edges (using bubble sort)
        keep_prelast = 0;

        do {
            prelast = &tmp;
            last    = tmp.next;

            while (last != keep_prelast && last->next != 0) {
                PolyEdge *te = last->next;

                // swap edges
                if (last->x > te->x) {
                    prelast->next = te;
                    last->next    = te->next;
                    te->next      = last;
                    prelast       = te;
                    sort_flag     = 1;
                } else {
                    prelast = last;
                    last    = te;
                }
            }
            keep_prelast = prelast;
        } while (sort_flag && keep_prelast != tmp.next && keep_prelast != &tmp);
    }
}

void ContourFinder::DrawContour_fill(const std::vector<PointI32> vp, unsigned char *img_data, unsigned char val, int w,
                                     int h) {
    // step zero
    // 如果不把轮廓画出来的话，最后的结果边缘会产生变化
    DrawContour(vp, img_data, val, w, h);

    // step one
    std::vector<PolyEdge> edges;
    CollectPolyEdges(img_data, w, h, vp, edges);

    // step two
    FillEdgeCollection_(img_data, w, h, edges, val);
}

void ContourFinder::CollectPolyEdges(unsigned char *img, int w, int h, const std::vector<PointI32> &v,
                                     std::vector<PolyEdge> &edges, const void *color, int line_type, int shift,
                                     PointI32 offset) {
    int count = v.size();

    int i, delta = offset.y + ((1 << shift) >> 1);
    PointI32 pt0 = v[count - 1], pt1;
    pt0.x        = (pt0.x + offset.x) << (XY_SHIFT - shift);   // pt0.x = pt0.x*65536
    pt0.y        = (pt0.y + delta) >> shift;

    edges.reserve(edges.size() + count);

    for (i = 0; i < count; i++, pt0 = pt1) {
        PointI32 t0, t1;
        PolyEdge edge;

        pt1   = v[i];
        pt1.x = (pt1.x + offset.x) << (XY_SHIFT - shift);
        pt1.y = (pt1.y + delta) >> shift;

        //// TH 注释
        // if (line_type < CV_AA)
        //{
        //    t0.y = pt0.y; t1.y = pt1.y;
        //    t0.x = (pt0.x + (XY_ONE >> 1)) >> XY_SHIFT;
        //    t1.x = (pt1.x + (XY_ONE >> 1)) >> XY_SHIFT;
        //    Line(img, t0, t1, color, line_type);
        //}
        // else
        //{
        //    t0.x = pt0.x; t1.x = pt1.x;
        //    t0.y = pt0.y << XY_SHIFT;
        //    t1.y = pt1.y << XY_SHIFT;
        //    LineAA(img, t0, t1, color);
        //}

        if (pt0.y == pt1.y)
            continue;

        if (pt0.y < pt1.y) {
            edge.y0 = static_cast<int>(pt0.y);
            edge.y1 = static_cast<int>(pt1.y);
            edge.x  = pt0.x;
        } else {
            edge.y0 = static_cast<int>(pt1.y);
            edge.y1 = static_cast<int>(pt0.y);
            edge.x  = pt1.x;
        }
        edge.dx = (pt1.x - pt0.x) / (pt1.y - pt0.y);
        edges.push_back(edge);
    }
}

std::vector<PointI32> ContourFinder::ConvertScatterContourToContinueContour(const std::vector<PointI32> &vp) {
    std::vector<PointI32> vpc;

    if (vp.size() <= 1) {
        vpc = vp;
        return vpc;
    }

    size_t vpSize = vp.size();
    PointI32 p1, p2;

    for (size_t i = 1; i < vpSize; i++) {
        p1 = vp[i - 1];
        p2 = vp[i];
        // bug
        if (!(p1 == p2)) {
            if (abs(p1.x - p2.x) > abs(p1.y - p2.y)) {
                int delta = abs(p1.x - p2.x);
                int k     = 0;
                if (p2.x > p1.x)
                    k = 1;
                else
                    k = -1;

                for (int j = 0; j < delta; j++) {
                    PointI32 p;
                    p.x = p1.x + k * j;
                    p.y = p1.y + round(static_cast<float>(p2.y - p1.y) / (p2.x - p1.x) * k * j);
                    vpc.push_back(p);
                }
            } else {
                int delta = abs(p1.y - p2.y);
                int k     = 0;
                if (p2.y > p1.y)
                    k = 1;
                else
                    k = -1;

                for (int j = 0; j < delta; j++) {
                    PointI32 p;
                    p.y = p1.y + k * j;
                    p.x = p1.x + round(static_cast<float>(p2.x - p1.x) / (p2.y - p1.y) * k * j);
                    vpc.push_back(p);
                }
            }
        }
    }

    {
        p1 = vp[vpSize - 1];
        p2 = vp[0];
        if (!(p1 == p2)) {   // bug
            if (abs(p1.x - p2.x) > abs(p1.y - p2.y)) {
                int delta = abs(p1.x - p2.x);
                int k     = 0;
                if (p2.x > p1.x)
                    k = 1;
                else
                    k = -1;
                for (int j = 0; j <= delta; j++) {   // =符号
                    PointI32 p;
                    p.x = p1.x + k * j;
                    p.y = p1.y + round(static_cast<float>(p2.y - p1.y) / (p2.x - p1.x) * k * j);
                    vpc.push_back(p);
                }
            } else {
                int delta = abs(p1.y - p2.y);
                int k     = 0;
                if (p2.y > p1.y)
                    k = 1;
                else
                    k = -1;
                for (int j = 0; j <= delta; j++) {   // =符号
                    PointI32 p;
                    p.y = p1.y + k * j;
                    p.x = p1.x + round(static_cast<float>(p2.x - p1.x) / (p2.y - p1.y) * k * j);
                    vpc.push_back(p);
                }
            }
        }
    }
    return vpc;
}

}   // namespace LDCV
