// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Backslash: the backslash grind physics state.

#ifndef PHYSICS_STATES_GRIND_BACKSLASH_H
#define PHYSICS_STATES_GRIND_BACKSLASH_H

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

/// The backslash grind state: orients the board to the backslash tilt and handles its contact and involuntary exit.
class PhysState_Grind_Backslash : public PhysState_Grind_Common
{
public:
    PhysState_Grind_Backslash(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindJumper *grindJumper)
        : PhysState_Grind_Common(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector, grindJumper)
    {
    }

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_GRIND_BACKSLASH;
    }

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    static float GetBackslashTiltRad();

private:
    virtual float GetGeometrySideJumpScalar() const;

    virtual void Update_Contact();

    virtual void Update_InvoluntaryExit();

    virtual const char *GetTypeString(eGrindSubstate substate) const;

    void OrientBoard();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_GRIND_BACKSLASH_H
