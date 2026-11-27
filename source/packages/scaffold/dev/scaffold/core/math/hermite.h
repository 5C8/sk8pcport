// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Math::Hermite, cubic Hermite spline evaluation (point, tangent, y component) from a matrix of
/// control values.

#ifndef SCAFFOLD_CORE_MATH_HERMITE_H
#define SCAFFOLD_CORE_MATH_HERMITE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Math {

/// Cubic Hermite spline helpers: the spline matrix holds the control values (one per row); they are
/// multiplied by the Hermite basis matrix and weighted by (t^3, t^2, t, 1).
class Hermite
{
public:
    Hermite();

    ~Hermite();

    static rw::math::vpu::Vector3 Evaluate(const rw::math::vpu::Matrix44 &splineMat, const rw::math::vpu::VecFloat &t);

    static rw::math::vpu::Vector3 EvaluateTangent(const rw::math::vpu::Matrix44 &splineMat, const rw::math::vpu::VecFloat &t);

    static rw::math::vpu::VecFloat EvaluateForY(const rw::math::vpu::Matrix44 &fSplineMat, const rw::math::vpu::VecFloat &t);
};

} // namespace Math

#endif // SCAFFOLD_CORE_MATH_HERMITE_H
