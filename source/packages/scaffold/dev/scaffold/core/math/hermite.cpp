// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Math::Hermite: evaluation of a cubic Hermite spline given as a matrix of its control values.

#include "hermite.h"

#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "rw/math/vpu/matrix44.h"

/// The cubic Hermite basis: [t^3 t^2 t 1] * hermiteBasisMat * splineMat is the spline at t, where
/// the rows of splineMat are the start point, the end point, the start tangent and the end tangent.
static rw::math::vpu::Matrix44 hermiteBasisMat(2.0f, -2.0f, 1.0f, 1.0f,
                                               -3.0f, 3.0f, -2.0f, -1.0f,
                                               0.0f, 0.0f, 1.0f, 0.0f,
                                               1.0f, 0.0f, 0.0f, 0.0f);

namespace Math {

/**
  \brief The point of the spline at t.
  \param splineMat  Start point, end point, start tangent and end tangent, one per row.
  \param t          The spline parameter, 0 to 1.
  \return           The point.
*/
// 0x8373E640
rw::math::vpu::Vector3 Hermite::Evaluate(const rw::math::vpu::Matrix44 &splineMat, const rw::math::vpu::VecFloat &t)
{
    rw::math::vpu::Vector4 tPowers(t * t * t, t * t, t, rw::math::vpu::VecFloat(1.0f));
    rw::math::vpu::Matrix44 mtx = hermiteBasisMat;
    return rw::math::vpu::Vector3(tPowers * (mtx * splineMat));
}

/**
  \brief The y of the spline point at t.
*/
// 0x8373E760
rw::math::vpu::VecFloat Hermite::EvaluateForY(const rw::math::vpu::Matrix44 &fSplineMat, const rw::math::vpu::VecFloat &t)
{
    rw::math::vpu::Vector3 position = Evaluate(fSplineMat, t);
    return position.GetY();
}

/**
  \brief The derivative of the spline at t.
  \param splineMat  Start point, end point, start tangent and end tangent, one per row.
  \param t          The spline parameter, 0 to 1.
  \return           The tangent.
*/
// 0x8373E7A8
rw::math::vpu::Vector3 Hermite::EvaluateTangent(const rw::math::vpu::Matrix44 &splineMat, const rw::math::vpu::VecFloat &t)
{
    rw::math::vpu::Vector4 tDerivatives(rw::math::vpu::VecFloat(3.0f) * t * t, rw::math::vpu::VecFloat(2.0f) * t,
                                        rw::math::vpu::VecFloat(1.0f), rw::math::vpu::VecFloat(0.0f));
    rw::math::vpu::Matrix44 mtx = hermiteBasisMat;
    return rw::math::vpu::Vector3(tDerivatives * (mtx * splineMat));
}

} // namespace Math
