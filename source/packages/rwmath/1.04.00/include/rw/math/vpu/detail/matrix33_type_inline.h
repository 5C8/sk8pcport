// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline members of rw::math::vpu::Matrix33: constructors, assignment, and the row, column
/// and element accessors.
///
/// Written as the reference (RenderWare math vpu/detail/matrix33_type_inline.h); the PDB line
/// numbers of this version are the reference's less the eight lines of its two
/// RW_MATH_ENABLE_COMPLIANT_POINTER_ARITHMETIC blocks, up to the float reference constructor. The
/// members without a copy in the binary (Set(Vector3, Vector3, Vector3), SetZero, GetElem(i),
/// the const operator(), XAxis/YAxis/ZAxis, the column accessors, SetElem, including the two
/// SetElem(.., VecFloatRef<INDEX>) member templates) sit in the gaps of those line numbers and are
/// written as the reference, as is Matrix33(const float m[9]) after the last of them. The
/// reference's fpu::Matrix33Template constructor, also in the gaps, is left out: this version has
/// no fpu::Matrix33Template and vpu/matrix33.h does not declare it. The asserts of the reference
/// are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_MATRIX33_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_MATRIX33_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/matrix33.h"

namespace rw {
namespace math {
namespace vpu {

// 0x829648D0
inline Matrix33 &Matrix33::operator=(const Matrix33 &m)
{
    xAxis.mV = m.xAxis.mV;
    yAxis.mV = m.yAxis.mV;
    zAxis.mV = m.zAxis.mV;
    return *this;
}

// 0x82964900
inline Vector3 &Matrix33::GetRow(int i)
{
    return (&xAxis)[i];
}

// 0x82964910
inline const Vector3 &Matrix33::GetRow(int i) const
{
    return (&xAxis)[i];
}

/**
  \brief Sets the rows (m0, m1, m2), (m3, m4, m5) and (m6, m7, m8), each built in memory.
*/
// 0x82964920
inline void Matrix33::Set(float m0, float m1, float m2,     //  x  row 0
                          float m3, float m4, float m5,     //  y  row 1
                          float m6, float m7, float m8)     //  z  row 2
{
    xAxis.Set(m0, m1, m2);
    yAxis.Set(m3, m4, m5);
    zAxis.Set(m6, m7, m8);
}

inline void Matrix33::Set(const Vector3 &row0, const Vector3 &row1, const Vector3 &row2)
{
    xAxis = row0;
    yAxis = row1;
    zAxis = row2;
}

/**
  \brief Makes a matrix from three row vectors (assigned in the body; the Vector3 members are
         default constructed first).
*/
// 0x829649B0
inline Matrix33::Matrix33(const __vector4 &row0, const __vector4 &row1, const __vector4 &row2)
{
    xAxis.mV = row0;
    yAxis.mV = row1;
    zAxis.mV = row2;
}

inline void Matrix33::SetZero()
{
    RW_MATH_VPU_GetZero(xAxis.mV);
    yAxis.mV = xAxis.mV;
    zAxis.mV = xAxis.mV;
}

/**
  \brief Sets the identity: the unit x, y and z axes (detail::gIVector, gJVector, gKVector).
*/
// 0x834449B8
inline void Matrix33::SetIdentity()
{
    RW_MATH_VPU_GetI(xAxis.mV);
    RW_MATH_VPU_GetJ(yAxis.mV);
    RW_MATH_VPU_GetK(zAxis.mV);
}

/**
  \brief A reference to the element in row row, column column.
*/
// 0x834398B0
inline VecFloatRefIndex Matrix33::GetElem(int row, int column)
{
    return GetRow(row).GetComponent(column);
}

// 0x829649E0
inline const VecFloatRefIndex Matrix33::GetElem(int row, int column) const
{
    return GetRow(row).GetComponent(column);
}

/**
  \brief A reference to element i, counted row by row: row i / 3, column i % 3.
*/
inline VecFloatRefIndex Matrix33::GetElem(int i)
{
    return GetElem(i / 3, i % 3);
}

inline const VecFloatRefIndex Matrix33::GetElem(int i) const
{
    return GetElem(i / 3, i % 3);
}

// 0x834398C8
inline VecFloatRefIndex Matrix33::operator()(int row, int column)
{
    return GetElem(row, column);
}

inline const VecFloatRefIndex Matrix33::operator()(int row, int column) const
{
    return GetElem(row, column);
}

// 0x82964A00
inline Vector3 &Matrix33::GetX()
{
    return xAxis;
}

// 0x82964A08
inline Vector3 &Matrix33::GetY()
{
    return yAxis;
}

// 0x82964A18
inline Vector3 &Matrix33::GetZ()
{
    return zAxis;
}

// 0x834398E0
inline const Vector3 &Matrix33::GetX() const
{
    return xAxis;
}

// 0x834398E8
inline const Vector3 &Matrix33::GetY() const
{
    return yAxis;
}

// 0x834398F0
inline const Vector3 &Matrix33::GetZ() const
{
    return zAxis;
}

inline Vector3 &Matrix33::XAxis()
{
    return xAxis;
}

inline Vector3 &Matrix33::YAxis()
{
    return yAxis;
}

inline Vector3 &Matrix33::ZAxis()
{
    return zAxis;
}

inline const Vector3 &Matrix33::XAxis() const
{
    return xAxis;
}

inline const Vector3 &Matrix33::YAxis() const
{
    return yAxis;
}

inline const Vector3 &Matrix33::ZAxis() const
{
    return zAxis;
}

// 0x82D052B8
inline Vector3 &Matrix33::Right()
{
    return xAxis;
}

// 0x82D052C0
inline Vector3 &Matrix33::Up()
{
    return yAxis;
}

// 0x82D052D0
inline Vector3 &Matrix33::At()
{
    return zAxis;
}

// 0x82D6F0E0
inline const Vector3 &Matrix33::Right() const
{
    return xAxis;
}

// 0x82D6F0E8
inline const Vector3 &Matrix33::Up() const
{
    return yAxis;
}

// 0x82D6F0F8
inline const Vector3 &Matrix33::At() const
{
    return zAxis;
}

/**
  \brief Column 0: the x elements of the three rows.
*/
inline Vector3 Matrix33::GetXColumn() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_ExtractXElementsAsVectorA3V3(result, xAxis.mV, yAxis.mV, zAxis.mV);
    return Vector3(result);
}

/**
  \brief Column 1: the y elements of the three rows.
*/
inline Vector3 Matrix33::GetYColumn() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_ExtractYElementsAsVectorA3V3(result, xAxis.mV, yAxis.mV, zAxis.mV);
    return Vector3(result);
}

/**
  \brief Column 2: the z elements of the three rows.
*/
inline Vector3 Matrix33::GetZColumn() const
{
    VectorIntrinsic result;
    RW_MATH_VPU_ExtractZElementsAsVectorA3V3(result, xAxis.mV, yAxis.mV, zAxis.mV);
    return Vector3(result);
}

/**
  \brief Sets column 0 (the x element of each row) to v.
*/
inline void Matrix33::SetXColumn(const Vector3 &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, xAxis.mV, VectorAxisX, v.mV, VectorAxisX);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, yAxis.mV, VectorAxisX, v.mV, VectorAxisY);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, zAxis.mV, VectorAxisX, v.mV, VectorAxisZ);
}

/**
  \brief Sets column 1 (the y element of each row) to v.
*/
inline void Matrix33::SetYColumn(const Vector3 &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, xAxis.mV, VectorAxisY, v.mV, VectorAxisX);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, yAxis.mV, VectorAxisY, v.mV, VectorAxisY);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, zAxis.mV, VectorAxisY, v.mV, VectorAxisZ);
}

/**
  \brief Sets column 2 (the z element of each row) to v.
*/
inline void Matrix33::SetZColumn(const Vector3 &v)
{
    RW_MATH_VPU_SwizzleStore_I_I(xAxis.mV, xAxis.mV, VectorAxisZ, v.mV, VectorAxisX);
    RW_MATH_VPU_SwizzleStore_I_I(yAxis.mV, yAxis.mV, VectorAxisZ, v.mV, VectorAxisY);
    RW_MATH_VPU_SwizzleStore_I_I(zAxis.mV, zAxis.mV, VectorAxisZ, v.mV, VectorAxisZ);
}

inline void Matrix33::SetElem(int row, int col, const VecFloat &f)
{
    GetRow(row).SetComponent(col, f);
}

inline void Matrix33::SetElem(int i, const VecFloat &f)
{
    SetElem(i / 3, i % 3, f);
}

inline void Matrix33::SetElem(int row, int col, float f)
{
    GetRow(row).SetComponent(col, VecFloat(f));
}

inline void Matrix33::SetElem(int i, float f)
{
    SetElem(i / 3, i % 3, VecFloat(f));
}

template <VectorAxis INDEX>
inline void Matrix33::SetElem(int i, VecFloatRef<INDEX> f)
{
    SetElem(i, VecFloat(f));
}

inline void Matrix33::SetElem(int i, const VecFloatRefIndex &f)
{
    SetElem(i, VecFloat(f));
}

template <VectorAxis INDEX>
inline void Matrix33::SetElem(int row, int col, VecFloatRef<INDEX> f)
{
    SetElem(row, col, VecFloat(f));
}

inline void Matrix33::SetElem(int row, int col, const VecFloatRefIndex &f)
{
    SetElem(row, col, VecFloat(f));
}

// 0x82964A28
inline void Matrix33::SetRow(int i, const Vector3 &v)
{
    GetRow(i) = v;
}

// 0x82964A40
inline void Matrix33::SetX(const Vector3 &v)
{
    SetRow(0, v);
}

// 0x82964A50
inline void Matrix33::SetY(const Vector3 &v)
{
    SetRow(1, v);
}

// 0x82964A68
inline void Matrix33::SetZ(const Vector3 &v)
{
    SetRow(2, v);
}

// 0x82964A80
inline Matrix33::Matrix33()
{
}

// 0x82964A88
#if !RW_MATH_VPU_IMPLICIT_COPY
inline Matrix33::Matrix33(const Matrix33 &m)
{
    xAxis.mV = m.xAxis.mV;
    yAxis.mV = m.yAxis.mV;
    zAxis.mV = m.zAxis.mV;
}
#endif

// 0x82964AB8
inline Matrix33::Matrix33(const Vector3 &row0, const Vector3 &row1, const Vector3 &row2)
    : xAxis(row0)
    , yAxis(row1)
    , zAxis(row2)
{
}

/**
  \brief Makes a matrix from nine floats, row by row (through Set).
*/
// 0x82964AE8
inline Matrix33::Matrix33(const float &m0, const float &m1, const float &m2,     //  x  row 0
                          const float &m3, const float &m4, const float &m5,     //  y  row 1
                          const float &m6, const float &m7, const float &m8)     //  z  row 2
{
    Set(m0, m1, m2, m3, m4, m5, m6, m7, m8);
}

/**
  \brief Makes a matrix from an array of nine floats, row by row.
*/
inline Matrix33::Matrix33(const float m[9])
{
    Set(m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8]);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MATRIX33_TYPE_INLINE_H
