// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GlobalMetrics: scoring measurements not tied to one trick (the takeoff normal).

#ifndef SCORE_SCORE2_NURSARY_GLOBALMETRICS_H
#define SCORE_SCORE2_NURSARY_GLOBALMETRICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

/// Scoring metrics shared by the trick collectors, read from the PhysOut each update: the normal of
/// the surface the skater is on (ground up vector or grind normal; the J axis otherwise), the takeoff normal.
class GlobalMetrics
{
    Sk8::Physics::PhysOut *mPhysOut;
    rw::math::vpu::Vector3 mTakeoffNormal;

public:
    GlobalMetrics(Sk8::Physics::PhysOut *physOut);

    ~GlobalMetrics();

    void Reset();

    void Update();

    // 0x82F8A5B0
    const rw::math::vpu::Vector3 &GetTakeoffNormal() const
    {
        return mTakeoffNormal;
    }

    void FillPhysOut();
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_GLOBALMETRICS_H
