// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skeleton collision: the contacts of the ragdoll skeleton's bodies (forces, normals, audio surfaces, hit body parts).

#ifndef PHYSICS_SKELETON_PHYSICSSKELETONCOLLISION_H
#define PHYSICS_SKELETON_PHYSICSSKELETONCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/skeleton/physicsskeletondata.h"
#include "physics/physdata.h"
#include "pegasus/raindata.h"

namespace Sk8 {
namespace Physics {

/// The two skeleton parts the skeleton collision tracks on their own (96 bytes): per part its index,
/// world position, offset, squared radius and current and recent contact flags (physics skeleton
/// collision, UpdateSpecificBodyParts).
struct SpecificBodyParts
{
    SkeletonData::PartIndex mPartIndex[2];
    rw::math::vpu::Vector3 mWorldPos[2];
    rw::math::vpu::Vector3 mOffset[2];
    float mRadiusSquared[2];
    bool mContact[2];
    bool mRecentContact[2];
};

} // namespace Physics
} // namespace Sk8

namespace Sk8 {
namespace Physics {

struct PhysOut;
class SkeletonBody;
class SkeletonState;

/// Collision state of a skater's physics skeleton: per-part contact stress, force, slide speed, audio
/// surface and normal from the simulation's contacts, plus the most vertical contact normals and
/// which special body parts (groin, face) and other actors (skaters, vehicles, pedestrians) were hit.
class SkeletonCollision
{
public:
    enum
    {
        kMaxCollisionNormals = 20,
    };

    /// One collected contact normal and the skeleton part it belongs to.
    struct NormalInfo
    {
        rw::math::vpu::Vector3 mNormal;
        SkeletonData::PartIndex mPartIndex;

        NormalInfo()
            : mNormal(0.0f, 0.0f, 0.0f)
            , mPartIndex(SkeletonData::FIRST_PART_INDEX)
        {
        }
    };

private:
    SkeletonCollision::NormalInfo mNormalInfo[20];
    float mTimeSinceCollision[24];
    float mPriority[24];
    float mContactStress[24];
    bool mJustCollided[24];
    bool mIsCompliant[24];
    float mContactForce[8];
    float mContactFrictionForce[8];
    float mSlideSpeed[8];
    pegasus::tAudioSurfaceType mAudioSurfaceType[8];
    rw::math::vpu::Vector3 mContactNormal[8];
    rw::math::vpu::Vector3 mMostVerticalContactNormal;
    rw::math::vpu::Vector3 mMostVerticalToeContactNormal;
    SkeletonData::PartIndex mContactBone[8];
    bool mIsBroken[8];
    eSkeletonDamageLevel mDamageLevel[24];
    SpecificBodyParts mSpecificBodyParts;
    SkeletonState &mSkeletonState;
    SkeletonBody *mSkeletonBody;
    float mCollisionTimer;
    float mDriveStrength;
    float mCollisionPriority;
    float mContactForceTotalDuringWipeout;
    float mSlideForceTotalDuringWipeout;
    float mTimeInWipeout;
    float mSkaterContact;
    float mVehicleContact;
    float mPedestrianContact;
    bool mUnrideableContact;
    bool mNonCompliantJustCollided;
    bool mCompliantJustCollided;
    bool mCompliantActive;
    bool mHitVehicle;
    bool mIsWipingOut;
    bool mOpposingContacts;
    int mNumNormals;

public:
    SkeletonCollision(SkeletonState &ss, SkeletonBody *skeletonBody)
        : mSkeletonState(ss)
        , mSkeletonBody(skeletonBody)
    {
        Reset();
        InitSpecificBodyParts();
    }

    bool IsSkeletonInCollision() const
    {
        return mCompliantJustCollided;
    }

    float GetGeneralDriveStrength() const
    {
        return mDriveStrength;
    }

    rw::math::vpu::Vector3 CalculateNormalDisplacement(const rw::math::vpu::Vector3 &displacement, const rw::math::vpu::Vector3 &groundNormal);

    void SetIsCompliant(SkeletonData::PartIndex idx, bool compliant)
    {
        mIsCompliant[idx] = compliant;
    }

    void SetPriority(SkeletonData::PartIndex idx, float priority)
    {
        mPriority[idx] = priority;
    }

    void Update(rw::physics::Simulation &sim, eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &contactSpyList, const rw::math::vpu::Vector3 &groundPos, const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &systemVelocity, float time, bool isRagDoll, bool isDangerZone, bool isAISkater);

    bool CalculateIsGroundPlane(ContactInfo &contactInfo, const rw::math::vpu::Vector3 &groundPos, const rw::math::vpu::Vector3 &groundNormal);

    void Reset();

    float GetContactStress(SkeletonData::PartIndex);

    float GetContactForce(SkeletonCollisionPart part)
    {
        return mContactForce[part];
    }

    float GetContactFrictionForce(SkeletonCollisionPart);

    pegasus::tAudioSurfaceType GetAudioType(SkeletonCollisionPart part)
    {
        return mAudioSurfaceType[part];
    }

    float GetSlideSpeed(SkeletonCollisionPart part)
    {
        return mSlideSpeed[part];
    }

    rw::math::vpu::Vector3 GetContactNormal(SkeletonCollisionPart part)
    {
        return mContactNormal[part];
    }

    SkeletonData::PartIndex GetContactBone(SkeletonCollisionPart part)
    {
        return mContactBone[part];
    }

    bool GetIsBroken(SkeletonCollisionPart part)
    {
        return mIsBroken[part];
    }

    rw::math::vpu::Vector3 GetMostVerticalContactNormal()
    {
        return mMostVerticalContactNormal;
    }

    bool DidHitVehicle();

    bool DidHitSkater()
    {
        return mSkaterContact > 0.0f;
    }

    bool DidHitGroin()
    {
        return mSpecificBodyParts.mContact[0];
    }

    bool DidHitFace()
    {
        return mSpecificBodyParts.mContact[1];
    }

    bool HasHitGroin()
    {
        return mSpecificBodyParts.mRecentContact[0];
    }

    bool HasHitFace()
    {
        return mSpecificBodyParts.mRecentContact[1];
    }

    bool GetOpposingContactsPresent() const
    {
        return mOpposingContacts;
    }

    rw::math::vpu::Vector3 GetMostVerticalToeContactNormal()
    {
        return mMostVerticalToeContactNormal;
    }

    void FillPhysOut_AudioCollisionInfo(PhysOut *physOut_outArg);

    float GetVehicleContact()
    {
        return mVehicleContact;
    }

private:
    void InitSpecificBodyParts();

    void UpdateSpecificBodyParts();

    bool CheckForConflictingContacts();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSSKELETONCOLLISION_H
