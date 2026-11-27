// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_5050: the 50-50 grind physics state.

#ifndef PHYSICS_STATES_GRIND_5050_H
#define PHYSICS_STATES_GRIND_5050_H

#if defined _MSC_VER
    #pragma once
#endif

#include "grind_common.h"

namespace Sk8 {
namespace Physics {

class GrindJumper;
struct PhysOut;
struct ProcessedPhysIn;
class Reckoning;
class Skateboard;
class Skeleton;
class TrajectorySelector;
class Wipeout;

/// The 50-50 grind physics state: orients the board for the grind and handles its contact and involuntary exit.
class PhysState_Grind_5050 : public PhysState_Grind_Common
{
public:
    // 0x82D0BE40
    PhysState_Grind_5050(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindJumper *grindJumper)
        : PhysState_Grind_Common(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector, grindJumper)
    {
    }

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_GRIND_5050;
    }

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

private:
    virtual float GetGeometrySideJumpScalar() const;

    virtual void Update_Contact();

    virtual void Update_InvoluntaryExit();

    virtual const char *GetTypeString(eGrindSubstate substate) const;

    void OrientBoard();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_GRIND_5050_H
