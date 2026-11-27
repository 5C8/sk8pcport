// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindBalance: the skater's balance on a grind (grind normal, target up vector, exit lean).

#ifndef PHYSICS_SYSTEMS_GRINDBALANCE_H
#define PHYSICS_SYSTEMS_GRINDBALANCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

struct GrindInvestigation;
class Island;
struct ProcessedPhysIn;

/// Balance on a grind: smooths the grind normal and the skater's target up vector, leans the skater off a droppable
/// grind (ledge, tip slide) after a while, and asks for an automatic exit when the lean gets too far.
class GrindBalance
{
    ProcessedPhysIn *mProcessedPhysIn;
    float mTimeInDroppableGrind;
    float mExitTiltAngleDeg;
    float mExitStartTime;
    int mNonGrindFrames;
    rw::math::vpu::Vector3 mGrindNormal;
    rw::math::vpu::Vector3 mHighSideDir;

public:
    GrindBalance(ProcessedPhysIn *processedPhysIn);

    void Update(GrindInvestigation *grindInvestigation_outArg, Island &physicsIsland);

    float GetExitLeanAngleDeg() const
    {
        return mExitTiltAngleDeg;
    }

    rw::math::vpu::Vector3 GetExitLeanHighSideDir() const
    {
        return mHighSideDir;
    }

private:
    void UpdateTargetUpVector(GrindInvestigation *grindInvestigation_outArg);

    void UpdateExitLean(GrindInvestigation *grindInvestigation_outArg);

    void UpdateForceExit(GrindInvestigation *grindInvestigation_outArg, Island &physicsIsland);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDBALANCE_H
