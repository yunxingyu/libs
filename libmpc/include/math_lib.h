#pragma once

#ifndef M_PI_4
    #define M_PI_4 0.785398163397448309616   // pi/4
#endif

#ifndef M_PI_2
    #define M_PI_2 1.57079632679489661923   // pi/2
#endif

#ifndef M_PI
    #define M_PI 3.14159265358979323846   // pi
#endif

#ifndef M_2PI
    #define M_2PI 6.2831853071795864769
#endif

/**
 * @brief 角度转弧度
 */
#ifndef DEG2RAD
    #define DEG2RAD(x) ((x)*0.017453292519943)
#endif

/**
 * @brief 弧度转角度
 */
#ifndef RAD2DEG
    #define RAD2DEG(x) ((x)*57.2957795130823)
#endif

/**
 * @brief 将数值归一化到[0,2pi)
 */
template <class T>
inline void WrapTo2PiInPlace(T &a) {
    bool was_neg = a < 0;
    a            = fmod(a, static_cast<T>(2.0 * M_PI));
    if (was_neg)
        a += static_cast<T>(2.0 * M_PI);
}

/**
 * @brief 将数值归一化到[0,2pi)
 * @tparam T
 * @param a
 * @return T
 */
template <class T>
inline T WrapTo2Pi(T a) {
    WrapTo2PiInPlace(a);
    return a;
}

/**
 * @brief 将数值归一化到[-Pi,pi)
 */
template <class T>
inline T WrapToPi(T a) {
    return WrapTo2Pi(a + static_cast<T>(M_PI)) - static_cast<T>(M_PI);
}

/**
 * @brief 整数转换到0-360度
 * @param deg
 * @return int
 */
int WrapTo360Deg(int deg);

/**
 * @brief 整数转换到0-36000
 * @param deg
 * @return int
 */
int WrapTo360DegX1000(int deg);