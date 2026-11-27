// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline functions of Vector2: construction, element access and assignment.
///
/// Written in the reference form (RenderWare math vpu/detail/vector2_type_inline.h) with the forms
/// of this version: a vector built from two floats has z = w = 0, and the member templates (the
/// constructor from two VecFloatRefs, Set, SetComponent, SetX, SetY) are declared in
/// rw/math/vpu/vector2.h. The PDB line numbers are the reference's less 19 from the
/// operator=(__vector4) on (that and the __vector4 conversions are not deprecated here), so the
/// members without a copy in the binary are there too and are written as the reference; the
/// constructor from an fpu::Vector2Template is left out (no fpu/vector2.h in this tree, not
/// declared in vector2.h). The alignment-check asserts of the reference are compiled out in this
/// build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR2_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR2_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief Constructs an uninitialized vector.
*/
// 0x829644E0
inline Vector2::Vector2()
{
}

/**
  \brief Constructs a vector with all its elements equal to scalar.
*/
inline Vector2::Vector2(const VecFloat &scalar)
    : mV(scalar.mV)
{
}

/**
  \brief Constructs the vector (x, y) (z = w = 0).
*/
// 0x829071F0
inline Vector2::Vector2(float x, float y)
{
    RW_MATH_VPU_CreateVectorV2(mV, x, y);
}

/**
  \brief Constructs the vector from two floats in memory, which must be 16-byte aligned (the
         whole vector is loaded).
*/
inline Vector2::Vector2(const float xy[2])
    : mV(RW_MATH_VPU_LoadFromAlignedFloatPointer(xy))
{
}

/**
  \brief Constructs the vector from a vector intrinsic.
*/
// 0x828BD4D8
inline Vector2::Vector2(const __vector4 &v)
    : mV(v)
{
}

/**
  \brief Copy constructor.
*/
// 0x82907220
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Vector2::Vector2(const Vector2 &rhs)
    : mV(rhs.mV)
{
}
#endif

/**
  \brief Constructs the vector (x, y) from two VecFloats.
*/
// 0x829746C0
inline Vector2::Vector2(const VecFloat &x, const VecFloat &y)
    : mV(_asmCreateVectorAxis<VectorAxisX, VectorAxisY>(x.mV, y.mV))
{
}

/**
  \brief Constructs the vector (x, y) from two elements chosen at run time.
*/
// 0x82AC87C8
inline Vector2::Vector2(const VecFloatRefIndex &x, const VecFloatRefIndex &y)
{
    VectorIntrinsic xV, yV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_CreateVectorAxisA2_I(mV, xV, VectorAxisX, yV, VectorAxisY);
}

/**
  \brief Constructs the vector (x, y) from two elements of other vectors.
*/
// 0x82809F88: Vector2<0,2> (0x8297FE80 <1,0>; 0x83841080 <0,1>, an unoptimized copy)
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX>
inline Vector2::Vector2(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y)
    : mV(_asmCreateVectorAxis<XSRC_INDEX, YSRC_INDEX>(x.mV, y.mV))
{
}

/**
  \brief Assignment.
*/
// 0x82907230
inline Vector2 &Vector2::operator=(const Vector2 &v)
{
    mV = v.mV;
    return *this;
}

/**
  \brief Assigns a vector intrinsic.
*/
// 0x829644E8
inline Vector2 &Vector2::operator=(const __vector4 &v)
{
    mV = v;
    return *this;
}

/**
  \brief The vector intrinsic.
*/
// 0x830A2400
inline Vector2::operator __vector4 &()
{
    return mV;
}

/**
  \brief The vector intrinsic.
*/
// 0x82AC8830
inline Vector2::operator const __vector4 &() const
{
    return mV;
}

/**
  \brief Sets the vector intrinsic.
*/
inline void Vector2::SetVector(const __vector4 &v)
{
    mV = v;
}

/**
  \brief The vector intrinsic.
*/
inline __vector4 &Vector2::GetVector()
{
    return mV;
}

/**
  \brief The vector intrinsic.
*/
inline const __vector4 &Vector2::GetVector() const
{
    return mV;
}

/**
  \brief Sets the vector to (x, y) from two VecFloats.
*/
// 0x82A3AE60
inline void Vector2::Set(const VecFloat &x, const VecFloat &y)
{
    RW_MATH_VPU_CreateVectorAxisA2_I(mV, x.mV, VectorAxisX, y.mV, VectorAxisY);
}

/**
  \brief Sets the vector to (x, y) from two elements chosen at run time.
*/
inline void Vector2::Set(const VecFloatRefIndex &x, const VecFloatRefIndex &y)
{
    VectorIntrinsic xV, yV;
    RW_MATH_VPU_Splat(xV, x.mV, x.mIndex);
    RW_MATH_VPU_Splat(yV, y.mV, y.mIndex);
    RW_MATH_VPU_CreateVectorAxisA2_I(mV, xV, VectorAxisX, yV, VectorAxisY);
}

/**
  \brief Sets the vector to (x, y) from two elements of other vectors.
*/
template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX>
inline void Vector2::Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y)
{
    RW_MATH_VPU_CreateVectorAxisA2_I(mV, x.mV, XSRC_INDEX, y.mV, YSRC_INDEX);
}

/**
  \brief Sets element i to value, through a copy of the vector in memory.
*/
// 0x82A7C300
inline void Vector2::SetComponent(int i, float value)
{
    detail::VectorIntrinsicUnion temp;
    temp.vector = mV;
    temp.scalarFloat[i] = value;
    mV = temp.vector;
}

/**
  \brief Sets element i to value.
*/
inline void Vector2::SetComponent(int i, const VecFloat &value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, VectorAxisX);
}

/**
  \brief Sets element i to the element value references.
*/
inline void Vector2::SetComponent(int i, const VecFloatRefIndex &value)
{
    RW_MATH_VPU_SwizzleStore_V_V(mV, mV, i, value.mV, value.mIndex);
}

/**
  \brief Sets element i to the element value references.
*/
template <VectorAxis INDEX>
inline void Vector2::SetComponent(int i, VecFloatRef<INDEX> value)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, i, value.mV, INDEX);
}

/**
  \brief A reference to element i.
*/
inline VecFloatRefIndex Vector2::GetComponent(int i)
{
    return VecFloatRefIndex(mV, i);
}

/**
  \brief A reference to element i.
*/
inline const VecFloatRefIndex Vector2::GetComponent(int i) const
{
    return VecFloatRefIndex(const_cast<Vector2 *>(this)->mV, i);
}

/**
  \brief A reference to element i.
*/
// 0x82A7C338
inline VecFloatRefIndex Vector2::operator[](int i)
{
    return VecFloatRefIndex(mV, i);
}

/**
  \brief A reference to element i.
*/
// 0x82A197F0
inline const VecFloatRefIndex Vector2::operator[](int i) const
{
    return VecFloatRefIndex(const_cast<Vector2 *>(this)->mV, i);
}

/**
  \brief Sets the vector to (x, y) (z = w = 0).
*/
// 0x8383B230 (an unoptimized copy)
inline void Vector2::Set(float x, float y)
{
    RW_MATH_VPU_CreateVectorV2(mV, x, y);
}

// References to the elements. The const versions also hand out a (const) reference to the
// vector, which VecFloatRef holds non-const.

// 0x829EAB88
inline VecFloatRefX Vector2::X() { return VecFloatRefX(mV); }
// 0x82A71358
inline const VecFloatRefX Vector2::X() const { return VecFloatRefX(const_cast<Vector2 *>(this)->mV); }
// 0x829EAB98
inline VecFloatRefY Vector2::Y() { return VecFloatRefY(mV); }
// 0x82A71368
inline const VecFloatRefY Vector2::Y() const { return VecFloatRefY(const_cast<Vector2 *>(this)->mV); }

// 0x82922828
inline VecFloatRefX Vector2::GetX() { return VecFloatRefX(mV); }
// 0x829746E8
inline const VecFloatRefX Vector2::GetX() const { return VecFloatRefX(const_cast<Vector2 *>(this)->mV); }
// 0x82922838
inline VecFloatRefY Vector2::GetY() { return VecFloatRefY(mV); }
// 0x829746F8
inline const VecFloatRefY Vector2::GetY() const { return VecFloatRefY(const_cast<Vector2 *>(this)->mV); }

/**
  \brief Sets x.
*/
// 0x837329E0
inline void Vector2::SetX(float x)
{
    SetComponent(0, x);
}

/**
  \brief Sets x.
*/
// 0x838E6348 (an unoptimized copy)
inline void Vector2::SetX(const VecFloat &x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, VectorAxisX);
}

/**
  \brief Sets x to the element x references.
*/
inline void Vector2::SetX(const VecFloatRefIndex &x)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisX, x.mV, x.mIndex);
}

/**
  \brief Sets x to the element x references.
*/
// 0x82ACDF68: SetX<0>
template <VectorAxis INDEX>
inline void Vector2::SetX(VecFloatRef<INDEX> x)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisX, x.mV, INDEX);
}

/**
  \brief Sets y.
*/
// 0x82A7C348
inline void Vector2::SetY(float y)
{
    SetComponent(1, y);
}

/**
  \brief Sets y.
*/
// 0x838E6380 (an unoptimized copy)
inline void Vector2::SetY(const VecFloat &y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, VectorAxisY);
}

/**
  \brief Sets y to the element y references.
*/
inline void Vector2::SetY(const VecFloatRefIndex &y)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, VectorAxisY, y.mV, y.mIndex);
}

/**
  \brief Sets y to the element y references.
*/
// 0x82ACDFC0: SetY<2> (0x838F4D30 <1>, an unoptimized copy)
template <VectorAxis INDEX>
inline void Vector2::SetY(VecFloatRef<INDEX> y)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, VectorAxisY, y.mV, INDEX);
}

/**
  \brief Sets all elements to zero.
*/
inline void Vector2::SetZero()
{
    RW_MATH_VPU_GetZero(mV);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR2_TYPE_INLINE_H
