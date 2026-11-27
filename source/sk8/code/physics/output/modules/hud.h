// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_Hud: the physics output module that drives the HUD.

#ifndef PHYSICS_OUTPUT_MODULES_HUD_H
#define PHYSICS_OUTPUT_MODULES_HUD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "hud_tweakables.h"
#include "iphysoutmodule.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

class Scorable;

} // namespace Score

namespace Physics {

/// Physics output module that feeds the HUD: trick stats of newly scored tricks, spin and distance readouts.
class PhysOutModule_Hud : public IPhysOutModule
{
    HUDTweaks mScoringTweaks;
    bool mbActiveSpin;
    float mfCurrentDistance;

public:
    PhysOutModule_Hud()
        : mfCurrentDistance(0.0f)
    {
    }

    virtual void Update(Sk8::SimulationFlags updateMask);

private:
    void UpdateTrickStats(const Sk8::Score::Scorable &newTrickScorable);
};

void DebugDraw(const PhysOut *physOut);

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_HUD_H
