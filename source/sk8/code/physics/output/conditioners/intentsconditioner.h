// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Intents: the intents conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_INTENTSCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_INTENTSCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

/// Conditioner for the intents data of the PhysOut; Update and Reset are empty in this build.
class PhysOutConditioner_Intents : public IPhysOutConditioner
{
public:
    PhysOutConditioner_Intents(PhysOut *physOut);

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_INTENTSCONDITIONER_H
