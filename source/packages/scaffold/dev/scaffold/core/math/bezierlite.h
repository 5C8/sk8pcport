// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Math::BezierLite: evaluation of cubic Bezier curves given as a spline matrix.

#ifndef SCAFFOLD_CORE_MATH_BEZIERLITE_H
#define SCAFFOLD_CORE_MATH_BEZIERLITE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector4.h"
#include "xcore/impl/memory.h"

namespace Math {

/// Cubic Bezier curve evaluation (1 byte, static functions). The curve is the spline matrix times the Bezier basis matrix:
/// Evaluate gives the point at parameter t (and the tangent when asked), EvaluateTangent the tangent, EvaluateForY the y
/// value at t, and EvaluateYatX the y value at a given x, found by up to ten Newton steps on t from 0.5.
class BezierLite
{
public:
    BezierLite();

    ~BezierLite();

    static rw::math::vpu::Vector4 Evaluate(const rw::math::vpu::Matrix44 &splineMat, const float t, rw::math::vpu::Vector4 *tangent);

    static rw::math::vpu::Vector4 EvaluateTangent(const rw::math::vpu::Matrix44 &splineMat, const float t);

    static float EvaluateForY(const rw::math::vpu::Matrix44 &fSplineMat, const float t);

    static float EvaluateYatX(const rw::math::vpu::Matrix44 &fSplineMat, const float x);
};

} // namespace Math

void *operator new[](unsigned int size, xcore::MemCategoryID catID, unsigned int flags);

#endif // SCAFFOLD_CORE_MATH_BEZIERLITE_H
