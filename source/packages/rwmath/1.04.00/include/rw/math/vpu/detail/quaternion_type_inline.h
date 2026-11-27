// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The inline members of rw::math::vpu::Quaternion: construction, element access and assignment.
///
/// Written as the reference (RenderWare math vpu/detail/quaternion_type_inline.h); the PDB line
/// numbers of this version are the reference's without its three Vector3 + w constructors (21
/// lines; this version does not declare them) and without its RW_MATH_VPU_MEMBER_INIT_FUNCTION
/// and RW_MATH_VEC_INTRINSIC_MEMBER_VALIDATE_FUNCTION_4 blocks. The members without a copy in the
/// binary sit in the gaps of those line numbers and are written as the reference too. The member
/// templates (the constructor and Set from four VecFloatRefs, SetComponent, SetX..SetW) are
/// declared in rw/math/vpu/quaternion.h, which includes this file at its end as the reference
/// does. The reference's fpu::QuaternionTemplate constructor is left out (no fpu/quaternion.h in
/// this tree), and so is its EndianSwap(Quaternion) (not in the binary nor declared in this
/// tree). The asserts of the reference are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_QUATERNION_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_QUATERNION_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/quaternion.h"

namespace rw {
namespace math {
namespace vpu {

// 0x82974740
inline Quaternion::Quaternion(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w)
    : mV(_asmCreateVectorAxis<VectorAxisX, VectorAxisY, VectorAxisZ, VectorAxisW>(
        x.mV, y.mV, z.mV, w.mV))
{
}

/**
  \brief A quaternion from four elements of vectors, each picked by an index known at run time.
*/
inline Quaternion::Quaternion(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z, const VecFloatRefIndex &w)
{
    VectorIntrinsic xV, yV, zV, wV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_Splat(wV, w.mV, w.mIndex);
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, xV, yV, zV, wV);
}

// 0x83434580: Quaternion<3,3,3,3>
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
inline Quaternion::Quaternion(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> w)
    : mV(_asmCreateVectorAxis<XSRC_INDEX, YSRC_INDEX, ZSRC_INDEX, WSRC_INDEX>(
        x.mV, y.mV, z.mV, w.mV))
{
}

/**
  \brief Sets (x, y, z, w) as the constructor does: two permutes and a shift taking x.x, y.y, z.z
         and w.w (the reference merges the x elements instead).
*/
// 0x82841A78
inline void Quaternion::Set(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w)
{
    mV = _asmCreateVectorAxis<VectorAxisX, VectorAxisY, VectorAxisZ, VectorAxisW>(x.mV, y.mV, z.mV, w.mV);
}

inline void Quaternion::Set(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z, const VecFloatRefIndex &w)
{
    VectorIntrinsic xV, yV, zV, wV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_Splat(wV, w.mV, w.mIndex);
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, xV, yV, zV, wV);
}

template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
inline void Quaternion::Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> w)
{
    RW_MATH_VPU_CreateVectorAxisA4_I(mV, x.mV, XSRC_INDEX, y.mV, YSRC_INDEX, z.mV, ZSRC_INDEX, w.mV, WSRC_INDEX);
}

/**
  \brief Sets element i to value, through memory (the vector stored, the float written, the
         vector loaded back).
*/
// 0x827EF408
inline void Quaternion::SetComponent(int i, float value)
{
    detail::VectorIntrinsicUnion temp;
    temp.vector = mV;
    temp.scalarFloat[i] = value;
    mV = temp.vector;
}

inline void Quaternion::SetComponent(int i, const VecFloat &value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, VectorAxisX);
}

inline void Quaternion::SetComponent(int i, const VecFloatRefIndex &value)
{
    RW_MATH_VPU_SwizzleStore_V_V(mV, mV, i, value.mV, value.mIndex);
}

template <VectorAxis INDEX>
inline void Quaternion::SetComponent(int i, VecFloatRef<INDEX> value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, INDEX);
}

// 0x827EF440
inline void Quaternion::SetX(float x)
{
    SetComponent(0, x);
}

// 0x82E8C5B0
inline void Quaternion::SetX(const VecFloat &x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, VectorAxisX);
}

inline void Quaternion::SetX(const VecFloatRefIndex &x)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisX, x.mV, x.mIndex);
}

template <VectorAxis INDEX>
inline void Quaternion::SetX(VecFloatRef<INDEX> x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, INDEX);
}

// 0x827EF468
inline void Quaternion::SetY(float y)
{
    SetComponent(1, y);
}

// 0x82E8C5D0
inline void Quaternion::SetY(const VecFloat &y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, VectorAxisY);
}

inline void Quaternion::SetY(const VecFloatRefIndex &y)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisY, y.mV, y.mIndex);
}

template <VectorAxis INDEX>
inline void Quaternion::SetY(VecFloatRef<INDEX> y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, INDEX);
}

// 0x827EF490
inline void Quaternion::SetZ(float z)
{
    SetComponent(2, z);
}

// 0x82E8C5F0
inline void Quaternion::SetZ(const VecFloat &z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, VectorAxisZ);
}

inline void Quaternion::SetZ(const VecFloatRefIndex &z)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisZ, z.mV, z.mIndex);
}

template <VectorAxis INDEX>
inline void Quaternion::SetZ(VecFloatRef<INDEX> z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, INDEX);
}

// 0x827EF4B8
inline void Quaternion::SetW(float w)
{
    SetComponent(3, w);
}

// 0x82E8C610
inline void Quaternion::SetW(const VecFloat &w)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, w.mV, VectorAxisW);
}

inline void Quaternion::SetW(const VecFloatRefIndex &w)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisW, w.mV, w.mIndex);
}

template <VectorAxis INDEX>
inline void Quaternion::SetW(VecFloatRef<INDEX> w)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, w.mV, INDEX);
}

inline void Quaternion::SetZero()
{
    RW_MATH_VPU_GetZero(mV);
}

/**
  \brief Sets the identity rotation (0, 0, 0, 1), detail::gLVector.
*/
// 0x829648B0
inline void Quaternion::SetIdentity()
{
    RW_MATH_VPU_GetL(mV);
}

// 0x827EF4E0
inline Quaternion::Quaternion()
{
}

// 0x82841B58
inline Quaternion::Quaternion(float x, float y, float z, float w)
{
    RW_MATH_VPU_CreateVectorV4(mV, x, y, z, w);
}

/**
  \brief A quaternion from four floats in memory (x, y, z, w).
*/
inline Quaternion::Quaternion(const float *xyzw)
{
    RW_MATH_VPU_CreateVectorV4(mV, xyzw[0], xyzw[1], xyzw[2], xyzw[3]);
}

// 0x827EF4E8
inline Quaternion::Quaternion(const __vector4 &v)
    : mV(v)
{
}

// 0x827EF4F8
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Quaternion::Quaternion(const Quaternion &rhs)
    : mV(rhs.mV)
{
}
#endif

// 0x827EF508
inline Quaternion &Quaternion::operator=(const Quaternion &q)
{
    mV = q.mV;
    return *this;
}

inline Quaternion &Quaternion::operator=(const __vector4 &v)
{
    mV = v;
    return *this;
}

inline Quaternion::operator __vector4 &()
{
    return mV;
}

inline Quaternion::operator const __vector4 &() const
{
    return mV;
}

inline void Quaternion::SetVector(const __vector4 &v)
{
    mV = v;
}

// 0x82DF00F0
inline void Quaternion::Set(float x, float y, float z, float w)
{
    RW_MATH_VPU_CreateVectorV4(mV, x, y, z, w);
}

inline __vector4 &Quaternion::GetVector()
{
    return mV;
}

inline const __vector4 &Quaternion::GetVector() const
{
    return mV;
}

// 0x83433708
inline VecFloatRefX Quaternion::X()
{
    return VecFloatRefX(mV);
}

// 0x82D12948
inline const VecFloatRefX Quaternion::X() const
{
    return VecFloatRefX(const_cast<Quaternion *>(this)->mV);
}

// 0x83433710
inline VecFloatRefY Quaternion::Y()
{
    return VecFloatRefY(mV);
}

// 0x82D12958
inline const VecFloatRefY Quaternion::Y() const
{
    return VecFloatRefY(const_cast<Quaternion *>(this)->mV);
}

// 0x83433718
inline VecFloatRefZ Quaternion::Z()
{
    return VecFloatRefZ(mV);
}

// 0x82D12968
inline const VecFloatRefZ Quaternion::Z() const
{
    return VecFloatRefZ(const_cast<Quaternion *>(this)->mV);
}

// 0x83433720
inline VecFloatRefW Quaternion::W()
{
    return VecFloatRefW(mV);
}

// 0x82D12978
inline const VecFloatRefW Quaternion::W() const
{
    return VecFloatRefW(const_cast<Quaternion *>(this)->mV);
}

// 0x827FF328
inline VecFloatRefX Quaternion::GetX()
{
    return VecFloatRefX(mV);
}

// 0x827FF338
inline const VecFloatRefX Quaternion::GetX() const
{
    return VecFloatRefX(const_cast<Quaternion *>(this)->mV);
}

// 0x827FF348
inline VecFloatRefY Quaternion::GetY()
{
    return VecFloatRefY(mV);
}

// 0x827FF358
inline const VecFloatRefY Quaternion::GetY() const
{
    return VecFloatRefY(const_cast<Quaternion *>(this)->mV);
}

// 0x827FF368
inline VecFloatRefZ Quaternion::GetZ()
{
    return VecFloatRefZ(mV);
}

// 0x827FF378
inline const VecFloatRefZ Quaternion::GetZ() const
{
    return VecFloatRefZ(const_cast<Quaternion *>(this)->mV);
}

// 0x827FF388
inline VecFloatRefW Quaternion::GetW()
{
    return VecFloatRefW(mV);
}

// 0x827FF398
inline const VecFloatRefW Quaternion::GetW() const
{
    return VecFloatRefW(const_cast<Quaternion *>(this)->mV);
}

inline VecFloatRefIndex Quaternion::GetComponent(int i)
{
    return VecFloatRefIndex(mV, i);
}

inline const VecFloatRefIndex Quaternion::GetComponent(int i) const
{
    return VecFloatRefIndex(const_cast<Quaternion *>(this)->mV, i);
}

inline VecFloatRefIndex Quaternion::operator[](int i)
{
    return VecFloatRefIndex(mV, i);
}

// 0x830A2408
inline const VecFloatRefIndex Quaternion::operator[](int i) const
{
    return VecFloatRefIndex(const_cast<Quaternion *>(this)->mV, i);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_QUATERNION_TYPE_INLINE_H
