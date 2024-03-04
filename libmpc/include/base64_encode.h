
/**
 * @file base64_encode.h
 * @author TanHuan (th@ldrobot.com)
 * @brief 精简字符base64转换工具类
 * @version 0.1
 * @date 2021-06-29
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

/** \example sample_base64.cpp
 * This is an example of how to use the base64.
 * More details about this example.
 */

/** \example gtest_base64.cpp
 * This is an example of how to use the base64.
 * More details about this example.
 */

// base64encode.h - modified by David Lazar
// Originally:
// cencode.h - c header for a base64 encoding algorithm
// This is part of the libb64 project, and has been placed in the public domain.
// For details, see http://sourceforge.net/projects/libb64
// Copyright [year] <Copyright Owner>

#pragma once

#include <stddef.h>
#include <stdint.h>

typedef enum { step_A, step_B, step_C } base64_encodestep;

typedef struct {
    base64_encodestep step;
    uint8_t result;
} base64_encodestate;

/**
 * @brief 依次调用base64_encode_init base64_encode_update base64_encode_final
 * @param data
 * @param datalen
 * @param encoded
 * @return ptrdiff_t
 */
ptrdiff_t base64_encode(const uint8_t *data, uint64_t datalen, char *encoded);

void base64_encode_init(base64_encodestate *S);

ptrdiff_t base64_encode_update(base64_encodestate *S, const uint8_t *data, uint64_t datalen, char *encoded);

ptrdiff_t base64_encode_final(base64_encodestate *S, char *encoded);

