// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The Xbox 360 (VMX) quaternion operations of rw::math::vpu: product, linear and spherical
/// interpolation, inverse and conjugate.

#ifndef RW_MATH_VPU_DETAIL_QUATERNION_OPERATION_PLATFORM_INLINE_H
#define RW_MATH_VPU_DETAIL_QUATERNION_OPERATION_PLATFORM_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "quaternion_type_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

class VecFloat;

// Defined in quaternion_operation_inline.h, used by SLerp below.
inline Quaternion Negate(const Quaternion &q);
inline VecFloat Dot(const Quaternion &a, const Quaternion &b);
inline Quaternion Mult(const Quaternion &q, const VecFloat &s);
inline Quaternion Add(const Quaternion &a, const Quaternion &b);
inline Quaternion NLerp(const Quaternion &q0, const Quaternion &q1, const VecFloat &t);

/**
  \brief The quaternion product a * b.
*/
// 0x82842510
inline Quaternion Mult(const Quaternion &a, const Quaternion &b)
{
    //Vector3 v1(a.mV);
    //Vector3 v2(b.mV);
    //Vector3 lImaginary(v2*a.W() + v1*b.W() + Cross(v1, v2));
    //VecFloat lrReal = a.W()*b.W() - Dot(v1, v2);
    //return Quaternion(lImaginary.X(), lImaginary.Y(), lImaginary.Z(), lrReal);

    VectorIntrinsic aW, bW, imaginary, real, dot_a_b, aW_mult_bW;
    RW_MATH_VPU_Splat_I(aW, a.mV, VectorAxisW);
    RW_MATH_VPU_Splat_I(bW, b.mV, VectorAxisW);
    RW_MATH_VPU_CrossV3(imaginary, a.mV, b.mV);
    RW_MATH_VPU_MultAdd(imaginary, b.mV, aW, imaginary);
    RW_MATH_VPU_MultAdd(imaginary, a.mV, bW, imaginary);

    RW_MATH_VPU_DotV3(dot_a_b, a.mV, b.mV);
    RW_MATH_VPU_Mult(aW_mult_bW, aW, bW);
    RW_MATH_VPU_Subtract(real, aW_mult_bW, dot_a_b);

    RW_MATH_VPU_SwizzleStore_I_I(imaginary, imaginary, VectorAxisW, real, VectorAxisX);
    return Quaternion(imaginary);
}

/**
  \brief Linear interpolation between two quaternions along the shorter arc (q1 is negated when
         the two are more than 90 degrees apart). The result is not normalized.
  \param t  The interpolation parameter, 0 for q0 and 1 for q1.
*/
// 0x827EFE18
inline Quaternion Lerp(const Quaternion &q0, const Quaternion &q1, const VecFloat &t)
{
    //if (Dot(q0,q1)>GetVecFloat_Zero())
    //{
    //    return Add(Mult(Subtract(q1,q0),t),q0);
    //}
    //else
    //{
    //    return Add(Mult(Add(q1,q0),-t), q0);
    //}

    VectorIntrinsic dot_q0_q1, zero_vector, is_dot_q0_q1_gte_zero;
    RW_MATH_VPU_GetZero(zero_vector);
    RW_MATH_VPU_DotV4(dot_q0_q1, q0.mV, q1.mV);
    RW_MATH_VPU_IsGreater(is_dot_q0_q1_gte_zero, dot_q0_q1, zero_vector);

    VectorIntrinsic result_gt_zero, result_lt_zero, result;
    RW_MATH_VPU_Subtract(result_gt_zero, q1.mV, q0.mV);
    RW_MATH_VPU_MultAdd(result_gt_zero, result_gt_zero, t.mV, q0.mV);

    RW_MATH_VPU_Add(result_lt_zero, q1.mV, q0.mV);
    RW_MATH_VPU_MultSubNeg(result_lt_zero, result_lt_zero, t.mV, q0.mV);

    RW_MATH_VPU_Select(result, result_lt_zero, result_gt_zero, is_dot_q0_q1_gte_zero);
    return Quaternion(result);
}

/**
  \brief Spherical linear interpolation between two unit quaternions along the shorter arc;
         normalized linear interpolation when they are closer than fpu::VECTOR_MIN_SLERP_ANGLE.
  \param t  The interpolation parameter, 0 for v0 and 1 for v1.
*/
// 0x827FF3A8
inline Quaternion SLerp(const Quaternion &v0, const Quaternion &v1, const VecFloat &t)
{
    // Since we may have to negate v0, and we don't want to change input data without the user
    // knowing about it, we copy it to an internal variable which we use instead.
    Quaternion v0temp = v0;
    VecFloat dp = Dot(v0temp, v1);

    if (dp < VecFloat(RW_MATH_VPU_GetZero_R()))
    {
        v0temp = Negate(v0temp);
        dp = -dp;
    }

    // switch to nlerp if angle < VECTOR_MIN_SLERP_ANGLE
    if (dp > Cos(VecFloat(fpu::VECTOR_MIN_SLERP_ANGLE)))
    {
        return NLerp(v0temp, v1, t);
    }

    VecFloat theta = ACos(dp);

    // Sin(theta) is written twice: the compiler sees that XMVectorSin has no side effects and
    // calls it once, but still takes the reciprocal of sin(theta) for each division. The Mult and
    // the Add become one multiply-add.
    v0temp = Mult(v0temp, Sin((GetVecFloat_One() - t) * theta) / Sin(theta));
    return Add(v0temp,
               Mult(v1, Sin(t * theta) / Sin(theta))
               );
}

/**
  \brief Spherical linear interpolation between two unit quaternions as they are (no shorter-arc
         negation); a linear blend when they are closer than the slerp dot tolerance.
  \param t  The interpolation parameter, 0 for quat1 and 1 for quat2.
*/
// not in the binary: written as the reference (rwmath 1.02); the PDB lines of SLerp and Inverse
// (67, 134: the reference's plus one) leave its place, and its body is the one that names
// fpu::QUATERNION_SLERP_DOT_TOLERANCE, which every unit including this header emits.
inline Quaternion SLerpNoCheck(const Quaternion &quat1, const Quaternion &quat2, const VecFloat &t)
{
    VecFloat alpha = t;
    VecFloat beta = GetVecFloat_One() - alpha;

    VecFloat cosTheta = Dot(quat1, quat2);

    if (cosTheta < VecFloat(fpu::QUATERNION_SLERP_DOT_TOLERANCE))
    {
        VecFloat lrTheta = ACos(cosTheta);
        VecFloat lrCosecTheta = Sin(lrTheta);
        lrCosecTheta = GetVecFloat_One() / lrCosecTheta;

        beta *= lrTheta;
        beta = Sin(beta);
        beta *= lrCosecTheta;

        alpha *= lrTheta;
        alpha = Sin(alpha);
        alpha *= lrCosecTheta;
    }

    // beta * quat1 + alpha * quat2
    return Add(Mult(quat1, beta), Mult(quat2, alpha));
}

/**
  \brief The inverse of a quaternion: its conjugate divided by its squared length.
*/
// 0x82DF0858
inline Quaternion Inverse(const Quaternion &q)
{
    // s = 1.0f / Dot(q, q);
    VectorIntrinsic s;
    RW_MATH_VPU_DotV4(s, q.mV, q.mV);
    RW_MATH_VPU_Reciprocal(s, s);

    // conj(q) * s;
    VectorIntrinsic v, mask;
    RW_MATH_VPU_GetSignMaskXYZ(mask);
    RW_MATH_VPU_Xor(v, q.mV, mask);

    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v, s);

    return Quaternion(ret);
}

/**
  \brief The conjugate of a quaternion (x, y and z negated).
*/
// 0x82842568
inline Quaternion Conj(const Quaternion &q)
{
    VectorIntrinsic v, mask;
    RW_MATH_VPU_GetSignMaskXYZ(mask);
    RW_MATH_VPU_Xor(v, q.mV, mask);
    return Quaternion(v);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_QUATERNION_OPERATION_PLATFORM_INLINE_H
