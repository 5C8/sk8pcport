// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::IPhysOutModule: interface of the physics output modules.

#ifndef PHYSICS_OUTPUT_MODULES_IPHYSOUTMODULE_H
#define PHYSICS_OUTPUT_MODULES_IPHYSOUTMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"

namespace Sk8 {
namespace Physics {

/// Interface of the physics output modules (camera, audio, HUD, particles, stats keeper, mission and path recording
/// systems, ...), which pass the results of a physics step on to the rest of the game: Update gets the simulation
/// flags of the actors to update.
class IPhysOutModule
{
public:
    // 0x82D56238
    virtual ~IPhysOutModule()
    {
    }

    virtual void Update(Sk8::SimulationFlags updateMask) = 0;
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_IPHYSOUTMODULE_H
