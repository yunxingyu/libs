/**
 * @file graphic.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#include "graphic.h"

#include <limits.h>
#include <memory.h>

#include <algorithm>

#ifndef MIN
    #define MIN(a, b) ((a) > (b) ? (b) : (a))
#endif

#ifndef MAX
    #define MAX(a, b) ((a) < (b) ? (b) : (a))
#endif

#define XY_SHIFT 16
#define XY_ONE   (1 << XY_SHIFT)

namespace LDCV {

void Graphic::DrawPolygon(const std::vector<PointI32> &polygon_points, uint8_t color, bool fill_flag) {
    int count = polygon_points.size();
    if (count == 0)
        return;
    if (fill_flag == false) {
        for (int i = 1; i < count; i++) {
            const PointI32 &pt1 = polygon_points[i - 1];
            const PointI32 &pt2 = polygon_points[i];
            DrawLine(pt1, pt2, color);
        }
    } else {
        std::vector<PolyEdge> edge;
        CollectEdges(polygon_points, edge, color);
        FillEdgeCollection(edge, color);
    }
}

void Graphic::DrawHandleArea(const std::vector<PointI32> &polygon_points, uint8_t color) {
    int count = polygon_points.size();
    if (count == 0)
        return;

    std::vector<PolyEdge> edge;
    CollectHandleEdge(polygon_points, edge, color);
    FillHandleCollection(edge, color);
}

void Graphic::DrawLine(PointI32 pt1, PointI32 pt2, uint8_t color) {
    LineIterator iterator(this, pt1, pt2);
    int i, count = iterator.count;
    // int pix_size = 1;

    for (i = 0; i < count; i++) {
        *(*iterator) = color;
        iterator++;
    }
}

void Graphic::DrawHandleLine(PointI32 pt1, PointI32 pt2, uint8_t color) {
    LineIterator iterator(this, pt1, pt2);
    int i, count = iterator.count;
    // int pix_size = 1;

    for (i = 0; i < count; i++) {
        if (*(*iterator) > 0) {
            *(*iterator) = color;
        }
        iterator++;
    }
}

void Graphic::DrawCircle(PointI32 center, int32_t radius, uint8_t color, bool fill_flag) {
    size_t step = width_ * channel_num_;
    // int pix_size = 1;
    uint8_t *ptr = data_;
    int err = 0, dx = radius, dy = 0, plus = 1, minus = (radius << 1) - 1;
    int inside = center.x >= radius && center.x < width_ - radius && center.y >= radius && center.y < height_ - radius;

    while (dx >= dy) {
        int mask;
        int y11 = center.y - dy, y12 = center.y + dy, y21 = center.y - dx, y22 = center.y + dx;
        int x11 = center.x - dx, x12 = center.x + dx, x21 = center.x - dy, x22 = center.x + dy;

        if (inside) {
            uint8_t *tptr0 = ptr + y11 * step;
            uint8_t *tptr1 = ptr + y12 * step;

            if (!fill_flag) {
                *(tptr0 + x11 * channel_num_) = color;
                *(tptr1 + x11 * channel_num_) = color;
                *(tptr0 + x12 * channel_num_) = color;
                *(tptr1 + x12 * channel_num_) = color;
            } else {
                // memset(tptr0 + x11, color, x12 - x11 + 1);
                // memset(tptr1 + x11, color, x12 - x11 + 1);
                for (int i = x11; i <= x12; i++) {
                    *(tptr0 + i * channel_num_) = color;
                    *(tptr1 + i * channel_num_) = color;
                }
            }

            tptr0 = ptr + y21 * step;
            tptr1 = ptr + y22 * step;

            if (!fill_flag) {
                *(tptr0 + x21 * channel_num_) = color;
                *(tptr1 + x21 * channel_num_) = color;
                *(tptr0 + x22 * channel_num_) = color;
                *(tptr1 + x22 * channel_num_) = color;
            } else {
                // memset(tptr0 + x21, color, x22 - x21 + 1);
                // memset(tptr1 + x21, color, x22 - x21 + 1);
                for (int i = x21; i <= x22; i++) {
                    *(tptr0 + i * channel_num_) = color;
                    *(tptr1 + i * channel_num_) = color;
                }
            }
        } else if (x11 < width_ && x12 >= 0 && y21 < height_ && y22 >= 0) {
            if (fill_flag) {
                x11 = std::max(x11, 0);
                x12 = MIN(x12, width_ - 1);
            }

            if ((unsigned)y11 < (unsigned)height_) {
                uint8_t *tptr = ptr + y11 * step;

                if (!fill_flag) {
                    if (x11 >= 0)
                        *(tptr + x11 * channel_num_) = color;
                    if (x12 < width_)
                        *(tptr + x12 * channel_num_) = color;
                } else {
                    // memset(tptr + x11, color, x12 - x11 + 1);
                    for (int i = x11; i <= x12; i++) *(tptr + i * channel_num_) = color;
                }
            }

            if ((unsigned)y12 < (unsigned)height_) {
                uint8_t *tptr = ptr + y12 * step;

                if (!fill_flag) {
                    if (x11 >= 0)
                        *(tptr + x11 * channel_num_) = color;
                    if (x12 < width_)
                        *(tptr + x12 * channel_num_) = color;
                } else {
                    // memset(tptr + x11, color, x12 - x11 + 1);
                    for (int i = x11; i <= x12; i++) *(tptr + i * channel_num_) = color;
                }
            }

            if (x21 < width_ && x22 >= 0) {
                if (fill_flag) {
                    x21 = std::max(x21, 0);
                    x22 = MIN(x22, width_ - 1);
                }

                if ((unsigned)y21 < (unsigned)height_) {
                    uint8_t *tptr = ptr + y21 * step;

                    if (!fill_flag) {
                        if (x21 >= 0)
                            *(tptr + x21 * channel_num_) = color;
                        if (x22 < width_)
                            *(tptr + x22 * channel_num_) = color;
                    } else {
                        // memset(tptr + x21, color, x22 - x21 + 1);
                        for (int i = x21; i <= x22; i++) *(tptr + i * channel_num_) = color;
                    }
                }

                if ((unsigned)y22 < (unsigned)height_) {
                    uint8_t *tptr = ptr + y22 * step;

                    if (!fill_flag) {
                        if (x21 >= 0)
                            *(tptr + x21 * channel_num_) = color;
                        if (x22 < width_)
                            *(tptr + x22 * channel_num_) = color;
                    } else {
                        // memset(tptr + x21, color, x22 - x21 + 1);
                        for (int i = x21; i <= x22; i++) *(tptr + i * channel_num_) = color;
                    }
                }
            }
        }
        dy++;
        err += plus;
        plus += 2;

        mask = (err <= 0) - 1;

        err -= minus & mask;
        dx += mask;
        minus -= mask & 2;
    }
}

void Graphic::CollectEdges(const std::vector<PointI32> &polygon_points, std::vector<PolyEdge> &edges, uint8_t color) {
    int i;
    // int delta = 0;
    int32_t count     = polygon_points.size();
    const PointI32 *v = &polygon_points[0];
    PointI32 pt0      = v[0], pt1;
    pt0.x             = pt0.x << XY_SHIFT;
    // pt0.y = pt0.y;

    edges.reserve(edges.size() + count + 1);
    PointI32 t0, t1;

    for (i = 0; i < count; i++, pt0 = pt1) {
        pt1   = v[i];
        pt1.x = pt1.x << XY_SHIFT;
        // pt1.y = pt1.y;

        t0.y = pt0.y;
        t1.y = pt1.y;
        t0.x = (pt0.x + (XY_ONE >> 1)) >> XY_SHIFT;
        t1.x = (pt1.x + (XY_ONE >> 1)) >> XY_SHIFT;
        DrawLine(t0, t1, color);

        if (pt0.y == pt1.y)
            continue;

        PolyEdge edge;
        if (pt0.y < pt1.y) {
            edge.y0 = pt0.y;
            edge.y1 = pt1.y;
            edge.x  = pt0.x;
        } else {
            edge.y0 = pt1.y;
            edge.y1 = pt0.y;
            edge.x  = pt1.x;
        }

        edge.dx = (pt1.x - pt0.x) / (pt1.y - pt0.y);
        edges.push_back(edge);
    }

    pt1   = v[0];
    pt1.x = pt1.x << XY_SHIFT;
    // pt1.y = pt1.y;

    t0.y = pt0.y;
    t1.y = pt1.y;
    t0.x = (pt0.x + (XY_ONE >> 1)) >> XY_SHIFT;
    t1.x = (pt1.x + (XY_ONE >> 1)) >> XY_SHIFT;
    DrawLine(t0, t1, color);

    if (pt0.y != pt1.y) {
        PolyEdge edge;
        if (pt0.y < pt1.y) {
            edge.y0 = pt0.y;
            edge.y1 = pt1.y;
            edge.x  = pt0.x;
        } else {
            edge.y0 = pt1.y;
            edge.y1 = pt0.y;
            edge.x  = pt1.x;
        }

        edge.dx = (pt1.x - pt0.x) / (pt1.y - pt0.y);
        edges.push_back(edge);
    }
}

void Graphic::CollectHandleEdge(const std::vector<PointI32> &polygon_points, std::vector<PolyEdge> &edges,
                                uint8_t color) {
    int i;
    // int delta = 0;
    int32_t count     = polygon_points.size();
    const PointI32 *v = &polygon_points[0];
    PointI32 pt0      = v[0], pt1;
    pt0.x             = pt0.x << XY_SHIFT;
    // pt0.y = pt0.y;

    edges.reserve(edges.size() + count + 1);
    PointI32 t0, t1;

    for (i = 0; i < count; i++, pt0 = pt1) {
        pt1   = v[i];
        pt1.x = pt1.x << XY_SHIFT;
        // pt1.y = pt1.y;

        t0.y = pt0.y;
        t1.y = pt1.y;
        t0.x = (pt0.x + (XY_ONE >> 1)) >> XY_SHIFT;
        t1.x = (pt1.x + (XY_ONE >> 1)) >> XY_SHIFT;
        DrawHandleLine(t0, t1, color);

        if (pt0.y == pt1.y)
            continue;

        PolyEdge edge;
        if (pt0.y < pt1.y) {
            edge.y0 = pt0.y;
            edge.y1 = pt1.y;
            edge.x  = pt0.x;
        } else {
            edge.y0 = pt1.y;
            edge.y1 = pt0.y;
            edge.x  = pt1.x;
        }

        edge.dx = (pt1.x - pt0.x) / (pt1.y - pt0.y);
        edges.push_back(edge);
    }

    pt1   = v[0];
    pt1.x = pt1.x << XY_SHIFT;
    // pt1.y = pt1.y;

    t0.y = pt0.y;
    t1.y = pt1.y;
    t0.x = (pt0.x + (XY_ONE >> 1)) >> XY_SHIFT;
    t1.x = (pt1.x + (XY_ONE >> 1)) >> XY_SHIFT;
    DrawHandleLine(t0, t1, color);

    if (pt0.y != pt1.y) {
        PolyEdge edge;
        if (pt0.y < pt1.y) {
            edge.y0 = pt0.y;
            edge.y1 = pt1.y;
            edge.x  = pt0.x;
        } else {
            edge.y0 = pt1.y;
            edge.y1 = pt0.y;
            edge.x  = pt1.x;
        }

        edge.dx = (pt1.x - pt0.x) / (pt1.y - pt0.y);
        edges.push_back(edge);
    }
}

void Graphic::FillEdgeCollection(std::vector<PolyEdge> &edges, uint8_t color) {
    PolyEdge tmp;
    int i, y, total = static_cast<int>(edges.size());
    // int32_t size = width_ * height_;
    PolyEdge *e;
    int y_max = INT_MIN, x_max = INT_MIN, y_min = INT_MAX, x_min = INT_MAX;
    // int pix_size = 1;

    if (total < 2)
        return;

    for (i = 0; i < total; i++) {
        PolyEdge &e1 = edges[i];
        // Determine x-coordinate of the end of the edge.
        // (This is not necessary x-coordinate of any vertex in the array.)
        int x1 = e1.x + (e1.y1 - e1.y0) * e1.dx;
        y_min  = std::min(y_min, e1.y0);
        y_max  = std::max(y_max, e1.y1);
        x_min  = std::min(x_min, e1.x);
        x_max  = std::max(x_max, e1.x);
        x_min  = std::min(x_min, x1);
        x_max  = std::max(x_max, x1);
    }

    if (y_max < 0 || y_min >= height_ || x_max < 0 || x_min >= (width_ << XY_SHIFT))
        return;

    std::sort(edges.begin(), edges.end(), PolyEdge::CmpEdges());

    // start drawing
    tmp.y0 = INT_MAX;
    edges.push_back(tmp);   // after this point we do not add
                            // any elements to edges, thus we can use pointers
    i        = 0;
    tmp.next = 0;
    e        = &edges[i];
    y_max    = MIN(y_max, height_);

    for (y = e->y0; y < y_max; y++) {
        PolyEdge *last, *prelast, *keep_prelast;
        int sort_flag = 0;
        int draw      = 0;
        int clipline  = y < 0;

        prelast = &tmp;
        last    = tmp.next;
        while (last || e->y0 == y) {
            if (last && last->y1 == y) {
                // exclude edge if y reachs its lower point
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
                // insert new edge into active list if y reachs its upper point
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
                    uint8_t *timg = data_ + width_ * channel_num_ * y;
                    int x1        = keep_prelast->x;
                    int x2        = prelast->x;

                    if (x1 > x2) {
                        int t = x1;

                        x1 = x2;
                        x2 = t;
                    }

                    x1 = (x1 + XY_ONE - 1) >> XY_SHIFT;
                    x2 = x2 >> XY_SHIFT;

                    // clip and draw the line
                    if (x1 < width_ && x2 >= 0) {
                        if (x1 < 0)
                            x1 = 0;
                        if (x2 >= width_)
                            x2 = width_ - 1;
                        // memset(timg + x1*channel_num_, color, (x2 - x1 + 1)*channel_num_);
                        for (int i = x1; i <= x2; i++) {
                            *(timg + i * channel_num_) = color;
                        }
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

void Graphic::FillHandleCollection(std::vector<PolyEdge> &edges, uint8_t color) {
    PolyEdge tmp;
    int i, y, total = static_cast<int>(edges.size());
    // int32_t size = width_ * height_;
    PolyEdge *e;
    int y_max = INT_MIN, x_max = INT_MIN, y_min = INT_MAX, x_min = INT_MAX;
    // int pix_size = 1;

    if (total < 2)
        return;

    for (i = 0; i < total; i++) {
        PolyEdge &e1 = edges[i];
        // Determine x-coordinate of the end of the edge.
        // (This is not necessary x-coordinate of any vertex in the array.)
        int x1 = e1.x + (e1.y1 - e1.y0) * e1.dx;
        y_min  = std::min(y_min, e1.y0);
        y_max  = std::max(y_max, e1.y1);
        x_min  = std::min(x_min, e1.x);
        x_max  = std::max(x_max, e1.x);
        x_min  = std::min(x_min, x1);
        x_max  = std::max(x_max, x1);
    }

    if (y_max < 0 || y_min >= height_ || x_max < 0 || x_min >= (width_ << XY_SHIFT))
        return;

    std::sort(edges.begin(), edges.end(), PolyEdge::CmpEdges());

    // start drawing
    tmp.y0 = INT_MAX;
    edges.push_back(tmp);   // after this point we do not add
                            // any elements to edges, thus we can use pointers
    i        = 0;
    tmp.next = 0;
    e        = &edges[i];
    y_max    = MIN(y_max, height_);

    for (y = e->y0; y < y_max; y++) {
        PolyEdge *last, *prelast, *keep_prelast;
        int sort_flag = 0;
        int draw      = 0;
        int clipline  = y < 0;

        prelast = &tmp;
        last    = tmp.next;
        while (last || e->y0 == y) {
            if (last && last->y1 == y) {
                // exclude edge if y reachs its lower point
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
                // insert new edge into active list if y reachs its upper point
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
                    uint8_t *timg = data_ + width_ * channel_num_ * y;
                    int x1        = keep_prelast->x;
                    int x2        = prelast->x;

                    if (x1 > x2) {
                        int t = x1;

                        x1 = x2;
                        x2 = t;
                    }

                    x1 = (x1 + XY_ONE - 1) >> XY_SHIFT;
                    x2 = x2 >> XY_SHIFT;

                    // clip and draw the line
                    if (x1 < width_ && x2 >= 0) {
                        if (x1 < 0)
                            x1 = 0;
                        if (x2 >= width_)
                            x2 = width_ - 1;
                        // memset(timg + x1*channel_num_, color, (x2 - x1 + 1)*channel_num_);
                        for (int i = x1; i <= x2; i++) {
                            *(timg + i * channel_num_) = color;
                        }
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

int32_t Graphic::GetArea() {
    if (data_ == NULL) {
        return -1;
    }

    int32_t area = 0;
    for (int i = 0; i < height_; i++) {
        int32_t i_width = i * width_;
        for (int j = 0; j < width_; j++) {
            if (data_[i_width + j] > 0) {
                area++;
            }
        }
    }

    return area;
}

void Graphic::SetGraph(uint8_t *data, int32_t w, int32_t h, int32_t channel_num) {
    data_  = data;
    width_ = w, height_ = h;
    channel_num_ = channel_num;
}

int32_t Graphic::GetSize(int32_t *w, int32_t *h) {
    int32_t s = width_ * height_;
    if (*w)
        *w = width_;
    if (*h)
        *h = height_;
    return s;
}

bool Graphic::ClipLine(PointI32 &pt1, PointI32 &pt2) {
    int64_t x1, y1, x2, y2;
    int c1, c2;
    int64_t right = width_ - 1, bottom = height_ - 1;

    if (width_ <= 0 || height_ <= 0)
        return false;

    x1 = pt1.x;
    y1 = pt1.y;
    x2 = pt2.x;
    y2 = pt2.y;
    c1 = (x1 < 0) + (x1 > right) * 2 + (y1 < 0) * 4 + (y1 > bottom) * 8;
    c2 = (x2 < 0) + (x2 > right) * 2 + (y2 < 0) * 4 + (y2 > bottom) * 8;

    if ((c1 & c2) == 0 && (c1 | c2) != 0) {
        int64_t a;
        if (c1 & 12) {
            a = c1 < 8 ? 0 : bottom;
            x1 += (a - y1) * (x2 - x1) / (y2 - y1);
            y1 = a;
            c1 = (x1 < 0) + (x1 > right) * 2;
        }
        if (c2 & 12) {
            a = c2 < 8 ? 0 : bottom;
            x2 += (a - y2) * (x2 - x1) / (y2 - y1);
            y2 = a;
            c2 = (x2 < 0) + (x2 > right) * 2;
        }
        if ((c1 & c2) == 0 && (c1 | c2) != 0) {
            if (c1) {
                a = c1 == 1 ? 0 : right;
                y1 += (a - x1) * (y2 - y1) / (x2 - x1);
                x1 = a;
                c1 = 0;
            }
            if (c2) {
                a = c2 == 1 ? 0 : right;
                y2 += (a - x2) * (y2 - y1) / (x2 - x1);
                x2 = a;
                c2 = 0;
            }
        }

        pt1.x = static_cast<int>(x1);
        pt1.y = static_cast<int>(y1);
        pt2.x = static_cast<int>(x2);
        pt2.y = static_cast<int>(y2);
    }

    return (c1 | c2) == 0;
}

Graphic::LineIterator::LineIterator(Graphic *g, PointI32 &pt1, PointI32 &pt2) {
    count = -1;

    if ((unsigned)pt1.x >= (unsigned)(g->width_) || (unsigned)pt2.x >= (unsigned)(g->width_) ||
        (unsigned)pt1.y >= (unsigned)(g->height_) || (unsigned)pt2.y >= (unsigned)(g->height_)) {
        if (!g->ClipLine(pt1, pt2)) {
            ptr = g->data_;
            err = plusDelta = minusDelta = plusStep = minusStep = count = 0;
            return;
        }
    }

    int bt_pix0 = g->channel_num_, bt_pix = bt_pix0;
    size_t istep = g->width_ * g->channel_num_;

    int dx = pt2.x - pt1.x;
    int dy = pt2.y - pt1.y;
    int s  = dx < 0 ? -1 : 0;

    dx = (dx ^ s) - s;
    dy = (dy ^ s) - s;
    pt1.x ^= (pt1.x ^ pt2.x) & s;
    pt1.y ^= (pt1.y ^ pt2.y) & s;

    ptr = reinterpret_cast<uint8_t *>(g->data_ + pt1.y * istep + pt1.x * bt_pix0);

    s     = dy < 0 ? -1 : 0;
    dy    = (dy ^ s) - s;
    istep = (istep ^ s) - s;

    s = dy > dx ? -1 : 0;

    /* conditional swaps */
    dx ^= dy & s;
    dy ^= dx & s;
    dx ^= dy & s;

    bt_pix ^= istep & s;
    istep ^= bt_pix & s;
    bt_pix ^= istep & s;

    err        = dx - (dy + dy);
    plusDelta  = dx + dx;
    minusDelta = -(dy + dy);
    plusStep   = static_cast<int>(istep);
    minusStep  = bt_pix;
    count      = dx + 1;

    this->ptr0     = g->data_;
    this->step     = static_cast<int>(g->width_);
    this->elemSize = bt_pix0;
}

}   // namespace LDCV
