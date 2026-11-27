// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Operations on rw::math::vpu::Mask4: the logical operators, mask comparison and the any/all
/// reductions to a MaskScalar.
///
/// Written as the reference (RenderWare math vpu/detail/mask4_operation_inline.h, VMX branch)
/// with the functions of rwmath 1.02.00's file, whose PDB line numbers this version has (the
/// reference's Select and RotateLeft/Right are later additions); only And has a copy in the
/// binary.

#ifndef RW_MATH_VPU_DETAIL_MASK4_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_MASK4_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/mask4.h"
#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"

namespace rw {
namespace math {
namespace vpu {

inline Mask4 Not(const Mask4 &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Not(result, a.mV);
    return Mask4(result);
}

// 0x8341A430
inline Mask4 And(const Mask4 &a, const Mask4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_And(result, a.mV, b.mV);
    return Mask4(result);
}

inline Mask4 Or(const Mask4 &a, const Mask4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Or(result, a.mV, b.mV);
    return Mask4(result);
}

inline Mask4 Xor(const Mask4 &a, const Mask4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Xor(result, a.mV, b.mV);
    return Mask4(result);
}

/**
  \brief The mask of the elements where a and b are the same (not (a xor b)).
*/
inline Mask4 CompEqual(const Mask4 &a, const Mask4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Xor(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask4(result);
}

inline Mask4 CompNotEqual(const Mask4 &a, const Mask4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Xor(result, a.mV, b.mV);
    return Mask4(result);
}

/**
  \brief True when any element of a is set.
*/
inline MaskScalar CompAnyTrue(const Mask4 &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_CompAnyTrueV4(result, a.mV);
    return MaskScalar(result);
}

/**
  \brief True when every element of a is set.
*/
inline MaskScalar CompAllTrue(const Mask4 &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_CompAllTrueV4(result, a.mV);
    return MaskScalar(result);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MASK4_OPERATION_INLINE_H
