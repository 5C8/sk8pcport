// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutModule_Particles: physics output module for particles.

#ifndef PHYSICS_OUTPUT_MODULES_PARTICLES_H
#define PHYSICS_OUTPUT_MODULES_PARTICLES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"

namespace Sk8 {
namespace Physics {

/// Physics output module for particles; its Update does nothing.
class PhysOutModule_Particles : public IPhysOutModule
{
public:
    virtual void Update(Sk8::SimulationFlags updateMask);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_PARTICLES_H
