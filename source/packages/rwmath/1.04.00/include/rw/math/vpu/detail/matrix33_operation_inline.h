// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Operations on rw::math::vpu::Matrix33: comparison, products with vectors, scalars and
/// matrices, sums, inverses, vector transforms and the rotation matrix of Euler angles (VMX code).

#ifndef RW_MATH_VPU_DETAIL_MATRIX33_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_MATRIX33_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix33_operation_platform_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

/**
  \brief True when every element of a differs from the one of b by no more than epsilon.
*/
// 0x834399C8
inline bool IsSimilar(const Matrix33 &a, const Matrix33 &b, const VecFloat &epsilon)
{
    return _asmIsSimilarV3(a.xAxis.mV, a.yAxis.mV, a.zAxis.mV,
                           b.xAxis.mV, b.yAxis.mV, b.zAxis.mV,
                           epsilon.mV);
}

/**
  \brief A row vector multiplied by a matrix.
*/
// 0x829655A8
inline Vector3 Mult(const Vector3 &v, const Matrix33 &m)
{
    VectorIntrinsic tmp = v.mV;
    VectorIntrinsic xSplat, ySplat, zSplat, result;

    RW_MATH_VPU_Splat_I(xSplat, tmp, 0);
    RW_MATH_VPU_Splat_I(ySplat, tmp, 1);
    RW_MATH_VPU_Splat_I(zSplat, tmp, 2);

    RW_MATH_VPU_Mult(result, m.xAxis.mV, xSplat);
    RW_MATH_VPU_MultAdd(result, m.yAxis.mV, ySplat, result);
    RW_MATH_VPU_MultAdd(result, m.zAxis.mV, zSplat, result);

    return Vector3(result);
}

/**
  \brief Every element of a matrix multiplied by a scalar.
*/
// 0x83732DC0
inline Matrix33 Mult(const Matrix33 &m, const VecFloat &a)
{
    return Matrix33(
        Mult(m.xAxis, a),
        Mult(m.yAxis, a),
        Mult(m.zAxis, a)
    );
}

/**
  \brief Every element of a matrix divided by a scalar (multiplied by its reciprocal).
*/
// 0x83732DF8
inline Matrix33 Divide(const Matrix33 &m, const VecFloat &a)
{
    VecFloat recipA = Reciprocal(a);
    return Mult(m, recipA);
}

/**
  \brief The sum of two matrices, row by row.
*/
// 0x83732E50
inline Matrix33 Add(const Matrix33 &a, const Matrix33 &b)
{
    return Matrix33(
                Add(a.xAxis, b.xAxis),
                Add(a.yAxis, b.yAxis),
                Add(a.zAxis, b.zAxis)
            );
}

/**
  \brief The difference of two matrices, row by row.
*/
// 0x83732E90
inline Matrix33 Subtract(const Matrix33 &a, const Matrix33 &b)
{
    return Matrix33(
                Subtract(a.xAxis, b.xAxis),
                Subtract(a.yAxis, b.yAxis),
                Subtract(a.zAxis, b.zAxis)
            );
}

/**
  \brief The inverse of an orthonormal matrix (its transpose).
*/
// 0x83444AE0
inline Matrix33 InverseOrthonormal(const Matrix33 &in)
{
    return Transpose(in);
}

/**
  \brief The inverse of a matrix (the determinant is computed and dropped).
*/
// 0x829655F0
inline Matrix33 Inverse(const Matrix33 &m)
{
    VecFloat determinant;
    return Inverse(m, determinant);
}

/**
  \brief A vector transformed by a matrix (the row vector times the matrix).
*/
// 0x82965638
inline Vector3 Transform(const Vector3 &vec, const Matrix33 &matrix)
{
    return Mult(vec, matrix);
}

/**
  \brief Transforms an array of vectors by a matrix.
  \param vecs             The vectors to transform.
  \param numVectors       How many there are.
  \param transformedVecs  Receives the transformed vectors (numVectors of them).
*/
// 0x83444B28
inline void Transform(const Vector3 *const vecs, int numVectors, const Matrix33 &matrix, Vector3 *transformedVecs)
{
    for (int vecIndex = 0; vecIndex < numVectors; ++vecIndex)
    {
        transformedVecs[vecIndex] = Transform(vecs[vecIndex], matrix);
    }
}

/**
  \brief The rotation matrix of Euler angles applied in x, y, z order.
  \param euler  The rotation angles about x, y and z, in radians.
*/
// 0x82974C30
inline Matrix33 Matrix33FromEulerXYZ(const Vector3 &euler)
{
    VecFloat ci, cj, ch, si, sj, sh;

    SinCos(euler.X(), si, ci);
    SinCos(euler.Y(), sj, cj);
    SinCos(euler.Z(), sh, ch);

    VecFloat cc = ci * ch;
    VecFloat cs = ci * sh;
    VecFloat sc = si * ch;
    VecFloat ss = si * sh;

    // The nine elements go through the float constructor (each VecFloat read back as a float).
    return Matrix33(
        cj * ch     ,  cj * sh     , -sj      ,
        sj * sc - cs,  sj * ss + cc,  cj * si ,
        sj * cc + ss,  sj * cs - sc,  cj * ci
        );
}

/**
  \brief Every element of a matrix multiplied by a scalar.
*/
// 0x83732ED0
inline Matrix33 operator*(const VecFloat &a, const Matrix33 &b)
{
    return Mult(b, a);
}

/**
  \brief Every element of a matrix divided by a scalar.
*/
// 0x83732F08
inline Matrix33 operator/(const Matrix33 &m, const VecFloat &a)
{
    return Divide(m, a);
}

/**
  \brief A row vector multiplied by a matrix.
*/
// 0x82E47A18
inline Vector3 operator*(const Vector3 &v, const Matrix33 &m)
{
    return Mult(v, m);
}

/**
  \brief Multiplies m by b (m = m * b).
*/
// 0x82D740F8
inline Matrix33 &operator*=(Matrix33 &m, const Matrix33 &b)
{
    m = Mult(m, b);
    return m;
}

/**
  \brief Adds b to m.
*/
// 0x83732F60
inline Matrix33 &operator+=(Matrix33 &m, const Matrix33 &b)
{
    m = Add(m, b);
    return m;
}

/**
  \brief The sum of two matrices.
*/
// 0x83732FA8
inline Matrix33 operator+(const Matrix33 &a, const Matrix33 &b)
{
    return Add(a, b);
}

/**
  \brief The difference of two matrices.
*/
// 0x83732FE8
inline Matrix33 operator-(const Matrix33 &a, const Matrix33 &b)
{
    return Subtract(a, b);
}

/**
  \brief The matrix product a * b.
*/
// 0x82974E60
inline Matrix33 operator*(const Matrix33 &a, const Matrix33 &b)
{
    return Mult(a, b);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MATRIX33_OPERATION_INLINE_H
