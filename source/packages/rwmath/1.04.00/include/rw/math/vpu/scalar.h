// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The vpu scalar functions: the generic Abs, Min and Max templates and the declarations of the
/// VecFloat math, defined in rw/math/vpu/detail/scalar_operation_inline.h.

#ifndef RW_MATH_VPU_SCALAR_H
#define RW_MATH_VPU_SCALAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/maskscalar.h"

namespace rw {
namespace math {
namespace vpu {

inline int FastFloatToInt32(float a);

inline int IntFloor(VecFloat::InParam a);
inline int IntCeil(VecFloat::InParam a);
inline int IntRound(VecFloat::InParam a);

inline VecFloat Floor(VecFloat::InParam a);
inline VecFloat Ceil(VecFloat::InParam a);
inline VecFloat Round(VecFloat::InParam a);
inline VecFloat Modulo(VecFloat::InParam a, VecFloat::InParam modulus);

template <class T> inline T Abs(const T &a);
template <class T> inline T Min(const T &a, const T &b);
template <class T> inline T Min(const T &a, const T &b, const T &c);
template <class T> inline T Max(const T &a, const T &b);
template <class T> inline T Max(const T &a, const T &b, const T &c);

// The generic versions, for any type with the comparison operators (and unary minus for Abs).

// 0x827FBFB8: Abs<int> (0x82980090 <Math::Angle>)
template <class T> inline T Abs(const T &a) { return a >= static_cast<T>(0.0f) ? a : -a; }
// 0x827FBFF8: Min<int> (0x827FC2F8 <unsigned int>, 0x833FFEA8 <void *>, 0x82809B38 <VecFloatRef<0>>,
// 0x82809B88 <VecFloatRef<1>>, 0x82809BD8 <VecFloatRef<2>>, 0x82E4A6A0 <VecFloatRefIndex>)
template <class T> inline T Min(const T &a, const T &b) { return (a < b ? a : b); }
// 0x82D0B2E8: Min<float>
template <class T> inline T Min(const T &a, const T &b, const T &c) { return Min(Min(a, b), c); }
// 0x827FBFD8: Max<int> (0x82ACE130 <unsigned int>, 0x82D8D178 <Sk8::Physics::eSkeletonDamageLevel>,
// 0x82809C28 <VecFloatRef<0>>, 0x82809C78 <VecFloatRef<1>>, 0x82809CC8 <VecFloatRef<2>>,
// 0x82E4A720 <VecFloatRefIndex>)
template <class T> inline T Max(const T &a, const T &b) { return (a > b ? a : b); }
// 0x82D0B2C0: Max<float>
template <class T> inline T Max(const T &a, const T &b, const T &c) { return Max(Max(a, b), c); }

// float and double go through the FPU select and absolute value instructions
// (rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h).
template <> inline float Abs<float>(const float &a);
template <> inline double Abs<double>(const double &a);

template <> inline float Min<float>(const float &a, const float &b);
template <> inline double Min<double>(const double &a, const double &b);

template <> inline float Max<float>(const float &a, const float &b);
template <> inline double Max<double>(const double &a, const double &b);

template <> inline VecFloat Abs<VecFloat>(const VecFloat &a);

template <VectorAxis INDEX>
inline VecFloat Abs(const VecFloatRef<INDEX> &a);

template <> inline VecFloat Min<VecFloat>(const VecFloat &a, const VecFloat &b);

template <> inline VecFloat Min<VecFloat>(const VecFloat &a, const VecFloat &b, const VecFloat &c);

template <> inline VecFloat Max<VecFloat>(const VecFloat &a, const VecFloat &b);

template <> inline VecFloat Max<VecFloat>(const VecFloat &a, const VecFloat &b, const VecFloat &c);

inline VecFloat Lerp(VecFloat::InParam a, VecFloat::InParam b, VecFloat::InParam t);

inline VecFloat Reciprocal(VecFloat::InParam a);
inline VecFloat ReciprocalFast(VecFloat::InParam a);

inline VecFloat Sqrt(VecFloat::InParam a);
inline VecFloat SqrtFast(VecFloat::InParam a);

inline VecFloat InvSqrt(VecFloat::InParam a);
inline VecFloat InvSqrtFast(VecFloat::InParam a);

inline VecFloat DivSqrt(VecFloat::InParam a, VecFloat::InParam dividend);
inline VecFloat DivSqrtFast(VecFloat::InParam a, VecFloat::InParam dividend);

inline VecFloat Pow(VecFloat::InParam base, VecFloat::InParam exponent);
inline VecFloat Clamp(VecFloat::InParam value, VecFloat::InParam min, VecFloat::InParam max);

//! This routine was placed in the vpu namespace because users were
//! accidentally calling rw::math::vpu::Clamp for float values.  However,
//! users should instead be calling rw::math::fpu::Clamp directly.
inline float Clamp(const float &value, const float &min, const float &max);

//! This routine was placed in the vpu namespace because users were
//! accidentally calling rw::math::vpu::Clamp for double values.  However,
//! users should instead be calling rw::math::fpu::Clamp directly.
inline double Clamp(const double &value, const double &min, const double &max);

inline VecFloat Log(VecFloat::InParam a);

inline VecFloat Exp(VecFloat::InParam a);

inline VecFloat Sgn(VecFloat::InParam a);

inline VecFloat SgnNonZero(VecFloat::InParam a);

inline bool IsValid(VecFloat::InParam value);
inline bool IsNaN(VecFloat::InParam value);
inline bool IsZero(VecFloat::InParam value, VecFloat::InParam tolerance = VecFloat(fpu::EPSILON));

template <VectorAxis INDEX>
inline bool IsSimilar(VecFloat::InParam a, VecFloatRef<INDEX> b,        VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(VecFloat::InParam a, VecFloatRefIndex::InParam b, VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(VecFloat::InParam a, const float &b,              VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(VecFloat::InParam a, VecFloat::InParam b,         VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));

template <VectorAxis INDEX>
inline bool IsSimilar(VecFloatRef<INDEX> a,  VecFloat::InParam b,         VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
template <VectorAxis INDEX1, VectorAxis INDEX2>
inline bool IsSimilar(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b,       VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
template <VectorAxis INDEX>
inline bool IsSimilar(VecFloatRef<INDEX> a,  VecFloatRefIndex::InParam b, VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
template <VectorAxis INDEX>
inline bool IsSimilar(VecFloatRef<INDEX> a,  const float &b,              VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));

template <VectorAxis INDEX>
inline bool IsSimilar(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b,        VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b, VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(VecFloatRefIndex::InParam a, const float &b,              VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(VecFloatRefIndex::InParam a, VecFloat::InParam b,         VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));

template <VectorAxis INDEX>
inline bool IsSimilar(const float &a, VecFloatRef<INDEX> b,        VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(const float &a, VecFloat::InParam b,         VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(const float &a, VecFloatRefIndex::InParam b, VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));
inline bool IsSimilar(const float &a, const float &b,              VecFloat::InParam epsilon = VecFloat(fpu::SMALL_FLOAT));

inline VecFloat MultAdd(VecFloat::InParam a, VecFloat::InParam b, VecFloat::InParam c);

inline MaskScalar CompLessThan(VecFloat::InParam a, VecFloat::InParam b);
inline MaskScalar CompGreaterThan(VecFloat::InParam a, VecFloat::InParam b);
inline MaskScalar CompLessEqual(VecFloat::InParam a, VecFloat::InParam b);
inline MaskScalar CompGreaterEqual(VecFloat::InParam a, VecFloat::InParam b);
inline MaskScalar CompEqual(VecFloat::InParam a, VecFloat::InParam b);
inline MaskScalar CompNotEqual(VecFloat::InParam a, VecFloat::InParam b);
inline VecFloat   Select(const MaskScalar &mask, VecFloat::InParam trueValue, VecFloat::InParam falseValue);

} // namespace vpu
} // namespace math
} // namespace rw

#include "rw/math/vpu/detail/scalar_operation_inline.h"

#endif // RW_MATH_VPU_SCALAR_H
