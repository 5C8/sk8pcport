// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Boardslide: the grind state of a boardslide (the deck slides on the rail).

#ifndef PHYSICS_STATES_GRIND_BOARDSLIDE_H
#define PHYSICS_STATES_GRIND_BOARDSLIDE_H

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

/// Grind state of a boardslide: orients the deck to the rail normal and applies the wipeout impulse.
class PhysState_Grind_Boardslide : public PhysState_Grind_Common
{
    rw::math::vpu::Vector3 mWipeoutImpulse;
    bool mApplyWipeoutImpulse;
    bool mPreparingToJump;

public:
    PhysState_Grind_Boardslide(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindJumper *grindJumper)
        : PhysState_Grind_Common(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector, grindJumper)
    {
    }

    virtual void Enter();

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_GRIND_BOARDSLIDE;
    }

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

private:
    virtual bool UserTriggeredExit() const;

    virtual float GetGeometrySideJumpScalar() const;

    virtual float GetVerticalJump() const;

    virtual void Update_Contact();

    virtual void Update_InvoluntaryExit();

    virtual const char *GetTypeString(eGrindSubstate substate) const;

    void ApplyTranslation();

    void OrientBoardToNormal();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_GRIND_BOARDSLIDE_H
