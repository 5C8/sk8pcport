// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Camera: the camera conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_PHYSOUTCAMCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_PHYSOUTCAMCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

/// Conditioner for the camera data of the PhysOut; Update and Reset are empty in this build.
class PhysOutConditioner_Camera : public IPhysOutConditioner
{
public:
    PhysOutConditioner_Camera(PhysOut *physOut);

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_PHYSOUTCAMCONDITIONER_H
