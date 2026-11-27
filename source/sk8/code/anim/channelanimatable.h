// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChannelAnimatable, an Animatable that also plays animations on named channels blended over its base animation.

#ifndef ANIM_CHANNELANIMATABLE_H
#define ANIM_CHANNELANIMATABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Animatable.h"
#include "anim/animtree/channelblend.h"
#include "entity/Entity.h"
#include "interfaces/ichannelanimatable.h"
#include "EASTL/hash_map.h"

namespace Anim {
namespace AnimTree {

class Transition;

} // namespace AnimTree
} // namespace Anim

namespace Sk8 {

class Entity;

} // namespace Sk8

namespace Anim {

/// Animatable with named channels (IChannelAnimatable): each channel plays an animation tree blended over the
/// channels below it (ChannelBlend nodes chained through mBase down to the base animation), with its own
/// transitions (sequence or blend) and priority. Channels, their trees and the name dictionary are allocated
/// by InitChannelAnimatable; mRootChannel is the top channel, whose blend node is the current animation.
class ChannelAnimatable : public Animatable, public IChannelAnimatable
{
public:
    /// One channel: its tree and transition tree slots, the blend node over the channel below (mBase), the
    /// transition nodes it can use (sequence or blend) and the one running, its parent channel and priority.
    struct Channel
    {
        PoolStack<AnimTree::Animation> *mChannelTree;
        PoolStack<AnimTree::Animation> *mTransitionTree;
        AnimTree::ChannelBlend mNode;
        AnimTree::Transition *mTransition;
        AnimTree::Sequence mSequence;
        AnimTree::TransitionBlend mTransitionBlend;
        bool mIsTransitioning;
        ChannelAnimatable::Channel *mParent;
        ChannelAnimatable::Channel *mBase;
        eChannelPriority mPriority;

    private:
        Channel(const Channel &);

    public:
        // 0x82845BF8
        Channel()
            : mChannelTree(NULL),
              mTransitionTree(NULL),
              mTransition(NULL),
              mIsTransitioning(false),
              mParent(NULL),
              mBase(NULL),
              mPriority(eChannelPriority_Low)
        {
        }

        // 0x8283E308
        void Clear()
        {
            mChannelTree = NULL;
            mTransitionTree = NULL;
            mIsTransitioning = false;
            mParent = NULL;
            mBase = NULL;
            mPriority = eChannelPriority_Low;
        }

    private:
        Channel &operator=(const Channel &);
    };

    typedef PoolStack<AnimTree::Animation> TreeSlot;
    typedef eastl::hash_map<Util::FastString<36>,ChannelAnimatable::Channel *,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> >,eastl::allocator,0> ChannelDict;
    typedef eastl::vector<ChannelAnimatable::Channel *,eastl::allocator> FreeChannels;
    typedef eastl::vector<PoolStack<AnimTree::Animation>,eastl::allocator> Trees;
    typedef eastl::vector<PoolStack<AnimTree::Animation> *,eastl::allocator> FreeTrees;
private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    static const int kMaxDefaultChannels = 3;
    int kMaxChannels;
    static const int kMaxNodesPerChannel = 20;
    int kMaxChannelTreeSize;
    ChannelAnimatable::Channel *mChannels;
    eastl::hash_map<Util::FastString<36>,ChannelAnimatable::Channel *,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> >,eastl::allocator,0> *mChannelDict;
    eastl::vector<ChannelAnimatable::Channel *,eastl::allocator> *mFreeChannels;
    eastl::vector<PoolStack<AnimTree::Animation>,eastl::allocator> *mTrees;
    eastl::vector<PoolStack<AnimTree::Animation> *,eastl::allocator> *mFreeTrees;
    ChannelAnimatable::Channel *mRootChannel;

public:
    // 0x828689F8
    ChannelAnimatable(Sk8::Entity *owner, eAnimLifeTime life)
        : Animatable(owner, life),
          IChannelAnimatable(owner),
          mChannels(NULL),
          mChannelDict(NULL),
          mFreeChannels(NULL),
          mTrees(NULL),
          mFreeTrees(NULL),
          mRootChannel(NULL)
    {
    }

    // 0x82868BA8
    virtual ~ChannelAnimatable()
    {
        delete[] mChannels;
        delete mChannelDict;
        delete mFreeChannels;
        delete mTrees;
        delete mFreeTrees;
    }

    virtual void InitChannelAnimatable(int maxChannelTreeSize, int maxChannels);

    virtual void ResetChannelAnimatable();

    virtual bool NewChannel(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, tChannelParams params);

    virtual bool TransitionTo(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, float transitionLength, tChannelParams params);

    virtual bool SequenceTo(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, tChannelParams params);

    // 0x8286C5D0
    virtual bool HasChannel(const Util::FastString<36> &channelName) const
    {
        ChannelDict::const_iterator it = mChannelDict->find(channelName);
        return it != mChannelDict->end();
    }

    virtual float TimeLeftInChannel(const Util::FastString<36> &channelName) const;

    virtual void EndChannelPrematurely(const Util::FastString<36> &channelName);

    virtual void EndChannelPrematurely(const Util::FastString<36> &channelName, float blendOutLength, bool blendOutFromCurrentFrame);

    virtual void EndAllChannelsPrematurely();

    virtual void EndAllChannelsPrematurely(float blendOutLength, bool blendOutFromCurrentFrames);

    virtual bool GetChannelInfluence(const Util::FastString<36> &channelName, float &influence) const;

    virtual bool SetChannelInfluence(const Util::FastString<36> &channelName, float influence);

    virtual void DebugDraw(int x, int y) const;

    // 0x82868AA8
    // The top channel's blend node, or the base animation when no channel plays.
    virtual AnimTree::Animation *GetCurrAnim()
    {
        if (mRootChannel != NULL)
            return &mRootChannel->mNode;
        return GetBaseAnim();
    }

    // 0x82868AD8
    virtual const AnimTree::Animation *GetCurrAnim() const
    {
        if (mRootChannel != NULL)
            return &mRootChannel->mNode;
        return GetBaseAnim();
    }

    // 0x82868B08
    // The base animation also goes under the bottom channel's blend node.
    virtual void SetBaseAnim(AnimTree::Animation *anim)
    {
        Animatable::SetBaseAnim(anim);
        if (mRootChannel != NULL)
        {
            Channel *channel = mRootChannel;
            while (channel->mBase != NULL)
                channel = channel->mBase;
            channel->mNode.SetBaseAnim(GetBaseAnim());
        }
    }

    // 0x82868D68
    virtual void AddTime(float dt)
    {
        UpdateTransitions();
        RemoveExpiredChannels();
        Animatable::AddTime(dt);
    }

private:
    bool StartTransition(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, float transitionLength, tChannelParams params, Animatable::eTransType transType);

    virtual void RemoveExpiredChannels();

    virtual void UpdateTransitions();

    void RemoveChannel(const Util::FastString<36> &channelName);

    virtual void CompleteTransition(ChannelAnimatable::Channel *channel);
};

} // namespace Anim

#endif // ANIM_CHANNELANIMATABLE_H
