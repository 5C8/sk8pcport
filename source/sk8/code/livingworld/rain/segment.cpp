// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::Segment: one road segment: its normal, centre curve and points across its width.
#include "segment.h"

#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Number of points each road segment's centre curve is debug-drawn with.
#line 15
static cVarIntRef kDebugDrawRoadCurveResolution("AI_RAIN", "kDebugDrawRoadCurveResolution", "Road Curve Resolution", 3, 2, 20, NULL);

/**
  \brief Wraps a pegasus road segment; its normal is the normal of the quad its four corners span.
  \param pPegasusRoadSegment  The segment (segments are only made from pegasus data).
*/
// 0x82B5C900
Segment::Segment(pegasus::tRAINRoadSegment *pPegasusRoadSegment)
    : mNormal(rw::math::vpu::GetVector3_Zero())
    , mpPegasusRoadSegment(pPegasusRoadSegment)
    , mCurve(&pPegasusRoadSegment->m_Curve)
{
    // The normal of the quad: the cross product of its two diagonals.
    const rw::math::vpu::Vector3 *corners = mpPegasusRoadSegment->m_Vertices;
    mNormal = rw::math::vpu::Normalize(rw::math::vpu::Cross(corners[3] - corners[0], corners[2] - corners[1]));
}

// 0x82B5CA38
Segment::~Segment()
{
}

// 0x82B5A7D0
void Segment::Init()
{
}

// 0x82B5A7D8
void Segment::Deinit()
{
}

/**
  \brief Debug-draws the segment's centre curve.
  \param dT  Frame time.
*/
// 0x82B5F610
void Segment::Update(float dT)
{
    mCurve.Update(dT, kDebugDrawRoadCurveResolution);
}

/**
  \brief Converts a distance along the whole road into a distance along this segment's curve.
  \param fullDistance  Distance from the start of the road.
  \return              Distance from the start of this segment's curve (0 before the segment).
*/
// 0x82B5CA60
float Segment::EvaluateOnCurveDistance(float fullDistance) const
{
    // The aggregate length is the road length up to the end of this segment.
    const float onCurveDistance = mCurve.GetLength() - (mpPegasusRoadSegment->m_fAggregateLength - fullDistance);
    return onCurveDistance >= 0.0f ? onCurveDistance : 0.0f;
}

/**
  \brief The transform of a point on the segment: facing along the curve, up along the segment normal, positioned
         across the road's width.
  \param onCurveDistance  Distance along the segment's curve.
  \param widthDistance    Position across the road (0 and 1 are its sides, 0.5 its centre).
  \return                 The transform.
*/
// 0x82B689A8
rw::math::vpu::Matrix44Affine Segment::EvaluateTransform(float onCurveDistance, float widthDistance) const
{
    const float widthOffset = widthDistance - 0.5f;
    const Curve &curve = GetCurve();
    const rw::math::vpu::Vector3 *corners = mpPegasusRoadSegment->m_Vertices;

    // The road's width at this point, measured between its two sides, which run linearly from corner to corner.
    const rw::math::vpu::VecFloat linearParam(onCurveDistance / curve.GetLength());
    const rw::math::vpu::VecFloat onCurveParam = curve.CalculateParamFromArcLength(rw::math::vpu::VecFloat(onCurveDistance));
    const rw::math::vpu::Vector3 onCurvePoint = curve.CalculatePointFromParam(onCurveParam);
    const rw::math::vpu::Vector3 onCurveTangent = curve.CalculateTangentFromParam(onCurveParam);
    const rw::math::vpu::VecFloat roadWidth = rw::math::vpu::Magnitude(
        rw::math::vpu::Lerp(corners[1], corners[3], linearParam) - rw::math::vpu::Lerp(corners[0], corners[2], linearParam));

    rw::math::vpu::Matrix44Affine transform = Math::Matrix44AffineFromLookAtUpEyePos(onCurvePoint + onCurveTangent, GetNormal(), onCurvePoint);
    transform.GetW() -= transform.GetX() * roadWidth * rw::math::vpu::VecFloat(widthOffset);
    return transform;
}

/**
  \brief A point on the segment.
  \param onCurveDistance  Distance along the segment's curve.
  \param widthDistance    Position across the road (0 and 1 are its sides, 0.5 its centre).
  \return                 The point.
*/
// 0x82B6AC08
rw::math::vpu::Vector3 Segment::EvaluatePosition(float onCurveDistance, float widthDistance) const
{
    const float widthOffset = widthDistance - 0.5f;

    const rw::math::vpu::Vector3 onCurvePoint = mCurve.CalculatePointFromArcLength(rw::math::vpu::VecFloat(onCurveDistance));
    const rw::math::vpu::Vector3 biNormal = EvaluateBinormal(onCurveDistance);
    return onCurvePoint - biNormal * rw::math::vpu::VecFloat(widthOffset);
}

/**
  \brief The tangent of the segment's curve.
  \param onCurveDistance  Distance along the segment's curve.
  \return                 The tangent.
*/
// 0x82B6AD00
rw::math::vpu::Vector3 Segment::EvaluateTangent(float onCurveDistance, float widthDistance) const
{
    return mCurve.CalculateTangentFromArcLength(rw::math::vpu::VecFloat(onCurveDistance));
}

/**
  \brief The binormal across the road, scaled to the road's width at that point.
  \param onCurveDistance  Distance along the segment's curve.
  \return                 The binormal.
*/
// 0x82B68BB0
rw::math::vpu::Vector3 Segment::EvaluateBinormal(float onCurveDistance) const
{
    const Curve &curve = GetCurve();
    const rw::math::vpu::Vector3 *corners = mpPegasusRoadSegment->m_Vertices;

    // The road's width at this point, measured between its two sides, which run linearly from corner to corner.
    const rw::math::vpu::VecFloat linearParam(onCurveDistance / curve.GetLength());
    const rw::math::vpu::VecFloat onCurveParam = curve.CalculateParamFromArcLength(rw::math::vpu::VecFloat(onCurveDistance));
    const rw::math::vpu::Vector3 onCurveTangent = curve.CalculateTangentFromParam(onCurveParam);
    const rw::math::vpu::VecFloat roadWidth = rw::math::vpu::Magnitude(
        rw::math::vpu::Lerp(corners[1], corners[3], linearParam) - rw::math::vpu::Lerp(corners[0], corners[2], linearParam));

    return rw::math::vpu::Normalize(rw::math::vpu::Cross(GetNormal(), onCurveTangent)) * roadWidth;
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
