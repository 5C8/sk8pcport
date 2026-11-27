// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::HeadTracking: makes the skater's head look at a target position.

#ifndef PHYSICS_SYSTEMS_HEADTRACKING_H
#define PHYSICS_SYSTEMS_HEADTRACKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/physics_headtracking.h"
#include "physics/physicspidfilter.h"

namespace Sk8 {

class SyncLog;

namespace Physics {

/// Skater head look-at: Update turns the target position set with SetTarget into Euler angles that a PID
/// filter (gains from the physics_headtracking attributes) eases toward, and writes the result into the head
/// transform; GetSyncLog records the state for the sync log.
class HeadTracking
{
    Attrib::Gen::physics_headtracking mAttribs;
    PIDFilter<rw::math::vpu::Vector3> mEulerHeadRotFilter;
    rw::math::vpu::Vector3 mTargetPos;
    rw::math::vpu::Vector3 mEulerRot;
    rw::math::vpu::Vector3 mEulerRotVel;
    bool mValidTarget;

public:
    HeadTracking();

    void Reset();

    void SetTarget(rw::math::vpu::Vector3 target);

    void Update(const rw::math::vpu::Matrix44Affine &worldToAnim, rw::math::vpu::Matrix44Affine &headTransform);

    void GetSyncLog(Sk8::SyncLog &log) const;
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_HEADTRACKING_H
