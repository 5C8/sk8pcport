// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::Curve: points and tangents of a pegasus RAIN curve by parameter or arc length.
#include "curve.h"

#include "EASTL/algorithm.h"
#include "debug/debugoverlay.h"
#include "scaffold/core/math/hermite.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/**
  \brief Wraps a pegasus RAIN curve.
  \param pPegasusCurve  The curve (curves are only made from pegasus data).
*/
// 0x82B5A5E8
Curve::Curve(pegasus::tRAINCurve *pPegasusCurve)
    : mpPegasusCurve(pPegasusCurve)
{
#line 18
    XCORE_ASSERT_MSG(pPegasusCurve != NULL, "Error: Non-pegasus curve generation is not allowed");
}

// 0x82B5C888
Curve::~Curve()
{
}

// 0x82B5A670
void Curve::Init()
{
}

// 0x82B5A678
void Curve::Deinit()
{
}

/**
  \brief Debug-draws the curve (drawingRes points, in yellow) and its two tangents (in red), raised a little
         above the ground.
  \param dT          Frame time (unused).
  \param drawingRes  Number of points the curve is drawn with.
*/
// 0x82B5EE78
void Curve::Update(float dT, unsigned int drawingRes)
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    rw::math::vpu::Vector3 previousPoint = Math::Hermite::Evaluate(mpPegasusCurve->m_CurveMat, rw::math::vpu::VecFloat(0.0f));
    rw::math::vpu::Vector3 point = previousPoint;
    const rw::math::vpu::Vector3 drawOffset(0.0f, 0.4f, 0.0f);

    for (unsigned int pointIndex = 1; pointIndex < drawingRes; ++pointIndex)
    {
        const float param = (float)pointIndex / (float)(drawingRes - 1);
        point = Math::Hermite::Evaluate(mpPegasusCurve->m_CurveMat, rw::math::vpu::VecFloat(param));
        debugOverlay.DrawLine3D(previousPoint + drawOffset, point + drawOffset, 1, xcore::tRGBA::kYellow, 1);
        previousPoint = point;
    }

    // The curve matrix rows are the start point, end point, start tangent and end tangent.
    debugOverlay.DrawLine3D(mpPegasusCurve->m_CurveMat.GetX() + drawOffset, mpPegasusCurve->m_CurveMat.GetX() + mpPegasusCurve->m_CurveMat.GetZ() + drawOffset, 1, xcore::tRGBA::kRed, 1);
    debugOverlay.DrawLine3D(mpPegasusCurve->m_CurveMat.GetY() + drawOffset, mpPegasusCurve->m_CurveMat.GetY() + mpPegasusCurve->m_CurveMat.GetW() + drawOffset, 1, xcore::tRGBA::kRed, 1);
}

/**
  \brief The point at a curve parameter.
  \param param  The parameter (0 to 1).
  \return       The point.
*/
// 0x82B5A680
rw::math::vpu::Vector3 Curve::CalculatePointFromParam(const rw::math::vpu::VecFloat &param) const
{
    return Math::Hermite::Evaluate(mpPegasusCurve->m_CurveMat, param);
}

/**
  \brief The tangent at a curve parameter.
  \param param  The parameter (0 to 1).
  \return       The tangent.
*/
// 0x82B5A6C8
rw::math::vpu::Vector3 Curve::CalculateTangentFromParam(const rw::math::vpu::VecFloat &param) const
{
    return Math::Hermite::EvaluateTangent(mpPegasusCurve->m_CurveMat, param);
}

/**
  \brief The point at an arc length along the curve.
  \param arcLength  The arc length.
  \return           The point.
*/
// 0x82B6A9F8
rw::math::vpu::Vector3 Curve::CalculatePointFromArcLength(const rw::math::vpu::VecFloat &arcLength) const
{
    return Math::Hermite::Evaluate(mpPegasusCurve->m_CurveMat, CalculateParamFromArcLength(arcLength));
}

/**
  \brief The tangent at an arc length along the curve.
  \param arcLength  The arc length.
  \return           The tangent.
*/
// 0x82B6AA50
rw::math::vpu::Vector3 Curve::CalculateTangentFromArcLength(const rw::math::vpu::VecFloat &arcLength) const
{
    return Math::Hermite::EvaluateTangent(mpPegasusCurve->m_CurveMat, CalculateParamFromArcLength(arcLength));
}

/**
  \brief The curve parameter at an arc length: the pegasus curve has the arc lengths at m_iNumParametricPoints
         evenly spaced parameters; the parameter is interpolated linearly between the two around arcLength.
  \param arcLength  The arc length.
  \return           The parameter (1 at or past the end of the table).
*/
// 0x82B685B8
rw::math::vpu::VecFloat Curve::CalculateParamFromArcLength(const rw::math::vpu::VecFloat &arcLength) const
{
    rw::math::vpu::VecFloat param(1.0f);

    const float *arcLengthsBegin = mpPegasusCurve->m_pParameterArcLengths;
    const float *arcLengthsEnd = arcLengthsBegin + mpPegasusCurve->m_iNumParametricPoints;
    const float *upperArcLength = eastl::upper_bound(arcLengthsBegin, arcLengthsEnd, (float)arcLength);

    if (upperArcLength != arcLengthsEnd)
    {
        const rw::math::vpu::VecFloat lowerArcLengthValue(upperArcLength[-1]);
        const rw::math::vpu::VecFloat segmentFraction = (arcLength - lowerArcLengthValue) / (rw::math::vpu::VecFloat(upperArcLength[0]) - lowerArcLengthValue);
        param = (rw::math::vpu::VecFloat((float)(upperArcLength - arcLengthsBegin)) - 1.0f + segmentFraction) / rw::math::vpu::VecFloat((float)(mpPegasusCurve->m_iNumParametricPoints - 1));
    }

    return param;
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
