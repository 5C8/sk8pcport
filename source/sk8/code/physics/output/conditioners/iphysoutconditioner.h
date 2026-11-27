// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::IPhysOutConditioner: base of the physics output conditioners.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_IPHYSOUTCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_IPHYSOUTCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct PhysOutConditionerExternalInput;

/// Base of the physics output conditioners (anim, audio, camera, grind, intents, mission, path
/// recording, physics, scoring): each one derives its part of a skater's PhysOut from the physics
/// results every update (Update, with the external input) and can be reset.
class IPhysOutConditioner
{
    PhysOut *mPhysOut;

public:
    // 0x82D50C58
    IPhysOutConditioner(PhysOut *physOut)
    : mPhysOut(physOut)
    {
    }

    // 0x82D50C78
    virtual ~IPhysOutConditioner()
    {
    }

    virtual void Update(const PhysOutConditionerExternalInput &) = 0;

    virtual void Reset() = 0;

    // 0x82D50CA0
    PhysOut *GetPhysOut()
    {
        return mPhysOut;
    }

    // 0x82D50C90
    const PhysOut *GetPhysOut() const
    {
        return mPhysOut;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_IPHYSOUTCONDITIONER_H
