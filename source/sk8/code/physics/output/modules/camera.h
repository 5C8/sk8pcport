// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutModule_Camera: physics output module that feeds the skaters' camera player data.

#ifndef PHYSICS_OUTPUT_MODULES_CAMERA_H
#define PHYSICS_OUTPUT_MODULES_CAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"

namespace Sk8 {
namespace Physics {

/// Physics output module for the camera (4 bytes, vtable only). Update runs through the skaters of the SkaterManager
/// whose actor flags match the update mask and copies the physics state's wiping-out flag into bit 31 of the
/// actor's camera player data.
class PhysOutModule_Camera : public IPhysOutModule
{
public:
    virtual void Update(Sk8::SimulationFlags updateMask);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_CAMERA_H
