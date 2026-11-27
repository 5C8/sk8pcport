// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Operations on rw::math::vpu::Mask3: the logical operators, mask comparison and the any/all
/// reductions (of x, y, z) to a MaskScalar.
///
/// Written as the reference (RenderWare math vpu/detail/mask3_operation_inline.h, VMX branch),
/// whose PDB line numbers this version has (Or and CompAnyTrue, the two functions with a copy in
/// the binary); as for Mask4, the reference's Select and RotateLeft/Right are later additions and
/// left out.

#ifndef RW_MATH_VPU_DETAIL_MASK3_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_MASK3_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/mask3.h"
#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"

namespace rw {
namespace math {
namespace vpu {

inline Mask3 Not(const Mask3 &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Not(result, a.mV);
    return Mask3(result);
}

inline Mask3 And(const Mask3 &a, const Mask3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_And(result, a.mV, b.mV);
    return Mask3(result);
}

// 0x82D09948
inline Mask3 Or(const Mask3 &a, const Mask3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Or(result, a.mV, b.mV);
    return Mask3(result);
}

inline Mask3 Xor(const Mask3 &a, const Mask3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Xor(result, a.mV, b.mV);
    return Mask3(result);
}

/**
  \brief The elements where the masks agree: the complement of their exclusive or.
*/
inline Mask3 CompEqual(const Mask3 &a, const Mask3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Xor(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask3(result);
}

inline Mask3 CompNotEqual(const Mask3 &a, const Mask3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Xor(result, a.mV, b.mV);
    return Mask3(result);
}

/**
  \brief True (all bits) when x, y or z is set: the most significant byte of each of them gathered
         into one word by a permute, then that word compared with zero and negated.
*/
// 0x82D09968
inline MaskScalar CompAnyTrue(const Mask3 &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_CompAnyTrueV3(result, a.mV);
    return MaskScalar(result);
}

/**
  \brief True (all bits) when x, y and z are all set.
*/
inline MaskScalar CompAllTrue(const Mask3 &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_CompAllTrueV3(result, a.mV);
    return MaskScalar(result);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MASK3_OPERATION_INLINE_H
