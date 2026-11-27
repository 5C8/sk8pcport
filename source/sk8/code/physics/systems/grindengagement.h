// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindEngagement: how the skater engages a grind.

#ifndef PHYSICS_SYSTEMS_GRINDENGAGEMENT_H
#define PHYSICS_SYSTEMS_GRINDENGAGEMENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physicswipeout.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

struct GrindInvestigation;
struct ProcessedPhysIn;

/// Decides how the skater engages a grind (12 bytes). Update clears the impact speed, considers grabbing a tipslide
/// (ConsiderGrabbingTipslide) and, while the grind is still possible, works out the engagement velocity change
/// (DecideEngagement, using the per grind type engagement variables) and measures the impact (MeasureImpact). The checks
/// CheckForOffBalance and DropCondition (balance and deck speed below kMaxDropInSpeed) can rule the grind out, and Wipeout
/// starts a wipeout of the given type. GetMaxDropInSpeed returns the variable kMaxDropInSpeed.
class GrindEngagement
{
    ProcessedPhysIn *mProcessedPhysIn;
    Wipeout *mWipeout;
    int mTipslideGrabTimer;

public:
    GrindEngagement(ProcessedPhysIn *processedPhysIn, Wipeout *wipeout);

    void Update(GrindInvestigation *grindInvestigation_outArg);

    static float GetMaxDropInSpeed();

private:
    bool CheckForOffBalance(const GrindInvestigation *grindInvestigation_outArg) const;

    rw::math::vpu::Vector3 DecideEngagement(GrindInvestigation *grindInvestigation_outArg);

    void MeasureImpact(GrindInvestigation *grindInvestigation_outArg, const rw::math::vpu::Vector3 &engagementDV);

    bool DropCondition() const;

    void ConsiderGrabbingTipslide(GrindInvestigation *grindInvestigation_outArg);

    void Wipeout(GrindInvestigation *grindInvestigation_outArg, Wipeout::WipeoutType wipeoutType);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDENGAGEMENT_H
