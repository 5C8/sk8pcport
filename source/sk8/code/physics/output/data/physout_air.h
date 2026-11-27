// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Air: physics output of the air state (jump and trajectory data).

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_AIR_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_AIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/phystypes_trajectory.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the air state (384 bytes): the predicted jump trajectory (apex, collision position,
/// normal, time and speed, start and current position, target heading), the jump (velocity change, height,
/// times in the air and to the apex, landing normal, body spin speed, centre of mass heights) and the
/// air state flags (at apex, preparing or starting to jump, flipping, targeting a grind or wall ride).
/// Get/Set accessors for every member; Reset restores the defaults.
struct PhysOut_Air
{
private:
    rw::math::vpu::Vector3 mTrajApex;
    rw::math::vpu::Vector3 mTrajCollPosition;
    rw::math::vpu::Vector3 mTrajCollNormal;
    rw::math::vpu::Vector3 mTrajStartPosition;
    rw::math::vpu::Vector3 mTrajCurrentPos;
    rw::math::vpu::Vector3 mTrajTargetHeading;
    rw::math::vpu::Vector3 mTrajectoryOffset;
    rw::math::vpu::Vector3 mJumpDV;
    rw::math::vpu::Vector3 mStateIntendedJumpVel;
    rw::math::vpu::Vector3 mLandingNormal;
    float mTimeInKnownAir;
    float mTrajTotalTime;
    float mTrajCollisionTime;
    float mTrajCollisionSpeed;
    float mTimeSinceWheelsTouching;
    float mTotalTimeToApex;
    float mJumpHeight;
    float mBodySpinSpeed;
    int mTrajIndex;
    tTrajectory mTrajectoryStruct;
    float mHeightOfCOM[25];
    bool mIsAtApex;
    bool mIsTrajValid;
    bool mIsSkateboardAirborne;
    bool mIsPreparingToJump;
    bool mIsStartingToJump;
    bool mIsFlipping;
    bool mStateTriggeredJump;
    bool mIsTargetingGrind;
    bool mIsTargetingWallRide;
    bool mIsFrontFlipping;

public:
    const rw::math::vpu::Vector3 &GetTrajApex() const;

    const rw::math::vpu::Vector3 &GetTrajCollPosition() const;

    const rw::math::vpu::Vector3 &GetTrajCollNormal() const;

    const rw::math::vpu::Vector3 &GetTrajStartPosition() const;

    const rw::math::vpu::Vector3 &GetTrajCurrentPos() const;

    const rw::math::vpu::Vector3 &GetTrajTargetHeading() const;

    const rw::math::vpu::Vector3 &GetTrajectoryOffset() const;

    const rw::math::vpu::Vector3 &GetJumpDV() const;

    const rw::math::vpu::Vector3 &GetStateIntendedJumpVel() const;

    const rw::math::vpu::Vector3 &GetLandingNormal() const;

    const float &GetTimeInKnownAir() const;

    const float &GetTrajTotalTime() const;

    const float &GetTrajCollisionTime() const;

    const float &GetTrajCollisionSpeed() const;

    const float &GetTimeSinceWheelsTouching() const;

    const float &GetTotalTimeToApex() const;

    const float &GetJumpHeight() const;

    const float &GetBodySpinSpeed() const;

    const int &GetTrajIndex() const;

    const tTrajectory &GetTrajectoryStruct() const;

    const bool GetIsAtApex() const;

    const bool GetIsTrajValid() const;

    const bool GetIsSkateboardAirborne() const;

    const bool GetIsPreparingToJump() const;

    const bool GetIsStartingToJump() const;

    const bool GetIsFlipping() const;

    const bool GetStateTriggeredJump() const;

    const bool GetIsTargetingGrind() const;

    const bool GetIsTargetingWallRide() const;

    const bool GetIsFrontFlipping() const;

    const float &GetHeightOfCOM(unsigned int i) const;

    tTrajectory &ManageTrajectoryStruct();

    void SetTrajApex(const rw::math::vpu::Vector3 &val);

    void SetTrajCollPosition(const rw::math::vpu::Vector3 &val);

    void SetTrajCollNormal(const rw::math::vpu::Vector3 &val);

    void SetTrajStartPosition(const rw::math::vpu::Vector3 &val);

    void SetTrajCurrentPos(const rw::math::vpu::Vector3 &val);

    void SetTrajTargetHeading(const rw::math::vpu::Vector3 &val);

    void SetTrajectoryOffset(const rw::math::vpu::Vector3 &val);

    void SetJumpDV(const rw::math::vpu::Vector3 &val);

    void SetStateIntendedJumpVel(const rw::math::vpu::Vector3 &val);

    void SetLandingNormal(const rw::math::vpu::Vector3 &val);

    void SetTimeInKnownAir(const float &val);

    void SetTrajTotalTime(const float &val);

    void SetTrajCollisionTime(const float &val);

    void SetTrajCollisionSpeed(const float &val);

    void SetTimeSinceWheelsTouching(const float &val);

    void SetTotalTimeToApex(const float &val);

    void SetJumpHeight(const float &val);

    void SetBodySpinSpeed(const float &val);

    void SetTrajIndex(const int &val);

    void SetIsAtApex(const bool &val);

    void SetIsTrajValid(const bool &val);

    void SetIsSkateboardAirborne(const bool &val);

    void SetIsPreparingToJump(const bool &val);

    void SetIsStartingToJump(const bool &val);

    void SetIsFlipping(const bool &val);

    void SetStateTriggeredJump(const bool &val);

    void SetIsTargetingGrind(const bool &val);

    void SetIsTargetingWallRide(const bool &val);

    void SetIsFrontFlipping(const bool &val);

    void SetTrajectoryStruct(const tTrajectory &val);

    void SetHeightOfCOM(unsigned int i, const float &val);

    PhysOut_Air();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Air
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Vector3, TrajApex, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, TrajCollPosition, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, TrajCollNormal, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, TrajStartPosition, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, TrajCurrentPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, TrajTargetHeading, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, TrajectoryOffset, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, JumpDV, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, StateIntendedJumpVel, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, LandingNormal, rw::math::vpu::GetVector3_YAxis()) \
    X(float, TimeInKnownAir, 0.0f) \
    X(float, TrajTotalTime, 0.0f) \
    X(float, TrajCollisionTime, 0.0f) \
    X(float, TrajCollisionSpeed, 0.0f) \
    X(float, TimeSinceWheelsTouching, 0.0f) \
    X(float, TotalTimeToApex, 0.0f) \
    X(float, JumpHeight, 0.0f) \
    X(float, BodySpinSpeed, 0.0f) \
    X(int, TrajIndex, 0)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsAtApex, false) \
    X(bool, IsTrajValid, false) \
    X(bool, IsSkateboardAirborne, false) \
    X(bool, IsPreparingToJump, false) \
    X(bool, IsStartingToJump, false) \
    X(bool, IsFlipping, false) \
    X(bool, StateTriggeredJump, false) \
    X(bool, IsTargetingGrind, false) \
    X(bool, IsTargetingWallRide, false) \
    X(bool, IsFrontFlipping, false)
#define PHYSOUT_STRUCTS(X) \
    X(tTrajectory, TrajectoryStruct, PHYSOUT_CALL_RESET)
#define PHYSOUT_ARRAYS(X) \
    X(float, HeightOfCOM, unsigned int, 25, 0.0f)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_AIR_H
