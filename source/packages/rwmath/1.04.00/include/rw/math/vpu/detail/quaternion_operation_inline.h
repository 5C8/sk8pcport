// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Operations on rw::math::vpu::Quaternion: arithmetic, magnitude and normalization, axis-angle
/// and Euler conversions, the quaternion of a rotation matrix, vector rotation and validity tests
/// (VMX code).

#ifndef RW_MATH_VPU_DETAIL_QUATERNION_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_QUATERNION_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "quaternion_type_inline.h"
#include "quaternion_operation_platform_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

class Matrix33;
class Matrix44;
class Matrix44Affine;

/**
  \brief The negated quaternion (every element).
*/
// 0x827EFE60
inline Quaternion Negate(const Quaternion &q)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Negate(ret, q.mV);
    return Quaternion(ret);
}

/**
  \brief Every element of a quaternion multiplied by a scalar.
*/
// 0x827EFE80
inline Quaternion Mult(const Quaternion &q, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, q.mV, s.mV);
    return Quaternion(ret);
}

/**
  \brief Every element of a quaternion multiplied by one element of a vector.
*/
// 0x834333E8: Mult<0> (0x83433408 <1>, 0x83433428 <2>, 0x83433448 <3>)
template <VectorAxis INDEX>
inline Quaternion Mult(const Quaternion &q, VecFloatRef<INDEX> s)
{
    VectorIntrinsic ret, scale;
    RW_MATH_VPU_Splat_I(scale, s.mV, INDEX);
    RW_MATH_VPU_Mult(ret, q.mV, scale);
    return Quaternion(ret);
}

/**
  \brief The element-wise sum of two quaternions.
*/
// 0x827EFEA0
inline Quaternion Add(const Quaternion &a, const Quaternion &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Add(ret, a.mV, b.mV);
    return Quaternion(ret);
}

/**
  \brief The four-element dot product of two quaternions.
*/
// 0x827EFEC0
inline VecFloat Dot(const Quaternion &a, const Quaternion &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV4(ret, a.mV, b.mV);
    return VecFloat(ret);
}

/**
  \brief The length of a quaternion (0 for the zero quaternion).
*/
// 0x827EFEE0
inline VecFloat Magnitude(const Quaternion &q)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SquareRootDotV4(ret, q.mV, q.mV);
    return VecFloat(ret);
}

/**
  \brief The squared length of a quaternion.
*/
// 0x827EFF50
inline VecFloat MagnitudeSquared(const Quaternion &q)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV4(ret, q.mV, q.mV);
    return VecFloat(ret);
}

/**
  \brief The quaternion scaled to unit length.
*/
// 0x827EFF68
inline Quaternion Normalize(const Quaternion &q)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV4(ret, q.mV);
    return Quaternion(ret);
}

/**
  \brief Normalized linear interpolation between two quaternions (along the shorter arc, see
         Lerp).
  \param t  The interpolation parameter, 0 for q0 and 1 for q1.
*/
// 0x827EFFC8
inline Quaternion NLerp(const Quaternion &q0, const Quaternion &q1, const VecFloat &t)
{
    Quaternion l = Lerp(q0, q1, t);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV4(ret, l.mV);
    return Quaternion(ret);
}

/**
  \brief The quaternion of a rotation about a unit axis.
  \param angle_radians  The rotation angle.
*/
// 0x82AD6A08
inline Quaternion QuaternionFromAxisRotationAngle(const Vector3 &axis, const VecFloat &angle_radians)
{
    VecFloat s, c;

    SinCos(angle_radians / GetVecFloat_Two(), s, c);

    // (axis * sin(angle / 2), cos(angle / 2)), built element by element.
    return Quaternion(axis.X() * s, axis.Y() * s, axis.Z() * s, c);
}

/**
  \brief The rotation axis and angle of a unit quaternion.
  \param axis_out   Receives the unit axis (the x axis when the rotation is too small to give one).
  \param angle_out  Receives the angle, in radians.
*/
// 0x82D74338
inline void AxisAngleFromQuaternion(const Quaternion &q, Vector3 &axis_out, VecFloat &angle_out)
{
    VecFloat smallFloat(fpu::SMALL_FLOAT);
    angle_out = ACos(q.W()) * VecFloat(RW_MATH_VPU_GetTwo_R());

    VectorIntrinsic qW;
    VectorIntrinsic qWSquared;
    VectorIntrinsic sRecipSqrt;
    VectorIntrinsic tempResult;
    VectorIntrinsic iAxis;
    RW_MATH_VPU_GetI(iAxis);
    VectorIntrinsic one = RW_MATH_VPU_GetOne_R();
    RW_MATH_VPU_Splat_I(qW, q.mV, VectorAxisW);
    RW_MATH_VPU_Mult(qWSquared, qW, qW);
    // sin^2(angle / 2) = 1 - w^2; the axis is (x, y, z) / sin(angle / 2).
    VectorIntrinsic sinSquared = RW_MATH_VPU_Subtract_R(one, qWSquared);
    VectorIntrinsic isNotSmall = RW_MATH_VPU_IsGreaterEqual_R(sinSquared, smallFloat.mV);
    RW_MATH_VPU_ReciprocalSquareRoot(sRecipSqrt, sinSquared);
    RW_MATH_VPU_Mult(tempResult, q.mV, sRecipSqrt);
    RW_MATH_VPU_Select(axis_out.mV, iAxis, tempResult, isNotSmall);
}

/**
  \brief A vector rotated by a unit quaternion.
*/
// 0x82842590
inline Vector3 TransformVector(const Vector3 &v, const Quaternion &q)
{
    // v + 2 * Cross(q, Cross(q, v) + q.W() * v)
    VectorIntrinsic two, q_cross_v, ret, qW;
    RW_MATH_VPU_GetTwo(two);
    RW_MATH_VPU_Splat_I(qW, q.mV, VectorAxisW);
    RW_MATH_VPU_CrossV3(q_cross_v, q.mV, v.mV);
    RW_MATH_VPU_MultAdd(ret, qW, v.mV, q_cross_v);
    RW_MATH_VPU_CrossV3(ret, q.mV, ret);
    RW_MATH_VPU_MultAdd(ret, two, ret, v.mV);
    return Vector3(ret);
}

/**
  \brief The quaternion of a rotation matrix.
  \param epsilon  The smallest trace for which the trace formula is used; below it the formula
                  of the largest diagonal element is.
*/
// 0x827F0060
inline Quaternion QuaternionFromMatrix33(const Matrix33 &m, const VecFloat &epsilon)
{
    using namespace rw::math::vpu::detail;
    VectorIntrinsic half = RW_MATH_VPU_GetHalf_R();
    VectorIntrinsic one = RW_MATH_VPU_GetOne_R();
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic recipSqrt;

    VectorIntrinsic splatX, splatY, splatZ;
    RW_MATH_VPU_Splat_I(splatX, m.xAxis.mV, 0);
    RW_MATH_VPU_Splat_I(splatY, m.yAxis.mV, 1);
    RW_MATH_VPU_Splat_I(splatZ, m.zAxis.mV, 2);

    VectorIntrinsic signedX = RW_MATH_VPU_Xor_R(splatX, gQuatFromMat_xSigns);
    VectorIntrinsic signedY = RW_MATH_VPU_Xor_R(splatY, gQuatFromMat_ySigns);
    VectorIntrinsic signedZ = RW_MATH_VPU_Xor_R(splatZ, gQuatFromMat_zSigns);
    VectorIntrinsic sumXY = RW_MATH_VPU_Add_R(signedX, signedY);
    VectorIntrinsic sumZOne = RW_MATH_VPU_Add_R(signedZ, one);
    VectorIntrinsic valuesToSqrt = RW_MATH_VPU_Add_R(sumXY, sumZOne);

    VectorIntrinsic trace = RW_MATH_VPU_Add_R(sumXY, splatZ);
    RW_MATH_VPU_Splat_I(trace, trace, 0);

    // RW_MATH_VPU_ReciprocalSquareRootEstimate could be used instead to increase performance.
    RW_MATH_VPU_ReciprocalSquareRoot(recipSqrt, valuesToSqrt);
    VectorIntrinsic s, s2;
    RW_MATH_VPU_Mult(s, valuesToSqrt, recipSqrt);
    RW_MATH_VPU_Mult(s2, half, recipSqrt);

    VectorIntrinsic quat_from_mat_temp1, quat_from_mat_temp2;
    RW_MATH_VPU_CreateVectorAxisA4_I(quat_from_mat_temp1, m.yAxis.mV, 2, m.zAxis.mV, 0, m.xAxis.mV, 1, half, 0);
    RW_MATH_VPU_CreateVectorAxisA4_I(quat_from_mat_temp2, m.zAxis.mV, 1, m.xAxis.mV, 2, m.yAxis.mV, 0, zero, 0);
    VectorIntrinsic N = RW_MATH_VPU_Subtract_R(quat_from_mat_temp1, quat_from_mat_temp2);
    VectorIntrinsic S = RW_MATH_VPU_Add_R(quat_from_mat_temp1, quat_from_mat_temp2);

    // trace is greater than epsilon
    VectorIntrinsic permuteScales0 = (VectorIntrinsic)RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(X1, X1, X1, X0);
    VectorIntrinsic scale0 = RWMATH_VPU_DETAIL_VecPerm(s, s2, permuteScales0);
    VectorIntrinsic unscaledQ0 = N;
    VectorIntrinsic scaledQ0;
    RW_MATH_VPU_Mult(scaledQ0, unscaledQ0, scale0);

    // m[0][0] is greatest
    VectorIntrinsic permuteScales1 = (VectorIntrinsic)RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(Y0, Y1, Y1, Y1);
    VectorIntrinsic scale1 = RWMATH_VPU_DETAIL_VecPerm(s, s2, permuteScales1);
    VectorIntrinsic permute1 = (VectorIntrinsic)RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(W0, Z1, Y1, X0);
    VectorIntrinsic unscaledQ1 = RWMATH_VPU_DETAIL_VecPerm(N, S, permute1);
    VectorIntrinsic scaledQ1;
    RW_MATH_VPU_Mult(scaledQ1, unscaledQ1, scale1);

    // m[1][1] is greatest
    VectorIntrinsic permuteScales2 = (VectorIntrinsic)RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(Z1, Z0, Z1, Z1);
    VectorIntrinsic scale2 = RWMATH_VPU_DETAIL_VecPerm(s, s2, permuteScales2);
    VectorIntrinsic permute2 = (VectorIntrinsic)RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(Z1, W0, X1, Y0);
    VectorIntrinsic unscaledQ2 = RWMATH_VPU_DETAIL_VecPerm(N, S, permute2);
    VectorIntrinsic scaledQ2;
    RW_MATH_VPU_Mult(scaledQ2, unscaledQ2, scale2);

    // m[2][2] is greatest
    VectorIntrinsic permuteScales3 = (VectorIntrinsic)RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(W1, W1, W0, W1);
    VectorIntrinsic scale3 = RWMATH_VPU_DETAIL_VecPerm(s, s2, permuteScales3);
    VectorIntrinsic permute3 = (VectorIntrinsic)RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(Y1, X1, W0, Z0);
    VectorIntrinsic unscaledQ3 = RWMATH_VPU_DETAIL_VecPerm(N, S, permute3);
    VectorIntrinsic scaledQ3;
    RW_MATH_VPU_Mult(scaledQ3, unscaledQ3, scale3);

    //  This C code represents the behaviour of the selection code below:
    //
    //  if (trace > epsilon) // Condition3
    //  {
    //      return Quaternion(scaledQ0);
    //  }
    //  else
    //  {
    //      if ((m.xAxis.X() > m.yAxis.Y()) && (m.xAxis.X() > m.zAxis.Z()))  // Condition2
    //      {
    //          return Quaternion(scaledQ1);
    //      }
    //      else if (m.yAxis.Y() > m.zAxis.Z())  // Condition1
    //      {
    //          return Quaternion(scaledQ2);
    //      }
    //      else
    //      {
    //          return Quaternion(scaledQ3);
    //      }
    //  }

    // Use selects to implement conditions.
    VectorIntrinsic condition1Mask = RWMATH_VPU_DETAIL_VecCmpGT(splatY, splatZ);
    VectorIntrinsic condition2Mask = RW_MATH_VPU_And_R(
                                        RWMATH_VPU_DETAIL_VecCmpGT(splatX, splatY),
                                        RWMATH_VPU_DETAIL_VecCmpGT(splatX, splatZ)
                                        );
    VectorIntrinsic condition3Mask = RWMATH_VPU_DETAIL_VecCmpGT(trace, epsilon.mV);
    VectorIntrinsic result = RW_MATH_VPU_Select_R(scaledQ3, scaledQ2, condition1Mask);
    result = RW_MATH_VPU_Select_R(result, scaledQ1, condition2Mask);
    result = RW_MATH_VPU_Select_R(result, scaledQ0, condition3Mask);
    return Quaternion(result);
}

/**
  \brief The quaternion of the rotation part (x, y and z rows) of a matrix.
*/
// 0x82DF08C0
inline Quaternion QuaternionFromMatrix44(const Matrix44 &m, const VecFloat &epsilon)
{
    // The x, y and z rows of a Matrix44 are laid out as a Matrix33 (the binary passes the matrix
    // itself; no copy).
    return QuaternionFromMatrix33(reinterpret_cast<const Matrix33 &>(m), epsilon);
}

/**
  \brief The quaternion of the rotation part (x, y and z rows) of an affine matrix.
*/
// 0x827F0328
inline Quaternion QuaternionFromMatrix44Affine(const Matrix44Affine &m, const VecFloat &epsilon)
{
    // As above: the binary passes the matrix itself as the Matrix33.
    return QuaternionFromMatrix33(reinterpret_cast<const Matrix33 &>(m), epsilon);
}

/**
  \brief The quaternion of Euler angles applied in x, y, z order.
  \param euler  The rotation angles about x, y and z, in radians.
*/
// 0x82974EF8
inline Quaternion QuaternionFromEulerXYZ(const Vector3 &euler)
{
    VecFloat ci, cj, ch, si, sj, sh;

    // The sines and cosines of the half angles, one element at a time (the three angles are read
    // before the first SinCos call).
    const VecFloat half(RW_MATH_VPU_GetHalf_R());
    const VecFloat ti(euler.X());
    const VecFloat tj(euler.Y());
    const VecFloat th(euler.Z());
    SinCos(ti * half, si, ci);
    SinCos(tj * half, sj, cj);
    SinCos(th * half, sh, ch);

    const VecFloat cc = ci * ch;
    const VecFloat cs = ci * sh;
    const VecFloat sc = si * ch;
    const VecFloat ss = si * sh;

    return Quaternion(
        (cj * sc) - (sj * cs),
        (cj * ss) + (sj * cc),
        (cj * cs) - (sj * sc),
        (cj * cc) + (sj * ss)
        );
}

// The three rows of the rotation matrix of a unit quaternion, not in the binary: written as the
// reference (rwmath 1.02). The PDB lines around them (QuaternionFromEulerXYZ 471,
// QuaternionFromAxisAngle 737: the reference's plus 17) leave their place, and their bodies name
// fpu::SQRT_2, which every unit including this header emits. Scaling by sqrt(2) makes each
// product of two elements the doubled product the matrix needs.
inline Quaternion operator*(const Quaternion &v, const VecFloat &s);

/**
  \brief The x row of the affine rotation matrix of a unit quaternion.
*/
inline Vector3 QuaternionGetMatrix44AffineRowX(const Quaternion &quat)
{
    Quaternion quatTemp = quat * VecFloat(fpu::SQRT_2);
    VecFloat twoXY = quatTemp.X() * quatTemp.Y();
    VecFloat twoXZ = quatTemp.X() * quatTemp.Z();
    VecFloat twoYY = quatTemp.Y() * quatTemp.Y();
    VecFloat twoZZ = quatTemp.Z() * quatTemp.Z();
    VecFloat twoWY = quatTemp.W() * quatTemp.Y();
    VecFloat twoWZ = quatTemp.W() * quatTemp.Z();

    return Vector3(
        GetVecFloat_One() - twoYY - twoZZ,
        twoXY + twoWZ,
        twoXZ - twoWY
        );
}

/**
  \brief The y row of the affine rotation matrix of a unit quaternion.
*/
inline Vector3 QuaternionGetMatrix44AffineRowY(const Quaternion &quat)
{
    Quaternion quatTemp = quat * VecFloat(fpu::SQRT_2);
    VecFloat twoXX = quatTemp.X() * quatTemp.X();
    VecFloat twoXY = quatTemp.X() * quatTemp.Y();
    VecFloat twoYZ = quatTemp.Y() * quatTemp.Z();
    VecFloat twoZZ = quatTemp.Z() * quatTemp.Z();
    VecFloat twoWX = quatTemp.W() * quatTemp.X();
    VecFloat twoWZ = quatTemp.W() * quatTemp.Z();

    return Vector3(
        twoXY - twoWZ,
        GetVecFloat_One() - twoXX - twoZZ,
        twoYZ + twoWX
        );
}

/**
  \brief The z row of the affine rotation matrix of a unit quaternion.
*/
inline Vector3 QuaternionGetMatrix44AffineRowZ(const Quaternion &quat)
{
    Quaternion quatTemp = quat * VecFloat(fpu::SQRT_2);
    VecFloat twoXX = quatTemp.X() * quatTemp.X();
    VecFloat twoXZ = quatTemp.X() * quatTemp.Z();
    VecFloat twoYY = quatTemp.Y() * quatTemp.Y();
    VecFloat twoYZ = quatTemp.Y() * quatTemp.Z();
    VecFloat twoWX = quatTemp.W() * quatTemp.X();
    VecFloat twoWY = quatTemp.W() * quatTemp.Y();

    return Vector3(
        twoXZ + twoWY,
        twoYZ - twoWX,
        GetVecFloat_One() - twoXX - twoYY
        );
}

/**
  \brief The quaternion of a rotation about a unit axis, returned through r.
*/
// 0x82B87158
inline void QuaternionFromAxisAngle(const Vector3 &q, const VecFloat &angle_radians, Quaternion &r)
{
    r = QuaternionFromAxisRotationAngle(q, angle_radians);
}

/**
  \brief True when no element of the quaternion is a NaN (each element tested on its own).
*/
// 0x82D12A28
inline bool IsValid(const Quaternion &q)
{
    return (IsValid(q.X()) && IsValid(q.Y()) && IsValid(q.Z()) && IsValid(q.W()));
}

/**
  \brief True when any element of the quaternion is a NaN.
*/
// 0x827F0368
inline bool IsAnyNaN(const Quaternion &q)
{
    bool equal;
    RW_MATH_VPU_IsEqualV4(equal, q.mV, q.mV);
    return !equal;
}

/**
  \brief Multiplies every element of v by a scalar.
*/
// 0x828425F8
inline Quaternion &operator*=(Quaternion &v, const VecFloat &a)
{
    RW_MATH_VPU_Mult(v.mV, v.mV, a.mV);
    return v;
}

/**
  \brief Every element of a quaternion multiplied by a scalar.
*/
// 0x82DF0900
inline Quaternion operator*(const Quaternion &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV);
    return Quaternion(ret);
}

/**
  \brief Multiplies every element of v by a float.
*/
// 0x82DF0920
inline Quaternion &operator*=(Quaternion &v, float s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s));
    v.mV = ret;
    return v;
}

/**
  \brief Every element of a quaternion multiplied by a float.
*/
// 0x83786CA8
inline Quaternion operator*(float s, const Quaternion &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s));
    return Quaternion(ret);
}

/**
  \brief Adds b to v, element by element.
*/
// 0x83439AD0
inline Quaternion &operator+=(Quaternion &v, const Quaternion &b)
{
    v = Add(v, b);
    return v;
}

/**
  \brief The quaternion product a * b.
*/
// 0x82842618
inline Quaternion operator*(const Quaternion &a, const Quaternion &b)
{
    return Mult(a, b);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_QUATERNION_OPERATION_INLINE_H
