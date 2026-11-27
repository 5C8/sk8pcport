// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_SkateboardMotion: physics output of the skateboard motion (velocities, speeds, wheels).

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_SKATEBOARDMOTION_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_SKATEBOARDMOTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the skateboard motion (288 bytes): teleport transform, deck angular velocity, velocity and
/// acceleration (also the empirical ones), surface velocity, speeds, speed wobble, deck tilt, pump potential,
/// heading adjust factor, push speed, wheel hardness, the linear velocity of each of the four wheels, and teleport,
/// flip and push flags. Get/Set accessors for every member; Reset (SetResetValues) restores the identity teleport
/// transform, zero vectors and scalars, a wheel hardness of 1 and cleared flags.
struct PhysOut_SkateboardMotion
{
private:
    rw::math::vpu::Matrix44Affine mTeleportTransform;
    rw::math::vpu::Vector3 mDeckAngularVelocity;
    rw::math::vpu::Vector3 mDeckVelocity;
    rw::math::vpu::Vector3 mSkateboardSurfaceVelocity;
    rw::math::vpu::Vector3 mDeckAcceleration;
    rw::math::vpu::Vector3 mEmpericalDeckAcceleration;
    rw::math::vpu::Vector3 mEmpericalDeckVelocity;
    float mDeckSpeed;
    float mSkateboardSurfaceSpeed;
    float mSkateboardZSpeed;
    float mSkateboardSurfaceVelAngle;
    float mSpeedWobbleEffect;
    float mSpeedWobbleTilt;
    float mDeckTilt;
    float mPumpPotential;
    float mHeadingAdjustFactor;
    float mAnimPushSpeed;
    float mWheelHardness;
    rw::math::vpu::Vector3 mWheelLinearVelocity[4];
    bool mDidTeleport;
    bool mSkateboardFlipped;
    bool mIsPushAccelerating;
    bool mIsPhysicallyPushing;
    bool mIsAtPushableSpeed;

public:
    const rw::math::vpu::Matrix44Affine &GetTeleportTransform() const;

    const rw::math::vpu::Vector3 &GetDeckAngularVelocity() const;

    const rw::math::vpu::Vector3 &GetDeckVelocity() const;

    const rw::math::vpu::Vector3 &GetSkateboardSurfaceVelocity() const;

    const rw::math::vpu::Vector3 &GetDeckAcceleration() const;

    const rw::math::vpu::Vector3 &GetEmpericalDeckAcceleration() const;

    const rw::math::vpu::Vector3 &GetEmpericalDeckVelocity() const;

    const float &GetDeckSpeed() const;

    const float &GetSkateboardSurfaceSpeed() const;

    const float &GetSkateboardZSpeed() const;

    const float &GetSkateboardSurfaceVelAngle() const;

    const float &GetSpeedWobbleEffect() const;

    const float &GetSpeedWobbleTilt() const;

    const float &GetDeckTilt() const;

    const float &GetPumpPotential() const;

    const float &GetHeadingAdjustFactor() const;

    const float &GetAnimPushSpeed() const;

    const float &GetWheelHardness() const;

    const bool GetDidTeleport() const;

    const bool GetSkateboardFlipped() const;

    const bool GetIsPushAccelerating() const;

    const bool GetIsPhysicallyPushing() const;

    const bool GetIsAtPushableSpeed() const;

    const rw::math::vpu::Vector3 &GetWheelLinearVelocity(eWheelIndex i) const;

    void SetTeleportTransform(const rw::math::vpu::Matrix44Affine &val);

    void SetDeckAngularVelocity(const rw::math::vpu::Vector3 &val);

    void SetDeckVelocity(const rw::math::vpu::Vector3 &val);

    void SetSkateboardSurfaceVelocity(const rw::math::vpu::Vector3 &val);

    void SetDeckAcceleration(const rw::math::vpu::Vector3 &val);

    void SetEmpericalDeckAcceleration(const rw::math::vpu::Vector3 &val);

    void SetEmpericalDeckVelocity(const rw::math::vpu::Vector3 &val);

    void SetDeckSpeed(const float &val);

    void SetSkateboardSurfaceSpeed(const float &val);

    void SetSkateboardZSpeed(const float &val);

    void SetSkateboardSurfaceVelAngle(const float &val);

    void SetSpeedWobbleEffect(const float &val);

    void SetSpeedWobbleTilt(const float &val);

    void SetDeckTilt(const float &val);

    void SetPumpPotential(const float &val);

    void SetHeadingAdjustFactor(const float &val);

    void SetAnimPushSpeed(const float &val);

    void SetWheelHardness(const float &val);

    void SetDidTeleport(const bool &val);

    void SetSkateboardFlipped(const bool &val);

    void SetIsPushAccelerating(const bool &val);

    void SetIsPhysicallyPushing(const bool &val);

    void SetIsAtPushableSpeed(const bool &val);

    void SetWheelLinearVelocity(eWheelIndex i, const rw::math::vpu::Vector3 &val);

    PhysOut_SkateboardMotion();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_SkateboardMotion
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Matrix44Affine, TeleportTransform, rw::math::vpu::GetMatrix44Affine_Identity()) \
    X(rw::math::vpu::Vector3, DeckAngularVelocity, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, DeckVelocity, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkateboardSurfaceVelocity, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, DeckAcceleration, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, EmpericalDeckAcceleration, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, EmpericalDeckVelocity, rw::math::vpu::GetVector3_Zero()) \
    X(float, DeckSpeed, 0.0f) \
    X(float, SkateboardSurfaceSpeed, 0.0f) \
    X(float, SkateboardZSpeed, 0.0f) \
    X(float, SkateboardSurfaceVelAngle, 0.0f) \
    X(float, SpeedWobbleEffect, 0.0f) \
    X(float, SpeedWobbleTilt, 0.0f) \
    X(float, DeckTilt, 0.0f) \
    X(float, PumpPotential, 0.0f) \
    X(float, HeadingAdjustFactor, 0.0f) \
    X(float, AnimPushSpeed, 0.0f) \
    X(float, WheelHardness, 1.0f)
#define PHYSOUT_BOOLS(X) \
    X(bool, DidTeleport, false) \
    X(bool, SkateboardFlipped, false) \
    X(bool, IsPushAccelerating, false) \
    X(bool, IsPhysicallyPushing, false) \
    X(bool, IsAtPushableSpeed, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X) \
    X(rw::math::vpu::Vector3, WheelLinearVelocity, eWheelIndex, WHEEL_NUM, rw::math::vpu::GetVector3_Zero())
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_SKATEBOARDMOTION_H
