// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_MissionSystem: the mission system conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_MISSIONCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_MISSIONCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

/// Conditioner for the mission system data of the PhysOut; Update, Reset and UpdateTutorial are empty in this build.
class PhysOutConditioner_MissionSystem : public IPhysOutConditioner
{
public:
    PhysOutConditioner_MissionSystem(PhysOut *physOut);

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();

private:
    void UpdateTutorial();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_MISSIONCONDITIONER_H
