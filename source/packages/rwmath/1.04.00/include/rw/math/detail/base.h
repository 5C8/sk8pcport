// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Basic helpers of the math library (rw::math::detail): the alignment test, the unions that give
/// the bits of a float or a double, and the byte-order conversion of float arrays, which is empty
/// in this native big-endian build.
///
/// Written as the reference (RenderWare math 1.02 rw/math/detail/base.h), with its Flt32UInt32Union
/// and Flt64UInt64Union (layouts as the PDB: 4 and 8 bytes, both members at offset 0).

#ifndef RW_MATH_DETAIL_BASE_H
#define RW_MATH_DETAIL_BASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"

namespace rw {
namespace math {
namespace detail {

/**
  \brief True when ptr is a multiple of align (a power of two).
*/
inline bool IsAlignedTo(const void *ptr, uint32_t align)
{
    return 0 == (reinterpret_cast<intptr_t>(ptr) & static_cast<intptr_t>(align - 1));
}

/// A float and its 32-bit pattern: reads or writes the bits of a float.
union Flt32UInt32Union
{
    float f;
    unsigned int i;
};

/// A double and its 64-bit pattern: reads or writes the bits of a double.
union Flt64UInt64Union
{
    double f;
    uint64_t i;
};

/**
  \brief Converts an array of elements to the target byte order: nothing to do in this build (the
         data is already big-endian; a bare blr in the binary).
*/
// 0x833FFD90: EndianSwapArray<float>
template <class T>
inline void EndianSwapArray(T *, uint32_t)
{
}

} // namespace detail
} // namespace math
} // namespace rw

#endif // RW_MATH_DETAIL_BASE_H
