
/**
 * @file pose2d.h
 * @author TanHuan (th@ldrobot.com)
 * @brief pose2d
 * @version 0.1
 * @date 2021-05-10
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

/** \example sample_pose.cpp
 * This is an example of how to use the pose2d.
 * More details about this example.
 */

#ifndef PROTOCOL_POSE_POSE2D_H_
#define PROTOCOL_POSE_POSE2D_H_

#include <inttypes.h>
#include <math.h>
#include <algorithm>

#ifdef USING_NEON
    #include <arm_neon.h>
#endif


#include "math_lib.h"
#include "math_table.h"
#include "date_time.h"

#pragma pack(push, 1)

class Pose2D {
 public:
    float x, y;

    Pose2D();
    Pose2D(const float _x, const float _y, const float phi);

    /**
     * @brief 加法重构：注意是带有矩阵旋转的重构
     * 相对于世界坐标系的A点 + 相对于A点坐标系的b 得到相对于世界坐标系的 C
     * @param b
     * @return Pose2D
     */
    Pose2D operator+(const Pose2D &b) const;

    /**
     * @brief 减法重构
     * 相对于世界坐标系的A - 相对于世界坐标系的B = A相对于B的坐标变换
     * @param b
     * @return Pose2D
     */
    Pose2D operator-(const Pose2D &b) const;

    /**
     * @brief A - pose(0,0,0)
     * @return Pose2D
     */
    Pose2D operator-();

    /**
     * @brief 等比例放大 x y phi 随后归一化角度
     * @param s
     */
    void operator*=(const float s);

    /**
     * @brief 
     * 
     * @param tmp 
     * @return Pose2D& 
     */
    Pose2D& operator= (const Pose2D &tmp);

    /**
     * @brief Set the Phi object
     * 设置角度，角度会被归一化到(-pi , pi)
     * @param phi
     */
    void SetPhi(float phi);

    /**
     * @brief 得到phi角
     * @return float
     */
    inline float Phi() const { return phi_; }

    /**
     * @brief 得到模长
     * @return float
     */
    inline float Normal() const { return sqrt(x * x + y * y); }

    /**
     * @brief 归一化角度
     */
    void NormalizePhi();

    /**
     * @brief 获得距离的平方
     * @param pose
     * @return float
     */
    float LineDistanceSq(const Pose2D *pose);

    /**
     * @brief 获得角度的差值
     * @param pose
     * @return float
     */
    float AngleDifference(const Pose2D *pose);

    /**
     * @brief 重置
     * @param x
     * @param y
     * @param phi
     */
    void Reset(float _x = 0.0f, float _y = 0.0, float phi = 0.0f);

    /**
     * @brief Get the Distance object
     * 得到两点之间的距离
     * @param point
     * @return float
     */
    float GetDistance(Pose2D point);

    /**
     * @brief 得到A相对于B之间的变换
     * @param A
     * @param B
     */
    void ComposeFrom(const Pose2D &A, const Pose2D &B);

    /**
     * @brief 得到A相对于B直接的变化的逆矩阵(B相对于A的变换)
     * @param A
     * @param B
     */
    void InverseComposeFrom(const Pose2D &A, const Pose2D &B);

    /**
     * @brief Get the Float Buffer object
     * 用x y phi 填充数据ptrf
     * @param ptrf
     */
    void GetFloatBuffer(float *ptrf);

 private:
    float phi_;

#ifdef USE_SIN_COS_TABLE
    mutable float sin_phi_ = 0;
    mutable float cos_phi_ = 0;
    void UpdateSinCosCache() const {
        sin_phi_ = GetSin(phi_);
        cos_phi_ = GetCos(phi_);
    }
#endif
};

inline float Pose2D::GetDistance(Pose2D point) {
    return sqrt((x - point.x) * (x - point.x) + (y - point.y) * (y - point.y));
}

inline void Pose2D::SetPhi(float phi) {
    phi_ = phi;
    NormalizePhi();
}

inline Pose2D Pose2D::operator+(const Pose2D &b) const {
#ifdef USE_SIN_COS_TABLE
    UpdateSinCosCache();
#else
    float cos_phi_ = cos(phi_);
    float sin_phi_ = sin(phi_);
#endif

#ifdef USING_NEON
    // 待优化，没有提升性能
    // | cos -sin  X |		|b.x|
    // | sin cos   Y | * 	|b.y|
    // | 0    0   1  |		|1	|
    float32x4_t v1 = {b.x, b.y, 1.0};
    float32x4_t v2 = {cos_phi_, -sin_phi_, x};
    float32x4_t v3 = {sin_phi_, cos_phi_, y};

    float32x4_t v1xv2 = vmulq_f32(v1, v2);
    float32x4_t v1xv3 = vmulq_f32(v1, v3);

    // 将neon float32x4_t的4个参数求和
    float32x2_t ss , ss_2;
    ss = vadd_f32(vget_low_f32(v1xv2), vget_high_f32(v1xv2));
    ss_2 = vpadd_f32(ss, ss);
    float x = vget_lane_f32(ss_2, 0);

    ss = vadd_f32(vget_low_f32(v1xv2), vget_high_f32(v1xv2));
    ss_2 = vpadd_f32(ss, ss);
    float y = vget_lane_f32(ss_2, 0);

    // float phi = 0;
    return Pose2D(x, y, phi_ + b.phi_);
#else
    return Pose2D(x + b.x * cos_phi_ - b.y * sin_phi_, y + b.x * sin_phi_ + b.y * cos_phi_, phi_ + b.phi_);
#endif
}

inline Pose2D Pose2D::operator-(const Pose2D &b) const {
    Pose2D ret;
    ret.InverseComposeFrom(*this, b);
    return ret;
}

inline void Pose2D::InverseComposeFrom(const Pose2D &a, const Pose2D &b) {
#ifdef USE_SIN_COS_TABLE
    b.UpdateSinCosCache();
    x = (a.x - b.x) * b.cos_phi_ + (a.y - b.y) * b.sin_phi_;
    y = -(a.x - b.x) * b.sin_phi_ + (a.y - b.y) * b.cos_phi_;
#else
    float cos_phi = cos(b.phi_);
    float sin_phi = sin(b.phi_);
    x              = (a.x - b.x) * cos_phi + (a.y - b.y) * sin_phi;
    y              = -(a.x - b.x) * sin_phi + (a.y - b.y) * cos_phi;
#endif

    SetPhi(a.phi_ - b.phi_);
}

struct Pose2DInt {
    Pose2DInt() : x(0), y(0), phi(0) {}
    Pose2DInt(int32_t _x, int32_t _y, int32_t _phi) {
        x   = _x;
        y   = _y;
        phi = _phi;
    }
    int32_t x, y, phi;   //!< Bin indices

    struct lt_operator {
        inline bool operator()(const Pose2DInt &s1, const Pose2DInt &s2) const {
            if (s1.x < s2.x)
                return true;
            if (s1.x > s2.x)
                return false;
            if (s1.y < s2.y)
                return true;
            if (s1.y > s2.y)
                return false;
            return s1.phi < s2.phi;
        }
    };
};

struct PoseTime {
    Pose2D pos;
    TimeStamp time;
    PoseTime() {
        pos.Reset(0, 0, 0);
        time = 0;
    }

    PoseTime(const Pose2D &in_pos, const TimeStamp &in_time) : pos(in_pos), time(in_time) {}
};

#pragma pack(pop)

#endif   // PROTOCOL_POSE_POSE2D_H_
