// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_GameCam: the game camera conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_CAMCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_CAMCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"
#include "physics/physdata.h"
#include "physics/tools/popsmoother.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

/// Conditioner for the game camera: Update runs UpdateGrindTarget, which smooths the grind position with a PopSmoother
/// (restarted when a grind begins or its type or primitive midpoint changes).
class PhysOutConditioner_GameCam : public IPhysOutConditioner
{
    Sk8::PopSmoother<rw::math::vpu::Vector3> mGrindPosSmoother;
    float mLastPrimitiveMidpointX;
    float mLastPrimitiveMidpointY;
    float mLastPrimitiveMidpointZ;
    eGrindType mLastGrindType;
    bool mWasGrinding;

public:
    PhysOutConditioner_GameCam(PhysOut *physOut);

    virtual void Update(const PhysOutConditionerExternalInput &);

    virtual void Reset();

private:
    void UpdateGrindTarget();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_CAMCONDITIONER_H
