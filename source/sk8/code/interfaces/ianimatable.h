// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IAnimatable, the UCOM interface of an animated entity, and TransitionParams, how a new animation takes over.

#ifndef INTERFACES_IANIMATABLE_H
#define INTERFACES_IANIMATABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/animtree/animation.h"
#include "anim/posebufferext.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Attribute;
class Attributes;
class BlendPoseBuffer;

} // namespace AnimTree

class PlaybackData;

/// UCOM interface of an entity animated by animation trees (Anim::Animatable and its subclasses): playing,
/// sequencing and blending to animations, the base and current animation, tree attributes and construction
/// attributes, evaluation into pose buffers.
struct IAnimatable : public UCOM::IUnknown
{
    // 0x8283D300
    static const char *_IName()
    {
        return "IAnimatable";
    }

    // 0x8283D310
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x828431F8
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IAnimatable()
    {
    }

private:
    IAnimatable(const IAnimatable &);

protected:
    // 0x82843218
    // Registers the interface with owner under _IName.
    IAnimatable(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IAnimatable &operator=(const IAnimatable &);

public:
    virtual void Init(const PlaybackData *, const DataHeaderSt *, int, int, int) = 0;

    virtual void Clear() = 0;

    virtual void DebugDraw(int, int) const = 0;

    virtual bool PlayAnim(const Util::FastString<36> &, float, float) = 0;

    virtual bool SequenceAnim(const Util::FastString<36> &, float, float, eTransitionPlacement) = 0;

    virtual bool TransitionBlendAnim(const Util::FastString<36> &, float, float, float, bool, eTransitionPlacement) = 0;

    virtual bool TransitionChannelBlendAnim(const Util::FastString<36> &, float, float, float, bool, eTransitionPlacement, bool) = 0;

    virtual void AddTime(float) = 0;

    virtual AnimTree::Animation *GetBaseAnim() = 0;

    virtual const AnimTree::Animation *GetBaseAnim() const = 0;

    virtual AnimTree::Animation *GetCurrAnim() = 0;

    virtual const AnimTree::Animation *GetCurrAnim() const = 0;

    virtual const AnimTree::AnimProperty *GetAnimProp() const = 0;

    virtual bool Transitioning() const = 0;

    virtual const PlaybackData *GetPlaybackData() const = 0;

    virtual AnimTree::Animation *GetAnimTree(PoolStack<AnimTree::Animation> *, const Util::FastString<36> &) = 0;

    virtual void AddSettableAtt(const Util::FastString<30> &, float, bool) = 0;

    virtual void SetAttributes() = 0;

    virtual const AnimTree::Attributes &GetTreeAttrs() const = 0;

    virtual bool GetTreeAttr(const Util::FastString<30> &, AnimTree::Attribute &) const = 0;

    virtual void SetConstructionAttr(const Util::FastString<30> &, const Util::FastString<30> &) = 0;

    virtual void RemoveConstructionAttr(const Util::FastString<30> &) = 0;

    virtual bool HasConstructionAttr(const Util::FastString<30> &) const = 0;

    virtual void ClearConstructionAttrs() = 0;

    virtual void ProcessTreeAttrs() = 0;

    virtual const HierarchyData *GetHierarchy() const = 0;

    virtual unsigned int GetNbBones() const = 0;

    virtual void EvalCurrAnim() = 0;

    virtual void EvalBlendPose(AnimTree::BlendPoseBuffer &) = 0;

    virtual void UpdateTrajectoryNode() = 0;

    virtual PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetPoseBuffer() = 0;

    virtual const PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetPoseBuffer() const = 0;

    virtual PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetLocalPoseBuffer() = 0;

    virtual const PoseBufferExt<rw::math::vpu::Matrix44Affine> &GetLocalPoseBuffer() const = 0;
};

/// How an animation takes over from the current one (Animatable::TransitionAnim): sequence, blend or channel
/// blend, the blend length, where the transition goes in the tree, whether to blend from the current frame and
/// whether a channel blend takes its channels from the weights.
struct TransitionParams
{
    eTransType mTransType;
    float mBlendLength;
    eTransitionPlacement mTransPlacement;
    unsigned int mBlendWithCurrentFrame : 1;
    unsigned int mUseChannelFromWeights : 1;

    // 0x82A3A870
    // Default arguments as the __dflt_ctor_closure (0x82A50648) passes them.
    TransitionParams(eTransType transType = TRANS_TYPE_DEFAULT, float blendLength = 0.2f, bool blendWithCurrentFrame = false, eTransitionPlacement place = OVER, bool useChannelFromWeights = false)
        : mTransType(transType),
          mBlendLength(blendLength),
          mTransPlacement(place),
          mBlendWithCurrentFrame(blendWithCurrentFrame),
          mUseChannelFromWeights(useChannelFromWeights)
    {
    }
};

} // namespace Anim

#endif // INTERFACES_IANIMATABLE_H
