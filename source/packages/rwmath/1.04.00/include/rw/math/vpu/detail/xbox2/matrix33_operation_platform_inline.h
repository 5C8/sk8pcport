// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The Xbox 360 (VMX) Matrix33 operations of rw::math::vpu: the matrix of a quaternion, the
/// matrix product, transpose, orthonormalization and inverse, the rotation matrices about the
/// axes (through xboxmath's XMMatrixRotationX/Y/Z) and the rotation axis and Euler angles of a
/// matrix.
///
/// Written as the reference (RenderWare math vpu/detail/matrix33_operation_platform_inline.h) with
/// the forms this version shows: the axis rotation matrices come from xboxmath (XMMATRIX rows
/// copied by detail::XMMATRIXToMatrix33), Mult(Matrix33, Matrix33) multiplies row by row through
/// Mult(Vector3, Matrix33) of matrix33_operation_inline.h (this version has that function there),
/// OrthoNormalize tests the row lengths (Magnitude) and takes Abs of each dot product,
/// QueryRotateDegenerateUnitAxis reads 1 once before its branches, and EulerXYZFromMatrix33 (the
/// older form of fpu/matrix33_operation.h) calls ATan2 once per angle. Only the functions the
/// binary has a copy of are written; the PDB line gaps leave room for the reference's
/// GetNormalError (or Determinant), Matrix33FromAxisRotationAngle, QueryRotate, SLerp and
/// SLerpByAngle.

#ifndef RW_MATH_VPU_DETAIL_XBOX2_MATRIX33_OPERATION_PLATFORM_INLINE_H
#define RW_MATH_VPU_DETAIL_XBOX2_MATRIX33_OPERATION_PLATFORM_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

// Defined in matrix33_operation_inline.h, which includes this file before its own definitions.
inline Vector3 Mult(const Vector3 &v, const Matrix33 &m);

namespace detail {

/**
  \brief The upper 3x3 of an xboxmath matrix: its first three rows (the w elements copied too).
*/
// 0x829653D0
inline Matrix33 XMMATRIXToMatrix33(const XMMATRIX &m)
{
    return Matrix33(m.r[0], m.r[1], m.r[2]);
}

} // namespace detail

/**
  \brief The rotation matrix of a unit quaternion.
*/
// 0x82965400
inline Matrix33 Matrix33FromQuaternion(const Quaternion &q)
{
    VectorIntrinsic x, y, z;
    RW_MATH_VPU_MatrixFromQuaternion(x, y, z, q.mV);
    return Matrix33(x, y, z);
}

/**
  \brief The matrix product m * b: each row of m multiplied by b.
*/
// 0x829747B0
inline Matrix33 Mult(const Matrix33 &m, const Matrix33 &b)
{
    return Matrix33(Mult(m.xAxis, b), Mult(m.yAxis, b), Mult(m.zAxis, b));
}

/**
  \brief The transpose of m.
*/
// 0x82AC9230
inline Matrix33 Transpose(const Matrix33 &m)
{
    VectorIntrinsic x, y, z;
    RW_MATH_VPU_TransposeA3V3(x, y, z, m.xAxis.mV, m.yAxis.mV, m.zAxis.mV);
    return Matrix33(x, y, z);
}

/**
  \brief The nearest orthonormal matrix: the rows normalized, then the two rows that are closest to
         perpendicular (or the ones that are not zero) kept and the third rebuilt from their cross
         product, and the second of them from the cross product of the other two.
*/
// 0x82AD65E8
inline Matrix33 OrthoNormalize(const Matrix33 &matrix)
{
    Vector3 *vpU, *vpV, *vpW;

    Vector3 right = Normalize(matrix.xAxis);
    Vector3 up    = Normalize(matrix.yAxis);
    Vector3 at    = Normalize(matrix.zAxis);

    Vector3 vInner(Magnitude(matrix.xAxis),
                   Magnitude(matrix.yAxis),
                   Magnitude(matrix.zAxis));

    VecFloat zero(GetVecFloat_Zero());
    if (vInner.X() > zero)
    {
        if (vInner.Y() > zero)
        {
            if (vInner.Z() > zero)
            {
                // Keep the pair of rows whose dot product is smallest (the most perpendicular).
                Vector3 vOuter(Abs(Dot(up, at)), Abs(Dot(at, right)), Abs(Dot(right, up)));
                if (vOuter.X() < vOuter.Y())
                {
                    if (vOuter.X() < vOuter.Z())
                    {
                        vpU = &up;
                        vpV = &at;
                        vpW = &right;
                    }
                    else
                    {
                        vpU = &right;
                        vpV = &up;
                        vpW = &at;
                    }
                }
                else
                {
                    if (vOuter.Y() < vOuter.Z())
                    {
                        vpU = &at;
                        vpV = &right;
                        vpW = &up;
                    }
                    else
                    {
                        vpU = &right;
                        vpV = &up;
                        vpW = &at;
                    }
                }
            }
            else
            {
                vpU = &right;
                vpV = &up;
                vpW = &at;
            }
        }
        else
        {
            vpU = &at;
            vpV = &right;
            vpW = &up;
        }
    }
    else
    {
        vpU = &up;
        vpV = &at;
        vpW = &right;
    }
    *vpW = Normalize(Cross(*vpU, *vpV));
    *vpV = Normalize(Cross(*vpW, *vpU));
    // Through the __vector4 constructor (it assigns the rows in its body), as the binary shows.
    return Matrix33(right.mV, up.mV, at.mV);
}

/**
  \brief The inverse of m (the transposed cofactors over the determinant).
  \param m            The matrix.
  \param determinant  Receives the determinant of m (in every element).
*/
// 0x829654C0
inline Matrix33 Inverse(const Matrix33 &m, VecFloat &determinant)
{
    VectorIntrinsic d;
    VectorIntrinsic x;
    VectorIntrinsic y;
    VectorIntrinsic z;
    RW_MATH_VPU_InverseA3V3(d, x, y, z, m.xAxis.mV, m.yAxis.mV, m.zAxis.mV);
    determinant = VecFloat(d);
    return Matrix33(x, y, z);
}

/**
  \brief The rotation matrix about the x axis.
  \param angle  The angle, in radians.
*/
// 0x82974848
inline Matrix33 Matrix33FromXRotationAngle(const VecFloat &angle)
{
    return detail::XMMATRIXToMatrix33(XMMatrixRotationX(angle.GetFloat()));
}

/**
  \brief The rotation matrix about the y axis.
  \param angle  The angle, in radians.
*/
// 0x829748D0
inline Matrix33 Matrix33FromYRotationAngle(const VecFloat &angle)
{
    return detail::XMMATRIXToMatrix33(XMMatrixRotationY(angle.GetFloat()));
}

/**
  \brief The rotation matrix about the z axis.
  \param angle  The angle, in radians.
*/
// 0x8345BA20
inline Matrix33 Matrix33FromZRotationAngle(const VecFloat &angle)
{
    return detail::XMMATRIXToMatrix33(XMMatrixRotationZ(angle.GetFloat()));
}

/**
  \brief The axis of a rotation by (nearly) 180 degrees, where the antisymmetric part of the matrix
         that QueryRotate uses vanishes: taken from the symmetric part, along the row with the
         largest diagonal element.
  \param matrix  A rotation matrix.
  \return        The unit axis.
*/
// 0x82D916A8
inline Vector3 QueryRotateDegenerateUnitAxis(const Matrix33 &matrix)
{
    const VecFloat one(GetVecFloat_One());

    if (matrix.xAxis.X() > matrix.yAxis.Y())
    {
        if (matrix.xAxis.X() > matrix.zAxis.Z())
        {
            VecFloat xVal = one + matrix.xAxis.X();
            return Normalize(Vector3(
                xVal * xVal,
                matrix.xAxis.Y() + matrix.yAxis.X(),
                matrix.xAxis.Z() + matrix.zAxis.X()
                ));
        }
        else
        {
            VecFloat zVal = one + matrix.zAxis.Z();
            return Normalize(Vector3(
                matrix.zAxis.X() + matrix.xAxis.Z(),
                matrix.zAxis.Y() + matrix.yAxis.Z(),
                zVal * zVal
                ));
        }
    }
    else
    {
        if (matrix.yAxis.Y() > matrix.zAxis.Z())
        {
            VecFloat yVal = one + matrix.yAxis.Y();
            return Normalize(Vector3(
                matrix.yAxis.X() + matrix.xAxis.Y(),
                yVal * yVal,
                matrix.yAxis.Z() + matrix.zAxis.Y()
                ));
        }
        else
        {
            VecFloat zVal = one + matrix.zAxis.Z();
            return Normalize(Vector3(
                matrix.zAxis.X() + matrix.xAxis.Z(),
                matrix.zAxis.Y() + matrix.yAxis.Z(),
                zVal * zVal
                ));
        }
    }
}

/**
  \brief The Euler angles (rotations about x, then y, then z, in radians) of a rotation matrix.
         Where cos(y) is (nearly) zero, x and z are not separable: z is set to 0 and x takes the
         whole rotation.
*/
// 0x82974958
inline Vector3 EulerXYZFromMatrix33(const Matrix33 &m)
{
    // The elements are read by index (VecFloatRefIndex, a run-time splat), as the binary shows.
    VecFloat cy = Sqrt(m.xAxis[0] * m.xAxis[0] + m.xAxis[1] * m.xAxis[1]);

    if (cy > VecFloat(0.001f))    // SMALL_REAL
    {
        return Vector3(ATan2(m.yAxis[2], m.zAxis[2]),
                       ATan2(-m.xAxis[2], cy),
                       ATan2(m.xAxis[1], m.xAxis[0]));
    }
    else
    {
        return Vector3(ATan2(-m.zAxis[1], m.yAxis[1]),
                       ATan2(-m.xAxis[2], cy),
                       GetVecFloat_Zero());
    }
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_XBOX2_MATRIX33_OPERATION_PLATFORM_INLINE_H
