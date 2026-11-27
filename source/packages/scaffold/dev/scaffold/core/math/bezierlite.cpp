// (c) Electronic Arts. All Rights Reserved.
/// \file
/// BezierLite: evaluation of a cubic Bezier curve given as a matrix of its 4 control points.

#include "bezierlite.h"

#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "rw/math/vpu/matrix44.h"

#include <float.h>

/// The cubic Bezier basis: [t^3 t^2 t 1] * bezierBasisMat * controlPoints is the curve point at t.
static rw::math::vpu::Matrix44 bezierBasisMat(-1.0f, 3.0f, -3.0f, 1.0f,
                                              3.0f, -6.0f, 3.0f, 0.0f,
                                              -3.0f, 3.0f, 0.0f, 0.0f,
                                              1.0f, 0.0f, 0.0f, 0.0f);

namespace Math {

/**
  \brief The point of the curve at t, and optionally its tangent there (both with w = 1).
  \param splineMat  The 4 control points, one per row.
  \param t          The curve parameter, 0 to 1.
  \param tangent    Receives the derivative at t, unless NULL.
  \return           The point.
*/
// 0x83739570
rw::math::vpu::Vector4 BezierLite::Evaluate(const rw::math::vpu::Matrix44 &splineMat, const float t, rw::math::vpu::Vector4 *tangent)
{
    rw::math::vpu::Vector4 tPowers(t * t * t, t * t, t, 1.0f);
    rw::math::vpu::Matrix44 basis = bezierBasisMat;
    rw::math::vpu::Matrix44 coefficients = basis * splineMat;

    if (tangent != NULL)
    {
        rw::math::vpu::Vector4 tDerivatives(t * t * 3.0f, t * 2.0f, 1.0f, 0.0f);
        *tangent = tDerivatives * coefficients;
        tangent->SetW(1.0f);
    }

    rw::math::vpu::Vector4 point = tPowers * coefficients;
    point.SetW(1.0f);
    return point;
}

/**
  \brief The y of the curve point at t.
*/
// 0x83740F90
float BezierLite::EvaluateForY(const rw::math::vpu::Matrix44 &fSplineMat, const float t)
{
    rw::math::vpu::Vector4 position = Evaluate(fSplineMat, t, NULL);
    return position.GetY();
}

/**
  \brief The derivative of the curve at t (w = 1).
*/
// 0x83739710
rw::math::vpu::Vector4 BezierLite::EvaluateTangent(const rw::math::vpu::Matrix44 &splineMat, const float t)
{
    rw::math::vpu::Vector4 tDerivatives(t * t * 3.0f, t * 2.0f, 1.0f, 0.0f);
    rw::math::vpu::Matrix44 basis = bezierBasisMat;
    rw::math::vpu::Matrix44 coefficients = basis * splineMat;

    rw::math::vpu::Vector4 tangent = tDerivatives * coefficients;
    tangent.SetW(1.0f);
    return tangent;
}

/**
  \brief The y of the curve where its x is x: Newton's method from t = 0.5, at most 10 curve
         evaluations, until x is within 0.01 (or the slope in x is about 0).
*/
// 0x83740FD0
float BezierLite::EvaluateYatX(const rw::math::vpu::Matrix44 &fSplineMat, const float x)
{
    float t = 0.5f;
    rw::math::vpu::Vector4 point(0.0f, 0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector4 tangent(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < 10; i++)
    {
        if (i > 0)
        {
            const float dx = x - point.GetX();
            const float slope = tangent.GetX();
            if (fabsf(dx) <= 0.01f || fabsf(slope) <= FLT_EPSILON)
                break;
            t += dx / slope;
        }
        point = Evaluate(fSplineMat, t, &tangent);
    }

    return point.GetY();
}

} // namespace Math
