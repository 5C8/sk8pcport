// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Audio: physics output read by the skater's audio (grinds, wheel landings, impacts).

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_AUDIO_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_AUDIO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physout_collision.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
namespace Sk8 {
namespace Physics {

/// Per-wheel landing of the board (20 bytes): impact strength and whether the wheel landed, for each
/// of the four wheels.
struct tWheelLanding
{
    float mImpactStrength[4];
    bool mLanded[4];

    // 0x82D59AE8
    tWheelLanding()
    {
        Init();
    }

    /**
      \brief Clears every wheel's impact strength and landed flag.
    */
    // 0x82D54EF0
    void Init()
    {
        for (int wheel = 0; wheel < WHEEL_NUM; ++wheel)
        {
            mImpactStrength[wheel] = 0.0f;
            mLanded[wheel] = false;
        }
    }

    // 0x82D54F38
    void Reset()
    {
    }
};

/// Physics output for the skater's audio (PhysOut_Audio): deck angular speed, wheel slide, jump
/// fraction, the grind (type, impact speed, surface), the averaged deck contact force, the current and
/// previous wheel landings and the averaged skeleton collisions, and the grinding / wiped out /
/// respawned flags. Get/Set accessors for every member; Reset restores the defaults.
struct PhysOut_Audio
{
private:
    rw::math::vpu::Vector3 mDeckLocalXYZAngularSpeed;
    float mWheelSlide;
    float mJumpFraction;
    eGrindType mGrindType;
    float mGrindImpactSpeed;
    float mAveragedDeckContactForce;
    pegasus::tAudioSurfaceType mGrindAudioSurfaceType;
    tWheelLanding mWheelLanding;
    tWheelLanding mPrevWheelLanding;
    SkeletonCollisionInfoAudio mAveragedSkeletonCollisionInfo;
    bool mIsGrinding;
    bool mJustWipedOut;
    bool mJustRespawned;

public:
    const rw::math::vpu::Vector3 &GetDeckLocalXYZAngularSpeed() const;

    const float &GetWheelSlide() const;

    const float &GetJumpFraction() const;

    const eGrindType &GetGrindType() const;

    const float &GetGrindImpactSpeed() const;

    const float &GetAveragedDeckContactForce() const;

    const pegasus::tAudioSurfaceType &GetGrindAudioSurfaceType() const;

    const tWheelLanding &GetWheelLanding() const;

    const tWheelLanding &GetPrevWheelLanding() const;

    const SkeletonCollisionInfoAudio &GetAveragedSkeletonCollisionInfo() const;

    const bool GetIsGrinding() const;

    const bool GetJustWipedOut() const;

    const bool GetJustRespawned() const;

    tWheelLanding &ManageWheelLanding();

    tWheelLanding &ManagePrevWheelLanding();

    SkeletonCollisionInfoAudio &ManageAveragedSkeletonCollisionInfo();

    void SetDeckLocalXYZAngularSpeed(const rw::math::vpu::Vector3 &val);

    void SetWheelSlide(const float &val);

    void SetJumpFraction(const float &val);

    void SetGrindType(const eGrindType &val);

    void SetGrindImpactSpeed(const float &val);

    void SetAveragedDeckContactForce(const float &val);

    void SetGrindAudioSurfaceType(const pegasus::tAudioSurfaceType &val);

    void SetIsGrinding(const bool &val);

    void SetJustWipedOut(const bool &val);

    void SetJustRespawned(const bool &val);

    void SetWheelLanding(const tWheelLanding &val);

    void SetPrevWheelLanding(const tWheelLanding &val);

    void SetAveragedSkeletonCollisionInfo(const SkeletonCollisionInfoAudio &val);

    PhysOut_Audio();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Audio
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Vector3, DeckLocalXYZAngularSpeed, rw::math::vpu::GetVector3_Zero()) \
    X(float, WheelSlide, 0.0f) \
    X(float, JumpFraction, 0.0f) \
    X(eGrindType, GrindType, GRIND_TYPE_NONE) \
    X(float, GrindImpactSpeed, 0.0f) \
    X(float, AveragedDeckContactForce, 0.0f) \
    X(pegasus::tAudioSurfaceType, GrindAudioSurfaceType, pegasus::eAudioSurfaceType_Undefined)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsGrinding, false) \
    X(bool, JustWipedOut, false) \
    X(bool, JustRespawned, false)
#define PHYSOUT_STRUCTS(X) \
    X(tWheelLanding, WheelLanding, PHYSOUT_NO_RESET) \
    X(tWheelLanding, PrevWheelLanding, PHYSOUT_NO_RESET) \
    X(SkeletonCollisionInfoAudio, AveragedSkeletonCollisionInfo, PHYSOUT_CALL_RESET)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_AUDIO_H
