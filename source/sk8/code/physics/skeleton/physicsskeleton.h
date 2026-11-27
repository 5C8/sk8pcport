// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::Skeleton: the skater's physics skeleton (ragdoll body, drives, IK) driven by the animation.

#ifndef PHYSICS_SKELETON_PHYSICSSKELETON_H
#define PHYSICS_SKELETON_PHYSICSSKELETON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physicsskeletonstate.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#line 15
#include "generated/attribsys/classes/animation.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "generated/attribsys/classes/physics_skeleton.h"
#include "physics/physdata.h"               // AnimOut, AnimOutPhysIn, eFilteredPhysicsState

namespace Anim {

struct HierarchyData;
struct PhysicsParamData_;

} // namespace Anim

namespace Sk8 {

class Actor;
namespace Input {

class InputSK8;

} // namespace Input

namespace Physics {

class GrindAirAdjust;
class HeadTracking;
struct IPhysical;
struct PhysOut;
struct ProcessedPhysIn;
class Reckoning;
class SkeletonBody;
class SkeletonDrives;
struct TrajectoryLaunchInfo;
class World;

} // namespace Physics

class SyncLog;

namespace Physics {

/// Physics skeleton of a skater: the rigid-body ragdoll (SkeletonBody) that the drives (SkeletonDrives)
/// pull toward the animated pose each frame, with foot and hand IK against the deck, the skateboard
/// transforms, landing and grind adjustment and the wipeout checks. Nested enums: IKBone (the IK
/// limbs), PhysicsAnimationState (whether the skateboard follows the animation data or is forced
/// physical or animated), eLineTestStatus (result of an IK contact line test).
class Skeleton
{
public:
    enum IKBone
    {
        IK_BONE_FOOT_LEFT = 0,
        IK_BONE_FOOT_RIGHT = 1,
        IK_BONE_HAND_LEFT = 2,
        IK_BONE_HAND_RIGHT = 3,
        NUM_IK_PARTS = 4,
    };

    enum PhysicsAnimationState
    {
        FOLLOW_ANIMATION_DATA = 0,
        FORCE_PHYSICS_SKATEBOARD = 1,
        FORCE_ANIM_SKATEBOARD = 2,
    };

    enum eLineTestStatus
    {
        WAITING = 0,
        VALID = 1,
        NOT_VALID = 2,
    };

    /// State of the vertical adjustment that eases the skeleton onto what it lands on (ground, grind,
    /// manual, coffin).
    struct LandingAdjustData
    {
        enum eLandingAdjustType
        {
            GROUND = 0,
            GRIND = 1,
            MANUAL = 2,
            COFFIN = 3,
        };

        bool mDoLandingAdjust;
        Skeleton::LandingAdjustData::eLandingAdjustType mType;
        float mTime;
        float mYPos;
        float mYVel;
        float mSecondLastComVel;
        float mLastAnimPos;
        eFilteredPhysicsState mLastPhysicsFilteredState;
        float mDesiredComForGrind;

        // 0x82D8C418
        LandingAdjustData()
            : mDoLandingAdjust(false),
              mType(GROUND),
              mTime(0.0f),
              mYPos(0.0f),
              mYVel(0.0f),
              mSecondLastComVel(0.0f),
              mLastAnimPos(rw::math::MAX_FLOAT),
              mLastPhysicsFilteredState(FILTERED_PHYSICS_STATE_INVALID),
              mDesiredComForGrind(0.0f)
        {
        }
    };

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    const ProcessedPhysIn *mProcessedPhysIn;
    Attrib::Gen::animation mAnimAttribs;
    Attrib::Gen::physics_animation mPhysicsAnimAttribs;
    Attrib::Gen::physics_skeleton mPhysicsSkeletonAttribs;
    GrindAirAdjust *mGrindAirAdjust;
    Sk8::Actor *mOwner;
    SkeletonData mSkeletonData;
    SkeletonBody *mSkeletonBody;
    SkeletonDrives *mSkeletonDrives;
    SkeletonState mSkeletonState;
    IPhysical *mPhysical;
    AnimOutPhysIn *mAnimOutPhysIn;
    float mTimeDelta;
    bool mDoIK;
    bool mSkateboardDontPush;
    bool mTellAnimDontPushOrBrake;
    float mIKBlendValue[4];
    bool mIKEnabled[4];
    int mIKBoneIds[4];
    int mIKTargetBoneIds[4];
    rw::math::vpu::Matrix44Affine mIKTargetTransform[4];
    SkeletonData::PartIndex mIKPartIdx[4];
    SkeletonData::PartIndex mIKPartParentIdx[4];
    rw::math::vpu::Matrix44Affine mIKPartToWorld[4];
    rw::math::vpu::Matrix44Affine mIKPartToDeck[4];
    rw::math::vpu::Vector3 mIKPartPos[4];
    rw::math::vpu::Matrix44Affine mIKParentToWorld[4];
    rw::math::vpu::Matrix44Affine mIKParentToDeck[4];
    float mIKContactTargetOffset[4];
    float mIKContactOffset[4];
    rw::math::vpu::Vector3 mIKContactPosition[4];
    Skeleton::eLineTestStatus mIKContactValid[4];
    unsigned int mIKPartOnDeck[4];
    World &mPhysicsWorld;
    int mNumAnimBones;
    int mTrajNodeBoneId;
    rw::math::vpu::Matrix44Affine mSkateTransformAnim;
    rw::math::vpu::Matrix44Affine mHipsTransformAnim;
    rw::math::vpu::Matrix44Affine mAnimToBoardPos;
    rw::math::vpu::Matrix44Affine mAnimToWorldTransform;
    rw::math::vpu::Matrix44Affine mWorldToAnimTransform;
    rw::math::vpu::Matrix44Affine mTrajectoryTransform;
    rw::math::vpu::Matrix44Affine mTrajectoryTransformInverse;
    rw::math::vpu::Matrix44Affine mNextTrajectoryTransform;
    rw::math::vpu::Matrix44Affine mAnimBoardToPhysicsBoard;
    rw::math::vpu::Matrix44Affine mSkateboardMtx;
    rw::math::vpu::Matrix44Affine mInverseSkateboardMtx;
    rw::math::vpu::Matrix44Affine mAnimAngleMtx;
    rw::math::vpu::Matrix44Affine mPhysicsSkateboardMtx;
    rw::math::vpu::Matrix44Affine mAnimVolumesPoseBuffer[24];
    rw::math::vpu::Matrix44Affine mAnimPoseBuffer[24];
    rw::math::vpu::Matrix44Affine mSkateboardOffsetTransform;
    rw::math::vpu::Vector3 mComToDeckWorld;
    rw::math::vpu::Vector3 mComToDeckWorldDelta;
    rw::math::vpu::Vector3 mPredictedBoardPos;
    rw::math::vpu::Vector3 mSkateboardVelocity;
    rw::math::vpu::Vector3 mCentreOfMass;
    rw::math::vpu::Vector3 mCentreOfMassPrev;
    rw::math::vpu::Vector3 mSkateboardPosLast;
    rw::math::vpu::Vector3 mCentreOfMassLocal;
    rw::math::vpu::Vector3 mSkateboardError;
    rw::math::vpu::Vector3 mDeckLocal;
    rw::math::vpu::Vector3 mHipsOffset;
    rw::math::vpu::Vector3 mLastFootLPosDeckSpace;
    rw::math::vpu::Vector3 mLastFootRPosDeckSpace;
    rw::math::vpu::Vector3 mHookToHips;
    float mMaxDisplacement;
    bool mAddSkateboardErrorToSkeleton;
    bool mSkateboardOffsetTransformJustSet;
    float mSkateboardOffsetTransformActiveCount;
    bool mSkateboardOffsetTransformYPosJustSet;
    float mSkateboardOffsetTransformYPosActiveCount;
    bool mPredictedBoardPosValid;
    bool mUpdateHeading;
    Skeleton::PhysicsAnimationState mPhysAnimState;
    Reckoning *mReckoning;
    HeadTracking *mHeadTracking;
    int mTruckBackIdx;
    int mTruckFrontIdx;
    int mWheelFrontLeftIdx;
    int mWheelFrontRightIdx;
    int mWheelBackLeftIdx;
    int mWheelBackRightIdx;
    int mHeadIdx;
    int mHeadParentIdx;
    bool mNeedAirCollision;
    Schema::eHatType mHatType;
    float mJumpAdjustX;
    float mJumpAdjustZ;
    float mDeckBoxHalfWidth;
    float mDeckBoxHalfLength;
    float mDeckTotalHalfLength;
    float mDeckEndSlope;
    float mAnimDeckZYLast;
    rw::math::vpu::Matrix44Affine mLeftFootR;
    rw::math::vpu::Matrix44Affine mRightFootR;
    rw::math::vpu::Matrix44Affine mLeftHandR;
    rw::math::vpu::Matrix44Affine mRightHandR;
    bool mTeleportReset;
    bool mUsePhysicsTruckTilt;
    bool mWantRespawn;
    Skeleton::LandingAdjustData mLandingAdjustData;
    int mPrintBoneCursor;

public:
    Skeleton(IPhysical *physical, const ProcessedPhysIn *processedPhysIn, Reckoning *reckoning, GrindAirAdjust *grindAirAdjust, Schema::eHatType hatType, Sk8::Actor *pOwner);

    ~Skeleton();

    void Init(const Anim::HierarchyData *hir, const Anim::PhysicsParamData_ *pp, const Anim::PoseBufferExt<rw::math::vpu::Matrix44Affine> &pose);

    void Set(const Anim::HierarchyData *hir);

    void Reload();

    void ResetSkeleton();

    void TeleportReset();

    void TeleportSomewhereAppropriate();

    void ProcessData(AnimOutPhysIn *input, ProcessedPhysIn *processedPhysIn, AnimOut *animOut);

    bool IsSkateboardAnimated();

    void GeneralUpdate();

    void UpdateDebugDisplay();

    void SetLinearHookHard(float str);

    void SetAngularHookHard(float str);

    void SetLinearHookSoft(float str);

    void SetAngularHookSoft(float str);

    void SetLinearDrag(float linearDrag);

    void SetHipsVelocity(const rw::math::vpu::Vector3 &vel);

    void ScaleVelocityAlongVector(const rw::math::vpu::Vector3 &dir, float scalarLower, float scalarUpper);

    void ClampVelocityMagnitude(rw::math::vpu::VecFloat maxMagnitude);

    void SetPartTransform(const rw::math::vpu::Matrix44Affine &transform, SkeletonData::PartIndex partIdx);

    bool IsSkeletonInCollision();

    rw::math::vpu::Vector3 GetHookToHips();

    void EnableIK();

    void DisableIK();

    // 0x82D05090
    void ResetPushAbort()
    {
        mSkateboardDontPush = false;
    }

    void StateSetHeadTrackingTarget(rw::math::vpu::Vector3 target);

    // 0x8304A280
    void SetPhysicsAnimState(Skeleton::PhysicsAnimationState physicsAnimationState)
    {
        mPhysAnimState = physicsAnimationState;
    }

    void UpdateGroundSkateboard(ProcessedPhysIn *processedPhysIn);

    void UpdateAnimatedSkateboard(ProcessedPhysIn *processedPhysIn, bool bUseFastBlend);

    void UpdateWipeout(ProcessedPhysIn *processedPhysIn, float driveStrength);

    void InitAirCollisionUpdate();

    void UpdateAirCollision();

    void PushRagdoll(rw::math::vpu::Vector3 push);

    rw::math::vpu::Vector3 GetPhysBonePos(int boneId);

    rw::math::vpu::Vector3 GetHeading();

    // 0x82DBF180
    rw::math::vpu::Vector3 GetCentreOfMass()
    {
        return mCentreOfMass;
    }

    // 0x82D8F7F0
    rw::math::vpu::Vector3 GetCentreOfMassLocal()
    {
        return mCentreOfMassLocal;
    }

    // 0x82D8F808
    rw::math::vpu::Vector3 GetDeckLocal()
    {
        return mDeckLocal;
    }

    rw::math::vpu::Vector3 GetCOMToDeckWorld();

    rw::math::vpu::Vector3 GetCOMToDeckWorldDelta();

    rw::math::vpu::Vector3 GetSkateboardError();

    rw::math::vpu::Matrix44Affine GetPartTransform(SkeletonData::PartIndex partIndex) const;

    rw::math::vpu::Vector3 GetPartVelocity(SkeletonData::PartIndex partIndex) const;

    void FillPhysOut(PhysOut *physOut_outArg);

    void UpdatePostPhysics(float dt);

    void UpdatePostPhysics_PostWipeoutCheck(float dt, bool wipeOutStarting);

    bool CheckForCollisionWipeout(float maxDisp);

    bool CheckForCollisionForceWipeout(float maxContactForce, float maxContactForceArms);

    bool CheckForSquashedWipeout(float maxDisplacement);

    // 0x82D12618
    void SetPredictedSkateboardPos(const rw::math::vpu::Vector3 &pos)
    {
        mPredictedBoardPos = pos;
        mPredictedBoardPosValid = true;
    }

    // 0x82DBDF78
    void AddSkateboardErrorToSkeleton()
    {
        mAddSkateboardErrorToSkeleton = true;
    }

    void DisableFeetCollision();

    void EnableFeetCollision();

    void SetUpRagdoll();

    void SetUpNormal();

    void SetUpAirCollision();

    void SetUpGroundCollision();

    void CollideWithWorldOnly();

    void CollideNormally();

    // 0x82DBDF88
    void RequestPushExit()
    {
        mTellAnimDontPushOrBrake = true;
    }

    void AddOffsetToHooks(rw::math::vpu::Vector3 offset);

    // 0x82DBDF98
    void UsePhysicsTruckTilt()
    {
        mUsePhysicsTruckTilt = true;
    }

    // 0x82DBDFA8
    void UseAnimationTruckTilt()
    {
        mUsePhysicsTruckTilt = false;
    }

    rw::math::vpu::Matrix44Affine GetAnimToWorldTransform();

    // 0x82DD3F38
    rw::math::vpu::Matrix44Affine GetWorldToAnimTransform()
    {
        return mWorldToAnimTransform;
    }

    Sk8::Input::InputSK8 *GetInput();

    void GetLaunchInfo(TrajectoryLaunchInfo &launchInfo);

    void GetSyncLog(Sk8::SyncLog &log) const;

    void DebugDraw();

    // 0x82A5F118
    SkeletonBody *GetSkeletonBody()
    {
        return mSkeletonBody;
    }

    // 0x82D050A0
    const SkeletonBody *GetSkeletonBody() const
    {
        return mSkeletonBody;
    }

private:
    void FillPhysOut_AudioCollisionInfo(PhysOut *physOut_outArg);

    void FillPhysOut_FeetDeckInteraction(PhysOut *physOut_outArg);

    void FillPhysOut_HandGrabInfo(PhysOut *physOut_outArg);

    void ProcessAnimAttributes(ProcessedPhysIn *processedPhysIn, AnimOut *animOut);

    void UpdateGrindAirAdjust();

    void UpdateWipeoutAdjust();

    void UpdateLandingAdjust();

    void UpdateSkateboardOffset();

    void UpdateSkateboardOffsetTransform();

    void SetSkateboardOffsetTransform(const rw::math::vpu::Matrix44Affine &adjust);

    void SetSkateboardOffsetY(float yOffset, float framesToBlendAwayOffset);

    void UpdateRootTransforms(float dt);

    void UpdateSkeletonRootTransforms(float);

    bool UpdateHookPositions();

    void DoPostPhysicsFootIK(bool wipeoutStarting);

    void DoPostPhysicsHandIK();

    bool DoesBoneIntersectDeck(const rw::math::vpu::Matrix44Affine &deckTransform, const rw::math::vpu::Vector3 &bonePos, const rw::math::vpu::Vector3 &boneParentPos, const rw::math::vpu::Vector3 &targetInDeckSpace, bool wipeOutStarting, rw::math::vpu::Vector3 &newPos);

    void DoTwoBoneIk_PostPhysics(SkeletonData::PartIndex partIdx, const rw::math::vpu::Vector3 &delta);

    void DoTwoBoneIk_PrePhysics(SkeletonData::PartIndex partIdx, const rw::math::vpu::Vector3 &delta);

    rw::math::vpu::Vector3 GetBonePos(SkeletonData::PartIndex partIdx);

    rw::math::vpu::Matrix44Affine CalculateMatrixFromLine(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, const rw::math::vpu::Vector3 &aNew, const rw::math::vpu::Vector3 &bNew);

    void CalculateHookToHips();

    void CalculateHookToHipsAir();

    void UpdateRecords(float dt);

    void UpdatePhysicsRecords();

    void UpdateAnimRecords();

    void UpdatePoseBuffer();

    void UseSkateboardError();

    bool IsSkateboardAnimating();

    void CalculateVolumeMtxs(rw::math::vpu::Matrix44Affine *posebuffer);

    rw::math::vpu::Matrix44Affine GetBoneMtx(rw::math::vpu::Matrix44Affine *posebuffer, int boneID);

    rw::math::vpu::Matrix44Affine GetVolumeMtx(rw::math::vpu::Matrix44Affine *posebuffer, SkeletonData::PartIndex partIndex);

    rw::math::vpu::Matrix44Affine GetBoneMtxFromVolMtx(const rw::math::vpu::Matrix44Affine &volMtx, SkeletonData::PartIndex partIndex);

    rw::math::vpu::Matrix44Affine GetTargetVolumeMtx(rw::math::vpu::Matrix44Affine *posebuffer, int targetBoneID, SkeletonData::PartIndex partIndex);

    rw::math::vpu::Matrix44Affine GetVolumeMtxFromPhysicsBuffer(rw::math::vpu::Matrix44Affine *posebuffer, SkeletonData::PartIndex partIndex);

    rw::math::vpu::Matrix44Affine GetPrecalculatedVolumeMtx(SkeletonData::PartIndex partIdx);

    void DebugDrawFootPrints();

    void ResetIK();

    void UpdateIK();

    void CalculateIKTargetTransforms(rw::math::vpu::Matrix44Affine *posebuffer);

    void IKUpdateStatus();

    void IKCalculateInitialPartTransforms();

    void IKUpdateBlendValues();

    void IKUpdateFeet();

    void IKBlendTransforms();

    void IKUpdateContact();

    void IKBlendContactOffset(int ikBone, float newTarget);

    void IKAddInContactOffset(int ikBone);

    float IKGetDistToContact(int ikBone);

    void IKForceOffsetForPenetration(int ikBone, float penetration);

    void IKContactLineTest(int ikBone);

    void IKUpdateDriveFrames();

    void PrintBone(const char *boneName, bool reset);

    void PrintMatrix(const rw::math::vpu::Matrix44Affine &m, bool reset);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSSKELETON_H
