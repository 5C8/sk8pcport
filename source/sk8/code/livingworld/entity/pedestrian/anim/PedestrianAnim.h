// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::cPedestrianAnim: the channel animatable of a living-world pedestrian.

#ifndef LIVINGWORLD_ENTITY_PEDESTRIAN_ANIM_PEDESTRIANANIM_H
#define LIVINGWORLD_ENTITY_PEDESTRIAN_ANIM_PEDESTRIANANIM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/channelanimatable.h"

namespace Anim {

struct HierarchyData;
class PlaybackData;

} // namespace Anim

namespace Sk8 {

class Entity;

} // namespace Sk8

namespace Anim {

/// Pedestrian animation: a ChannelAnimatable evaluated either on the full skeleton (regular or
/// marquee) or at sim LOD into a pose buffer, with its own blend pose buffer, mirroring flag and a
/// copy of the animation properties that keeps "expired or looped" across updates.
class cPedestrianAnim : public ChannelAnimatable
{
    const HierarchyData *Hierarchy;
    unsigned int BindPoseSQTId;
    AnimTree::BlendPoseBuffer mBlendPoseBuffer;
    bool Mirrored;
    AnimTree::AnimProperty mAnimProp;

public:
    cPedestrianAnim(Sk8::Entity *owner, unsigned int bindposeId, const HierarchyData *hir);

    virtual ~cPedestrianAnim();

    virtual AnimTree::Animation *GetAnimTree(PoolStack<AnimTree::Animation> *tree, const Util::FastString<36> &animName);

    // 0x82B4ABA8 (#line: the assert reports line 36, as in the binary)
#line 36
    virtual void EvalCurrAnim() { XCORE_ASSERT_MSG(false, "Use EvalFullSkelCurrAnim or EvalSimLODlCurrAnim for the pedestrians"); }

    void EvalCurrAnimForSimLOD(const PlaybackData *pbd, unsigned int id, rw::math::vpu::Matrix44Affine *poseBuffer, bool updateOldTime, AnimCmdSys::ACSFetchMode blendFrames, float uniformScaleSize);

    void EvalCurrAnimFullSkelRegular(const PlaybackData *pbd, unsigned int id, bool updateOldTime, AnimCmdSys::ACSFetchMode blendFrames, float uniformScaleSize);

    void EvalCurrAnimFullSkelMarquee(const PlaybackData *pbd, unsigned int id, bool updateOldTime, AnimCmdSys::ACSFetchMode blendFrames, float uniformScaleSize);

    void RegenerateBlendPoseBuffer();

    bool IsMirrored() const;

    // 0x83072618
    void SetMirrored(bool mirror)
    {
        Mirrored = mirror;
    }

    rw::math::vpu::Matrix44Affine GetPoseBoneMatrix(int);

    rw::math::vpu::Matrix44Affine *GetPoseBoneMatrixBuffer();

    // The two overloads in source order: the compiler puts the last-declared one (const) first in
    // the vtable (slot 41, the non-const one in slot 42, as in the binary).
    // 0x82B4AC08
    virtual AnimTree::BlendPoseBuffer &GetBlendPoseBuffer()
    {
        return mBlendPoseBuffer;
    }

    // 0x82B4AC18
    virtual const AnimTree::BlendPoseBuffer &GetBlendPoseBuffer() const
    {
        return mBlendPoseBuffer;
    }

    // 0x82B4AC28
    virtual void AddTime(float dt)
    {
        const AnimTree::AnimProperty lastAnimProp = Animatable::mAnimProp;

        ChannelAnimatable::AddTime(dt);

        // Animatable::AddTime clears mHasExpiredOrLooped before recomputing it; the pedestrian's copy
        // also keeps the value from before this update, so an expiry or loop is not lost.
        mAnimProp = Animatable::mAnimProp;
        mAnimProp.mHasExpiredOrLooped |= lastAnimProp.mHasExpiredOrLooped;
    }

    // 0x82B4AD00
    virtual const AnimTree::AnimProperty *GetAnimProp() const
    {
        return &mAnimProp;
    }

protected:
    virtual AnimTree::Animation *AddBindPose(PoolStack<AnimTree::Animation> *tree, AnimTree::Animation *anim);

    virtual float GetBlendCullThresh() const;

public:
    void DebugDump(const rw::math::vpu::Vector3 &pos);
};

} // namespace Anim

#endif // LIVINGWORLD_ENTITY_PEDESTRIAN_ANIM_PEDESTRIANANIM_H
