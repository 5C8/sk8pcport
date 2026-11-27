// (c) Electronic Arts. All Rights Reserved.
/// \file
/// RAIN::Segment: one segment of a living world road (pegasus segment data, normal, centre curve).
#ifndef LIVINGWORLD_RAIN_SEGMENT_H
#define LIVINGWORLD_RAIN_SEGMENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "curve.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// One segment of a RAIN road: its pegasus segment data, normal and centre curve.
class Segment
{
    rw::math::vpu::Vector3 mNormal;
    pegasus::tRAINRoadSegment *mpPegasusRoadSegment;
    Curve mCurve;

public:
    Segment(pegasus::tRAINRoadSegment *pPegasusRoadSegment);

    virtual ~Segment();

    void Init();

    void Deinit();

    void Update(float dT);

    const rw::math::vpu::Vector3 &GetCornerPos(int index) const
    {
        return mpPegasusRoadSegment->m_Vertices[index];
    }

    const rw::math::vpu::Vector3 &GetCornerTangent(int index) const
    {
        return mpPegasusRoadSegment->m_Tangents[index];
    }

    float GetAggregateLength() const
    {
        return mpPegasusRoadSegment->m_fAggregateLength;
    }

    rw::math::vpu::Vector3 GetNormal() const
    {
        return mNormal;
    }

    float EvaluateOnCurveDistance(float fullDistance) const;

    rw::math::vpu::Matrix44Affine EvaluateTransform(float onCurveDistance, float widthDistance) const;

    rw::math::vpu::Vector3 EvaluatePosition(float onCurveDistance, float widthDistance) const;

    rw::math::vpu::Vector3 EvaluateTangent(float onCurveDistance, float widthDistance) const;

    rw::math::vpu::Vector3 EvaluateBinormal(float onCurveDistance) const;

    const Curve &GetCurve() const
    {
        return mCurve;
    }

    Curve &GetCurve()
    {
        return mCurve;
    }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_SEGMENT_H
