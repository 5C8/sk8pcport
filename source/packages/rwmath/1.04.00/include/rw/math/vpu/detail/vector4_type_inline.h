// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The inline members of rw::math::vpu::Vector4: construction, element access and assignment.
///
/// Written as the reference (RenderWare math vpu/detail/vector4_type_inline.h); the PDB line
/// numbers of this version are the reference's (without its member-init and validate blocks), so
/// the members without a copy in the binary sit in the gaps and are written as the reference too.
/// The member templates (the constructor and Set from four VecFloatRefs, SetComponent,
/// SetX..SetW, the fpu::Vector4Template constructor) are declared in rw/math/vpu/vector4.h, which
/// includes this file at its end as the reference does. The asserts of the reference are compiled
/// out in this build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR4_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR4_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/fpu/vector4.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "rw/core/base/endianswap.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief A vector with all its elements equal to scalar.
*/
inline Vector4::Vector4(const VecFloat &scalar)
    : mV(scalar.mV)
{
}

/**
  \brief Sets (x, y, z, w), built in memory.
*/
// 0x829645B8
inline void Vector4::Set(float x, float y, float z, float w)
{
    RW_MATH_VPU_CreateVectorV4(mV, x, y, z, w);
}

/**
  \brief Sets (x, y, z, w) as the constructor does: two permutes and a shift taking x.x, y.y, z.z
         and w.w (the reference merges the x elements instead).
*/
// 0x82EE2E28
inline void Vector4::Set(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w)
{
    mV = _asmCreateVectorAxis<VectorAxisX, VectorAxisY, VectorAxisZ, VectorAxisW>(x.mV, y.mV, z.mV, w.mV);
}

inline void Vector4::Set(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z, const VecFloatRefIndex &w)
{
    VectorIntrinsic xV, yV, zV, wV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_Splat(wV, w.mV, w.mIndex);
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, xV, yV, zV, wV);
}

// 0x82DF3990: Set<0,1,2,3> (0x82EED948 <0,0,0,0>, 0x82EED9A8 <1,1,1,1>, 0x82EEDA08 <2,2,2,2>)
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
inline void Vector4::Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> w)
{
    RW_MATH_VPU_CreateVectorAxisA4_I(mV, x.mV, XSRC_INDEX, y.mV, YSRC_INDEX, z.mV, ZSRC_INDEX, w.mV, WSRC_INDEX);
}

/**
  \brief Sets element i to value, through memory (the vector stored, the float written, the
         vector loaded back).
*/
// 0x827EEF18
inline void Vector4::SetComponent(int i, float value)
{
    detail::VectorIntrinsicUnion temp;
    temp.vector = mV;
    temp.scalarFloat[i] = value;
    mV = temp.vector;
}

/**
  \brief Sets element i to value (a permute with the control for element i).
*/
// 0x82DF0028
inline void Vector4::SetComponent(int i, const VecFloat &value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, VectorAxisX);
}

inline void Vector4::SetComponent(int i, const VecFloatRefIndex &value)
{
    RW_MATH_VPU_SwizzleStore_V_V(mV, mV, i, value.mV, value.mIndex);
}

template <VectorAxis INDEX>
inline void Vector4::SetComponent(int i, VecFloatRef<INDEX> value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, INDEX);
}

// 0x827EEF50
inline void Vector4::SetX(float x)
{
    SetComponent(0, x);
}

// 0x82DF0058
inline void Vector4::SetX(const VecFloat &x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, VectorAxisX);
}

inline void Vector4::SetX(const VecFloatRefIndex &x)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisX, x.mV, x.mIndex);
}

// 0x82EED908: SetX<0> (0x82EEDAC0 <3>)
template <VectorAxis INDEX>
inline void Vector4::SetX(VecFloatRef<INDEX> x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, INDEX);
}

// 0x827EEF78
inline void Vector4::SetY(float y)
{
    SetComponent(1, y);
}

// 0x82DF0078
inline void Vector4::SetY(const VecFloat &y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, VectorAxisY);
}

inline void Vector4::SetY(const VecFloatRefIndex &y)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisY, y.mV, y.mIndex);
}

// 0x82EED928: SetY<1>
template <VectorAxis INDEX>
inline void Vector4::SetY(VecFloatRef<INDEX> y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, INDEX);
}

// 0x827EEFA0
inline void Vector4::SetZ(float z)
{
    SetComponent(2, z);
}

// 0x82EE2E78
inline void Vector4::SetZ(const VecFloat &z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, VectorAxisZ);
}

inline void Vector4::SetZ(const VecFloatRefIndex &z)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisZ, z.mV, z.mIndex);
}

// 0x82EED8C8: SetZ<2>
template <VectorAxis INDEX>
inline void Vector4::SetZ(VecFloatRef<INDEX> z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, INDEX);
}

// 0x827EEFC8
inline void Vector4::SetW(float w)
{
    SetComponent(3, w);
}

inline void Vector4::SetW(const VecFloat &w)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, w.mV, VectorAxisW);
}

inline void Vector4::SetW(const VecFloatRefIndex &w)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisW, w.mV, w.mIndex);
}

template <VectorAxis INDEX>
inline void Vector4::SetW(VecFloatRef<INDEX> w)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, w.mV, INDEX);
}

// 0x82EE2E98
inline void Vector4::SetZero()
{
    RW_MATH_VPU_GetZero(mV);
}

// 0x828498B8
inline Vector4::Vector4(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w)
    : mV(_asmCreateVectorAxis<VectorAxisX, VectorAxisY, VectorAxisZ, VectorAxisW>(
        x.mV, y.mV, z.mV, w.mV))
{
}

inline Vector4::Vector4(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z, const VecFloatRefIndex &w)
{
    VectorIntrinsic xV, yV, zV, wV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_Splat(wV, w.mV, w.mIndex);
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, xV, yV, zV, wV);
}

// 0x83791370: Vector4<0,1,2,3>
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
inline Vector4::Vector4(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> w)
    : mV(_asmCreateVectorAxis<XSRC_INDEX, YSRC_INDEX, ZSRC_INDEX, WSRC_INDEX>(
        x.mV, y.mV, z.mV, w.mV))
{
}

inline Vector4::Vector4(const Vector3 &v3, const VecFloatRefW &w)
    : mV(v3.mV)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, w.mV, VectorAxisW);
}

inline Vector4::Vector4(const Vector3 &v3, const VecFloatRefIndex &w)
    : mV(v3.mV)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisW, w.mV, w.mIndex);
}

/**
  \brief (v3.x, v3.y, v3.z, w).
*/
// 0x83732A70
inline Vector4::Vector4(const Vector3 &v3, const VecFloat &w)
    : mV(v3.mV)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, w.mV, VectorAxisW);
}

/**
  \brief (v3.x, v3.y, v3.z, w), w written through memory.
*/
// 0x82880D30
inline Vector4::Vector4(const Vector3 &v3, const float w)
    : mV(v3.mV)
{
    SetComponent(3, w);
}

template <class T>
inline Vector4::Vector4(const fpu::Vector4Template<T> &v)
{
    RW_MATH_VPU_CreateVectorV4(mV, (float)v.X(), (float)v.Y(), (float)v.Z(), (float)v.W());
}

// 0x827A7148
inline Vector4::Vector4()
{
}

// 0x827EEFF0
inline Vector4::Vector4(float x, float y, float z, float w)
{
    RW_MATH_VPU_CreateVectorV4(mV, x, y, z, w);
}

/**
  \brief The vector at xyzw (16-byte aligned).
*/
inline Vector4::Vector4(const float *xyzw)
    : mV(RW_MATH_VPU_LoadFromAlignedFloatPointer(xyzw))
{
}

// 0x827EF018
inline Vector4::Vector4(const __vector4 &v)
    : mV(v)
{
}

// 0x827EF028
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Vector4::Vector4(const Vector4 &rhs)
    : mV(rhs.mV)
{
}
#endif

// 0x827EF038
inline Vector4 &Vector4::operator=(const Vector4 &v)
{
    mV = v.mV;
    return *this;
}

// 0x827EF048
inline Vector4 &Vector4::operator=(const __vector4 &v)
{
    mV = v;
    return *this;
}

// 0x82A19800
inline Vector4::operator __vector4 &()
{
    return mV;
}

// 0x82907250
inline Vector4::operator const __vector4 &() const
{
    return mV;
}

// 0x834398A0
inline void Vector4::SetVector(const __vector4 &v)
{
    mV = v;
}

// 0x82D49860
inline __vector4 &Vector4::GetVector()
{
    return mV;
}

// 0x82D49868
inline const __vector4 &Vector4::GetVector() const
{
    return mV;
}

// 0x82E4B758
inline       VecFloatRefX Vector4::X()       { return VecFloatRefX(mV); }
// 0x82A1F998
inline const VecFloatRefX Vector4::X() const { return VecFloatRefX(const_cast<Vector4 *>(this)->mV); }
// 0x82E4B768
inline       VecFloatRefY Vector4::Y()       { return VecFloatRefY(mV); }
// 0x82A1F9A8
inline const VecFloatRefY Vector4::Y() const { return VecFloatRefY(const_cast<Vector4 *>(this)->mV); }
// 0x82E4B778
inline       VecFloatRefZ Vector4::Z()       { return VecFloatRefZ(mV); }
// 0x82A1F9B8
inline const VecFloatRefZ Vector4::Z() const { return VecFloatRefZ(const_cast<Vector4 *>(this)->mV); }
// 0x827FF268
inline       VecFloatRefW Vector4::W()       { return VecFloatRefW(mV); }
// 0x82A1F9C8
inline const VecFloatRefW Vector4::W() const { return VecFloatRefW(const_cast<Vector4 *>(this)->mV); }

// 0x82849910
inline       VecFloatRefX Vector4::GetX()       { return VecFloatRefX(mV); }
// 0x82A1F9D8
inline const VecFloatRefX Vector4::GetX() const { return VecFloatRefX(const_cast<Vector4 *>(this)->mV); }
// 0x82849920
inline       VecFloatRefY Vector4::GetY()       { return VecFloatRefY(mV); }
// 0x82A1F9E8
inline const VecFloatRefY Vector4::GetY() const { return VecFloatRefY(const_cast<Vector4 *>(this)->mV); }
// 0x82849930
inline       VecFloatRefZ Vector4::GetZ()       { return VecFloatRefZ(mV); }
// 0x82A1F9F8
inline const VecFloatRefZ Vector4::GetZ() const { return VecFloatRefZ(const_cast<Vector4 *>(this)->mV); }
// 0x82849940
inline       VecFloatRefW Vector4::GetW()       { return VecFloatRefW(mV); }
// 0x82A1FA08
inline const VecFloatRefW Vector4::GetW() const { return VecFloatRefW(const_cast<Vector4 *>(this)->mV); }

// 0x82A69AC8
inline VecFloatRefIndex Vector4::GetComponent(int i)
{
    return VecFloatRefIndex(mV, i);
}

// 0x82DF00A8
inline const VecFloatRefIndex Vector4::GetComponent(int i) const
{
    return VecFloatRefIndex(const_cast<Vector4 *>(this)->mV, i);
}

// 0x82D6EFC0
inline VecFloatRefIndex Vector4::operator[](int i)
{
    return VecFloatRefIndex(mV, i);
}

// 0x82E477A8
inline const VecFloatRefIndex Vector4::operator[](int i) const
{
    return VecFloatRefIndex(const_cast<Vector4 *>(this)->mV, i);
}

} // namespace vpu
} // namespace math

/**
  \brief Converts a vector to the target byte order: nothing to do in this native build (a bare
         blr in the binary).
*/
// 0x83400050
inline void EndianSwap(math::vpu::Vector4 &t)
{
}

} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR4_TYPE_INLINE_H
