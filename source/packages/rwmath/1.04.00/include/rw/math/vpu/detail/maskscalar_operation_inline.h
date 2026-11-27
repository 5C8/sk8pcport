// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The logical operations on MaskScalar: Not, And and Or, bit by bit on the whole vector.
///
/// Written as the reference (RenderWare math vpu/detail/maskscalar_operation_inline.h), whose
/// PDB line numbers this version has. Only these three have a copy in the binary; the reference's
/// Xor, CompEqual, CompNotEqual and Select on masks are not written (nothing shows that this
/// version has them).

#ifndef RW_MATH_VPU_DETAIL_MASKSCALAR_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_MASKSCALAR_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/maskscalar.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief The inverse of a mask (every bit flipped).
*/
// 0x82D05458
inline MaskScalar Not(const MaskScalar &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Not(result, a.mV);
    return MaskScalar(result);
}

/**
  \brief True where both masks are true (bitwise and).
*/
// 0x82D05470
inline MaskScalar And(const MaskScalar &a, const MaskScalar &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_And(result, a.mV, b.mV);
    return MaskScalar(result);
}

/**
  \brief True where either mask is true (bitwise or).
*/
// 0x82D05490
inline MaskScalar Or(const MaskScalar &a, const MaskScalar &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Or(result, a.mV, b.mV);
    return MaskScalar(result);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MASKSCALAR_OPERATION_INLINE_H
