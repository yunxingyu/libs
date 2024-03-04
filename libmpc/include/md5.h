
/**
 * @file md5.h
 * @author TanHuan (th@ldrobot.com)
 * @brief md5工具类
 * @version 0.1
 * @date 2021-06-29
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

// Copyright (C) 1991-2, RSA Data Security, Inc. Created 1991. All
// rights reserved.
//
// License to copy and use this software is granted provided that it
// is identified as the "RSA Data Security, Inc. MD5 Message-Digest
// Algorithm" in all material mentioning or referencing this software
// or this function.
//
// License is also granted to make and use derivative works provided
// that such works are identified as "derived from the RSA Data
// Security, Inc. MD5 Message-Digest Algorithm" in all material
// mentioning or referencing the derived work.
//
// RSA Data Security, Inc. makes no representations concerning either
// the merchantability of this software or the suitability of this
// software for any particular purpose. It is provided "as is"
// without express or implied warranty of any kind.
//
// These notices must be retained in any copies of any part of this
// documentation and/or software.
// The original md5 implementation avoids external libraries.
// This version has dependency on stdio.h for file input and
// string.h for memcpy.
//
// copy from https://bobobobo.wordpress.com/2010/10/17/md5-c-implementation/

#pragma once

#include <stdio.h>
#include <string.h>

#include <cstdint>

// convenient object that wraps
// the C-functions for use in C++ only
class MD5 {
 private:
    struct __context_t {
        uint32_t state[4];        /* state (ABCD) */
        uint32_t count[2];        /* number of bits, modulo 2^64 (lsb first) */
        unsigned char buffer[64]; /* input buffer */
    } context;

#if _MSC_VER
    #pragma region static helper functions
#endif

    // The core of the MD5 algorithm is here.
    // MD5 basic transformation. Transforms state based on block.
    static void MD5Transform(uint32_t state[4], unsigned char block[64]);

    // Encodes input (uint32_t) into output (unsigned char). Assumes len is
    // a multiple of 4.
    static void Encode(unsigned char *output, uint32_t *input, unsigned int len);

    // Decodes input (unsigned char) into output (uint32_t). Assumes len is
    // a multiple of 4.
    static void Decode(uint32_t *output, unsigned char *input, unsigned int len);

 public:
    // MAIN FUNCTIONS
    MD5();

    // MD5 initialization. Begins an MD5 operation, writing a new context.
    void Init();

    // MD5 block update operation. Continues an MD5 message-digest
    // operation, processing another message block, and updating the
    // context.
    // input block
    // length of input block
    void Update(unsigned char *input, unsigned int inputLen);

    // MD5 finalization. Ends an MD5 message-digest operation, writing the
    // the message digest and zeroizing the context.
    // Writes to digestRaw
    void Final();

    /// Buffer must be 32+1 (nul) = 33 chars long at least
    void writeToString();

 public:
    // an MD5 digest is a 16-byte number (32 hex digits)
    uint8_t digestRaw[16] = {0};

    // This version of the digest is actually
    // a "printf'd" version of the digest.
    char digestChars[33] = {0};

    /// Load a file from disk and digest it
    // Digests a file and returns the result.
    char *digestFile(const char *filename);

    /// Digests a byte-array already in memory
    char *digestMemory(uint8_t *memchunk, int len);

    // Digests a string and prints the result.
    char *digestString(char *str);
};
