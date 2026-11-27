// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterAnim, the animation component of a skater: its blend tree, stance and pro-skater state.

#ifndef ANIM_SKATERANIM_H
#define ANIM_SKATERANIM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animdebugdumper.h"
#include "channelanimatable.h"
#include "interfaces/iskateranim.h"
#include "physics/output/data/physout_skateboardreckoning.h"
namespace Anim {
namespace AnimTree {

class Clip;

} // namespace AnimTree

class PlaybackData;

} // namespace Anim

namespace Sk8 {

class Entity;
namespace Physics {

struct AnimOutPhysIn;

} // namespace Physics

class SyncLog;

namespace Skater {

/// The skater's animation: a ChannelAnimatable that also implements ISkaterAnim (stance, fakie,
/// mirroring, opacity, pro skater, gesture set) and plays the hands and face pose trees.
class SkaterAnim : public Anim::ChannelAnimatable, public ISkaterAnim
{
    Anim::PoseBufferExt<AnimCmdSys::SQTExt> mLeftHandLocalPoseBuffer;
    Anim::PoseBufferExt<AnimCmdSys::SQTExt> mRightHandLocalPoseBuffer;
    Anim::PoseBufferExt<AnimCmdSys::SQTExt> mFaceLocalPoseBuffer;
    PoolStack<Anim::AnimTree::Animation> mHandsFaceTree;
    Anim::AnimTree::Clip *mLeftHandPoseClip;
    Anim::AnimTree::Clip *mRightHandPoseClip;
    Anim::AnimTree::Clip *mFacePoseClip;
    const Anim::DataHeaderSt *mBoardBackwards;
    const Anim::DataHeaderSt *mBoardBackwardsIk;
    int mPlayerIndex;
    unsigned int mIsAnimBoardBackwards : 1;
    unsigned int mIsMirrored : 1;
    unsigned int mIsRidingFakie : 1;
    unsigned int mIsWeightOnNose : 1;
    unsigned int mUseLowBlendCullThresh : 1;
    unsigned int mOpacityMainCameraOnly : 1;
    unsigned int mInitLeftHand : 1;
    unsigned int mInitRightHand : 1;
    unsigned int mInitFace : 1;
    NaturalStance mNaturalStance;
    RelativeStance mRelativeStance;
    RelativeStance mSpawnInRelativeStance;
    float mOpacity;
    eGestureSet mGestureSet;
    Util::FastString<30> mProSkater;
    Anim::cAnimDebugDumper::TreeSummary mMaxSummary;
    Anim::cAnimDebugDumper::TreeSummary mAvgSummary;
    int mAvgSummaryCount;

public:
    SkaterAnim(Sk8::Entity *owner, Anim::eAnimLifeTime life);

    virtual ~SkaterAnim();

    void ToggleSkaterStates();

    virtual Anim::AnimTree::Animation *GetAnimTree(PoolStack<Anim::AnimTree::Animation> *tree, const Util::FastString<36> &animName);

    virtual void Init(const Anim::PlaybackData *playbackData);

    virtual void ResetSkaterAnim();

    virtual bool GetIsRidingFakie() const
    {
        return mIsRidingFakie;
    }

    virtual void SetIsRidingFakie(bool val)
    {
        mIsRidingFakie = val;
    }

    virtual bool GetIsWeightOnNose() const
    {
        return mIsWeightOnNose;
    }

    virtual void SetIsWeightOnNose(bool val)
    {
        mIsWeightOnNose = val;
    }

    virtual bool GetIsSwitch() const
    {
        return mRelativeStance == SWITCH;
    }

    virtual bool GetIsMirrored() const
    {
        return mIsMirrored;
    }

    virtual NaturalStance GetNaturalStance() const
    {
        return mNaturalStance;
    }

    virtual RelativeStance GetRelativeStance() const
    {
        return mRelativeStance;
    }

    virtual FootForward GetFootForward() const
    {
        // A regular skater rides left foot forward in his natural stance, a goofy one in switch.
        if ((mNaturalStance == REGULAR && mRelativeStance == NATURAL) || (mNaturalStance == GOOFY && mRelativeStance == SWITCH))
        {
            return FOOTFORWARD_LEFT;
        }

        return FOOTFORWARD_RIGHT;
    }

    virtual void SetSpawnRelativeStance(RelativeStance stance)
    {
        mSpawnInRelativeStance = stance;
    }

    virtual void SetSpawnFootForwardStance(FootForward footForward)
    {
        if (footForward == FOOTFORWARD_RIGHT)
        {
            mSpawnInRelativeStance = (mNaturalStance == GOOFY) ? NATURAL : SWITCH;
        }
        else
        {
            mSpawnInRelativeStance = (mNaturalStance == GOOFY) ? SWITCH : NATURAL;
        }
    }

    virtual void ResetToSpawnStance()
    {
        ResetToRelativeStance(mSpawnInRelativeStance);
        mSpawnInRelativeStance = NATURAL;
    }

    virtual const Util::FastString<30> &GetSelectedProSkater() const;

    virtual void SetProSkater(const Util::FastString<30> &skater)
    {
        mProSkater = skater;
    }

    virtual eGestureSet GetGestureSet() const
    {
        return mGestureSet;
    }

    virtual void SetGestureSet(eGestureSet set)
    {
        mGestureSet = set;
    }

    virtual void SetCACSettings();

    virtual void GetPhysUpdateData(Sk8::Physics::AnimOutPhysIn &data, const float timeDelta);

    const Anim::PoseBufferExt<AnimCmdSys::SQTExt> &GetLeftHandLocalPoseBuffer() const
    {
        return mLeftHandLocalPoseBuffer;
    }

    Anim::PoseBufferExt<AnimCmdSys::SQTExt> &GetLeftHandLocalPoseBuffer()
    {
        return mLeftHandLocalPoseBuffer;
    }

    const Anim::PoseBufferExt<AnimCmdSys::SQTExt> &GetRightHandLocalPoseBuffer() const
    {
        return mRightHandLocalPoseBuffer;
    }

    Anim::PoseBufferExt<AnimCmdSys::SQTExt> &GetRightHandLocalPoseBuffer()
    {
        return mRightHandLocalPoseBuffer;
    }

    const Anim::PoseBufferExt<AnimCmdSys::SQTExt> &GetFaceLocalPoseBuffer() const
    {
        return mFaceLocalPoseBuffer;
    }

    Anim::PoseBufferExt<AnimCmdSys::SQTExt> &GetFaceLocalPoseBuffer()
    {
        return mFaceLocalPoseBuffer;
    }

    void SetInitLeftHand(bool init)
    {
        mInitLeftHand = init;
    }

    void SetInitRightHand(bool init)
    {
        mInitRightHand = init;
    }

    void SetInitFace(bool init)
    {
        mInitFace = init;
    }

    bool IsInitLeftHand() const
    {
        return mInitLeftHand;
    }

    bool IsInitRightHand() const
    {
        return mInitRightHand;
    }

    bool IsInitFace() const
    {
        return mInitFace;
    }

    void InitLeftHand(Anim::PlaybackData *pbd);

    void InitRightHand(Anim::PlaybackData *pbd);

    void InitFace(Anim::PlaybackData *pbd);

    Anim::AnimTree::Clip *GetLeftHandPoseClip()
    {
        return mLeftHandPoseClip;
    }

    Anim::AnimTree::Clip *GetRightHandPoseClip()
    {
        return mRightHandPoseClip;
    }

    Anim::AnimTree::Clip *GetFacePoseClip()
    {
        return mFacePoseClip;
    }

    virtual void DebugDraw(int x, int y) const;

    virtual void DrawDebugSkeleton(const rw::math::vpu::Matrix44Affine &deck);

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    virtual void SetOpacity(float opacity, bool mainCameraOnly)
    {
        mOpacity = opacity;
        mOpacityMainCameraOnly = mainCameraOnly;
    }

    virtual float GetOpacity() const
    {
        return mOpacity;
    }

    virtual bool GetOpacityMainCameraOnly() const
    {
        return mOpacityMainCameraOnly;
    }

protected:
    virtual Anim::AnimTree::Animation *AddBindPose(PoolStack<Anim::AnimTree::Animation> *tree, Anim::AnimTree::Animation *anim);

    virtual float GetBlendCullThresh() const;

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    void ResetFootForwardStance(FootForward footForward)
    {
        // The board animations are authored for one foot forward: the other one plays them
        // mirrored and backwards.
        if (footForward == FOOTFORWARD_RIGHT)
        {
            mRelativeStance = (mNaturalStance == GOOFY) ? NATURAL : SWITCH;
            mIsAnimBoardBackwards = false;
            mIsMirrored = false;
        }
        else
        {
            mRelativeStance = (mNaturalStance == REGULAR) ? NATURAL : SWITCH;
            mIsAnimBoardBackwards = true;
            mIsMirrored = true;
        }
    }

    void ResetToRelativeStance(RelativeStance stance)
    {
        if ((mNaturalStance == GOOFY && stance == NATURAL) || (mNaturalStance == REGULAR && stance == SWITCH))
        {
            ResetFootForwardStance(FOOTFORWARD_RIGHT);
        }
        else
        {
            ResetFootForwardStance(FOOTFORWARD_LEFT);
        }
    }
};

// The commit callbacks of the "Animation_Skater" debug variables (defined in skateranim.cpp).
namespace AnimProSkater {

void SetProSkater(void *formal);

} // namespace AnimProSkater

void SetGestureSet(void *formal);

} // namespace Skater
} // namespace Sk8

#endif // ANIM_SKATERANIM_H
