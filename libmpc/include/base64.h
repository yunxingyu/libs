
/**
 * @file base64.h
 * @author your name (th@ldrobot.com)
 * @brief base64加密解密类
 * @version 0.1
 * @date 2021-05-08
 * @copyright Copyright (c) 2021
 */

/** \example sample_base64.cpp
 * This is an example of how to use the base64.
 * More details about this example.
 */

/** \example gtest_base64.cpp
 * This is an example of how to use the base64.
 * More details about this example.
 */

#pragma once

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "openssl/bio.h"
#include "openssl/buffer.h"
#include "openssl/evp.h"

/**
 * @brief
 * @param buffer
 * @param length
 * @return char*
 */
char *base64Encode(const unsigned char *buffer, const size_t length);

/**
 * @brief
 * @param b64message
 * @param length
 * @param buffer
 * @return int
 */
int base64Decode(const char *b64message, const size_t length, unsigned char **buffer);

