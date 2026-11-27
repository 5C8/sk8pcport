// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector helpers private to imageoperate: an unaligned VMX load, and the operators on 8-bit texels
/// (rw::math::fpu::Vector4Template<unsigned char>) that rwmath's fpu templates cannot provide, since
/// these mix the byte vector with a float: scaling into a float vector, and division by a float.
///
/// The binary has an out-of-line copy of each of the four functions but no call to any of them: every
/// use was inlined, and the compiler still emits a COMDAT copy of an inline function the unit
/// references (the link kept unreferenced COMDATs, as for private_rectangle.h's Rectangle members).
/// Several files of the unit include this header (blend.cpp and dxtcommon.cpp use LoadUnaligned,
/// rotate.cpp the float scaling, resize.cpp the sum and the division), so the functions are inline.

#ifndef SOURCE_PRIVATE_VECTORUTIL_H
#define SOURCE_PRIVATE_VECTORUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include <vectorintrinsics.h>

#include "rw/math/fpu/vector4.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Loads 16 bytes from an address with any alignment into a vector register.
  \param data    Base address.
  \param offset  Byte offset of the first byte from data.
  \return        The 16 bytes at data + offset.
*/
// 0x83449B10
inline __vector4 LoadUnaligned(const unsigned char *address, unsigned int offset)
{
    // lvlx loads the bytes up to the next 16-byte boundary, lvrx the rest from the next block.
    return __vor(__lvlx(address, offset), __lvrx(address, offset + 16));
}

} // namespace imageoperate
} // namespace graphics

namespace math {
namespace fpu {

/**
  \brief A byte vector scaled by a float, as a float vector.
  \param scalar  Scale factor.
  \param vec     Byte vector.
  \return        Every element of vec, converted to float, times scalar.
*/
// 0x8345E5F0
inline Vector4Template<float> operator*(const float &scalar, const Vector4Template<unsigned char> &vec)
{
    Vector4Template<float> r(vec.x * scalar, vec.y * scalar, vec.z * scalar, vec.w * scalar);
    return r;
}

/**
  \brief The element-wise sum of two byte vectors (each element wraps modulo 256).
*/
// 0x8345E668
inline Vector4Template<unsigned char> operator+(const Vector4Template<unsigned char> &vec1, const Vector4Template<unsigned char> &vec2)
{
    Vector4Template<unsigned char> r(static_cast<unsigned char>(vec1.x + vec2.x), static_cast<unsigned char>(vec1.y + vec2.y),
                                     static_cast<unsigned char>(vec1.z + vec2.z), static_cast<unsigned char>(vec1.w + vec2.w));
    return r;
}

/**
  \brief A byte vector divided by a float: every element times the reciprocal of scalar, truncated
         back to a byte (texel averages write (a + b) / 2).
*/
// 0x8345E6B0
inline Vector4Template<unsigned char> operator/(Vector4Template<unsigned char> vec1, const float scalar)
{
    const float scalarInv = 1.0f / scalar;
    Vector4Template<unsigned char> r(static_cast<unsigned char>(vec1.x * scalarInv), static_cast<unsigned char>(vec1.y * scalarInv),
                                     static_cast<unsigned char>(vec1.z * scalarInv), static_cast<unsigned char>(vec1.w * scalarInv));
    return r;
}

} // namespace fpu
} // namespace math
} // namespace rw

#endif // SOURCE_PRIVATE_VECTORUTIL_H
