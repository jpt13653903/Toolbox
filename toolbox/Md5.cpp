/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
------------------------------------------------------------------------------*/

#include "Md5.h"
//------------------------------------------------------------------------------

#include "FancyPrint.h"
//------------------------------------------------------------------------------

using std::string;
using namespace toolbox;
//------------------------------------------------------------------------------

uint8_t Md5::md5_byte(uint32_t byte_index)
{
    check(byte_index < padded_length, return 0);

    // The padding values are hard-coded according to the MD5 padding rules.
    // Refer to RFC 1321 for more information.
    if(byte_index <  length         ) return data[byte_index];
    if(byte_index == length         ) return 0x80;
    if(byte_index <  padded_length-8) return 0x00;

    uint64_t bit_length = length * 8LL;
    return (bit_length >> (8*((byte_index+8) - padded_length))) & 0xFF;
}
//------------------------------------------------------------------------------

void Md5::md5_block(uint32_t block_index, uint32_t* block)
{
    for(int n = 0; n < 16; n++){
        block[n] = (md5_byte(64*block_index + 4*n    )      )
                 | (md5_byte(64*block_index + 4*n + 1) <<  8)
                 | (md5_byte(64*block_index + 4*n + 2) << 16)
                 | (md5_byte(64*block_index + 4*n + 3) << 24);
    }
}
//------------------------------------------------------------------------------

void Md5::digest(const uint8_t* data, uint32_t length, uint32_t* result)
{
    check(data  , return);
    check(result, return);

    this->data   = data;
    this->length = length;

    // The padding lengths are hard-coded according to the MD5 padding rules.
    // Refer to RFC 1321 for more information.
    padded_length = length + 1;                      // Append the single high bit
    while(padded_length % 64 != 56) padded_length++; // Append the zeros
    padded_length += 8;                              // Append the length

    // Per-round shift amounts
    uint32_t shift[4][4] = {
        { 7, 12, 17, 22 },
        { 5,  9, 14, 20 },
        { 4, 11, 16, 23 },
        { 6, 10, 15, 21 }
    };

    uint32_t k[64] = { // floor(2^32 * abs(sin(n + 1)))
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
        0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
        0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
        0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
        0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
        0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
        0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
        0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
        0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
    };

    uint32_t a0 = 0x67452301;
    uint32_t b0 = 0xefcdab89;
    uint32_t c0 = 0x98badcfe;
    uint32_t d0 = 0x10325476;

    uint32_t block[16];

    for(uint32_t block_index = 0; block_index < padded_length/64; block_index++){
        md5_block(block_index, block);

        uint32_t a = a0;
        uint32_t b = b0;
        uint32_t c = c0;
        uint32_t d = d0;

        for(int n = 0; n < 64; n++){
            uint32_t f, g;

            if(n < 16){
                f = (b & c) | ((~b) & d);
                g = n;
            }
            else if(n < 32){
                f = (d & b) | ((~d) & c);
                g = (5*n + 1) % 16;
            }
            else if(n < 48){
                f = b ^ c ^ d;
                g = (3*n + 5) % 16;
            }
            else{
                f = c ^ (b | (~d));
                g = (7*n) % 16;
            }
            f = f + a + k[n] + block[g];
            a = d;
            d = c;
            c = b;
            b = b + ((f >> (32-shift[n/16][n%4])) | (f << shift[n/16][n%4]));
        }
        a0 += a;
        b0 += b;
        c0 += c;
        d0 += d;
    }

    result[0] = a0;
    result[1] = b0;
    result[2] = c0;
    result[3] = d0;
}
//------------------------------------------------------------------------------

void Md5::digest(const char* data, uint32_t* result)
{
    uint32_t length;
    for(length = 0; data[length]; length++);
    digest((uint8_t*)data, length, result);
}
//------------------------------------------------------------------------------

string Md5::to_string(const uint32_t* digest)
{
    static constexpr char hex[] = "0123456789abcdef";

    string result;
    result.reserve(32);

    for(int n = 0; n < 4; n++){
        for(int shift = 0; shift < 32; shift += 8){
            const uint32_t byte = (digest[n] >> shift) & 0xFF;
            result += hex[byte >> 4];
            result += hex[byte & 0xF];
        }
    }
    return result;
}
//------------------------------------------------------------------------------

string Md5::digest(const uint8_t* data, uint32_t length)
{
    uint32_t result[4];
    digest(data, length, result);
    return to_string(result);
}
//------------------------------------------------------------------------------

string Md5::digest(const char* data)
{
    uint32_t result[4];
    digest(data, result);
    return to_string(result);
}
//------------------------------------------------------------------------------

