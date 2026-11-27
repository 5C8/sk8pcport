// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::DynCurve: a Hermite curve built at run time, with an arc length table.
#include "dyncurve.h"

#include "EASTL/algorithm.h"
#include "debug/debugoverlay.h"
#include "scaffold/core/math/hermite.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/**
  \brief Constructs an identity curve matrix with no arc length table.
*/
// 0x82B5F188
DynCurve::DynCurve()
    : mCurveMat(rw::math::vpu::GetMatrix44_Identity())
{
}

/**
  \brief Constructs the curve from its Hermite matrix (no arc length table yet).
  \param curveMat  Rows: start point, end point, start tangent, end tangent.
*/
// 0x82B5F228
DynCurve::DynCurve(const rw::math::vpu::Matrix44 &curveMat)
    : mCurveMat(curveMat)
{
}

// 0x82B687C8
DynCurve::~DynCurve()
{
    Deinit();
}

/**
  \brief Builds the arc length table.
  \param numParametricPoints  Number of curve segments the table measures.
*/
// 0x82B70508
void DynCurve::Init(int numParametricPoints)
{
    ParameterizeByArclength(numParametricPoints);
}

/// Empties the arc length table.
// 0x82B5F2A0
void DynCurve::Deinit()
{
    mParameterArcLengths.clear();
}

/**
  \brief Debug-draws the curve (drawingRes segments, in yellow) and its two tangents (in red), raised a little
         above the ground.
  \param dT          Frame time (unused).
  \param drawingRes  Number of segments the curve is drawn with.
*/
// 0x82B5F2B0
void DynCurve::Update(float dT, unsigned int drawingRes)
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    rw::math::vpu::Vector3 previousPoint = Math::Hermite::Evaluate(mCurveMat, rw::math::vpu::VecFloat(0.0f));
    rw::math::vpu::Vector3 point = previousPoint;
    const rw::math::vpu::Vector3 drawOffset(0.0f, 0.4f, 0.0f);

    for (unsigned int pointIndex = 1; pointIndex <= drawingRes; ++pointIndex)
    {
        const float param = (float)pointIndex / (float)drawingRes;
        point = Math::Hermite::Evaluate(mCurveMat, rw::math::vpu::VecFloat(param));
        debugOverlay.DrawLine3D(previousPoint + drawOffset, point + drawOffset, 1, xcore::tRGBA::kYellow, 1);
        previousPoint = point;
    }

    // The curve matrix rows are the start point, end point, start tangent and end tangent.
    debugOverlay.DrawLine3D(mCurveMat.GetX() + drawOffset, mCurveMat.GetX() + mCurveMat.GetZ() + drawOffset, 1, xcore::tRGBA::kRed, 1);
    debugOverlay.DrawLine3D(mCurveMat.GetY() + drawOffset, mCurveMat.GetY() + mCurveMat.GetW() + drawOffset, 1, xcore::tRGBA::kRed, 1);
}

/**
  \brief The point at a curve parameter.
  \param t  The parameter (0 to 1).
  \return   The point.
*/
// 0x82B5A710
rw::math::vpu::Vector3 DynCurve::CalculatePointFromParam(const rw::math::vpu::VecFloat &t) const
{
    return Math::Hermite::Evaluate(mCurveMat, t);
}

/**
  \brief The tangent at a curve parameter.
  \param t  The parameter (0 to 1).
  \return   The tangent.
*/
// 0x82B5A758
rw::math::vpu::Vector3 DynCurve::CalculateTangentFromParam(const rw::math::vpu::VecFloat &t) const
{
    return Math::Hermite::EvaluateTangent(mCurveMat, t);
}

/**
  \brief The point at an arc length along the curve.
  \param s  The arc length.
  \return   The point.
*/
// 0x82B6AB38
rw::math::vpu::Vector3 DynCurve::CalculatePointFromArcLength(const rw::math::vpu::VecFloat &s) const
{
    return Math::Hermite::Evaluate(mCurveMat, CalculateParamFromArcLength(s));
}

/**
  \brief The tangent at an arc length along the curve.
  \param s  The arc length.
  \return   The tangent.
*/
// 0x82B6ABA0
rw::math::vpu::Vector3 DynCurve::CalculateTangentFromArcLength(const rw::math::vpu::VecFloat &s) const
{
    return Math::Hermite::EvaluateTangent(mCurveMat, CalculateParamFromArcLength(s));
}

/**
  \brief The curve parameter at an arc length, interpolated linearly between the two entries of the arc length
         table (arc lengths at evenly spaced parameters) around it.
  \param arcLength  The arc length.
  \return           The parameter (1 at or past the end of the table).
*/
// 0x82B68800
rw::math::vpu::VecFloat DynCurve::CalculateParamFromArcLength(const rw::math::vpu::VecFloat &arcLength) const
{
    rw::math::vpu::VecFloat param(1.0f);

    const ArcLengthVector::const_iterator arcLengthsBegin = mParameterArcLengths.begin();
    const ArcLengthVector::const_iterator arcLengthsEnd = mParameterArcLengths.end();
    const ArcLengthVector::const_iterator upperArcLength = eastl::upper_bound(arcLengthsBegin, arcLengthsEnd, arcLength);

    if (upperArcLength != arcLengthsEnd)
    {
        const rw::math::vpu::VecFloat upperIndex((float)(upperArcLength - arcLengthsBegin));
        const rw::math::vpu::VecFloat segmentFraction = (arcLength - upperArcLength[-1]) / (upperArcLength[0] - upperArcLength[-1]);
        param = (upperIndex - 1.0f + segmentFraction) / rw::math::vpu::VecFloat((float)(mParameterArcLengths.size() - 1));
    }

    return param;
}

/**
  \brief Builds the arc length table: the arc length at the start of each of numParametricPoints evenly spaced
         parameter steps and at the end, each step measured as a straight line; sets mLength to the total.
  \param numParametricPoints  Number of parameter steps (at least 2, else nothing is built).
  \return                     The curve's length (0 when nothing was built).
*/
// 0x82B6F708
rw::math::vpu::VecFloat DynCurve::ParameterizeByArclength(int numParametricPoints)
{
    rw::math::vpu::VecFloat length(0.0f);

    if (numParametricPoints >= 2)
    {
        // Vector4 points: the binary measures each step with the four-component magnitude (vmsum4fp).
        rw::math::vpu::Vector4 previousPoint = mCurveMat.GetX();
        rw::math::vpu::Vector4 point = previousPoint;
        mLength = 0.0f;
        mParameterArcLengths.clear();

        for (int pointIndex = 1; pointIndex <= numParametricPoints; ++pointIndex)
        {
            mParameterArcLengths.push_back(mLength);
            const float t = (float)pointIndex / (float)numParametricPoints;
            point = Math::Hermite::Evaluate(mCurveMat, rw::math::vpu::VecFloat(t));
            mLength += rw::math::vpu::Magnitude(point - previousPoint);
            previousPoint = point;
        }

        mParameterArcLengths.push_back(mLength);
        length = mLength;
    }

    return length;
}

/**
  \brief Sets the curve matrix.
  \param fromPoint    Start point.
  \param fromTangent  Start tangent.
  \param toPoint      End point.
  \param toTangent    End tangent.
*/
// 0x82B5C8A0
void DynCurve::SetParams(const rw::math::vpu::Vector3 &fromPoint, const rw::math::vpu::Vector3 &fromTangent, const rw::math::vpu::Vector3 &toPoint, const rw::math::vpu::Vector3 &toTangent)
{
    mCurveMat.xAxis = fromPoint;
    mCurveMat.yAxis = toPoint;
    mCurveMat.zAxis = fromTangent;
    mCurveMat.wAxis = toTangent;
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
