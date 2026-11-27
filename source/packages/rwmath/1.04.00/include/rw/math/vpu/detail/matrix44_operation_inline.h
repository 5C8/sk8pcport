// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Operations on rw::math::vpu::Matrix44: scalar and matrix products, sums, inverse, point and
/// vector transforms, and the matrices built from Euler angles, scales, quaternions and
/// translations (VMX code).

#ifndef RW_MATH_VPU_DETAIL_MATRIX44_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_MATRIX44_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "vector4_type_inline.h"
#include "vector4_operation_inline.h"
#include "matrix44_type_inline.h"
#include "matrix44_operation_platform_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

class Quaternion;

/**
  \brief Every element of a matrix multiplied by a scalar.
*/
// 0x82E8C740
inline Matrix44 Mult(const Matrix44 &m, const VecFloat &a)
{
    return Matrix44(
            a * m.xAxis,
            a * m.yAxis,
            a * m.zAxis,
            a * m.wAxis
            );
}

/**
  \brief Every element of a matrix multiplied by one element of a vector.
*/
// 0x82EF0DE0: Mult<0> (0x82EF0E40 <1>, 0x82EF0EA0 <2>, 0x82F02998 <3>)
template <VectorAxis INDEX>
inline Matrix44 Mult(const Matrix44 &m, VecFloatRef<INDEX> a)
{
    return Mult(m, VecFloat(a));
}

/**
  \brief The sum of two matrices, row by row.
*/
// 0x82EE3040
inline Matrix44 Add(const Matrix44 &a, const Matrix44 &b)
{
    return Matrix44(
                Add(a.xAxis, b.xAxis),
                Add(a.yAxis, b.yAxis),
                Add(a.zAxis, b.zAxis),
                Add(a.wAxis, b.wAxis)
            );
}

/**
  \brief The inverse of a matrix (the determinant is computed and dropped).
*/
// 0x82DF0608
inline Matrix44 Inverse(const Matrix44 &m)
{
    VecFloat determinant;
    return Inverse(m, determinant);
}

/**
  \brief A point transformed by a matrix: x, y and z rows scaled by the point's coordinates,
         plus the w row (the translation).
*/
// 0x82F4B510
inline Vector3 TransformPoint(const Vector3 &pt, const Matrix44 &matrix)
{
    VectorIntrinsic v = pt.mV;
    VectorIntrinsic mat_x = matrix.xAxis.mV;
    VectorIntrinsic mat_y = matrix.yAxis.mV;
    VectorIntrinsic mat_z = matrix.zAxis.mV;
    VectorIntrinsic mat_w = matrix.wAxis.mV;

    VectorIntrinsic ret, xSplat, ySplat, zSplat;
    RW_MATH_VPU_Splat_I(xSplat, v, 0);
    RW_MATH_VPU_Splat_I(ySplat, v, 1);
    RW_MATH_VPU_Splat_I(zSplat, v, 2);
    RW_MATH_VPU_MultAdd(ret, mat_x, xSplat, mat_w);
    RW_MATH_VPU_MultAdd(ret, mat_y, ySplat, ret);
    RW_MATH_VPU_MultAdd(ret, mat_z, zSplat, ret);
    return Vector3(ret);
}

/**
  \brief A vector transformed by a matrix: the x, y and z rows scaled by the vector's
         coordinates (no translation).
*/
// 0x82F4B560
inline Vector3 TransformVector(const Vector3 &vec, const Matrix44 &matrix)
{
    VectorIntrinsic result, xSplat, ySplat, zSplat;
    VectorIntrinsic inVec = vec.mV;

    RW_MATH_VPU_Splat_I(xSplat, inVec, 0);
    RW_MATH_VPU_Splat_I(ySplat, inVec, 1);
    RW_MATH_VPU_Splat_I(zSplat, inVec, 2);
    RW_MATH_VPU_Mult(result, matrix.xAxis.mV, xSplat);
    RW_MATH_VPU_MultAdd(result, matrix.yAxis.mV, ySplat, result);
    RW_MATH_VPU_MultAdd(result, matrix.zAxis.mV, zSplat, result);

    return Vector3(result);
}

/**
  \brief The rotation matrix of Euler angles applied in x, y, z order.
  \param euler  The rotation angles about x, y and z, in radians.
*/
// 0x82DF74E0
inline Matrix44 Matrix44FromEulerXYZ(const Vector3 &euler)
{
    VecFloat ci, cj, ch, si, sj, sh;

    SinCos(euler.X(), si, ci);
    SinCos(euler.Y(), sj, cj);
    SinCos(euler.Z(), sh, ch);

    VecFloat cc = ci * ch;
    VecFloat cs = ci * sh;
    VecFloat sc = si * ch;
    VecFloat ss = si * sh;

    // The sixteen elements go through the float constructor (each VecFloat read back as a float).
    const VecFloat zero(0.0f);
    const VecFloat one(1.0f);
    return Matrix44(
        cj * ch,      cj * sh,      -sj,     zero,
        sj * sc - cs, sj * ss + cc, cj * si, zero,
        sj * cc + ss, sj * cs - sc, cj * ci, zero,
        zero,         zero,         zero,    one);
}

/**
  \brief The scale matrix: the scale's x, y and z on the diagonal, 1 in the w row's w.
*/
// 0x82F4C310
inline Matrix44 Matrix44FromScale(const Vector3 &scale)
{
    //       X(),  zero, zero, zero,
    //       zero,  Y(), zero, zero,
    //       zero, zero,  Z(), zero,
    //       zero, zero, zero, one

    VectorIntrinsic row0 = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row1 = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row2 = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row3 = RW_MATH_VPU_GetZero_R();

    row0 = _asmSwizzleStore<VectorAxisX, VectorAxisX>(row0, scale.mV);
    row1 = _asmSwizzleStore<VectorAxisY, VectorAxisY>(row1, scale.mV);
    row2 = _asmSwizzleStore<VectorAxisZ, VectorAxisZ>(row2, scale.mV);
    row3 = _asmSwizzleStore<VectorAxisW, VectorAxisW>(row3, RW_MATH_VPU_GetOne_R());

    return Matrix44(Vector4(row0), Vector4(row1), Vector4(row2), Vector4(row3));
}

/**
  \brief The translation matrix: identity with the translation in the w row.
*/
// 0x82DF77B0
inline Matrix44 Matrix44FromTranslation(const Vector3 &trans)
{
    //  one,       zero,       zero,       zero,
    // zero,        one,       zero,       zero,
    // zero,       zero,        one,       zero,
    //  X(),        Y(),        Z(),        one
    VectorIntrinsic row0 = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row1 = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row2 = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row3 = trans.mV;

    VectorIntrinsic one = RW_MATH_VPU_GetOne_R();

    row0 = _asmSwizzleStore<VectorAxisX, VectorAxisX>(row0, one);
    row1 = _asmSwizzleStore<VectorAxisY, VectorAxisY>(row1, one);
    row2 = _asmSwizzleStore<VectorAxisZ, VectorAxisZ>(row2, one);
    row3 = _asmSwizzleStore<VectorAxisW, VectorAxisW>(row3, one);

    return Matrix44(Vector4(row0), Vector4(row1), Vector4(row2), Vector4(row3));
}

/**
  \brief The rotation matrix of a unit quaternion with its rows scaled by the scale's x, y and z.
*/
// 0x837ADDB8
inline Matrix44 Matrix44FromScaleQuaternion(const Vector3 &scale, const Quaternion &q)
{
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic x;
    VectorIntrinsic y;
    VectorIntrinsic z;
    VectorIntrinsic w = zero;

    RW_MATH_VPU_MatrixFromQuaternion(x, y, z, q.mV);

    x = _asmSwizzleStore<VectorAxisW, VectorAxisX>(x, zero);
    y = _asmSwizzleStore<VectorAxisW, VectorAxisX>(y, zero);
    z = _asmSwizzleStore<VectorAxisW, VectorAxisX>(z, zero);
    w = _asmSwizzleStore<VectorAxisW, VectorAxisX>(w, RW_MATH_VPU_GetOne_R());

    return Matrix44(Vector4(x) * scale.X(), Vector4(y) * scale.Y(), Vector4(z) * scale.Z(), Vector4(w));
}

/**
  \brief A matrix rotated about the x axis (the y and z rows rotated by the angle).
  \param angle  The rotation angle, in radians.
*/
// 0x82DF7810
inline Matrix44 RotateAroundXAxis(const Matrix44 &m, const VecFloat &angle)
{
    // Below is the product of a rotation matrix and a generic matrix where
    // each element has been labelled eij (i'th row index, j'th column index).
    // This matrix can be easily expressed as row vector operations.
    //
    //    [         e00                e01                e02                e03       ]
    //    [ e20 SIN + e10 COS  e21 SIN + e11 COS  e22 SIN + e12 COS  e23 SIN + e13 COS ]
    //    [ e20 COS - e10 SIN  e21 COS - e11 SIN  e22 COS - e12 SIN  e23 COS - e13 SIN ]
    //    [         e30                e31                e32                e33       ]
    VecFloat s, c;
    SinCos(angle, s, c);

    // rotate incrementally about x
    return Matrix44(
        m.xAxis,
        m.zAxis * s + m.yAxis * c,
        m.zAxis * c - m.yAxis * s,
        m.wAxis
    );
}

/**
  \brief A matrix rotated about the y axis (the x and z rows rotated by the angle).
  \param angle  The rotation angle, in radians.
*/
// 0x82DF78D0
inline Matrix44 RotateAroundYAxis(const Matrix44 &m, const VecFloat &angle)
{
    // Below is the product of a rotation matrix and a generic matrix where
    // each element has been labeled eij (i'th row index, j'th column index).
    // This matrix can be easily expressed as row vector operations.
    //
    //  [ e00 COS - e20 SIN  e01 COS - e21 SIN  e02 COS - e22 SIN  e03 COS - e23 SIN ]
    //  [         e10                e11                e12                e13       ]
    //  [ e00 SIN + e20 COS  e01 SIN + e21 COS  e02 SIN + e22 COS  e03 SIN + e23 COS ]
    //  [         e30                e31                e32                e33       ]
    VecFloat s, c;

    SinCos(angle, s, c);

    // rotate incrementally about y
    return Matrix44(
        m.xAxis * c - m.zAxis * s,
        m.yAxis,
        m.xAxis * s + m.zAxis * c,
        m.wAxis
    );
}

/**
  \brief A matrix with its x, y and z rows scaled (the w element of each row kept).
  \param r0  The scale of the x row.
  \param r1  The scale of the y row.
  \param r2  The scale of the z row.
*/
// 0x83839160 (an unoptimized copy)
inline Matrix44 ScaleRow(const Matrix44 &m, const VecFloat &r0, const VecFloat &r1, const VecFloat &r2)
{
    // The w scale of 1 is built from a float in each row (not GetVecFloat_One()).
    Vector4 row0Scale = Vector4(r0, r0, r0, VecFloat(1.0f));
    Vector4 row1Scale = Vector4(r1, r1, r1, VecFloat(1.0f));
    Vector4 row2Scale = Vector4(r2, r2, r2, VecFloat(1.0f));
    return Matrix44(
        Mult(row0Scale, m.xAxis),
        Mult(row1Scale, m.yAxis),
        Mult(row2Scale, m.zAxis),
        m.wAxis
        );
}

/**
  \brief The rotation matrix of a unit quaternion with the translation in the w row.
*/
// 0x82DF0678
inline Matrix44 Matrix44FromQuaternionTranslation(const Quaternion &q, const Vector3 &trans)
{
    VectorIntrinsic xRow, yRow, zRow, wRow;
    VectorIntrinsic one = RW_MATH_VPU_GetOne_R();
    RW_MATH_VPU_MatrixFromQuaternion(xRow, yRow, zRow, q.mV);
    RW_MATH_VPU_SwizzleStore_I_I(wRow, trans.mV, VectorAxisW, one, VectorAxisW);
    RW_MATH_VPU_SetWToZero(xRow, xRow);
    RW_MATH_VPU_SetWToZero(yRow, yRow);
    RW_MATH_VPU_SetWToZero(zRow, zRow);
    return Matrix44(xRow, yRow, zRow, wRow);
}

/**
  \brief The rotation matrix of a unit quaternion with its rows scaled by the scale's x, y and z
         and the translation in the w row.
*/
// 0x837AC320
inline Matrix44 Matrix44FromScaleQuaternionTranslation(const Vector3 &scale, const Quaternion &q, const Vector3 &trans)
{
    VectorIntrinsic xRow, yRow, zRow, wRow;
    VectorIntrinsic xScale, yScale, zScale;
    VectorIntrinsic one = RW_MATH_VPU_GetOne_R();
    RW_MATH_VPU_Splat_I(xScale, scale.mV, 0);
    RW_MATH_VPU_Splat_I(yScale, scale.mV, 1);
    RW_MATH_VPU_Splat_I(zScale, scale.mV, 2);
    RW_MATH_VPU_MatrixFromQuaternion(xRow, yRow, zRow, q.mV);
    RW_MATH_VPU_Mult(xRow, xRow, xScale);
    RW_MATH_VPU_Mult(yRow, yRow, yScale);
    RW_MATH_VPU_Mult(zRow, zRow, zScale);
    RW_MATH_VPU_SwizzleStore_I_I(wRow, trans.mV, VectorAxisW, one, VectorAxisW);
    RW_MATH_VPU_SetWToZero(xRow, xRow);
    RW_MATH_VPU_SetWToZero(yRow, yRow);
    RW_MATH_VPU_SetWToZero(zRow, zRow);
    return Matrix44(xRow, yRow, zRow, wRow);
}

/**
  \brief The rotation axis of the 3x3 part of a matrix whose rotation angle is pi (where the
         usual axis extraction degenerates).
*/
// 0x82E90838
inline Vector3 QueryRotateDegenerateUnitAxis(const Matrix44 &matrix)
{
    // The x, y and z rows of a Matrix44 are laid out as a Matrix33 (the binary passes the matrix
    // itself; no copy).
    return QueryRotateDegenerateUnitAxis(reinterpret_cast<const Matrix33 &>(matrix));
}

/**
  \brief Multiplies every element of m by a scalar.
*/
// 0x82E8C798
inline Matrix44 &operator*=(Matrix44 &m, const VecFloat &a)
{
    m = Mult(m, a);
    return m;
}

/**
  \brief Every element of a matrix multiplied by one element of a vector.
*/
// 0x82F00A10: operator*<0> (0x82F00A70 <1>, 0x82F00AD0 <2>, 0x82F126D8 <3>)
template <VectorAxis INDEX>
inline Matrix44 operator*(VecFloatRef<INDEX> a, const Matrix44 &m)
{
    return Mult(m, a);
}

/**
  \brief A row vector multiplied by a matrix.
*/
// 0x82DF0770
inline Vector4 operator*(const Vector4 &v, const Matrix44 &m)
{
    return Mult(v, m);
}

/**
  \brief Multiplies m by b (m = m * b).
*/
// 0x82DF07D0
inline Matrix44 &operator*=(Matrix44 &m, const Matrix44 &b)
{
    m = Mult(m, b);
    return m;
}

/**
  \brief Adds b to m.
*/
// 0x83439A70
inline Matrix44 &operator+=(Matrix44 &m, const Matrix44 &b)
{
    m = Add(m, b);
    return m;
}

/**
  \brief The sum of two matrices.
*/
// 0x82EE30A8
inline Matrix44 operator+(const Matrix44 &a, const Matrix44 &b)
{
    return Add(a, b);
}

/**
  \brief The matrix product a * b.
*/
// 0x82A69CE0
inline Matrix44 operator*(const Matrix44 &a, const Matrix44 &b)
{
    return Mult(a, b);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MATRIX44_OPERATION_INLINE_H
