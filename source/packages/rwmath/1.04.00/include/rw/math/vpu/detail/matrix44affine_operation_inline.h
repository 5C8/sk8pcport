// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Operations on rw::math::vpu::Matrix44Affine: products, inverses, orthonormalization, rotations
/// and the matrices built from quaternions, Euler angles and translations (VMX code).

#ifndef RW_MATH_VPU_DETAIL_MATRIX44AFFINE_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_MATRIX44AFFINE_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "matrix44affine_type_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"

#include <xboxmath.h>

// Inverse() below uses RW_MATH_VPU_CrossV3 (xbox2/vector_intrinsic_operation_macros.h) as a
// macro: the inline Cross() function gives different code.

namespace rw {
namespace math {
namespace vpu {

class Quaternion;

// Used before their definitions below.
void SelfSubtract(Matrix44Affine &a, const Matrix44Affine &b);
Matrix44Affine Subtract(const Matrix44Affine &a, const Matrix44Affine &b);

//
// Vector4 operations
//

/**
  \brief Transforms a row vector by an affine matrix.
  \param v  The vector; its w scales the matrix's w (translation) row.
  \param m  The matrix.
  \return   v * m, with v's own w.
*/
// 0x82A713E0
inline Vector4 operator*(const Vector4 &v, const Matrix44Affine &m)
{
    return Mult(v, m);
}

//
// Matrix44Affine operations
//

/**
  \brief Multiplies a matrix by another in place.
  \param m  The matrix, replaced by m * b.
  \param b  The matrix applied after m.
  \return   m.
*/
// 0x82D6F810
inline Matrix44Affine &operator*=(Matrix44Affine &m, const Matrix44Affine &b)
{
    m = Mult(m, b);
    return m;
}

/**
  \brief The product of two affine matrices: the transform a followed by b.
*/
// 0x829657A8
inline Matrix44Affine operator*(const Matrix44Affine &a, const Matrix44Affine &b)
{
    return Mult(a, b);
}

/**
  \brief Whether any element of the matrix (the x, y and z of each row) is a NaN.
*/
// 0x82AC93D0
inline bool IsAnyNaN(const Matrix44Affine &m)
{
    return (bool)(IsAnyNaN(m.xAxis) | IsAnyNaN(m.yAxis) | IsAnyNaN(m.zAxis) | IsAnyNaN(m.wAxis));
}

/**
  \brief Whether every row of the matrix holds valid numbers (no NaN).
*/
// 0x82A40418
inline bool IsValid(const Matrix44Affine &a)
{
    return (bool)(IsValid(a.xAxis) &
                  IsValid(a.yAxis) &
                  IsValid(a.zAxis) &
                  IsValid(a.wAxis));
}

/**
  \brief How far a matrix is from orthogonal.
  \param matrix  The matrix.
  \return        The squared magnitude of the four squared row magnitudes of
                 matrix * Transpose(matrix) - identity (zero for an orthonormal matrix).
*/
// 0x82D7FEF0
inline VecFloat GetOrthogonalError(const Matrix44Affine &matrix)
{
    Matrix44Affine identity;
    identity.SetIdentity();

    Matrix44Affine result = Mult(matrix, Transpose(matrix));
    SelfSubtract(result, identity);

    Vector4 errorVec(MagnitudeSquared(result.XAxis()),
                     MagnitudeSquared(result.YAxis()),
                     MagnitudeSquared(result.ZAxis()),
                     MagnitudeSquared(result.WAxis()));

    VecFloat error = MagnitudeSquared(errorVec);
    return error;
}

/**
  \brief Whether a matrix is orthogonal within a tolerance.
  \param a          The matrix.
  \param tolerance  The largest GetOrthogonalError() accepted.
*/
// 0x82D80078
inline bool IsOrthogonal(const Matrix44Affine &a, const VecFloat &tolerance)
{
    return IsZero(GetOrthogonalError(a), tolerance);
}

/**
  \brief Subtracts a matrix from another in place, row by row.
  \param a  The matrix, replaced by a - b.
  \param b  The matrix subtracted.
*/
// 0x82D745F8
inline void SelfSubtract(Matrix44Affine &a, const Matrix44Affine &b)
{
    a = Subtract(a, b);
}

/**
  \brief Scales every row of a matrix.
  \param m  The matrix.
  \param a  The scale.
  \return   m * a.
*/
// 0x82D8D450
inline Matrix44Affine Mult(const Matrix44Affine &m, const VecFloat &a)
{
    return Matrix44Affine(a * m.xAxis,
                          a * m.yAxis,
                          a * m.zAxis,
                          a * m.wAxis);
}

/**
  \brief The difference of two matrices, row by row.
  \return a - b.
*/
// 0x82D6F898
inline Matrix44Affine Subtract(const Matrix44Affine &a, const Matrix44Affine &b)
{
    return Matrix44Affine(Subtract(a.xAxis, b.xAxis),
                          Subtract(a.yAxis, b.yAxis),
                          Subtract(a.zAxis, b.zAxis),
                          Subtract(a.wAxis, b.wAxis));
}

/**
  \brief An orthonormal matrix "similar" to the input (Gram-Schmidt).

  How similar the result is depends on how close the input is to orthonormal. The input's four
  rows must be linearly independent (rank four). The last row of the result is (0, 0, 0, 1), the
  only unit row that keeps the matrix affine; for many uses orthonormalizing the upper left 3x3
  sub-matrix (OrthoNormalize3x3) is more useful.

  \param m  The matrix to orthonormalize.
  \return   The orthonormalized matrix.
*/
// 0x82D05658
inline Matrix44Affine OrthoNormalize(const Matrix44Affine &m)
{
    // Note: This implementation uses the Gram-Schmidt orthonormalization algorithm, which is
    // numerically unstable; it differs from the algorithm of the 3x3 orthonormalization.
    Matrix44Affine result;

    // First, set the last row to (0, 0, 0, 1): the only value of the last row that allows an
    // orthonormal matrix that is also affine.
    result.wAxis = Vector3(0.0f, 0.0f, 0.0f);

    // Loop over rows 2, 1 and 0
    for (int row = 2; row >= 0; --row)
    {
        // Start from the same row of the input matrix.
        const Vector3 &inputRow = m.GetRow(row);
        Vector3 tempResult = inputRow;

        // Subtract the components of the row that are not orthogonal to the basis built so far.
        // Operating on Vector3s removes the contribution of the last row (0, 0, 0, 1) too:
        // a - (0 0 0 1) * Dot(a, (0 0 0 1)) = (x y z w) - (0 0 0 w) = (x y z 0), and normalizing a
        // Vector4 with w = 0 is normalizing the Vector3.
        for (int i = 2; i > row; --i)
        {
            tempResult -= result.GetRow(i) * Dot(result.GetRow(i), inputRow);
        }
        result.SetRow(row, Normalize(tempResult));
    }
    return result;
}

/**
  \brief The inverse of an orthonormal matrix: its transpose.
*/
// 0x82D8D4A8
inline Matrix44Affine InverseOrthonormal(const Matrix44Affine &m)
{
    return Transpose(m);
}

/**
  \brief The inverse of an affine matrix.
  \param m            The matrix; it must not be singular.
  \param determinant  Receives the determinant of m (in every element).
  \return             The inverse of m.
*/
// 0x829657E8
inline Matrix44Affine Inverse(const Matrix44Affine &m, VecFloat &determinant)
{
    VectorIntrinsic signMask;
    VectorIntrinsic negatePos;
    RW_MATH_VPU_GetSignMaskXYZW(signMask);
    RW_MATH_VPU_Xor(negatePos, m.wAxis.mV, signMask);

    // Invert the upper left 3x3 submatrix.
    //
    // Note: The determinant of a Matrix44Affine is equal to the determinant of the upper left
    // 3x3 submatrix. Expanding the determinant along the fourth column, where a_14, a_24 and
    // a_34 are 0 and a_44 is 1, leaves det = C_44 = (-1)^(4+4) x M_44 = M_44, and that minor is
    // the determinant of the upper left 3x3 matrix.
    //
    // The cross products of pairs of rows are the rows of the cofactor matrix: their transpose
    // divided by the determinant (the x row dotted with its cofactor row) is the inverse.
    VectorIntrinsic crossYZ, crossZX, crossXY;
    RW_MATH_VPU_CrossV3(crossYZ, m.yAxis.mV, m.zAxis.mV);
    RW_MATH_VPU_CrossV3(crossZX, m.zAxis.mV, m.xAxis.mV);
    RW_MATH_VPU_CrossV3(crossXY, m.xAxis.mV, m.yAxis.mV);

    VectorIntrinsic det;
    RW_MATH_VPU_DotV3(det, m.xAxis.mV, crossYZ);

    // Transpose the cofactor rows (the middle row merged with itself stands in for the missing
    // fourth row).
    VectorIntrinsic temp0 = __vmrghw(crossYZ, crossXY);
    VectorIntrinsic temp1 = __vmrghw(crossZX, crossZX);
    VectorIntrinsic temp2 = __vmrglw(crossYZ, crossXY);
    VectorIntrinsic temp3 = __vmrglw(crossZX, crossZX);
    VectorIntrinsic adjointX = __vmrghw(temp0, temp1);
    VectorIntrinsic adjointY = __vmrglw(temp0, temp1);
    VectorIntrinsic adjointZ = __vmrghw(temp2, temp3);

    VectorIntrinsic xAxis, yAxis, zAxis, wAxis;
    RW_MATH_VPU_DivideAxisA3_I(xAxis, yAxis, zAxis, adjointX, adjointY, adjointZ, det, VectorAxisX);

    // Now compute the translation of the result that cancels the translation of the input:
    // the negated position transformed by the inverted 3x3.
    VectorIntrinsic transX, transY, transZ;
    RW_MATH_VPU_Splat_I(transX, negatePos, VectorAxisX);
    RW_MATH_VPU_Splat_I(transY, negatePos, VectorAxisY);
    RW_MATH_VPU_Splat_I(transZ, negatePos, VectorAxisZ);
    RW_MATH_VPU_Mult(wAxis, transX, xAxis);
    RW_MATH_VPU_MultAdd(wAxis, transY, yAxis, wAxis);
    RW_MATH_VPU_MultAdd(wAxis, transZ, zAxis, wAxis);

    determinant.mV = det;
    return Matrix44Affine(xAxis, yAxis, zAxis, wAxis);
}

/**
  \brief The inverse of an affine matrix.
  \param m  The matrix; it must not be singular.
*/
// 0x82965908
inline Matrix44Affine Inverse(const Matrix44Affine &m)
{
    VecFloat determinant;
    return Inverse(m, determinant);
}

/**
  \brief Transforms an array of points by a matrix (translation included).
  \param pts             The points.
  \param numPoints       How many there are.
  \param matrix          The transform.
  \param transformedPts  Receives the numPoints transformed points.
*/
// 0x83425EA8
inline void TransformPoints(const Vector3 *const pts, int numPoints, const Matrix44Affine &matrix, Vector3 *transformedPts)
{
    for (int point = 0; point < numPoints; point++)
    {
        transformedPts[point] = TransformPoint(pts[point], matrix);
    }
}

/**
  \brief The rotation matrix of a unit quaternion, with no translation.
*/
// 0x827F04A8
inline Matrix44Affine Matrix44AffineFromQuaternion(const Quaternion &q)
{
    return Matrix44Affine(q, GetVector3_Zero());
}

/**
  \brief The rotation matrix of Euler angles applied in the order x, y, z.
  \param euler  The angles about x, y and z, in radians.
*/
// 0x82975080
inline Matrix44Affine Matrix44AffineFromEulerXYZ(const Vector3 &euler)
{
    VecFloat ci, cj, ch, si, sj, sh;

    SinCos(euler.X(), si, ci);
    SinCos(euler.Y(), sj, cj);
    SinCos(euler.Z(), sh, ch);

    VecFloat cc = ci * ch;
    VecFloat cs = ci * sh;
    VecFloat sc = si * ch;
    VecFloat ss = si * sh;

    // The twelve elements go through the float constructor (each VecFloat read back as a float).
    const VecFloat zero(0.0f);
    return Matrix44Affine(
        cj * ch,      cj * sh,      -sj,
        sj * sc - cs, sj * ss + cc, cj * si,
        sj * cc + ss, sj * cs - sc, cj * ci,
        zero,         zero,         zero);
}

/**
  \brief The Euler angles (x, y, z order) of the rotation part of a matrix.
*/
// 0x82975328
inline Vector3 EulerXYZFromMatrix44Affine(const Matrix44Affine &m)
{
    // The x, y and z rows of a Matrix44Affine are laid out as a Matrix33.
    return EulerXYZFromMatrix33(reinterpret_cast<const Matrix33 &>(m));
}

/**
  \brief The matrix of a translation: identity rotation and trans as the w row.
*/
// 0x829B9468
inline Matrix44Affine Matrix44AffineFromTranslation(const Vector3 &trans)
{
    //  one, zero, zero
    // zero,  one, zero
    // zero, zero,  one
    //  X(),  Y(),  Z()
    VectorIntrinsic row0 = _asmGetZero();
    VectorIntrinsic row1 = _asmGetZero();
    VectorIntrinsic row2 = _asmGetZero();
    VectorIntrinsic row3 = trans.mV;

    VectorIntrinsic one = _asmGetOne();

    row0 = _asmSwizzleStore<VectorAxisX, VectorAxisX>(row0, one);
    row1 = _asmSwizzleStore<VectorAxisY, VectorAxisY>(row1, one);
    row2 = _asmSwizzleStore<VectorAxisZ, VectorAxisZ>(row2, one);
    return Matrix44Affine(Vector3(row0), Vector3(row1), Vector3(row2), Vector3(row3));
}

/**
  \brief Rotates a matrix about the x axis: the product of a rotation matrix and m.
  \param m      The matrix.
  \param angle  The angle, in radians.
*/
// 0x82E4B788
inline Matrix44Affine RotateAroundXAxis(const Matrix44Affine &m, const VecFloat &angle)
{
    // The product of the rotation matrix and a generic matrix whose elements are eij (row i,
    // column j), as row vector operations:
    //
    //    [         e00                e01                e02        0 ]
    //    [ e20 SIN + e10 COS  e21 SIN + e11 COS  e22 SIN + e12 COS  0 ]
    //    [ e20 COS - e10 SIN  e21 COS - e11 SIN  e22 COS - e12 SIN  0 ]
    //    [         e30                e31                e32        1 ]
    VecFloat s, c;
    SinCos(angle, s, c);

    return Matrix44Affine(
        m.xAxis,
        m.zAxis * s + m.yAxis * c,
        m.zAxis * c - m.yAxis * s,
        m.wAxis);
}

/**
  \brief Rotates a matrix about the y axis: the product of a rotation matrix and m.
  \param m      The matrix.
  \param angle  The angle, in radians.
*/
// 0x82E4B848
inline Matrix44Affine RotateAroundYAxis(const Matrix44Affine &m, const VecFloat &angle)
{
    // The product of the rotation matrix and a generic matrix whose elements are eij (row i,
    // column j), as row vector operations:
    //
    //  [ e00 COS - e20 SIN  e01 COS - e21 SIN  e02 COS - e22 SIN  0 ]
    //  [         e10                e11                e12        0 ]
    //  [ e00 SIN + e20 COS  e01 SIN + e21 COS  e02 SIN + e22 COS  0 ]
    //  [         e30                e31                e32        1 ]
    VecFloat s, c;
    SinCos(angle, s, c);

    return Matrix44Affine(
        m.xAxis * c - m.zAxis * s,
        m.yAxis,
        m.xAxis * s + m.zAxis * c,
        m.wAxis);
}

/**
  \brief Translates a matrix in its own frame: trans is rotated by m before it is added to the
         translation row.
  \param m      The matrix.
  \param trans  The translation, in the frame of m.
*/
// 0x838389E0 (an unoptimized copy)
inline Matrix44Affine Matrix44AffineTranslate(const Matrix44Affine &m, const Vector3 &trans)
{
    // Multiply the translation by the rotation of the matrix,
    Vector3 translationVector(
        (trans.X() * m.GetElem(0)) + (trans.Y() * m.GetElem(3)) + (trans.Z() * m.GetElem(6)),
        (trans.X() * m.GetElem(1)) + (trans.Y() * m.GetElem(4)) + (trans.Z() * m.GetElem(7)),
        (trans.X() * m.GetElem(2)) + (trans.Y() * m.GetElem(5)) + (trans.Z() * m.GetElem(8)));

    // and translate the matrix by the rotated translation.
    return Matrix44Affine(
        m.GetRow(0),
        m.GetRow(1),
        m.GetRow(2),
        m.GetRow(3) + translationVector);
}

/**
  \brief The matrix of a rotation (a unit quaternion) followed by a translation.
*/
// 0x82965950
inline Matrix44Affine Matrix44AffineFromQuaternionTranslation(const Quaternion &q, const Vector3 &trans)
{
    return Matrix44Affine(q, trans);
}

/**
  \brief A unit axis of the rotation part of a matrix for the degenerate rotations (angle 0 or
         pi), where QueryRotate cannot take the axis from the antisymmetric part.
*/
// 0x82D94438
inline Vector3 QueryRotateDegenerateUnitAxis(const Matrix44Affine &matrix)
{
    // The x, y and z rows of a Matrix44Affine are laid out as a Matrix33.
    return QueryRotateDegenerateUnitAxis(reinterpret_cast<const Matrix33 &>(matrix));
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MATRIX44AFFINE_OPERATION_INLINE_H
