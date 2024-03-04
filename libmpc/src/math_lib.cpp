#include "math_lib.h"

int WrapTo360Deg(int deg) {
    int ret = deg % 360;
    if (ret < 0) {
        ret = 360 + ret;
    }
    return ret;
}

int WrapTo360DegX1000(int deg) {
    int ret = deg % 360000;
    if (ret < 0) {
        ret = 360000 + ret;
    }
    return ret;
}