// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline members of rw::math::vpu::Vector3Plus: construction, element access and assignment.
///
/// Written as the reference (RenderWare math vpu/detail/vector3plus_type_inline.h). The members
/// without a copy in the binary are written as the reference too, with the forms Vector4 uses in
/// this version. The member templates (the constructor and Set from four VecFloatRefs,
/// SetComponent, SetX..SetPlus) are declared in rw/math/vpu/vector3plus.h, which includes this
/// file at its end as the reference does. The asserts of the reference are compiled out in this
/// build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR3PLUS_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR3PLUS_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector3plus.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief Sets (x, y, z, plus), built in memory.
*/
inline void Vector3Plus::Set(float x, float y, float z, float plus)
{
    RW_MATH_VPU_CreateVectorV4(mV, x, y, z, plus);
}

/**
  \brief Sets (x, y, z, plus) from the x elements of four VecFloats.
*/
inline void Vector3Plus::Set(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &plus)
{
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, x.mV, y.mV, z.mV, plus.mV);
}

/**
  \brief Sets (x, y, z, plus) from four referenced elements: each one is splatted, then the x
         elements are merged.
*/
inline void Vector3Plus::Set(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z, const VecFloatRefIndex &plus)
{
    VectorIntrinsic xV, yV, zV, plusV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_Splat(plusV, plus.mV, plus.mIndex);
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, xV, yV, zV, plusV);
}

/**
  \brief Sets (x, y, z, plus) from four elements whose axes are known at compile time.
*/
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
inline void Vector3Plus::Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> plus)
{
    RW_MATH_VPU_CreateVectorAxisA4_I(mV, x.mV, XSRC_INDEX, y.mV, YSRC_INDEX, z.mV, ZSRC_INDEX, plus.mV, WSRC_INDEX);
}

/**
  \brief Sets element i to value (through memory: the vector is stored, one float written, the
         vector reloaded).
*/
// 0x83430080
inline void Vector3Plus::SetComponent(int i, float value)
{
    detail::VectorIntrinsicUnion temp;
    temp.vector = mV;
    temp.scalarFloat[i] = value;
    mV = temp.vector;
}

/**
  \brief Sets element i to the x element of value.
*/
inline void Vector3Plus::SetComponent(int i, const VecFloat &value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, VectorAxisX);
}

/**
  \brief Sets element i to the element value references.
*/
inline void Vector3Plus::SetComponent(int i, const VecFloatRefIndex &value)
{
    RW_MATH_VPU_SwizzleStore_V_V(mV, mV, i, value.mV, value.mIndex);
}

/**
  \brief Sets element i to the element value references (axis known at compile time).
*/
template <VectorAxis INDEX>
inline void Vector3Plus::SetComponent(int i, VecFloatRef<INDEX> value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, INDEX);
}

inline void Vector3Plus::SetX(float x)
{
    SetComponent(0, x);
}

inline void Vector3Plus::SetX(const VecFloat &x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, VectorAxisX);
}

inline void Vector3Plus::SetX(const VecFloatRefIndex &x)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisX, x.mV, x.mIndex);
}

template <VectorAxis INDEX>
inline void Vector3Plus::SetX(VecFloatRef<INDEX> x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, INDEX);
}

inline void Vector3Plus::SetY(float y)
{
    SetComponent(1, y);
}

inline void Vector3Plus::SetY(const VecFloat &y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, VectorAxisY);
}

inline void Vector3Plus::SetY(const VecFloatRefIndex &y)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisY, y.mV, y.mIndex);
}

template <VectorAxis INDEX>
inline void Vector3Plus::SetY(VecFloatRef<INDEX> y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, INDEX);
}

inline void Vector3Plus::SetZ(float z)
{
    SetComponent(2, z);
}

inline void Vector3Plus::SetZ(const VecFloat &z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, VectorAxisZ);
}

inline void Vector3Plus::SetZ(const VecFloatRefIndex &z)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisZ, z.mV, z.mIndex);
}

template <VectorAxis INDEX>
inline void Vector3Plus::SetZ(VecFloatRef<INDEX> z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, INDEX);
}

/**
  \brief Sets the plus (w) element to plus.
*/
// 0x834300A8
inline void Vector3Plus::SetPlus(float plus)
{
    SetComponent(3, plus);
}

/**
  \brief Sets the plus (w) element to the x element of plus (one vrlimi128).
*/
// 0x834300C8
inline void Vector3Plus::SetPlus(const VecFloat &plus)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, plus.mV, VectorAxisW);
}

inline void Vector3Plus::SetPlus(const VecFloatRefIndex &plus)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisW, plus.mV, plus.mIndex);
}

/**
  \brief Sets the plus (w) element to element INDEX of the referenced vector.
*/
// 0x834335F0: SetPlus<VectorAxisX> (0x83433608 <VectorAxisY>, 0x83433620 <VectorAxisZ>)
template <VectorAxis INDEX>
inline void Vector3Plus::SetPlus(VecFloatRef<INDEX> plus)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisW, plus.mV, INDEX);
}

inline void Vector3Plus::SetZero()
{
    RW_MATH_VPU_GetZero(mV);
}

/**
  \brief Uninitialized vector.
*/
// 0x834300E0
inline Vector3Plus::Vector3Plus()
{
}

/**
  \brief Builds (x, y, z, plus) in memory.
*/
inline Vector3Plus::Vector3Plus(float x, float y, float z, float plus)
{
    RW_MATH_VPU_CreateVectorV4(mV, x, y, z, plus);
}

/**
  \brief The vector of the four floats at xyzplus.
*/
inline Vector3Plus::Vector3Plus(const float *xyzplus)
{
    RW_MATH_VPU_CreateVectorV4(mV, xyzplus[0], xyzplus[1], xyzplus[2], xyzplus[3]);
}

// 0x834300E8
inline Vector3Plus::Vector3Plus(const __vector4 &v)
    : mV(v)
{
}

/**
  \brief (x, y, z, plus) from the x elements of four VecFloats.
*/
inline Vector3Plus::Vector3Plus(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &plus)
    : mV(_asmCreateVectorAxis<VectorAxisX, VectorAxisY, VectorAxisZ, VectorAxisW>(x.mV, y.mV, z.mV, plus.mV))
{
}

/**
  \brief (x, y, z, plus) from four referenced elements: each one is splatted, then the x elements
         are merged.
*/
inline Vector3Plus::Vector3Plus(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z, const VecFloatRefIndex &plus)
{
    VectorIntrinsic xV, yV, zV, plusV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_Splat(plusV, plus.mV, plus.mIndex);
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(mV, xV, yV, zV, plusV);
}

/**
  \brief (x, y, z, plus) from four elements whose axes are known at compile time.
*/
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
inline Vector3Plus::Vector3Plus(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> plus)
    : mV(_asmCreateVectorAxis<XSRC_INDEX, YSRC_INDEX, ZSRC_INDEX, WSRC_INDEX>(x.mV, y.mV, z.mV, plus.mV))
{
}

#if !RW_MATH_VPU_IMPLICIT_COPY
inline Vector3Plus::Vector3Plus(const Vector3Plus &rhs)
    : mV(rhs.mV)
{
}
#endif

// 0x834300F8
inline Vector3Plus &Vector3Plus::operator=(const Vector3Plus &v)
{
    mV = v.mV;
    return *this;
}

// 0x83430108
inline Vector3Plus &Vector3Plus::operator=(const __vector4 &v)
{
    mV = v;
    return *this;
}

inline Vector3Plus::operator __vector4 &()
{
    return mV;
}

inline Vector3Plus::operator const __vector4 &() const
{
    return mV;
}

inline void Vector3Plus::SetVector(const __vector4 &v)
{
    mV = v;
}

inline __vector4 &Vector3Plus::GetVector()
{
    return mV;
}

inline const __vector4 &Vector3Plus::GetVector() const
{
    return mV;
}

inline       VecFloatRefX Vector3Plus::X()       { return VecFloatRefX(mV); }
inline const VecFloatRefX Vector3Plus::X() const { return VecFloatRefX(const_cast<Vector3Plus *>(this)->mV); }
inline       VecFloatRefY Vector3Plus::Y()       { return VecFloatRefY(mV); }
inline const VecFloatRefY Vector3Plus::Y() const { return VecFloatRefY(const_cast<Vector3Plus *>(this)->mV); }
inline       VecFloatRefZ Vector3Plus::Z()       { return VecFloatRefZ(mV); }
inline const VecFloatRefZ Vector3Plus::Z() const { return VecFloatRefZ(const_cast<Vector3Plus *>(this)->mV); }
inline       VecFloatRefW Vector3Plus::UserData()       { return VecFloatRefW(mV); }
inline const VecFloatRefW Vector3Plus::UserData() const { return VecFloatRefW(const_cast<Vector3Plus *>(this)->mV); }

inline       VecFloatRefX Vector3Plus::GetX()       { return VecFloatRefX(mV); }
inline const VecFloatRefX Vector3Plus::GetX() const { return VecFloatRefX(const_cast<Vector3Plus *>(this)->mV); }
inline       VecFloatRefY Vector3Plus::GetY()       { return VecFloatRefY(mV); }
inline const VecFloatRefY Vector3Plus::GetY() const { return VecFloatRefY(const_cast<Vector3Plus *>(this)->mV); }
inline       VecFloatRefZ Vector3Plus::GetZ()       { return VecFloatRefZ(mV); }
inline const VecFloatRefZ Vector3Plus::GetZ() const { return VecFloatRefZ(const_cast<Vector3Plus *>(this)->mV); }
inline       VecFloatRefW Vector3Plus::GetPlus()       { return VecFloatRefW(mV); }
inline const VecFloatRefW Vector3Plus::GetPlus() const { return VecFloatRefW(const_cast<Vector3Plus *>(this)->mV); }

inline VecFloatRefIndex Vector3Plus::GetComponent(int i)
{
    return VecFloatRefIndex(mV, i);
}

inline const VecFloatRefIndex Vector3Plus::GetComponent(int i) const
{
    return VecFloatRefIndex(const_cast<Vector3Plus *>(this)->mV, i);
}

inline VecFloatRefIndex Vector3Plus::operator[](int i)
{
    return VecFloatRefIndex(mV, i);
}

inline const VecFloatRefIndex Vector3Plus::operator[](int i) const
{
    return VecFloatRefIndex(const_cast<Vector3Plus *>(this)->mV, i);
}

/**
  \brief Sets x, y, z to those of v3, keeping the plus element.
*/
inline void Vector3Plus::SetVector3(const Vector3 &v3)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, v3.mV, VectorAxisW, mV, VectorAxisW);
}

/**
  \brief This vector seen as a Vector3 (the plus element is its undefined w).
*/
inline const Vector3 &Vector3Plus::GetVector3() const
{
    return reinterpret_cast<const Vector3 &>(*this);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR3PLUS_TYPE_INLINE_H
