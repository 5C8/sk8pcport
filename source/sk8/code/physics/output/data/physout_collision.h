// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Collision part of the physics output: board contacts (wheels, trucks, deck) and skeleton collision info.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_COLLISION_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_COLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "physics/skeleton/physicsskeletondata.h"
#include "pegasus/raindata.h"
#include "xcore/impl/assert.h"
#include "physics/skeleton/physicsskeletoncollision.h"
// (#line: the asserting accessors sit on the lines of the original header; their asserts report them.)

namespace Sk8 {
namespace Physics {

/// What the audio needs of the skeleton's collisions: per-part contact force, slide speed and
/// surface type, groin and face contact, vehicle and skater impacts.
struct SkeletonCollisionInfoAudio
{
private:
    friend class SkeletonCollision; // FillPhysOut_AudioCollisionInfo writes the per-part force, slide speed and surface
    float mContactForce[8];
    float mSlideSpeed[8];
    pegasus::tAudioSurfaceType mAudioSurfaceType[8];
    bool mIsGroinContact;
    bool mIsFaceContact;
    float mVehicleImpact;
    float mSkaterImpact;

public:
    /**
      \brief Clears the per-part contacts and the groin, face, vehicle and skater contacts.
    */
    // 0x82D51180
    void Reset()
    {
        for (int part = 0; part < NUM_SKELETON_COLLISION_PARTS; ++part)
        {
            mContactForce[part] = 0.0f;
            mSlideSpeed[part] = 0.0f;
            mAudioSurfaceType[part] = pegasus::eAudioSurfaceType_Undefined;
        }
        mIsGroinContact = false;
        mIsFaceContact = false;
        mVehicleImpact = 0.0f;
        mSkaterImpact = 0.0f;
    }

    // 0x82906F98
#line 69
    float GetSlideSpeed(SkeletonCollisionPart part) const
    {
        XCORE_ASSERT(part >= 0 && part < NUM_SKELETON_COLLISION_PARTS);
        return mSlideSpeed[part];
    }

    // 0x82907020
#line 76
    float GetContactForce(SkeletonCollisionPart part) const
    {
        XCORE_ASSERT(part >= 0 && part < NUM_SKELETON_COLLISION_PARTS);
        return mContactForce[part];
    }

    // 0x829070A8
#line 82
    pegasus::tAudioSurfaceType GetAudioSurfaceType(SkeletonCollisionPart part) const
    {
        XCORE_ASSERT(part >= 0 && part < NUM_SKELETON_COLLISION_PARTS);
        return mAudioSurfaceType[part];
    }

    // 0x82D511D8
    void SetContactForce(SkeletonCollisionPart part, float value)
    {
#line 89
        XCORE_ASSERT(part >= 0 && part < NUM_SKELETON_COLLISION_PARTS);
        mContactForce[part] = value;
    }

    // 0x82D0C498
    bool HasVehicleContact() const
    {
        return mVehicleImpact > 0.0f;
    }

    // 0x82907130
    bool IsGroinContact() const
    {
        return mIsGroinContact;
    }

    // 0x82907140
    bool IsFaceContact() const
    {
        return mIsFaceContact;
    }

    // 0x82907150
    float GetVehicleImpact() const
    {
        return mVehicleImpact;
    }

    // 0x82907160
    float GetSkaterImpact() const
    {
        return mSkaterImpact;
    }

    // 0x82D8C080
    void SetGroinContact(bool contact)
    {
        mIsGroinContact = contact;
    }

    // 0x82D8C090
    void SetFaceContact(bool contact)
    {
        mIsFaceContact = contact;
    }

    // 0x82D8C0A0
    void SetVehicleImpact(float impact)
    {
        mVehicleImpact = impact;
    }

    // 0x82D8C0B0
    void SetSkaterImpact(float impact)
    {
        mSkaterImpact = impact;
    }
};

/// The skeleton's collision state in the physics output: the audio info plus broken parts, the
/// wipeout's accumulated contact and slide forces and duration, and a damage level per bone.
struct SkeletonCollisionInfo : public SkeletonCollisionInfoAudio
{
private:
    friend class SkeletonCollision; // FillPhysOut_AudioCollisionInfo writes the broken flags and damage levels
    bool mIsBroken[8];
    float mContactForceTotalDuringWipeout;
    float mSlideForceTotalDuringWipeout;
    float mTimeWipingOut;
    bool mHasGroinContacted;
    bool mHasFaceContacted;
    bool mUnrideableContact;
    eSkeletonDamageLevel mDamageLevel[24];

public:
    // 0x82D582A8
    SkeletonCollisionInfo()
    {
        Reset();
    }

    // 0x82D8C0C0
    bool HasGroinContacted() const
    {
        return mHasGroinContacted;
    }

    // 0x82D8C0D0
    bool HasFaceContacted() const
    {
        return mHasFaceContacted;
    }

    // 0x82D0C4C8
    bool HasHitUnrideableSurface() const
    {
        return mUnrideableContact;
    }

    // 0x82E84328
    float GetContactForceTotalDuringWipeout() const
    {
        return mContactForceTotalDuringWipeout;
    }

    float GetSlideForceTotalDuringWipeout() const;

    // 0x82E84338
    float GetTimeInWipeout() const
    {
        return mTimeWipingOut;
    }

    // 0x82D51270
#line 136
    eSkeletonDamageLevel GetPartDamageLevel(SkeletonData::PartIndex bone) const
    {
        XCORE_ASSERT(bone >= 0 && bone < SkeletonData::NUM_PHYSICS_BONES);
        return mDamageLevel[bone];
    }

    /**
      \brief Counts the broken skeleton parts.
      \return The number of parts flagged broken.
    */
    // 0x82D512F8
    int GetNumBrokenBones() const
    {
        int numBroken = 0;
        for (int part = 0; part < NUM_SKELETON_COLLISION_PARTS; ++part)
        {
            if (mIsBroken[part])
                ++numBroken;
        }
        return numBroken;
    }

    // 0x82D8C0E0
    void SetHasGroinContacted(bool contact)
    {
        mHasGroinContacted = contact;
    }

    // 0x82D8C0F0
    void SetHasFaceContacted(bool contact)
    {
        mHasFaceContacted = contact;
    }

    // 0x82D8C100
    void SetUnrideableContact(bool contact)
    {
        mUnrideableContact = contact;
    }

    // 0x82D8C110
    void SetContactForceTotalDuringWipeout(float total)
    {
        mContactForceTotalDuringWipeout = total;
    }

    // 0x82D8C120
    void SetSlideForceTotalDuringWipeout(float total)
    {
        mSlideForceTotalDuringWipeout = total;
    }

    // 0x82D8C130
    void SetTimeInWipeout(float time)
    {
        mTimeWipingOut = time;
    }

    /**
      \brief Clears the audio info, the broken parts and the wipeout totals and flags. The per-bone
             damage levels are left as they are.
    */
    // 0x82D513A8
    void Reset()
    {
        SkeletonCollisionInfoAudio::Reset();
        for (int part = 0; part < NUM_SKELETON_COLLISION_PARTS; ++part)
            mIsBroken[part] = false;
        mContactForceTotalDuringWipeout = 0.0f;
        mSlideForceTotalDuringWipeout = 0.0f;
        mTimeWipingOut = 0.0f;
        mHasGroinContacted = false;
        mHasFaceContacted = false;
        mUnrideableContact = false;
    }
};

/// The collision part of the physics output: wheels, trucks and deck in contact with their contact
/// points, normals and surfaces, the average ground normal and the skeleton's collision info.
/// The accessors are defined by the macros of physics/output/data/implementation.h.
struct PhysOut_Collision
{
private:
    int mNumWheelsInContact;
    pegasus::tAudioSurfaceType mFrontTruckAudioSurfaceType;
    pegasus::tAudioSurfaceType mBackTruckAudioSurfaceType;
    pegasus::tAudioSurfaceType mDeckAudioSurfaceType;
    pegasus::tPhysicsSurfaceType mPhysicsSurfaceType;
    float mDeckSlideSpeed;
    float mDeckContactForce;
    rw::math::vpu::Vector3 mAverageGroundNormal;
    SkeletonCollisionInfo mSkeletonCollisionInfo;
    bool mIsWheelInContact[4];
    rw::math::vpu::Vector3 mWheelContactPos[4];
    rw::math::vpu::Vector3 mWheelContactNormal[4];
    pegasus::tAudioSurfaceType mWheelAudioSurfaceType[4];
    pegasus::tSurfacePatternType mWheelSurfacePattern[4];
    bool mIsATruckInContact;
    bool mIsFrontTruckInContact;
    bool mIsBackTruckInContact;
    bool mIsDeckInContact;
    bool mIsAnythingInContact;
    bool mIsSkeletonInContact;

public:
    const int &GetNumWheelsInContact() const;

    const pegasus::tAudioSurfaceType &GetFrontTruckAudioSurfaceType() const;

    const pegasus::tAudioSurfaceType &GetBackTruckAudioSurfaceType() const;

    const pegasus::tAudioSurfaceType &GetDeckAudioSurfaceType() const;

    const pegasus::tPhysicsSurfaceType &GetPhysicsSurfaceType() const;

    const float &GetDeckSlideSpeed() const;

    const float &GetDeckContactForce() const;

    const rw::math::vpu::Vector3 &GetAverageGroundNormal() const;

    const SkeletonCollisionInfo &GetSkeletonCollisionInfo() const;

    const bool GetIsATruckInContact() const;

    const bool GetIsFrontTruckInContact() const;

    const bool GetIsBackTruckInContact() const;

    const bool GetIsDeckInContact() const;

    const bool GetIsAnythingInContact() const;

    const bool GetIsSkeletonInContact() const;

    const bool &GetIsWheelInContact(eWheelIndex i) const;

    const rw::math::vpu::Vector3 &GetWheelContactPos(eWheelIndex i) const;

    const rw::math::vpu::Vector3 &GetWheelContactNormal(eWheelIndex i) const;

    const pegasus::tAudioSurfaceType &GetWheelAudioSurfaceType(eWheelIndex i) const;

    const pegasus::tSurfacePatternType &GetWheelSurfacePattern(eWheelIndex i) const;

    SkeletonCollisionInfo &ManageSkeletonCollisionInfo();

    void SetNumWheelsInContact(const int &val);

    void SetFrontTruckAudioSurfaceType(const pegasus::tAudioSurfaceType &val);

    void SetBackTruckAudioSurfaceType(const pegasus::tAudioSurfaceType &val);

    void SetDeckAudioSurfaceType(const pegasus::tAudioSurfaceType &val);

    void SetPhysicsSurfaceType(const pegasus::tPhysicsSurfaceType &val);

    void SetDeckSlideSpeed(const float &val);

    void SetDeckContactForce(const float &val);

    void SetAverageGroundNormal(const rw::math::vpu::Vector3 &val);

    void SetIsATruckInContact(const bool &val);

    void SetIsFrontTruckInContact(const bool &val);

    void SetIsBackTruckInContact(const bool &val);

    void SetIsDeckInContact(const bool &val);

    void SetIsAnythingInContact(const bool &val);

    void SetIsSkeletonInContact(const bool &val);

    void SetSkeletonCollisionInfo(const SkeletonCollisionInfo &val);

    void SetIsWheelInContact(eWheelIndex i, const bool &val);

    void SetWheelContactPos(eWheelIndex i, const rw::math::vpu::Vector3 &val);

    void SetWheelContactNormal(eWheelIndex i, const rw::math::vpu::Vector3 &val);

    void SetWheelAudioSurfaceType(eWheelIndex i, const pegasus::tAudioSurfaceType &val);

    void SetWheelSurfacePattern(eWheelIndex i, const pegasus::tSurfacePatternType &val);

    PhysOut_Collision();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Collision
#define PHYSOUT_VALUES(X) \
    X(int, NumWheelsInContact, 0) \
    X(pegasus::tAudioSurfaceType, FrontTruckAudioSurfaceType, pegasus::eAudioSurfaceType_Undefined) \
    X(pegasus::tAudioSurfaceType, BackTruckAudioSurfaceType, pegasus::eAudioSurfaceType_Undefined) \
    X(pegasus::tAudioSurfaceType, DeckAudioSurfaceType, pegasus::eAudioSurfaceType_Undefined) \
    X(pegasus::tPhysicsSurfaceType, PhysicsSurfaceType, pegasus::ePhysicsSurfaceType_Undefined) \
    X(float, DeckSlideSpeed, 0.0f) \
    X(float, DeckContactForce, 0.0f) \
    X(rw::math::vpu::Vector3, AverageGroundNormal, rw::math::vpu::GetVector3_YAxis())
#define PHYSOUT_BOOLS(X) \
    X(bool, IsATruckInContact, false) \
    X(bool, IsFrontTruckInContact, false) \
    X(bool, IsBackTruckInContact, false) \
    X(bool, IsDeckInContact, false) \
    X(bool, IsAnythingInContact, false) \
    X(bool, IsSkeletonInContact, false)
#define PHYSOUT_STRUCTS(X) \
    X(SkeletonCollisionInfo, SkeletonCollisionInfo, PHYSOUT_CALL_RESET)
#define PHYSOUT_ARRAYS(X) \
    X(bool, IsWheelInContact, eWheelIndex, WHEEL_NUM, false) \
    X(rw::math::vpu::Vector3, WheelContactPos, eWheelIndex, WHEEL_NUM, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, WheelContactNormal, eWheelIndex, WHEEL_NUM, rw::math::vpu::GetVector3_YAxis()) \
    X(pegasus::tAudioSurfaceType, WheelAudioSurfaceType, eWheelIndex, WHEEL_NUM, pegasus::eAudioSurfaceType_Undefined) \
    X(pegasus::tSurfacePatternType, WheelSurfacePattern, eWheelIndex, WHEEL_NUM, pegasus::eSurfacePatternType_None)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_COLLISION_H
