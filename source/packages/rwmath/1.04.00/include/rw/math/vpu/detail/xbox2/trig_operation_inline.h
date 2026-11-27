// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Xbox 360 trigonometry of VecFloat: degree/radian conversion, Sin, Cos, Tan and their
/// inverses through the xboxmath XMVector functions, ATan2, NormalizeAngle and SinCos.
///
/// Written as the reference (RenderWare math vpu/detail/trig_operation_inline.h, its VPU branch and
/// the RW_MATH_VPU_ATan2 / NormalizeAngle code of the xbox2 macros), with the forms of this version:
/// the functions call the xboxmath XMVectorSin.. directly (later versions call RWMATH_Sin..), and
/// ATan2 has the RW_MATH_VPU_ATan2 code in its body. The PI constants are the fpu ones
/// (rw/math/fpu/constants.h), which every file that uses them has its own copy of.

#ifndef RW_MATH_VPU_DETAIL_XBOX2_TRIG_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_XBOX2_TRIG_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_platform_inline.h"

#include <xtl.h>         // the Windows types xboxmath.h uses
#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

/**
  \brief angle_degrees in radians.
*/
// 0x82D6F118
inline VecFloat DegToRad(const VecFloat &angle_degrees)
{
    return Mult(angle_degrees, fpu::DEGREES_TO_RADIANS);
}

/**
  \brief angle_radians in degrees.
*/
// 0x82965048
inline VecFloat RadToDeg(const VecFloat &angle_radians)
{
    return Mult(angle_radians, fpu::RADIANS_TO_DEGREES);
}

/**
  \brief sin(a).
*/
// 0x827EF910
inline VecFloat Sin(const VecFloat &a)
{
    return VecFloat(XMVectorSin(a.mV));
}

/**
  \brief cos(a).
*/
// 0x827EF958
inline VecFloat Cos(const VecFloat &a)
{
    return VecFloat(XMVectorCos(a.mV));
}

/**
  \brief tan(a).
*/
// 0x82965098
inline VecFloat Tan(const VecFloat &a)
{
    return VecFloat(XMVectorTan(a.mV));
}

/**
  \brief asin(a).
*/
// 0x829650E0
inline VecFloat ASin(const VecFloat &a)
{
    return VecFloat(XMVectorASin(a.mV));
}

/**
  \brief acos(a).
*/
// 0x827EF9A0
inline VecFloat ACos(const VecFloat &a)
{
    return VecFloat(XMVectorACos(a.mV));
}

/**
  \brief atan(a).
*/
// 0x82965128
inline VecFloat ATan(const VecFloat &a)
{
    return VecFloat(XMVectorATan(a.mV));
}

/**
  \brief The angle of the point (b, a) from the x axis, in (-PI, PI]: atan(a / b), moved by PI
         when b < 0 and +-PI/2 when b == 0, the sign that of a.
*/
// 0x82965170
inline VecFloat ATan2(const VecFloat &a, const VecFloat &b)
{
    VectorIntrinsic zeroVec = RWMATH_VPU_DETAIL_VecZero();
    VectorIntrinsic signBit;
    RW_MATH_VPU_GetSignMaskXYZW(signBit);
    VectorIntrinsic half_pi = RW_MATH_VPU_CreateVectorFromScalar_R(fpu::HALF_PI);
    VectorIntrinsic pi = RW_MATH_VPU_CreateVectorFromScalar_R(fpu::PI);

    VectorIntrinsic a_signBit = RW_MATH_VPU_And_R(a.mV, signBit);

    VectorIntrinsic bNeg = RWMATH_VPU_DETAIL_VecCmpGT(zeroVec, b.mV);
    VectorIntrinsic bZero = RWMATH_VPU_DETAIL_VecCmpEq(zeroVec, b.mV);

    VectorIntrinsic res1 = RW_MATH_VPU_Or_R(half_pi, a_signBit);   // sign(a) * HALF_PI

    VectorIntrinsic bRecip;
    RW_MATH_VPU_ReciprocalFast(bRecip, b.mV);
    VectorIntrinsic res2 = XMVectorATan(RWMATH_VPU_DETAIL_VecMadd(a.mV, bRecip, zeroVec));   // atan(a / b)

    VectorIntrinsic b_signBit = RW_MATH_VPU_And_R(a.mV, signBit);

    VectorIntrinsic newRes = RW_MATH_VPU_Add_R(RW_MATH_VPU_Or_R(pi, b_signBit), res2);   // sign(a) * PI + res2
    res2 = RW_MATH_VPU_Select_R(res2, newRes, bNeg);

    return VecFloat(RW_MATH_VPU_Select_R(res2, res1, bZero));
}

/**
  \brief a moved into [-PI, PI] by a whole number of turns.
*/
// 0x82D6F168
inline VecFloat NormalizeAngle(const VecFloat &a)
{
    VectorIntrinsic floorScaledAngle, scaledAngle, angle, valueToSubtract, scaledAngleGreaterMask;
    RW_MATH_VPU_Mult(scaledAngle, a.mV, detail::g2PIReciprocal);
    RW_MATH_VPU_Floor(floorScaledAngle, scaledAngle);
    scaledAngle = RW_MATH_VPU_Subtract_R(scaledAngle, floorScaledAngle);

    // Pseudo code for next block of code:
    //   if( scaledAngle > 0.5f )
    //   {
    //       scaledAngle = scaledAngle - 1.0f;
    //   }
    scaledAngleGreaterMask = RW_MATH_VPU_IsGreater_R(scaledAngle, RW_MATH_VPU_GetHalf_R());
    valueToSubtract = RW_MATH_VPU_And_R(scaledAngleGreaterMask, RW_MATH_VPU_GetOne_R());
    scaledAngle = RW_MATH_VPU_Subtract_R(scaledAngle, valueToSubtract);

    RW_MATH_VPU_Mult(angle, scaledAngle, detail::g2PI)
    return VecFloat(angle);
}

/**
  \brief sin(a) and cos(a), computed together.
*/
// 0x82974790
inline void SinCos(const VecFloat &a, VecFloat &s_out, VecFloat &c_out)
{
    XMVectorSinCos(&s_out.mV, &c_out.mV, a.mV);
}

/**
  \brief (sin(a), cos(a), 0, 0).
*/
// 0x82D72520
inline Vector4 SinCos(const VecFloat &a)
{
    return Vector4(Sin(a), Cos(a), GetVecFloat_Zero(), GetVecFloat_Zero());
}

/**
  \brief (sin(a), cos(a), 0, 0).
*/
// 0x82D72600
inline Vector4 SinCosFast(const VecFloat &a)
{
    return SinCos(a);
}

/**
  \brief (sin(a), cos(a), sin(b), cos(b)).
*/
// 0x8284AB50
inline Vector4 SinCosFast2(const VecFloat &a, const VecFloat &b)
{
    // store sin(a) in x component, cos(a) in y component, sin(b) in z component, cos(b) in w component
    return Vector4(Sin(a), Cos(a), Sin(b), Cos(b));
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_XBOX2_TRIG_OPERATION_INLINE_H
