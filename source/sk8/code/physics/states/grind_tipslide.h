// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Tipslide: the tipslide grind physics state.

#ifndef PHYSICS_STATES_GRIND_TIPSLIDE_H
#define PHYSICS_STATES_GRIND_TIPSLIDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "grind_common.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Reckoning;
class Skateboard;
class Skeleton;
class TrajectorySelector;
class Wipeout;

/// The tipslide grind state: orients the board to the tipslide tilt, nudges it for stability and handles its contact, jump and involuntary exit.
class PhysState_Grind_Tipslide : public PhysState_Grind_Common
{
public:
    PhysState_Grind_Tipslide(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindJumper *grindJumper)
        : PhysState_Grind_Common(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector, grindJumper)
    {
    }

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_GRIND_TIPSLIDE;
    }

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    static float GetTipslideTiltRad();

private:
    virtual float GetVerticalJump() const;

    virtual float GetGeometrySideJumpScalar() const;

    virtual void Update_Contact();

    virtual void Update_InvoluntaryExit();

    virtual const char *GetTypeString(eGrindSubstate substate) const;

    void OrientBoard();

    void ApplyStabilityNudge();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_GRIND_TIPSLIDE_H
