// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The platform-specific inline functions of VecFloat: construction from a vector and GetVector.
/// vec_float_type_inline.h includes this file after it defines VecFloat.

#ifndef RW_MATH_VPU_DETAIL_VEC_FLOAT_TYPE_PLATFORM_INLINE_H
#define RW_MATH_VPU_DETAIL_VEC_FLOAT_TYPE_PLATFORM_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief A VecFloat of v, whose four elements must all hold the same value.
*/
// 0x827EEC80
inline VecFloat::VecFloat(VectorIntrinsicInParam v)
{
    #ifdef RW_MATH_ENABLE_ASSERTS
        // Compared as floats and as integers: a NaN differs from itself as a float, and some
        // vector unit results compare equal as floats although their bits differ.
        detail::VectorIntrinsicUnion unionVector;
        unionVector.vector = v;
        RW_MATH_ASSERT_MSG((unionVector.scalarFloat[0] == unionVector.scalarFloat[1]) &
                           (unionVector.scalarFloat[0] == unionVector.scalarFloat[2]) &
                           (unionVector.scalarFloat[0] == unionVector.scalarFloat[3])
                           || (unionVector.scalarUInt[0] == unionVector.scalarUInt[1]) &
                           (unionVector.scalarUInt[0] == unionVector.scalarUInt[2]) &
                           (unionVector.scalarUInt[0] == unionVector.scalarUInt[3]),
                           ("All element of input vector must be the same value to use this constructor."));
    #endif

    mV = v;
}

/**
  \brief The vector holding the value.
*/
// 0x83428D78
inline const VectorIntrinsic &VecFloat::GetVector() const
{
    return mV;
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VEC_FLOAT_TYPE_PLATFORM_INLINE_H
