// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Small integer helpers of the RenderWare standard C layer: Min and Max.

#ifndef RW_CORE_STDC_UTIL_H
#define RW_CORE_STDC_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace stdc {

/**
  \brief The smaller of two signed integers.
  \param a  First value.
  \param b  Second value.
  \return   a if it is less than b, otherwise b.
*/
// 0x833BA288
inline int Min(int a, int b)
{
    return (a < b) ? a : b;
}

/**
  \brief The smaller of two unsigned integers.
  \param a  First value.
  \param b  Second value.
  \return   a if it is less than b, otherwise b.
*/
// 0x833BCA30
inline unsigned int Min(unsigned int a, unsigned int b)
{
    return (a < b) ? a : b;
}

/**
  \brief The larger of two unsigned integers.
  \param a  First value.
  \param b  Second value.
  \return   a if it is greater than b, otherwise b.
*/
// 0x833BCA40
inline unsigned int Max(unsigned int a, unsigned int b)
{
    return (a > b) ? a : b;
}

/// Default seed of CalculateCrc16.
enum UtilValues
{
    DEFAULT_CRC16_SEED = 64490,
};

/// Table-driven CRC checksums of a memory buffer: 16 bit (rwcrc16.cpp) and 32 bit (rwcrc32.cpp).
unsigned short CalculateCrc16(const void *buf, unsigned int bufsize, unsigned short seed);

unsigned int CalculateCrc32(const void *buf, unsigned int bufsize);

} // namespace stdc
} // namespace core
} // namespace rw

#endif // RW_CORE_STDC_UTIL_H
