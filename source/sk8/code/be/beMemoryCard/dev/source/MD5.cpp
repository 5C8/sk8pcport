// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MD5: MD5 message digest (RFC 1321) of memory card data, as raw bytes or a hex string.

#include "be/beMemoryCard/dev/include/md5.hpp"
#include "xcore/impl/assert.h"
#include "rw/core/stdc/string.h"

// The four auxiliary functions of RFC 1321 (F and G in their xor forms).
#define F(x, y, z) ((z) ^ (((y) ^ (z)) & (x)))
#define G(x, y, z) ((y) ^ (((x) ^ (y)) & (z)))
#define H(x, y, z) ((x) ^ (y) ^ (z))
#define I(x, y, z) ((y) ^ ((x) | ~(z)))

#define ROTATE_LEFT(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

// One step of each round: a = b + ((a + f(b, c, d) + x + ac) <<< s).
#define FF(a, b, c, d, x, s, ac) { (a) += F((b), (c), (d)) + (x) + (ac); (a) = ROTATE_LEFT((a), (s)); (a) += (b); }
#define GG(a, b, c, d, x, s, ac) { (a) += G((b), (c), (d)) + (x) + (ac); (a) = ROTATE_LEFT((a), (s)); (a) += (b); }
#define HH(a, b, c, d, x, s, ac) { (a) += H((b), (c), (d)) + (x) + (ac); (a) = ROTATE_LEFT((a), (s)); (a) += (b); }
#define II(a, b, c, d, x, s, ac) { (a) += I((b), (c), (d)) + (x) + (ac); (a) = ROTATE_LEFT((a), (s)); (a) += (b); }

namespace EA {
namespace Memcard {

/**
  \brief Adds data to the hash. A finished hash is reset first, so Update after GetRaw starts a new one.
  \param buffer  Data.
  \param length  Size of the data; negative for a 0-terminated string.
*/
// 0x838D7A40
void MD5::Update(const void *buffer, int length)
{
    const unsigned char *_buffer = (const unsigned char *)buffer;

    if (computed == true)
        Reset();

#line 108
    XCORE_ASSERT(computed == false);

    if (length < 0)
        length = rw::core::stdc::StringLength((const char *)_buffer);

    // Fill the 64-byte block; each full block is transformed.
    unsigned int uIndex = uCount & 0x3F;
    for (; length > 0; --length)
    {
        strData[uIndex++] = *_buffer++;
        uCount++;

        if (uIndex == 64)
        {
            _Transform();
            uIndex = 0;
        }
    }
}

/**
  \brief Finishes the hash if needed and returns its 16 bytes.
  \return  The digest, or NULL when nothing was hashed.
*/
// 0x838D7B60
void *MD5::GetRaw()
{
    if (uCount == 0)
        return NULL;
    else if (computed == false)
        _Final();

#line 148
    XCORE_ASSERT(computed == true);
    return rawMD5;
}

/**
  \brief Finishes the hash if needed and returns it as a lowercase hex string.
  \return  The 32-digit string, or NULL when nothing was hashed.
*/
// 0x838D7BE8
const char *MD5::GetString()
{
    if (uCount == 0)
        return NULL;
    else if (computed == false)
        _Final();

#line 168
    XCORE_ASSERT(computed == true);
    return (const char *)strMD5;
}

/**
  \brief Hashes the 64-byte block in strData into uRegs (the 64 steps of RFC 1321).
*/
// 0x838D7C70
void MD5::_Transform()
{
    unsigned int uData[16];
    unsigned int a, b, c, d;
    unsigned char *pInput = strData;

#line 188
    XCORE_ASSERT(computed == false);

    // The block as 16 little-endian words (a and b serve as the word and byte index).
    for (a = b = 0; a < 16; a++, b += 4)
        uData[a] = pInput[b] | (pInput[b + 1] << 8) | (pInput[b + 2] << 16) | (pInput[b + 3] << 24);

    a = uRegs[0];
    b = uRegs[1];
    c = uRegs[2];
    d = uRegs[3];

    // Round 1
    FF(a, b, c, d, uData[ 0],  7, 0xD76AA478);
    FF(d, a, b, c, uData[ 1], 12, 0xE8C7B756);
    FF(c, d, a, b, uData[ 2], 17, 0x242070DB);
    FF(b, c, d, a, uData[ 3], 22, 0xC1BDCEEE);
    FF(a, b, c, d, uData[ 4],  7, 0xF57C0FAF);
    FF(d, a, b, c, uData[ 5], 12, 0x4787C62A);
    FF(c, d, a, b, uData[ 6], 17, 0xA8304613);
    FF(b, c, d, a, uData[ 7], 22, 0xFD469501);
    FF(a, b, c, d, uData[ 8],  7, 0x698098D8);
    FF(d, a, b, c, uData[ 9], 12, 0x8B44F7AF);
    FF(c, d, a, b, uData[10], 17, 0xFFFF5BB1);
    FF(b, c, d, a, uData[11], 22, 0x895CD7BE);
    FF(a, b, c, d, uData[12],  7, 0x6B901122);
    FF(d, a, b, c, uData[13], 12, 0xFD987193);
    FF(c, d, a, b, uData[14], 17, 0xA679438E);
    FF(b, c, d, a, uData[15], 22, 0x49B40821);

    // Round 2
    GG(a, b, c, d, uData[ 1],  5, 0xF61E2562);
    GG(d, a, b, c, uData[ 6],  9, 0xC040B340);
    GG(c, d, a, b, uData[11], 14, 0x265E5A51);
    GG(b, c, d, a, uData[ 0], 20, 0xE9B6C7AA);
    GG(a, b, c, d, uData[ 5],  5, 0xD62F105D);
    GG(d, a, b, c, uData[10],  9, 0x02441453);
    GG(c, d, a, b, uData[15], 14, 0xD8A1E681);
    GG(b, c, d, a, uData[ 4], 20, 0xE7D3FBC8);
    GG(a, b, c, d, uData[ 9],  5, 0x21E1CDE6);
    GG(d, a, b, c, uData[14],  9, 0xC33707D6);
    GG(c, d, a, b, uData[ 3], 14, 0xF4D50D87);
    GG(b, c, d, a, uData[ 8], 20, 0x455A14ED);
    GG(a, b, c, d, uData[13],  5, 0xA9E3E905);
    GG(d, a, b, c, uData[ 2],  9, 0xFCEFA3F8);
    GG(c, d, a, b, uData[ 7], 14, 0x676F02D9);
    GG(b, c, d, a, uData[12], 20, 0x8D2A4C8A);

    // Round 3
    HH(a, b, c, d, uData[ 5],  4, 0xFFFA3942);
    HH(d, a, b, c, uData[ 8], 11, 0x8771F681);
    HH(c, d, a, b, uData[11], 16, 0x6D9D6122);
    HH(b, c, d, a, uData[14], 23, 0xFDE5380C);
    HH(a, b, c, d, uData[ 1],  4, 0xA4BEEA44);
    HH(d, a, b, c, uData[ 4], 11, 0x4BDECFA9);
    HH(c, d, a, b, uData[ 7], 16, 0xF6BB4B60);
    HH(b, c, d, a, uData[10], 23, 0xBEBFBC70);
    HH(a, b, c, d, uData[13],  4, 0x289B7EC6);
    HH(d, a, b, c, uData[ 0], 11, 0xEAA127FA);
    HH(c, d, a, b, uData[ 3], 16, 0xD4EF3085);
    HH(b, c, d, a, uData[ 6], 23, 0x04881D05);
    HH(a, b, c, d, uData[ 9],  4, 0xD9D4D039);
    HH(d, a, b, c, uData[12], 11, 0xE6DB99E5);
    HH(c, d, a, b, uData[15], 16, 0x1FA27CF8);
    HH(b, c, d, a, uData[ 2], 23, 0xC4AC5665);

    // Round 4
    II(a, b, c, d, uData[ 0],  6, 0xF4292244);
    II(d, a, b, c, uData[ 7], 10, 0x432AFF97);
    II(c, d, a, b, uData[14], 15, 0xAB9423A7);
    II(b, c, d, a, uData[ 5], 21, 0xFC93A039);
    II(a, b, c, d, uData[12],  6, 0x655B59C3);
    II(d, a, b, c, uData[ 3], 10, 0x8F0CCC92);
    II(c, d, a, b, uData[10], 15, 0xFFEFF47D);
    II(b, c, d, a, uData[ 1], 21, 0x85845DD1);
    II(a, b, c, d, uData[ 8],  6, 0x6FA87E4F);
    II(d, a, b, c, uData[15], 10, 0xFE2CE6E0);
    II(c, d, a, b, uData[ 6], 15, 0xA3014314);
    II(b, c, d, a, uData[13], 21, 0x4E0811A1);
    II(a, b, c, d, uData[ 4],  6, 0xF7537E82);
    II(d, a, b, c, uData[11], 10, 0xBD3AF235);
    II(c, d, a, b, uData[ 2], 15, 0x2AD7D2BB);
    II(b, c, d, a, uData[ 9], 21, 0xEB86D391);

    uRegs[0] += a;
    uRegs[1] += b;
    uRegs[2] += c;
    uRegs[3] += d;
}

/**
  \brief Finishes the hash: pads the message with 0x80, zeros and its bit length, transforms the last block,
         and writes the digest as bytes (rawMD5) and as a hex string (strMD5).
*/
// 0x838D9638
void MD5::_Final()
{
    static const char hexChars[] = "0123456789abcdef";

    unsigned int uData = 0;
    int uIndex;
    unsigned char uPad = 0x80;

#line 309
    XCORE_ASSERT(computed == false);

    // 0x80, then zeros up to byte 56 of a block.
    uIndex = uCount & 0x3F;
    for (;;)
    {
        strData[uIndex++] = uPad;
        uPad = 0;

        if (uIndex == 64)
        {
            _Transform();
            uIndex = 0;
        }

        if (uIndex == 56)
            break;
    }

    // The message length in bits, little-endian 64-bit (the count of bytes fits 32 bits).
    strData[56] = (unsigned char)(uCount << 3);
    strData[57] = (unsigned char)(uCount >> 5);
    strData[58] = (unsigned char)(uCount >> 13);
    strData[59] = (unsigned char)(uCount >> 21);
    strData[60] = (unsigned char)(uCount >> 29);
    strData[61] = 0;
    strData[62] = 0;
    strData[63] = 0;
    _Transform();

    unsigned char *raw = rawMD5;
    char *str = (char *)strMD5;
    for (uIndex = 0; uIndex < 16; uIndex++)
    {
        if ((uIndex & 3) == 0)
            uData = uRegs[uIndex >> 2];

        *raw++ = (unsigned char)uData;
        *str++ = hexChars[(uData >> 4) & 0x0F];
        *str++ = hexChars[uData & 0x0F];
        uData >>= 8;
    }

    *str = 0;
    computed = true;
}

} // namespace Memcard
} // namespace EA

// The bulk build compiles other sources after this one.
#undef F
#undef G
#undef H
#undef I
#undef ROTATE_LEFT
#undef FF
#undef GG
#undef HH
#undef II
