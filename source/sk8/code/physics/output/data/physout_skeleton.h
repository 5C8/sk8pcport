// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Skeleton: physics output of the skater skeleton.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_SKELETON_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_SKELETON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/math.h"
#include "rw/math/vpu/matrix44affine.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the skater skeleton: head, hips and foot positions, looks and velocities, torso
/// angular velocity, root matrix, lean and twist, the pump, absorption, ground normal, feet IK and deck
/// angle compressions, deck yaw and pitch, and flags (push abort, feet on deck, grabbing, wipeout over).
/// Get/Set accessors for every member; Reset restores the defaults.
struct PhysOut_Skeleton
{
private:
    rw::math::vpu::Vector3 mSkeletonHeadLook;
    rw::math::vpu::Vector3 mSkeletonHeadPos;
    rw::math::vpu::Vector3 mSkeletonHipsLook;
    rw::math::vpu::Vector3 mSkeletonHipsPos;
    rw::math::vpu::Vector3 mSkeletonFootLeftPos;
    rw::math::vpu::Vector3 mSkeletonFootRightPos;
    rw::math::vpu::Vector3 mSkeletonHipsVel;
    rw::math::vpu::Vector3 mSkeletonFootLVelDeckSpace;
    rw::math::vpu::Vector3 mSkeletonFootRVelDeckSpace;
    rw::math::vpu::Vector3 mSkeletonFootRightLook;
    rw::math::vpu::Vector3 mSkeletonFootLeftLook;
    rw::math::vpu::Vector3 mSkeletonTorsoAngularVel;
    rw::math::vpu::Vector3 mSkeletonTorsoAngularVelDelta;
    rw::math::vpu::Matrix44Affine mSkeletonRootMatrix;
    float mSkeletonLean;
    float mSkeletonTwist;
    float mShoulderTwist;
    float mSkeletonTimeToLand;
    float mPumpingCompression;
    float mAbsorptionCompression;
    float mGroundNormalCompression;
    float mFeetIKCompression;
    float mGroundNormalMinCrouch;
    float mDeckAngleCompression;
    float mSkeletonDeckYaw;
    float mSkeletonDeckPitch;
    float mTimeInWipeoutOver;
    bool mAbortPush;
    bool mSkateboardDontPush;
    bool mTellAnimDontPushOrBrake;
    bool mIsWipeoutOver;
    bool mIsLeftFootOnDeck;
    bool mIsRightFootOnDeck;
    bool mIsGrabbingLeft;
    bool mIsGrabbingRight;

public:
    const rw::math::vpu::Vector3 &GetSkeletonHeadLook() const;

    const rw::math::vpu::Vector3 &GetSkeletonHeadPos() const;

    const rw::math::vpu::Vector3 &GetSkeletonHipsLook() const;

    const rw::math::vpu::Vector3 &GetSkeletonHipsPos() const;

    const rw::math::vpu::Vector3 &GetSkeletonFootLeftPos() const;

    const rw::math::vpu::Vector3 &GetSkeletonFootRightPos() const;

    const rw::math::vpu::Vector3 &GetSkeletonHipsVel() const;

    const rw::math::vpu::Vector3 &GetSkeletonFootLVelDeckSpace() const;

    const rw::math::vpu::Vector3 &GetSkeletonFootRVelDeckSpace() const;

    const rw::math::vpu::Vector3 &GetSkeletonFootRightLook() const;

    const rw::math::vpu::Vector3 &GetSkeletonFootLeftLook() const;

    const rw::math::vpu::Vector3 &GetSkeletonTorsoAngularVel() const;

    const rw::math::vpu::Vector3 &GetSkeletonTorsoAngularVelDelta() const;

    const rw::math::vpu::Matrix44Affine &GetSkeletonRootMatrix() const;

    const float &GetSkeletonLean() const;

    const float &GetSkeletonTwist() const;

    const float &GetShoulderTwist() const;

    const float &GetSkeletonTimeToLand() const;

    const float &GetPumpingCompression() const;

    const float &GetAbsorptionCompression() const;

    const float &GetGroundNormalCompression() const;

    const float &GetFeetIKCompression() const;

    const float &GetGroundNormalMinCrouch() const;

    const float &GetDeckAngleCompression() const;

    const float &GetSkeletonDeckYaw() const;

    const float &GetSkeletonDeckPitch() const;

    const float &GetTimeInWipeoutOver() const;

    const bool GetAbortPush() const;

    const bool GetSkateboardDontPush() const;

    const bool GetTellAnimDontPushOrBrake() const;

    const bool GetIsWipeoutOver() const;

    const bool GetIsLeftFootOnDeck() const;

    const bool GetIsRightFootOnDeck() const;

    const bool GetIsGrabbingLeft() const;

    const bool GetIsGrabbingRight() const;

    void SetSkeletonHeadLook(const rw::math::vpu::Vector3 &val);

    void SetSkeletonHeadPos(const rw::math::vpu::Vector3 &val);

    void SetSkeletonHipsLook(const rw::math::vpu::Vector3 &val);

    void SetSkeletonHipsPos(const rw::math::vpu::Vector3 &val);

    void SetSkeletonFootLeftPos(const rw::math::vpu::Vector3 &val);

    void SetSkeletonFootRightPos(const rw::math::vpu::Vector3 &val);

    void SetSkeletonHipsVel(const rw::math::vpu::Vector3 &val);

    void SetSkeletonFootLVelDeckSpace(const rw::math::vpu::Vector3 &val);

    void SetSkeletonFootRVelDeckSpace(const rw::math::vpu::Vector3 &val);

    void SetSkeletonFootRightLook(const rw::math::vpu::Vector3 &val);

    void SetSkeletonFootLeftLook(const rw::math::vpu::Vector3 &val);

    void SetSkeletonTorsoAngularVel(const rw::math::vpu::Vector3 &val);

    void SetSkeletonTorsoAngularVelDelta(const rw::math::vpu::Vector3 &val);

    void SetSkeletonRootMatrix(const rw::math::vpu::Matrix44Affine &val);

    void SetSkeletonLean(const float &val);

    void SetSkeletonTwist(const float &val);

    void SetShoulderTwist(const float &val);

    void SetSkeletonTimeToLand(const float &);

    void SetPumpingCompression(const float &val);

    void SetAbsorptionCompression(const float &val);

    void SetGroundNormalCompression(const float &val);

    void SetFeetIKCompression(const float &val);

    void SetGroundNormalMinCrouch(const float &val);

    void SetDeckAngleCompression(const float &val);

    void SetSkeletonDeckYaw(const float &val);

    void SetSkeletonDeckPitch(const float &val);

    void SetTimeInWipeoutOver(const float &val);

    void SetAbortPush(const bool &val);

    void SetSkateboardDontPush(const bool &val);

    void SetTellAnimDontPushOrBrake(const bool &val);

    void SetIsWipeoutOver(const bool &val);

    void SetIsLeftFootOnDeck(const bool &val);

    void SetIsRightFootOnDeck(const bool &val);

    void SetIsGrabbingLeft(const bool &val);

    void SetIsGrabbingRight(const bool &val);

    PhysOut_Skeleton();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Skeleton
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Vector3, SkeletonHeadLook, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonHeadPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonHipsLook, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonHipsPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonFootLeftPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonFootRightPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonHipsVel, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonFootLVelDeckSpace, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonFootRVelDeckSpace, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonFootRightLook, rw::math::vpu::GetVector3_XAxis()) \
    X(rw::math::vpu::Vector3, SkeletonFootLeftLook, rw::math::vpu::GetVector3_XAxis()) \
    X(rw::math::vpu::Vector3, SkeletonTorsoAngularVel, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, SkeletonTorsoAngularVelDelta, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Matrix44Affine, SkeletonRootMatrix, rw::math::vpu::GetMatrix44Affine_Identity()) \
    X(float, SkeletonLean, 0.0f) \
    X(float, SkeletonTwist, 0.0f) \
    X(float, ShoulderTwist, 0.0f) \
    X(float, SkeletonTimeToLand, 0.0f) \
    X(float, PumpingCompression, 0.0f) \
    X(float, AbsorptionCompression, 0.0f) \
    X(float, GroundNormalCompression, 0.0f) \
    X(float, FeetIKCompression, 0.0f) \
    X(float, GroundNormalMinCrouch, 0.0f) \
    X(float, DeckAngleCompression, 0.0f) \
    X(float, SkeletonDeckYaw, 0.0f) \
    X(float, SkeletonDeckPitch, 0.0f) \
    X(float, TimeInWipeoutOver, 0.0f)
#define PHYSOUT_BOOLS(X) \
    X(bool, AbortPush, false) \
    X(bool, SkateboardDontPush, false) \
    X(bool, TellAnimDontPushOrBrake, false) \
    X(bool, IsWipeoutOver, false) \
    X(bool, IsLeftFootOnDeck, false) \
    X(bool, IsRightFootOnDeck, false) \
    X(bool, IsGrabbingLeft, false) \
    X(bool, IsGrabbingRight, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_SKELETON_H
