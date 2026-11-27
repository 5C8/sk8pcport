// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The floating-point constants of the math library (rw::math::fpu, as in the RenderWare math
/// reference; the generated file had them in the global namespace). Each includer has its own
/// copy (internal linkage): the binary has one .rdata block of them per object file.
///
/// The order is the original's (rwmath 1.02's, less the constants this version does not have):
/// the compiler emits these in definition order, and the binary's blocks show it (MIN_FLOAT and
/// MAX_FLOAT before SMALL_FLOAT, QUARTER_PI after HALF_PI, SQRT_HALF after SQRT_2). A unit emits
/// the constants that a non-template function body it parses names, called or not (the XDK
/// compiler does not count using-declarations, default arguments or uninstantiated templates):
/// a unit that includes the whole vpu header set emits 13 (SMALL_FLOAT to EPSILON without
/// QUARTER_PI and SQRT_HALF, PI 4th; 157 such blocks in the binary), SQRT_2 for
/// QuaternionGetMatrix44AffineRowX/Y/Z and QUATERNION_SLERP_DOT_TOLERANCE for SLerpNoCheck,
/// inline functions the binary never emitted.

#ifndef RW_MATH_FPU_CONSTANTS_H
#define RW_MATH_FPU_CONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace math {
namespace fpu {

const float MIN_FLOAT = 1.17549435e-38f;
const float MAX_FLOAT = 3.402823466e+38f;     // FLT_MAX (0x7F7FFFFF); 3.40282347e+38f overflows in this compiler
const float SMALL_FLOAT = 1.52587891e-05f;
const float DEGREES_TO_RADIANS = 0.0174532924f;
const float RADIANS_TO_DEGREES = 57.2957802f;
const float PI = 3.14159274f;
const float TWO_PI = 6.28318548f;
const float HALF_PI = 1.57079637f;
const float QUARTER_PI = 0.785398185f;
const float SQRT_2 = 1.41421354f;
const float SQRT_HALF = 0.707106769f;
const float ZERO_FLOAT = 0.0f;
const float VECTOR_MIN_SLERP_ANGLE = 0.0872664675f;
const float MATRIX_MIN_SLERP_ANGLE = 0.0349065848f;
const float QUATERNION_SLERP_DOT_TOLERANCE = 0.999000013f;
const float MINIMUM_RECIPROCAL = 2.93873588e-39f;
const float EPSILON = 1.1920929e-07f;

} // namespace fpu
} // namespace math
} // namespace rw

#endif // RW_MATH_FPU_CONSTANTS_H
