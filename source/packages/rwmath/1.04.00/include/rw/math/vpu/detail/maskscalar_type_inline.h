// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline members of rw::math::vpu::MaskScalar: the constructors, the assignment, and the
/// conversions to bool and to a 32-bit mask.
///
/// Written as the reference (RenderWare math vpu/detail/maskscalar_type_inline.h, Xbox 360
/// branch) with the members of this version (no SetTrue/SetFalse). MaskScalar(bool),
/// MaskScalar(unsigned int) and ToUInt32 have no copy in the binary, but the gaps in the PDB line
/// numbers show them; they are written as the reference. The asserts of the reference are
/// compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_MASKSCALAR_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_MASKSCALAR_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/maskscalar.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief Leaves the mask uninitialized.
*/
// 0x82D05030
inline MaskScalar::MaskScalar()
{
}

/**
  \brief Copies a mask.
*/
// 0x82D05038
#if !RW_MATH_VPU_IMPLICIT_COPY
inline MaskScalar::MaskScalar(const MaskScalar &v)
    : mV(v.mV)
{
}
#endif

/**
  \brief Copies a mask.
  \return This mask.
*/
// 0x82D05048
inline MaskScalar &MaskScalar::operator=(const MaskScalar &v)
{
    mV = v.mV;
    return *this;
}

/**
  \brief Makes a mask from a vector whose elements are all set or all clear.
*/
// 0x82D05058
inline MaskScalar::MaskScalar(const __vector4 &v)
    : mV(v)
{
}

/**
  \brief Makes the mask of a bool: all bits set for true, all clear for false.
*/
inline MaskScalar::MaskScalar(bool v)
{
    RW_MATH_VPU_CreateVectorMaskFromBool(mV, v);
}

/**
  \brief Makes a mask with v in every element.
*/
inline MaskScalar::MaskScalar(unsigned int v)
{
    detail::VectorIntrinsicUnion value;
    value.scalarUInt[0] = v;
    value.scalarUInt[1] = v;
    value.scalarUInt[2] = v;
    value.scalarUInt[3] = v;
    mV = value.vector;
}

/**
  \brief The mask as a bool.
  \return False when every element is zero, true otherwise.
*/
// 0x82D05068
inline bool MaskScalar::GetBool() const
{
    // An all-set mask is a NaN, so it cannot be compared with true; it is compared with zero.
    bool equalToFalse;
    RW_MATH_VPU_IsEqualV4(equalToFalse, mV, RW_MATH_VPU_GetZero_R());
    return !equalToFalse;
}

/**
  \brief The mask's first element as an unsigned integer.
*/
inline unsigned int MaskScalar::ToUInt32() const
{
    detail::VectorIntrinsicUnion value;
    value.vector = mV;
    return value.scalarUInt[0];
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MASKSCALAR_TYPE_INLINE_H
