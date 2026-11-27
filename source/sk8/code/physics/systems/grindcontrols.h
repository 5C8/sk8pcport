// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindControls: the truck grind controls of the skater.

#ifndef PHYSICS_SYSTEMS_GRINDCONTROLS_H
#define PHYSICS_SYSTEMS_GRINDCONTROLS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

struct GrindInvestigation;
struct ProcessedPhysIn;

/// Turns the right analog stick of the processed physics input (and the skateboard orientation) into the truck grind
/// controls mTruckGrindControlLR and mTruckGrindControlUD for the grind being investigated (12 bytes); Update forwards to
/// UpdateControls, which uses the tuning variables kTruckGrindControlSmoothness, kDeckControlLRDeadzone and the like.
class GrindControls
{
    ProcessedPhysIn *mProcessedPhysIn;
    float mTruckGrindControlLR;
    float mTruckGrindControlUD;

public:
    GrindControls(ProcessedPhysIn *processedPhysIn);

    void Update(GrindInvestigation *grindInvestigation_outArg);

private:
    void UpdateControls(GrindInvestigation *grindInvestigation_outArg);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDCONTROLS_H
