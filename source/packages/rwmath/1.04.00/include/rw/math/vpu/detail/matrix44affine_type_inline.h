// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The inline members of rw::math::vpu::Matrix44Affine: constructors, assignment and the row and
/// element accessors.

#ifndef RW_MATH_VPU_DETAIL_MATRIX44AFFINE_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_MATRIX44AFFINE_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vector3_type_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/quaternion.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44;
class Quaternion;
class Vector3;

// 0x827EF518
inline Matrix44Affine &Matrix44Affine::operator=(const Matrix44Affine &m)
{
    xAxis.mV = m.xAxis.mV;
    yAxis.mV = m.yAxis.mV;
    zAxis.mV = m.zAxis.mV;
    wAxis.mV = m.wAxis.mV;
    return *this;
}

// 0x827EF558
inline Vector3 &Matrix44Affine::GetRow(int i)
{
    return (&xAxis)[i];
}

// 0x82842188
inline const Vector3 &Matrix44Affine::GetRow(int i) const
{
    return (&xAxis)[i];
}

// 0x82964BC0
inline void Matrix44Affine::Set(float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7, float m8, float m9, float m10, float m11)
{
    xAxis.Set(m0, m1, m2);
    yAxis.Set(m3, m4, m5);
    zAxis.Set(m6, m7, m8);
    wAxis.Set(m9, m10, m11);
}

// 0x82DBE9F8
inline void Matrix44Affine::Set(const Vector3 &row0, const Vector3 &row1, const Vector3 &row2, const Vector3 &row3)
{
    xAxis = row0;
    yAxis = row1;
    zAxis = row2;
    wAxis = row3;
}

inline void Matrix44Affine::SetZero()
{
    xAxis.SetZero();
    yAxis.SetZero();
    zAxis.SetZero();
    wAxis.SetZero();
}

/**
  \brief Sets the identity: unit x, y and z rows and a zero translation (built from floats).
*/
// 0x82A94050
inline void Matrix44Affine::SetIdentity()
{
    *this = Matrix44Affine(1.0f, 0.0f, 0.0f,
                           0.0f, 1.0f, 0.0f,
                           0.0f, 0.0f, 1.0f,
                           0.0f, 0.0f, 0.0f);
}

// 0x83838DA0 (an unoptimized copy)
inline VecFloatRefIndex Matrix44Affine::GetElem(int row, int column)
{
    return GetRow(row).GetComponent(column);
}

inline const VecFloatRefIndex Matrix44Affine::GetElem(int row, int col) const
{
    return GetRow(row).GetComponent(col);
}

/**
  \brief An element of the upper 3x3 by index: row i / 3, column i % 3.
*/
// 0x83838D38 (an unoptimized copy)
inline VecFloatRefIndex Matrix44Affine::GetElem(int i)
{
    const int row = i / 3;
    const int column = i % 3;
    return GetElem(row, column);
}

// 0x83838CF8 (an unoptimized copy)
inline const VecFloatRefIndex Matrix44Affine::GetElem(int i) const
{
    return const_cast<Matrix44Affine *>(this)->GetElem(i);
}

inline VecFloatRefIndex Matrix44Affine::operator()(int row, int column)
{
    return GetElem(row, column);
}

inline const VecFloatRefIndex Matrix44Affine::operator()(int row, int column) const
{
    return GetElem(row, column);
}

// 0x827EF568
inline Vector3 &Matrix44Affine::GetX()
{
    return xAxis;
}

// 0x827EF570
inline Vector3 &Matrix44Affine::GetY()
{
    return yAxis;
}

// 0x827EF580
inline Vector3 &Matrix44Affine::GetZ()
{
    return zAxis;
}

// 0x827EF590
inline Vector3 &Matrix44Affine::GetW()
{
    return wAxis;
}

// 0x827EF5A0
inline const Vector3 &Matrix44Affine::GetX() const
{
    return xAxis;
}

// 0x827EF5A8
inline const Vector3 &Matrix44Affine::GetY() const
{
    return yAxis;
}

// 0x827EF5B8
inline const Vector3 &Matrix44Affine::GetZ() const
{
    return zAxis;
}

// 0x827EF5C8
inline const Vector3 &Matrix44Affine::GetW() const
{
    return wAxis;
}

// 0x829E6DE0
inline Vector3 &Matrix44Affine::XAxis()
{
    return xAxis;
}

// 0x829E6DE8
inline Vector3 &Matrix44Affine::YAxis()
{
    return yAxis;
}

// 0x829E6DF8
inline Vector3 &Matrix44Affine::ZAxis()
{
    return zAxis;
}

// 0x82D6F108
inline Vector3 &Matrix44Affine::WAxis()
{
    return wAxis;
}

// 0x8340EED0
inline const Vector3 &Matrix44Affine::XAxis() const
{
    return xAxis;
}

// 0x8340EED8
inline const Vector3 &Matrix44Affine::YAxis() const
{
    return yAxis;
}

// 0x8340EEE0
inline const Vector3 &Matrix44Affine::ZAxis() const
{
    return zAxis;
}

inline const Vector3 &Matrix44Affine::WAxis() const
{
    return wAxis;
}

inline Vector3 &Matrix44Affine::Right()
{
    return xAxis;
}

inline Vector3 &Matrix44Affine::Up()
{
    return yAxis;
}

inline Vector3 &Matrix44Affine::At()
{
    return zAxis;
}

// 0x82A3AEA8
inline Vector3 &Matrix44Affine::Pos()
{
    return wAxis;
}

// 0x82A5F490
inline const Vector3 &Matrix44Affine::Right() const
{
    return xAxis;
}

// 0x82A5F498
inline const Vector3 &Matrix44Affine::Up() const
{
    return yAxis;
}

// 0x82A5F4A8
inline const Vector3 &Matrix44Affine::At() const
{
    return zAxis;
}

// 0x82A3AEB8
inline const Vector3 &Matrix44Affine::Pos() const
{
    return wAxis;
}

// 0x829C2F80
inline void Matrix44Affine::SetElem(int row, int col, const VecFloat &f)
{
    GetRow(row).SetComponent(col, f);
}

/**
  \brief Sets an element of the upper 3x3 by index: row i / 3, column i % 3.
*/
// 0x829C2FB8
inline void Matrix44Affine::SetElem(int i, const VecFloat &f)
{
    const int row = i / 3;
    const int column = i % 3;
    SetElem(row, column, f);
}

inline void Matrix44Affine::SetElem(int i, const VecFloatRefIndex &f)
{
    SetElem(i, VecFloat(f));
}

inline void Matrix44Affine::SetElem(int row, int col, const VecFloatRefIndex &f)
{
    SetElem(row, col, VecFloat(f));
}

// 0x827EF5D8
inline void Matrix44Affine::SetRow(int i, const Vector3 &v)
{
    GetRow(i) = v;
}

// 0x827EF5F0
inline void Matrix44Affine::SetX(const Vector3 &v)
{
    SetRow(0, v);
}

// 0x82964C80
inline void Matrix44Affine::SetY(const Vector3 &v)
{
    SetRow(1, v);
}

// 0x827EF600
inline void Matrix44Affine::SetZ(const Vector3 &v)
{
    SetRow(2, v);
}

// 0x827EF618
inline void Matrix44Affine::SetW(const Vector3 &v)
{
    SetRow(3, v);
}

// 0x827EF630
inline Matrix44Affine::Matrix44Affine()
{
}

// 0x827A7150
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Matrix44Affine::Matrix44Affine(const Matrix44Affine &m)
{
    xAxis.mV = m.xAxis.mV;
    yAxis.mV = m.yAxis.mV;
    zAxis.mV = m.zAxis.mV;
    wAxis.mV = m.wAxis.mV;
}
#endif

/**
  \brief The affine part of a 4x4 matrix (its w column is assumed to be (0, 0, 0, 1)).
*/
// 0x82AC9018
inline Matrix44Affine::Matrix44Affine(const Matrix44 &m)
{
    xAxis.mV = m.xAxis.mV;
    yAxis.mV = m.yAxis.mV;
    zAxis.mV = m.zAxis.mV;
    wAxis.mV = m.wAxis.mV;
}

// 0x82964C98
inline Matrix44Affine::Matrix44Affine(const Vector3 &row0, const Vector3 &row1, const Vector3 &row2, const Vector3 &row3)
    : xAxis(row0),
      yAxis(row1),
      zAxis(row2),
      wAxis(row3)
{
}

// 0x827EF638
inline Matrix44Affine::Matrix44Affine(const __vector4 &row0, const __vector4 &row1, const __vector4 &row2, const __vector4 &row3)
{
    xAxis.mV = row0;
    yAxis.mV = row1;
    zAxis.mV = row2;
    wAxis.mV = row3;
}

// 0x82964CD8
inline Matrix44Affine::Matrix44Affine(float m0, float m1, float m2,     //  x  row 0
                                      float m3, float m4, float m5,     //  y  row 1
                                      float m6, float m7, float m8,     //  z  row 2
                                      float m9, float m10, float m11)   //  w  row 3
{
    Set(m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11);
}

inline Matrix44Affine::Matrix44Affine(const float *m)
{
    xAxis = Vector3(m[0], m[1], m[2]);
    yAxis = Vector3(m[3], m[4], m[5]);
    zAxis = Vector3(m[6], m[7], m[8]);
    wAxis = Vector3(m[9], m[10], m[11]);
}

/**
  \brief The rotation of a unit quaternion followed by a translation.

  The rows come from RW_MATH_VPU_MatrixFromQuaternion (xbox2/vector_intrinsic_operation_macros.h).
*/
// 0x834398F8
inline Matrix44Affine::Matrix44Affine(const Quaternion &q, const Vector3 &pos)
{
    RW_MATH_VPU_MatrixFromQuaternion(xAxis.mV, yAxis.mV, zAxis.mV, q.mV);
    wAxis.mV = pos.mV;
}

} // namespace vpu
} // namespace math

/**
  \brief Converts a matrix to the target byte order: nothing to do in this native build (a bare
         blr in the binary).
*/
// 0x8343BC78
inline void EndianSwap(math::vpu::Matrix44Affine &t)
{
    EndianSwap(t.xAxis);
    EndianSwap(t.yAxis);
    EndianSwap(t.zAxis);
    EndianSwap(t.wAxis);
}

} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MATRIX44AFFINE_TYPE_INLINE_H
