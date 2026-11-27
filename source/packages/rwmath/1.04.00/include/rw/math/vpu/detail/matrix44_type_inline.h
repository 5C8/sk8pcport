// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The inline members of rw::math::vpu::Matrix44: constructors, assignment, and the row, column
/// and element accessors.
///
/// Written as the reference (RenderWare math vpu/detail/matrix44_type_inline.h); the PDB line
/// numbers of this version are the reference's without its Revolution (Wii) block and its two
/// RW_MATH_ENABLE_COMPLIANT_POINTER_ARITHMETIC blocks, with the copy constructor after the default
/// one. The members without a copy in the binary (SetZero, operator(), XAxis/YAxis/ZAxis, Right,
/// Up, At, Pos, the column accessors, the SetElem overloads but one, the Matrix44AffinePacked and
/// float array constructors, the two SetElem(.., VecFloatRef<INDEX>) member templates) sit in the
/// gaps of those line numbers and are written as the reference. Left out: the reference's
/// fpu::Matrix44Template constructor and VecFloat x16 constructor (this version has no
/// fpu::Matrix44Template, and vpu/matrix44.h declares neither). The asserts of the reference are
/// compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_MATRIX44_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_MATRIX44_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/vector4_type_inline.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/matrix44affinepacked.h"
#include "rw/core/base/endianswap.h"

namespace rw {
namespace math {
namespace vpu {

// 0x82964D98
inline Matrix44 &Matrix44::operator=(const Matrix44 &m)
{
    xAxis.mV = m.xAxis.mV;
    yAxis.mV = m.yAxis.mV;
    zAxis.mV = m.zAxis.mV;
    wAxis.mV = m.wAxis.mV;
    return *this;
}

// 0x82880DA0
inline Vector4 &Matrix44::GetRow(int i)
{
    return (&xAxis)[i];
}

// 0x82907378
inline const Vector4 &Matrix44::GetRow(int i) const
{
    return (&xAxis)[i];
}

/**
  \brief Sets the rows (m0..m3) to (m12..m15), each built in memory.
*/
// 0x82964DD8
inline void Matrix44::Set(float  m0, float  m1, float  m2, float  m3,      //  x  row 0
                          float  m4, float  m5, float  m6, float  m7,      //  y  row 1
                          float  m8, float  m9, float m10, float m11,      //  z  row 2
                          float m12, float m13, float m14, float m15)      //  w  row 3
{
    xAxis.Set( m0,  m1,  m2,  m3);
    yAxis.Set( m4,  m5,  m6,  m7);
    zAxis.Set( m8,  m9, m10, m11);
    wAxis.Set(m12, m13, m14, m15);
}

// 0x82EE2EA8
inline void Matrix44::Set(const Vector4 &row0, const Vector4 &row1, const Vector4 &row2, const Vector4 &row3)
{
    xAxis = row0;
    yAxis = row1;
    zAxis = row2;
    wAxis = row3;
}

inline void Matrix44::SetZero()
{
    VectorIntrinsic zero;
    RW_MATH_VPU_GetZero(zero);
    xAxis.mV = zero;
    yAxis.mV = zero;
    zAxis.mV = zero;
    wAxis.mV = zero;
}

/**
  \brief Sets the identity matrix: the rows are the unit axis constants detail::gIVector to
         gLVector.
*/
// 0x82880DB0
inline void Matrix44::SetIdentity()
{
    RW_MATH_VPU_GetI(xAxis.mV);
    RW_MATH_VPU_GetJ(yAxis.mV);
    RW_MATH_VPU_GetK(zAxis.mV);
    RW_MATH_VPU_GetL(wAxis.mV);
}

// 0x82A69AD8
inline VecFloatRefIndex Matrix44::GetElem(int row, int column)
{
    return GetRow(row).GetComponent(column);
}

// 0x82DF0158
inline const VecFloatRefIndex Matrix44::GetElem(int row, int column) const
{
    return GetRow(row).GetComponent(column);
}

/**
  \brief A reference to element i of the 16, row by row.
*/
// 0x82A69AF8
inline VecFloatRefIndex Matrix44::GetElem(int i)
{
    return GetElem(i / 4, i % 4);
}

// 0x82DF0178
inline const VecFloatRefIndex Matrix44::GetElem(int i) const
{
    return GetElem(i / 4, i % 4);
}

inline VecFloatRefIndex Matrix44::operator()(int row, int column)
{
    return GetElem(row, column);
}

inline const VecFloatRefIndex Matrix44::operator()(int row, int column) const
{
    return GetElem(row, column);
}

// 0x82B5B100
inline Vector4 &Matrix44::GetX()
{
    return xAxis;
}

// 0x82B5B108
inline Vector4 &Matrix44::GetY()
{
    return yAxis;
}

// 0x82B5B118
inline Vector4 &Matrix44::GetZ()
{
    return zAxis;
}

// 0x82A69B30
inline Vector4 &Matrix44::GetW()
{
    return wAxis;
}

// 0x82A19888
inline const Vector4 &Matrix44::GetX() const
{
    return xAxis;
}

// 0x82A19890
inline const Vector4 &Matrix44::GetY() const
{
    return yAxis;
}

// 0x82A198A0
inline const Vector4 &Matrix44::GetZ() const
{
    return zAxis;
}

// 0x82A198B0
inline const Vector4 &Matrix44::GetW() const
{
    return wAxis;
}

inline Vector4 &Matrix44::XAxis()
{
    return xAxis;
}

inline Vector4 &Matrix44::YAxis()
{
    return yAxis;
}

inline Vector4 &Matrix44::ZAxis()
{
    return zAxis;
}

// 0x82DF01B0
inline Vector4 &Matrix44::WAxis()
{
    return wAxis;
}

// 0x837754A8
inline const Vector4 &Matrix44::XAxis() const
{
    return xAxis;
}

// 0x837754B0
inline const Vector4 &Matrix44::YAxis() const
{
    return yAxis;
}

// 0x837754B8
inline const Vector4 &Matrix44::ZAxis() const
{
    return zAxis;
}

// 0x837754C0
inline const Vector4 &Matrix44::WAxis() const
{
    return wAxis;
}

inline Vector4 &Matrix44::Right()
{
    return xAxis;
}

inline Vector4 &Matrix44::Up()
{
    return yAxis;
}

inline Vector4 &Matrix44::At()
{
    return zAxis;
}

inline Vector4 &Matrix44::Pos()
{
    return wAxis;
}

inline const Vector4 &Matrix44::Right() const
{
    return xAxis;
}

inline const Vector4 &Matrix44::Up() const
{
    return yAxis;
}

inline const Vector4 &Matrix44::At() const
{
    return zAxis;
}

inline const Vector4 &Matrix44::Pos() const
{
    return wAxis;
}

/**
  \brief Column 0: the x element of each row.
*/
inline Vector4 Matrix44::GetXColumn() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_ExtractXElementsAsVectorA4V4(result, xAxis.mV, yAxis.mV, zAxis.mV, wAxis.mV);
    return Vector4(result);
}

/**
  \brief Column 1: the y element of each row.
*/
inline Vector4 Matrix44::GetYColumn() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_ExtractYElementsAsVectorA4V4(result, xAxis.mV, yAxis.mV, zAxis.mV, wAxis.mV);
    return Vector4(result);
}

/**
  \brief Column 2: the z element of each row.
*/
inline Vector4 Matrix44::GetZColumn() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_ExtractZElementsAsVectorA4V4(result, xAxis.mV, yAxis.mV, zAxis.mV, wAxis.mV);
    return Vector4(result);
}

/**
  \brief Column 3: the w element of each row.
*/
inline Vector4 Matrix44::GetWColumn() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_ExtractWElementsAsVectorA4V4(result, xAxis.mV, yAxis.mV, zAxis.mV, wAxis.mV);
    return Vector4(result);
}

/**
  \brief Sets column 0 (the x element of each row) to v.
*/
inline void Matrix44::SetXColumn(const Vector4 &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, xAxis.mV, VectorAxisX, v.mV, VectorAxisX);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, yAxis.mV, VectorAxisX, v.mV, VectorAxisY);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, zAxis.mV, VectorAxisX, v.mV, VectorAxisZ);
    RW_MATH_VPU_SwizzleStore_I_I(wAxis.mV, wAxis.mV, VectorAxisX, v.mV, VectorAxisW);
}

/**
  \brief Sets column 1 (the y element of each row) to v.
*/
inline void Matrix44::SetYColumn(const Vector4 &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, xAxis.mV, VectorAxisY, v.mV, VectorAxisX);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, yAxis.mV, VectorAxisY, v.mV, VectorAxisY);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, zAxis.mV, VectorAxisY, v.mV, VectorAxisZ);
    RW_MATH_VPU_SwizzleStore_I_I(wAxis.mV, wAxis.mV, VectorAxisY, v.mV, VectorAxisW);
}

/**
  \brief Sets column 2 (the z element of each row) to v.
*/
inline void Matrix44::SetZColumn(const Vector4 &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, xAxis.mV, VectorAxisZ, v.mV, VectorAxisX);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, yAxis.mV, VectorAxisZ, v.mV, VectorAxisY);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, zAxis.mV, VectorAxisZ, v.mV, VectorAxisZ);
    RW_MATH_VPU_SwizzleStore_I_I(wAxis.mV, wAxis.mV, VectorAxisZ, v.mV, VectorAxisW);
}

/**
  \brief Sets column 3 (the w element of each row) to v.
*/
inline void Matrix44::SetWColumn(const Vector4 &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, xAxis.mV, VectorAxisW, v.mV, VectorAxisX);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, yAxis.mV, VectorAxisW, v.mV, VectorAxisY);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, zAxis.mV, VectorAxisW, v.mV, VectorAxisZ);
    RW_MATH_VPU_SwizzleStore_I_I(wAxis.mV, wAxis.mV, VectorAxisW, v.mV, VectorAxisW);
}

// 0x82DF01C0
inline void Matrix44::SetElem(int row, int col, const VecFloat &f)
{
    GetRow(row).SetComponent(col, f);
}

template <VectorAxis INDEX>
inline void Matrix44::SetElem(int row, int col, VecFloatRef<INDEX> f)
{
    SetElem(row, col, VecFloat(f));
}

inline void Matrix44::SetElem(int row, int col, const VecFloatRefIndex &f)
{
    SetElem(row, col, VecFloat(f));
}

inline void Matrix44::SetElem(int i, const VecFloat &f)
{
    SetElem(i / 4, i % 4, f);
}

template <VectorAxis INDEX>
inline void Matrix44::SetElem(int i, VecFloatRef<INDEX> f)
{
    SetElem(i, VecFloat(f));
}

inline void Matrix44::SetElem(int i, const VecFloatRefIndex &f)
{
    SetElem(i, VecFloat(f));
}

// 0x82880E18
inline void Matrix44::SetRow(int i, const Vector4 &v)
{
    GetRow(i) = v;
}

// 0x82A69B40
inline void Matrix44::SetX(const Vector4 &v)
{
    SetRow(0, v);
}

// 0x82A69B50
inline void Matrix44::SetY(const Vector4 &v)
{
    SetRow(1, v);
}

// 0x82A69B68
inline void Matrix44::SetZ(const Vector4 &v)
{
    SetRow(2, v);
}

// 0x82880E30
inline void Matrix44::SetW(const Vector4 &v)
{
    SetRow(3, v);
}

// 0x82880E48
inline Matrix44::Matrix44()
{
}

// 0x827A7190
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Matrix44::Matrix44(const Matrix44 &m)
{
    xAxis.mV = m.xAxis.mV;
    yAxis.mV = m.yAxis.mV;
    zAxis.mV = m.zAxis.mV;
    wAxis.mV = m.wAxis.mV;
}
#endif

/**
  \brief The 4x4 matrix of an affine matrix: its rows with w = 0, the translation row with w = 1.
*/
// 0x82DF01F8
inline Matrix44::Matrix44(const Matrix44Affine &m)
{
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic one = RW_MATH_VPU_GetOne_R();
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, m.xAxis.mV, VectorAxisW, zero, VectorAxisW);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, m.yAxis.mV, VectorAxisW, zero, VectorAxisW);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, m.zAxis.mV, VectorAxisW, zero, VectorAxisW);
    RW_MATH_VPU_SwizzleStore_I_I(wAxis.mV, m.wAxis.mV, VectorAxisW,  one, VectorAxisW);
}

/**
  \brief The 4x4 matrix of a packed affine matrix, whose three rows hold the columns of the
         affine matrix: transposed, with (0, 0, 0, 1) as the fourth column.
*/
inline Matrix44::Matrix44(const Matrix44AffinePacked &m)
{
    VectorIntrinsic lVector = RW_MATH_VPU_GetL_R(); // (0, 0, 0, 1)
    RW_MATH_VPU_TransposeA4V4(xAxis.mV, yAxis.mV, zAxis.mV, wAxis.mV, m.xAxis.mV, m.yAxis.mV, m.zAxis.mV, lVector);
}

// 0x827EF678
inline Matrix44::Matrix44(const Vector4 &row0, const Vector4 &row1, const Vector4 &row2, const Vector4 &row3)
    : xAxis(row0)
    , yAxis(row1)
    , zAxis(row2)
    , wAxis(row3)
{
}

// 0x82A198C0
inline Matrix44::Matrix44(const __vector4 &row0, const __vector4 &row1, const __vector4 &row2, const __vector4 &row3)
    : xAxis(row0)
    , yAxis(row1)
    , zAxis(row2)
    , wAxis(row3)
{
}

// 0x82964E88
inline Matrix44::Matrix44(float  m0, float  m1, float  m2, float  m3,      //  x  row 0
                          float  m4, float  m5, float  m6, float  m7,      //  y  row 1
                          float  m8, float  m9, float m10, float m11,      //  z  row 2
                          float m12, float m13, float m14, float m15)      //  w  row 3
{
    Set(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14, m15);
}

/**
  \brief A matrix from 16 floats, row by row.
*/
inline Matrix44::Matrix44(const float *m)
    : xAxis(&m[ 0])
    , yAxis(&m[ 4])
    , zAxis(&m[ 8])
    , wAxis(&m[12])
{
}

} // namespace vpu
} // namespace math

// 0x83762580
inline void EndianSwap(math::vpu::Matrix44 &t)
{
    EndianSwap(t.xAxis);
    EndianSwap(t.yAxis);
    EndianSwap(t.zAxis);
    EndianSwap(t.wAxis);
}

} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MATRIX44_TYPE_INLINE_H
