// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The inline members of rw::math::vpu::Mask4: construction from masks, integers, booleans and
/// vectors, assignment, and element access.
///
/// Written as the reference (RenderWare math vpu/detail/mask4_type_inline.h, VMX branch) in the
/// order of rwmath 1.02.00's file, whose PDB line numbers this version has; the copy constructor,
/// the assignment and the vector constructor have copies in the binary. The MaskScalar x4
/// constructor merges the elements with two permutes and a shift, as that version does.

#ifndef RW_MATH_VPU_DETAIL_MASK4_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_MASK4_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/maskscalar_type_inline.h"
#include "rw/math/vpu/mask4.h"

namespace rw {
namespace math {
namespace vpu {

inline Mask4::Mask4()
{
}

// 0x8341A2B8
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Mask4::Mask4(const Mask4 &v)
    : mV(v.mV)
{
}
#endif

// 0x8341A2C8
inline Mask4 &Mask4::operator=(const Mask4 &v)
{
    mV = v.mV;
    return *this;
}

// 0x82EE2F58
inline Mask4::Mask4(const __vector4 &v)
    : mV(v)
{
}

/**
  \brief A mask of all bits set for each true argument, clear for each false one.
*/
inline Mask4::Mask4(bool x, bool y, bool z, bool w)
{
    VectorIntrinsic xVec, yVec, zVec, wVec;
    RW_MATH_VPU_CreateVectorMaskFromBool(xVec, x);
    RW_MATH_VPU_CreateVectorMaskFromBool(yVec, y);
    RW_MATH_VPU_CreateVectorMaskFromBool(zVec, z);
    RW_MATH_VPU_CreateVectorMaskFromBool(wVec, w);
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, xVec, yVec, zVec, wVec);
}

/**
  \brief A mask from four 32-bit element masks, written through memory.
*/
inline Mask4::Mask4(unsigned int xMask, unsigned int yMask, unsigned int zMask, unsigned int wMask)
{
    detail::VectorIntrinsicUnion value;
    value.scalarUInt[0] = xMask;
    value.scalarUInt[1] = yMask;
    value.scalarUInt[2] = zMask;
    value.scalarUInt[3] = wMask;
    mV = value.vector;
}

inline Mask4::Mask4(const MaskScalar &x, const MaskScalar &y, const MaskScalar &z, const MaskScalar &w)
{
    RW_MATH_VPU_CreateVectorAxisA4_I(mV, x.mV, VectorAxisX, y.mV, VectorAxisY, z.mV, VectorAxisZ, w.mV, VectorAxisW);
}

inline MaskScalar Mask4::GetX() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_Splat_I(result, mV, 0);
    return MaskScalar(result);
}

inline MaskScalar Mask4::GetY() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_Splat_I(result, mV, 1);
    return MaskScalar(result);
}

inline MaskScalar Mask4::GetZ() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_Splat_I(result, mV, 2);
    return MaskScalar(result);
}

inline MaskScalar Mask4::GetW() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_Splat_I(result, mV, 3);
    return MaskScalar(result);
}

inline void Mask4::SetX(const MaskScalar &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, v.mV, VectorAxisX);
}

inline void Mask4::SetY(const MaskScalar &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, v.mV, VectorAxisX);
}

inline void Mask4::SetZ(const MaskScalar &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, v.mV, VectorAxisX);
}

inline void Mask4::SetW(const MaskScalar &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, v.mV, VectorAxisX);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MASK4_TYPE_INLINE_H
