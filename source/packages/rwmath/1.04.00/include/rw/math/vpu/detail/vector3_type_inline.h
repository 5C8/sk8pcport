// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline functions of Vector3: construction, element access and assignment.
///
/// Written in the reference form (RenderWare math vpu/detail/vector3_type_inline.h) with the forms
/// of this version: a vector built from three floats has w = 0, and the member templates
/// (Set, SetComponent, SetX/Y/Z and the constructor from three VecFloatRefs) are declared in
/// rw/math/vpu/vector3.h, which includes this file at its end as the reference does. The
/// alignment-check asserts of the reference are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR3_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR3_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "rw/math/fpu/vector3.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief Constructs a vector with all its elements equal to scalar.
*/
// 0x82B76518
inline Vector3::Vector3(const VecFloat &scalar)
    : mV(scalar.mV)
{
}

/**
  \brief Sets the vector to (x, y, z) (w = 0).
*/
// 0x829644F8
inline void Vector3::Set(float x, float y, float z)
{
    RW_MATH_VPU_CreateVectorV3(mV, x, y, z);
}

/**
  \brief Sets the vector to (x, y, z) from three VecFloats.
*/
// 0x82964530
inline void Vector3::Set(const VecFloat &x, const VecFloat &y, const VecFloat &z)
{
    RW_MATH_VPU_CreateVectorAxisA3_I(mV, x.mV, VectorAxisX, y.mV, VectorAxisY, z.mV, VectorAxisZ);
}

/**
  \brief Sets the vector to (x, y, z) from three elements chosen at run time.
*/
inline void Vector3::Set(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z)
{
    VectorIntrinsic xV, yV, zV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_CreateVectorAxisA3_I(mV, xV, VectorAxisX, yV, VectorAxisY, zV, VectorAxisZ);
}

/**
  \brief Sets the vector to (x, y, z) from three elements of other vectors.
*/
// 0x82A94580: Set<0,1,2>
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX>
inline void Vector3::Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z)
{
    RW_MATH_VPU_CreateVectorAxisA3_I(mV, x.mV, XSRC_INDEX, y.mV, YSRC_INDEX, z.mV, ZSRC_INDEX);
}

/**
  \brief Sets element i to value, through a copy of the vector in memory.
*/
// 0x827EED38
inline void Vector3::SetComponent(int i, float value)
{
    detail::VectorIntrinsicUnion temp;
    temp.vector = mV;
    temp.scalarFloat[i] = value;
    mV = temp.vector;
}

/**
  \brief Sets element i to value.
*/
// 0x829C2F50
inline void Vector3::SetComponent(int i, const VecFloat &value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, VectorAxisX);
}

/**
  \brief Sets element i to the element value references.
*/
inline void Vector3::SetComponent(int i, const VecFloatRefIndex &value)
{
    RW_MATH_VPU_SwizzleStore_V_V(mV, mV, i, value.mV, value.mIndex);
}

/**
  \brief Sets element i to the element value references.
*/
// 0x82882F58: SetComponent<1>
template <VectorAxis INDEX>
inline void Vector3::SetComponent(int i, VecFloatRef<INDEX> value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, INDEX);
}

/**
  \brief Sets x.
*/
// 0x827EED70
inline void Vector3::SetX(float x)
{
    SetComponent(0, x);
}

/**
  \brief Sets x.
*/
// 0x828463C8
inline void Vector3::SetX(const VecFloat &x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, VectorAxisX);
}

/**
  \brief Sets x to the element x references.
*/
inline void Vector3::SetX(const VecFloatRefIndex &x)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisX, x.mV, x.mIndex);
}

/**
  \brief Sets x to the element x references.
*/
// 0x827FC298: SetX<0>
template <VectorAxis INDEX>
inline void Vector3::SetX(VecFloatRef<INDEX> x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, INDEX);
}

/**
  \brief Sets y.
*/
// 0x827EED98
inline void Vector3::SetY(float y)
{
    SetComponent(1, y);
}

/**
  \brief Sets y.
*/
// 0x82964568
inline void Vector3::SetY(const VecFloat &y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, VectorAxisY);
}

/**
  \brief Sets y to the element y references.
*/
inline void Vector3::SetY(const VecFloatRefIndex &y)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisY, y.mV, y.mIndex);
}

/**
  \brief Sets y to the element y references.
*/
// 0x827FC2B8: SetY<1>
template <VectorAxis INDEX>
inline void Vector3::SetY(VecFloatRef<INDEX> y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, INDEX);
}

/**
  \brief Sets z.
*/
// 0x827EEDC0
inline void Vector3::SetZ(float z)
{
    SetComponent(2, z);
}

/**
  \brief Sets z.
*/
// 0x82964588
inline void Vector3::SetZ(const VecFloat &z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, VectorAxisZ);
}

/**
  \brief Sets z to the element z references.
*/
inline void Vector3::SetZ(const VecFloatRefIndex &z)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisZ, z.mV, z.mIndex);
}

/**
  \brief Sets z to the element z references.
*/
// 0x827FC2D8: SetZ<2> (0x82922368 <1>)
template <VectorAxis INDEX>
inline void Vector3::SetZ(VecFloatRef<INDEX> z)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisZ, z.mV, INDEX);
}

/**
  \brief Sets every element to 0.
*/
// 0x8341E620
inline void Vector3::SetZero()
{
    RW_MATH_VPU_GetZero(mV);
}

/**
  \brief Constructs the vector (x, y, z) from three VecFloats.
*/
// 0x82974708
inline Vector3::Vector3(const VecFloat &x, const VecFloat &y, const VecFloat &z)
    : mV(_asmCreateVectorAxis<VectorAxisX, VectorAxisY, VectorAxisZ>(x.mV, y.mV, z.mV))
{
}

/**
  \brief Constructs the vector (x, y, z) from three elements chosen at run time.
*/
// 0x83732A00
inline Vector3::Vector3(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z)
{
    VectorIntrinsic xV, yV, zV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_Splat(zV, z.mV, z.mIndex);
    RW_MATH_VPU_CreateVectorAxisA3_I(mV, xV, VectorAxisX, yV, VectorAxisY, zV, VectorAxisZ);
}

/**
  \brief Constructs the vector (x, y, z) from three elements of other vectors.
*/
// 0x8296E0B8: Vector3<0,1,2> (0x82980020 <0,1,1>, 0x834345D0 <0,0,0>, 0x83434608 <1,1,1>,
// 0x83434640 <2,2,2>)
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX>
inline Vector3::Vector3(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z)
    : mV(_asmCreateVectorAxis<XSRC_INDEX, YSRC_INDEX, ZSRC_INDEX>(x.mV, y.mV, z.mV))
{
}

/**
  \brief Constructs the vector from an FPU vector (w = 0).
*/
// 0x828813A0: Vector3<float>
template <class T>
inline Vector3::Vector3(const fpu::Vector3Template<T> &v)
{
    RW_MATH_VPU_CreateVectorV3(mV, static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z));
}

/**
  \brief Constructs an uninitialized vector.
*/
// 0x827A7120
inline Vector3::Vector3()
{
}

/**
  \brief Copy constructor.
*/
// 0x827A7128
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Vector3::Vector3(const Vector3 &rhs)
    : mV(rhs.mV)
{
}
#endif

/**
  \brief Constructs the vector (x, y, z) (w = 0).
*/
// 0x827EEE08
inline Vector3::Vector3(float x, float y, float z)
{
    RW_MATH_VPU_CreateVectorV3(mV, x, y, z);
}

/**
  \brief Constructs the vector from three floats in memory, which must be 16-byte aligned (the
         fourth float is loaded too).
*/
// 0x82B74088
inline Vector3::Vector3(const float xyz[3])
    : mV(RW_MATH_VPU_LoadFromAlignedFloatPointer(xyz))
{
}

/**
  \brief Constructs the vector from a vector intrinsic.
*/
// 0x827A7138
inline Vector3::Vector3(const __vector4 &v)
    : mV(v)
{
}

/**
  \brief Assignment.
*/
// 0x827EEE40
inline Vector3 &Vector3::operator=(const Vector3 &v)
{
    mV = v.mV;
    return *this;
}

/**
  \brief Assigns a vector intrinsic.
*/
// 0x82907240
inline Vector3 &Vector3::operator=(const __vector4 &v)
{
    mV = v;
    return *this;
}

/**
  \brief The vector intrinsic.
*/
// 0x828414F0
inline Vector3::operator __vector4 &()
{
    return mV;
}

/**
  \brief The vector intrinsic.
*/
// 0x827EEE50
inline Vector3::operator const __vector4 &() const
{
    return mV;
}

/**
  \brief Sets the vector intrinsic.
*/
inline void Vector3::SetVector(const __vector4 &v)
{
    mV = v;
}

/**
  \brief The vector intrinsic.
*/
// 0x8340C400
inline __vector4 &Vector3::GetVector()
{
    return mV;
}

/**
  \brief The vector intrinsic.
*/
// 0x827EEE58
inline const __vector4 &Vector3::GetVector() const
{
    return mV;
}

// References to the elements. The const versions also hand out a (const) reference to the
// vector, which VecFloatRef holds non-const.

// 0x828CD410
inline VecFloatRefX Vector3::X() { return VecFloatRefX(mV); }
// 0x828CD420
inline const VecFloatRefX Vector3::X() const { return VecFloatRefX(const_cast<Vector3 *>(this)->mV); }
// 0x828CD430
inline VecFloatRefY Vector3::Y() { return VecFloatRefY(mV); }
// 0x828CD440
inline const VecFloatRefY Vector3::Y() const { return VecFloatRefY(const_cast<Vector3 *>(this)->mV); }
// 0x828CD450
inline VecFloatRefZ Vector3::Z() { return VecFloatRefZ(mV); }
// 0x828CD460
inline const VecFloatRefZ Vector3::Z() const { return VecFloatRefZ(const_cast<Vector3 *>(this)->mV); }

// 0x827FF148
inline VecFloatRefX Vector3::GetX() { return VecFloatRefX(mV); }
// 0x827FF158
inline const VecFloatRefX Vector3::GetX() const { return VecFloatRefX(const_cast<Vector3 *>(this)->mV); }
// 0x827FF168
inline VecFloatRefY Vector3::GetY() { return VecFloatRefY(mV); }
// 0x827FF178
inline const VecFloatRefY Vector3::GetY() const { return VecFloatRefY(const_cast<Vector3 *>(this)->mV); }
// 0x827FF188
inline VecFloatRefZ Vector3::GetZ() { return VecFloatRefZ(mV); }
// 0x827FF198
inline const VecFloatRefZ Vector3::GetZ() const { return VecFloatRefZ(const_cast<Vector3 *>(this)->mV); }

/**
  \brief A reference to element i.
*/
// 0x82D05118
inline VecFloatRefIndex Vector3::GetComponent(int i)
{
    return VecFloatRefIndex(mV, i);
}

/**
  \brief A reference to element i.
*/
// 0x827EEE70
inline const VecFloatRefIndex Vector3::GetComponent(int i) const
{
    return VecFloatRefIndex(const_cast<Vector3 *>(this)->mV, i);
}

/**
  \brief A reference to element i.
*/
// 0x829645A8
inline VecFloatRefIndex Vector3::operator[](int i)
{
    return VecFloatRefIndex(mV, i);
}

/**
  \brief A reference to element i.
*/
// 0x82AC88C0
inline const VecFloatRefIndex Vector3::operator[](int i) const
{
    return VecFloatRefIndex(const_cast<Vector3 *>(this)->mV, i);
}

} // namespace vpu
} // namespace math

/**
  \brief Converts a vector to the target byte order: nothing to do in this native build (a bare
         blr in the binary).
*/
// 0x8343BC70
inline void EndianSwap(math::vpu::Vector3 &t)
{
}

} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR3_TYPE_INLINE_H
