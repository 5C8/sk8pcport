// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Animatable, the base of the animated entities: plays animation trees built from its PlaybackData
/// and evaluates them into pose buffers.

#ifndef ANIM_ANIMATABLE_H
#define ANIM_ANIMATABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animatablestore.h"
#include "playbackdata.h"
#include "xcore/containers/xfixed_map.h"
#include "anim/animtree/settableatt.h"
#include "anim/animcmd/extractpacked.h"
#include "physics/physdata.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "anim/animtree/animproperty.h"
#include "anim/animtree/pose.h"
#include "interfaces/ianimatable.h"

namespace Anim {
namespace AnimTree {

class BlendPoseBuffer;
class Transition;

} // namespace AnimTree
} // namespace Anim

namespace Sk8 {
namespace Physics {

struct AnimOutPhysIn;

} // namespace Physics
} // namespace Sk8

namespace UCOM {

class Object;

} // namespace UCOM

namespace Anim {

/// IAnimatable implementation shared by the animated entities (ChannelAnimatable, the skater, pedestrians):
/// builds animation trees from its PlaybackData into pooled tree storage (mTreeStore, mTransitionStore),
/// plays the base animation and the transitions to new ones, collects the tree's attributes, and evaluates
/// the current animation into the world and local pose buffers.
class Animatable : public IAnimatable
{
public:
    enum eTransType
    {
        SEQUENCE = 0,
        BLEND = 1,
        CHANNELBLEND = 2,
    };

protected:
    Util::FastString<36> mBaseAnimName;
    const PlaybackData *mPlaybackData;
    const DataHeaderSt *mBindPose;
    int mNbBones;
    AnimTree::SettableAtts mSettableAtts;
    AnimTree::Attributes mTreeAttrs;
    SQTData mTrajectory;
    PoseBufferExt<rw::math::vpu::Matrix44Affine> mPoseBuffer;
    PoseBufferExt<rw::math::vpu::Matrix44Affine> mLocalPoseBuffer;
    AnimTree::Pose mBindPoseNode;
    AnimTree::AnimProperty mAnimProp;
private:
    const eAnimLifeTime mLife;
    AnimTree::Animation *mBaseAnim;
    xcore::xfixed_map<Util::FastString<30>,Util::FastString<30>,2,0,6,0,eastl::less<Util::FastString<30> > > mConstructionMap;
    TreeStore mTreeStore;
    TransitionStore mTransitionStore;

public:
    Animatable(UCOM::Object *owner, eAnimLifeTime life);

    virtual ~Animatable();

    virtual void Init(const PlaybackData *playbackData, const DataHeaderSt *pose, int maxTreeSize, int maxNumTrees, int maxNumTransitionBlends);

    virtual void Clear();

    virtual void DebugDraw(int x, int y) const;

    virtual bool PlayAnim(const Util::FastString<36> &animName, float playBackSpeed, float timeOffset);

    virtual bool SequenceAnim(const Util::FastString<36> &animName, float playBackSpeed, float timeOffset, eTransitionPlacement place);

    virtual bool TransitionBlendAnim(const Util::FastString<36> &animName, float transitionLength, float playBackSpeed, float timeOffset, bool blendFromCurrentFrame, eTransitionPlacement place);

    virtual bool TransitionChannelBlendAnim(const Util::FastString<36> &animName, float transitionLength, float playBackSpeed, float timeOffset, bool blendFromCurrentFrame, eTransitionPlacement place, bool useChannelFromWeights);

    // 0x82868870
    virtual void AddTime(float dt)
    {
        UpdateTransitions();
        mAnimProp.Reset();
        AnimTree::Animation *currAnim = GetCurrAnim();
        if (currAnim != NULL)
        { SK8_MOD_offboard(Mods::OffBoard::PhaseScope obPhase(this);)  // MOD(offboard): cadence for phase-driven clips
            currAnim->AddTime(dt, &mAnimProp);
            mAnimProp.mIsPlaying = true;
        }
    }

    // 0x82867C68
    virtual const AnimTree::Animation *GetBaseAnim() const
    {
        return mBaseAnim;
    }

    // 0x82867C48
    virtual AnimTree::Animation *GetBaseAnim()
    {
        return mBaseAnim;
    }

    // 0x82867C58
    virtual const AnimTree::Animation *GetCurrAnim() const
    {
        return mBaseAnim;
    }

    // 0x82867C38
    virtual AnimTree::Animation *GetCurrAnim()
    {
        return mBaseAnim;
    }

    // 0x82867C78
    virtual const AnimTree::AnimProperty *GetAnimProp() const
    {
        return &mAnimProp;
    }

    virtual bool Transitioning() const;

    // 0x82867BB8
    virtual const PlaybackData *GetPlaybackData() const
    {
        return mPlaybackData;
    }

    // 0x82870D58 (#line: the assert reports line 179, as in the binary)
    virtual AnimTree::Animation *GetAnimTree(PoolStack<AnimTree::Animation> *tree, const Util::FastString<36> &animName)
    {
#line 179
        XCORE_ASSERT(tree);
        return mPlaybackData->GetAnimTree(*tree, animName, &mConstructionMap);
    }

    PoolStack<AnimTree::Animation> *GetTempTree();

    void ReleaseTempTree(AnimTree::Animation *);

    virtual void AddSettableAtt(const Util::FastString<30> &AttrName, float AttrValue, bool isNorm);

    virtual void SetAttributes();

    // 0x82867BC8
    virtual const AnimTree::Attributes &GetTreeAttrs() const
    {
        return mTreeAttrs;
    }

    virtual bool GetTreeAttr(const Util::FastString<30> &attName, AnimTree::Attribute &attribute) const;

    // 0x82872C70
    virtual void SetConstructionAttr(const Util::FastString<30> &key, const Util::FastString<30> &attrName)
    {
        mConstructionMap[key] = attrName;
    }

    // 0x82868480
    virtual void RemoveConstructionAttr(const Util::FastString<30> &key)
    {
        eastl::map<Util::FastString<30>,Util::FastString<30>,eastl::less<Util::FastString<30> >,eastl::fixed_node_pool<56,6,4,0,0,xcore::eastl_allocator<2,0> > >::iterator it = mConstructionMap.find(key);
        if (it != mConstructionMap.end())
            mConstructionMap.erase(it);
    }

    // 0x828685C8
    virtual bool HasConstructionAttr(const Util::FastString<30> &key) const
    {
        return mConstructionMap.find(key) != mConstructionMap.end();
    }

    // 0x82868028
    virtual void ClearConstructionAttrs()
    {
        mConstructionMap.clear();
    }

    virtual void ProcessTreeAttrs();

    virtual const HierarchyData *GetHierarchy() const;

    // 0x82A3AB30
    int GetNumBones()
    {
        return mNbBones;
    }

    virtual unsigned int GetNbBones() const;

    virtual void EvalCurrAnim();

    virtual void EvalBlendPose(AnimTree::BlendPoseBuffer &buffer);

    virtual void UpdateTrajectoryNode();

    void GetPhysInitData(Sk8::Physics::Init_AnimPhysicsData &data);

    void GetPhysUpdateData(Sk8::Physics::AnimOutPhysIn &data, const float timeDelta);

    // 0x82867BD8
    virtual PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetPoseBuffer()
    {
        return mPoseBuffer;
    }

    // 0x82867BE8
    virtual const PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetPoseBuffer() const
    {
        return mPoseBuffer;
    }

    // 0x82867BF8
    virtual PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetLocalPoseBuffer()
    {
        return mLocalPoseBuffer;
    }

    // 0x82867C08
    virtual const PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetLocalPoseBuffer() const
    {
        return mLocalPoseBuffer;
    }

protected:
    bool TransitionAnim(const Util::FastString<36> &animName, float playBackSpeed, Animatable::eTransType transType, float transitionLength, float timeOffset, bool blendFromCurrentFrame, eTransitionPlacement place, bool useChannelFromWeights);

    void UpdateTransitions();

    virtual AnimTree::Animation *AddBindPose(PoolStack<AnimTree::Animation> *tree, AnimTree::Animation *anim);

    void SetPlaybackData(const PlaybackData *playbackData);

    // 0x82867C28
    virtual void SetBaseAnim(AnimTree::Animation *anim)
    {
        mBaseAnim = anim;
    }

    // 0x8283D558
    // Memory flags for the allocations of the animatable's trees: permanent memory unless it is transient.
    unsigned int GetXCoreMemFlags() const
    {
        return mLife == TRANSIENT ? EA::Allocator::MEM_TEMP : EA::Allocator::MEM_PERM;
    }

    // 0x82867C18
    virtual float GetBlendCullThresh() const
    {
        return 0.0f;
    }

private:
    void ReleaseAllTransitions(AnimTree::Animation *anim);

    void ForceTransitionRelease(AnimTree::Transition *trans);
};

void NormalizeBase(const rw::math::vpu::Matrix44Affine &daBase, rw::math::vpu::Matrix44Affine &normBase);

void NormalizePose(int nbBones, rw::math::vpu::Matrix44Affine *daPose, rw::math::vpu::Matrix44Affine *normPose);

} // namespace Anim

#endif // ANIM_ANIMATABLE_H
