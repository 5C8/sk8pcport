// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutModule_Juice: the physics output module that reports the local player's events to Juice.

#ifndef PHYSICS_OUTPUT_MODULES_JUICEPHYS_H
#define PHYSICS_OUTPUT_MODULES_JUICEPHYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

struct PhysOut_Scoring;

/// Physics output module (80 bytes) that sends the local player's gameplay events to Juice hooks (channels Player_Physics,
/// WorldMap, BE-Gameplay and BE-Scoring): tricks landed or wiped out, the line score range reached ("Line Score lt 100 gt 0
/// Achieved" up to "Line Score gt 5000 Achieved"), the number of tricks of a completed sequence, wipeout information
/// (landing force, duration, initial position and velocity), jump apexes, and grind start, success and wipeout.
/// GetLineDataCompletedMultiplier returns 1.0, 1.5, 2.0, 2.5 or 3.0 from the multiplier of the completed (or else the
/// current) line event of the scoring output.
class PhysOutModule_Juice : public IPhysOutModule
{
    float mWipeoutLandingForce;
    float mWipeoutDuration;
    bool mLocalPlayerHasWipedOut;
    rw::math::vpu::Vector3 mInitWipeoutPos;
    rw::math::vpu::Vector3 mInitWipeoutVelocity;
    rw::math::vpu::Vector3 mInitGrindPos;
    bool mIsGrindStart;

public:
    PhysOutModule_Juice();

    virtual ~PhysOutModule_Juice();

    virtual void Update(Sk8::SimulationFlags updateMask);

    float GetLineDataCompletedMultiplier(const PhysOut_Scoring *pPhysOutScoring);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_JUICEPHYS_H
