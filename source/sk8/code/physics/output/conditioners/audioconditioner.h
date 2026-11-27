// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Audio: the audio conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_AUDIOCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_AUDIOCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"
#include "physics/output/data/physout_collision.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

/// Conditioner that fills PhysOut::mAudio for the audio system each frame: wheel slide and landing, jump, angular
/// velocity, the grind (type, surface type, impact speed), the wipeout and respawn events and the averaged skeleton and
/// board collision info.
class PhysOutConditioner_Audio : public IPhysOutConditioner
{
    bool mWheelInContact[4];
    int mNumFramesInAir[4];
    rw::math::vpu::Vector3 mWheelVelocity[4];
    rw::math::vpu::Matrix44Affine mDeckTransform;
    rw::math::vpu::Vector3 mTorsoAngularVelocity;
    SkeletonCollisionInfoAudio skeletonCollisionInfo[4];
    int collisionInfoIndex;
    float boardCollisionInfo[4];
    int boardCollisionInfoIndex;
    float mLastGrindImpactSpeed;
    bool mIsWipingOut;
    eGrindType mGrindType;
    pegasus::tAudioSurfaceType mGrindAudioSurfaceType;

public:
    PhysOutConditioner_Audio(PhysOut *physOut);

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();

private:
    void UpdateWheelSlide();

    void UpdateWheelLanding();

    void UpdateJump();

    void UpdateAngularVelocity();

    void UpdateGrinds();

    void UpdateWipeoutStatus();

    void UpdateAveragedCollisionInfo();

    float GetMaxValueForPart(SkeletonCollisionPart part);

    void UpdateAveragedBoardCollisionInfo();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_AUDIOCONDITIONER_H
