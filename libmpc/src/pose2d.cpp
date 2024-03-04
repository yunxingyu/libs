#include "pose2d.h"

#include <stdio.h>
#include <string.h>

#include "math_lib.h"

Pose2D::Pose2D() {
    x = y = phi_ = 0;

#ifdef USE_SIN_COS_TABLE
    sin_phi_ = 0.0;
    cos_phi_ = 1.0;
#endif
}

Pose2D::Pose2D(const float _x, const float _y, const float phi) {
    x = _x;
    y = _y;
    SetPhi(phi);

#ifdef USE_SIN_COS_TABLE
    sin_phi_ = 0.0;
    cos_phi_ = 0.0;
#endif
}

// a_c_R = a_b_R * b_c_R
// Pose2D a_c_R = Pose2D(a_b_R)+ Pose2D(b_c_R)
Pose2D Pose2D::operator-() {
    Pose2D b_;
    b_.InverseComposeFrom(Pose2D(0, 0, 0), *this);
    return b_;
}

void Pose2D::operator*=(const float s) {
    x *= s;
    y *= s;
    phi_ *= s;
    NormalizePhi();
}


Pose2D& Pose2D::operator= (const Pose2D &tmp){
    if (&tmp == this) {
        return *this;
    }
    x = tmp.x;
    y = tmp.y;
    phi_ = tmp.Phi();
    return *this;
}


void Pose2D::NormalizePhi() { phi_ = WrapToPi(phi_); }

float Pose2D::LineDistanceSq(const Pose2D *pose) {
    float dx = x - pose->x;
    float dy = y - pose->y;
    return dx * dx + dy * dy;
}

float Pose2D::AngleDifference(const Pose2D *pose) {
    float v = phi_ - pose->phi_;
    return fabs(WrapToPi(v));
}

void Pose2D::Reset(float _x, float _y, float phi) {
    x    = _x;
    y    = _y;
    phi_ = phi;
}

void Pose2D::ComposeFrom(const Pose2D &a, const Pose2D &b) {
#ifdef USE_SIN_COS_TABLE
    a.UpdateSinCosCache();
    // Use temporary variables for the cases (a==this) or (b==this)
    const float new_x = a.x + b.x * a.cos_phi_ - b.y * a.sin_phi_;
    const float new_y = a.y + b.x * a.sin_phi_ + b.y * a.cos_phi_;
#else
    float cos_phi_     = cos(phi_);
    float sin_phi_     = sin(phi_);
    const float new_x = a.x + b.x * cos_phi_ - b.y * sin_phi_;
    const float new_y = a.y + b.x * sin_phi_ + b.y * cos_phi_;
#endif

    x = new_x;
    y = new_y;
    SetPhi(a.phi_ + b.phi_);
}

void Pose2D::GetFloatBuffer(float *ptrf) {
    *ptrf++   = x;
    *ptrf++   = y;
    (*ptrf++) = phi_;
}
