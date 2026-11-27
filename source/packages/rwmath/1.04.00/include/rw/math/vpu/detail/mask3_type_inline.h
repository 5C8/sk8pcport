// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The inline members of rw::math::vpu::Mask3: construction from masks, integers, booleans and
/// vectors, and element access.
///
/// Written as the reference (RenderWare math vpu/detail/mask3_type_inline.h, VMX branch) for the
/// members rw/math/vpu/mask3.h declares; only the vector constructor has a copy in the binary.
/// The copy constructor and the assignment (user-declared in the PDB, always inlined, in the form
/// of rwmath 1.02.00) have none. This version has no MaskScalar constructor, SetTrue or SetFalse.

#ifndef RW_MATH_VPU_DETAIL_MASK3_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_MASK3_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/maskscalar_type_inline.h"
#include "rw/math/vpu/mask3.h"

namespace rw {
namespace math {
namespace vpu {

inline Mask3::Mask3()
{
}

/**
  \brief Copies a mask.
*/
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Mask3::Mask3(const Mask3 &v)
    : mV(v.mV)
{
}
#endif

/**
  \brief Copies a mask.
  \return This mask.
*/
inline Mask3 &Mask3::operator=(const Mask3 &v)
{
    mV = v.mV;
    return *this;
}

// 0x82D05500
inline Mask3::Mask3(const __vector4 &v)
    : mV(v)
{
}

/**
  \brief A mask of all bits set for each true argument, clear for each false one (w clear).
*/
inline Mask3::Mask3(bool x, bool y, bool z)
{
    VectorIntrinsic xVec, yVec, zVec;
    RW_MATH_VPU_CreateVectorMaskFromBool(xVec, x);
    RW_MATH_VPU_CreateVectorMaskFromBool(yVec, y);
    RW_MATH_VPU_CreateVectorMaskFromBool(zVec, z);
    RW_MATH_VPU_ExtractXElementsAsVectorA3V3(mV, xVec, yVec, zVec);
}

/**
  \brief A mask from three 32-bit element masks, written through memory.
*/
inline Mask3::Mask3(unsigned int xMask, unsigned int yMask, unsigned int zMask)
{
    detail::VectorIntrinsicUnion value;
    value.scalarUInt[0] = xMask;
    value.scalarUInt[1] = yMask;
    value.scalarUInt[2] = zMask;
    mV = value.vector;
}

inline Mask3::Mask3(const MaskScalar &x, const MaskScalar &y, const MaskScalar &z)
{
    RW_MATH_VPU_CreateVectorAxisA3_I(mV, x.mV, VectorAxisX, y.mV, VectorAxisY, z.mV, VectorAxisZ);
}

inline MaskScalar Mask3::GetX() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_Splat_I(result, mV, 0);
    return MaskScalar(result);
}

inline MaskScalar Mask3::GetY() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_Splat_I(result, mV, 1);
    return MaskScalar(result);
}

inline MaskScalar Mask3::GetZ() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_Splat_I(result, mV, 2);
    return MaskScalar(result);
}

inline void Mask3::SetX(const MaskScalar &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, v.mV, VectorAxisX);
}

inline void Mask3::SetY(const MaskScalar &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, v.mV, VectorAxisX);
}

inline void Mask3::SetZ(const MaskScalar &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, v.mV, VectorAxisX);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MASK3_TYPE_INLINE_H
