// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector helpers of the collision_ppq primitive pair queries that rwmath does not provide: a
/// magnitude comparison, a three-way And and a select of MaskScalar values, a large float constant
/// and a Vector3 dot product (EA::Collision::xmath in the later eacollision_primitives).

#ifndef RW_COLLISION_COLLISION_PPQ_MATH_MATH_H
#define RW_COLLISION_COLLISION_PPQ_MATH_MATH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/vector3.h"

namespace collision_ppq {
namespace math {

/**
  \brief Tests whether the magnitude of x is less than h, as -h < x < h.

  The x < h half is computed as not (x >= h), as rwmath's CompLessThan does, so it is set when an
  operand is a NaN; the x > -h half is clear then. (The later eacollision compares Abs(h) > Abs(x).)
  \param x  The value tested.
  \param h  The bound, not negative.
  \return   The mask, set when x lies strictly between -h and h.
*/
// 0x82D099A0
inline rw::math::vpu::MaskScalar CompMagnitudeLessThan(const rw::math::vpu::VecFloat &x, const rw::math::vpu::VecFloat &h)
{
    // The sign bit in each element: -1 shifted left by its own low bits (31).
    rw::math::vpu::VectorIntrinsic signMask = __vspltisw(-1);
    signMask = __vslw(signMask, signMask);

    const rw::math::vpu::VectorIntrinsic xNotLessThanH = __vcmpgefp(x.mV, h.mV);
    const rw::math::vpu::VectorIntrinsic xGreaterThanNegH = __vcmpgtfp(x.mV, __vxor(h.mV, signMask));
    return rw::math::vpu::MaskScalar(__vand(__vnor(xNotLessThanH, xNotLessThanH), xGreaterThanNegH));
}

/**
  \brief The logical And of three masks.
  \param value0  The first mask.
  \param value1  The second mask.
  \param value2  The third mask.
  \return        value0 & value1 & value2.
*/
// 0x82D099D8
inline rw::math::vpu::MaskScalar And(const rw::math::vpu::MaskScalar &value0, const rw::math::vpu::MaskScalar &value1, const rw::math::vpu::MaskScalar &value2)
{
    return rw::math::vpu::MaskScalar(__vand(__vand(value0.mV, value1.mV), value2.mV));
}

/**
  \brief Chooses between two masks.
  \param cond        The condition mask.
  \param trueValue   The mask returned where cond is set.
  \param falseValue  The mask returned where cond is clear.
  \return            cond ? trueValue : falseValue, bit by bit.
*/
// 0x82D09A00
inline rw::math::vpu::MaskScalar Select(const rw::math::vpu::MaskScalar &cond, const rw::math::vpu::MaskScalar &trueValue, const rw::math::vpu::MaskScalar &falseValue)
{
    return rw::math::vpu::MaskScalar(__vsel(falseValue.mV, trueValue.mV, cond.mV));
}

/**
  \brief A large finite float, used where a query needs "no limit".
  \return  0x7F7F7F7F in every element (about 3.39e38): each byte 0xFF shifted right by 1.
*/
// 0x82D09A20
inline rw::math::vpu::VecFloat GetVecFloat_Large()
{
    return rw::math::vpu::VecFloat(__vsrb(__vspltisb(-1), __vspltisb(1)));
}

/**
  \brief The dot product of two Vector3 values.
  \param a  The first vector.
  \param b  The second vector.
  \return   a.x * b.x + a.y * b.y + a.z * b.z, in every element.
*/
// 0x82D09A40
inline rw::math::vpu::VecFloat Dot(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b)
{
    return rw::math::vpu::VecFloat(__vmsum3fp(a.mV, b.mV));
}

} // namespace math
} // namespace collision_ppq

#endif // RW_COLLISION_COLLISION_PPQ_MATH_MATH_H
