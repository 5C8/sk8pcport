// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChannelAnimatable: named animation channels stacked by priority and blended over the base animation.

#include "channelanimatable.h"

#include "anim/animtree/mirror.h"
#include "debug/debugoverlay.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"

namespace Anim {

/**
  \brief Allocates the channels, the channel dictionary, the trees and their free lists.
  \param maxChannelTreeSize  Size in bytes of each tree's node buffer.
  \param maxChannels         Number of channels; each has two trees (its animation and a transition's).
*/
// 0x82869BF0
void ChannelAnimatable::InitChannelAnimatable(int maxChannelTreeSize, int maxChannels)
{
    kMaxChannelTreeSize = maxChannelTreeSize;
    kMaxChannels = maxChannels;

    mChannels = new (kMemCategory_Anim, "Channel List", GetXCoreMemFlags()) Channel[kMaxChannels];
    mChannelDict = new (kMemCategory_Anim, "Channel Dict", GetXCoreMemFlags()) ChannelDict;
    mFreeChannels = new (kMemCategory_Anim, "Channel Free List", GetXCoreMemFlags()) FreeChannels;
    mFreeChannels->reserve(kMaxChannels);
    mTrees = new (kMemCategory_Anim, "Channel Tree Pool", GetXCoreMemFlags()) Trees;
    mTrees->resize(kMaxChannels * 2);
    mFreeTrees = new (kMemCategory_Anim, "Channel Free Tree List", GetXCoreMemFlags()) FreeTrees;
    mFreeTrees->reserve(kMaxChannels * 2);

    for (int i = 0; i < kMaxChannels; ++i)
    {
        mFreeChannels->push_back(&mChannels[i]);
#line 32
        XCORE_ASSERT(static_cast<int>(mFreeChannels->size()) <= kMaxChannels);
    }

    for (Trees::iterator it = mTrees->begin(), itEnd = mTrees->end(); it != itEnd; ++it)
    {
        mFreeTrees->push_back(it);
#line 39
        XCORE_ASSERT(static_cast<int>(mFreeTrees->size()) <= kMaxChannels * 2);
        it->Resize(kMaxChannelTreeSize, kMaxNodesPerChannel, kMemCategory_Anim, GetXCoreMemFlags(), "Channel Tree");
    }
}

/**
  \brief Ends every channel: all channels and trees back on the free lists, then the Animatable is cleared.
*/
// 0x8286A150
void ChannelAnimatable::ResetChannelAnimatable()
{
    mChannelDict->clear();

    mFreeChannels->clear();
    for (int i = 0; i < kMaxChannels; ++i)
    {
        mChannels[i].Clear();
        mFreeChannels->push_back(&mChannels[i]);
#line 53
        XCORE_ASSERT(static_cast<int>(mFreeChannels->size()) <= kMaxChannels);
    }

    mFreeTrees->clear();
    for (Trees::iterator it = mTrees->begin(), itEnd = mTrees->end(); it != itEnd; ++it)
    {
        it->Clear();
        mFreeTrees->push_back(it);
#line 62
        XCORE_ASSERT(static_cast<int>(mFreeTrees->size()) <= kMaxChannels * 2);
    }

    mRootChannel = NULL;
    Animatable::Clear();
}

/**
  \brief Starts animName on a new channel, stacked by its priority.
  \param channelName  The channel's name (not playing yet).
  \param animName     The animation to play on it.
  \param params       Priority, cycling, mirroring, speed and the blend-in/blend-out of the channel.
  \return             Whether the channel started: false when the name already plays, no channel is free
                      or the animation is unknown.
*/
// 0x82872CF8 (#line: the assert reports line 109, as in the binary)
bool ChannelAnimatable::NewChannel(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, tChannelParams params)
{
    // The name must not play yet, and a channel must be free.
    ChannelDict::iterator dictIt = mChannelDict->find(channelName);
    if (dictIt == mChannelDict->end() && mFreeChannels->size() != 0)
    {
        Channel *channel = mFreeChannels->back();
        channel->mChannelTree = mFreeTrees->back();
        AnimTree::Animation *anim = Animatable::GetAnimTree(channel->mChannelTree, animName);
        if (anim != NULL)
        {
            anim->SetSpeed(params.playBackSpeed);
            AnimTree::Animation *channelAnim = AddBindPose(channel->mChannelTree, anim);
            if (params.mirror)
            {
                AnimTree::Mirror *mirror = channel->mChannelTree->Push<AnimTree::Mirror>();
                mirror->Init(channelAnim, GetHierarchy(), AnimCmdSys::UseTrajectoryWithoutAdjtoChildren);
                channelAnim = mirror;
            }

            // The new blend node goes over the current animation: the top channel's blend node or the base
            // animation.
            AnimTree::Animation *baseAnim = mRootChannel != NULL ? &mRootChannel->mNode : GetBaseAnim();
            channel->mNode.Init(baseAnim, channelAnim, params.cycle, params.blendInLength, params.blendInToFirstFrame, params.blendOutLength, params.blendOutFromLastFrame);
            mFreeChannels->pop_back();
            mFreeTrees->pop_back();
            (*mChannelDict)[channelName] = channel;
#line 109
            XCORE_ASSERT(static_cast<int>(mChannelDict->size()) <= kMaxChannels);
            channel->mPriority = params.priority;

            // The channels are stacked by priority, the highest on top (mRootChannel): the new one goes above
            // the first channel from the top whose priority is not higher, or under the bottom channel.
            if (mRootChannel == NULL)
            {
                mRootChannel = channel;
            }
            else
            {
                Channel *other = mRootChannel;
                while (other->mBase != NULL && other->mPriority > params.priority)
                    other = other->mBase;

                if (other->mPriority > params.priority)
                {
                    channel->mParent = other;
                    channel->mBase = other->mBase;
                    other->mBase = channel;
                    if (channel->mBase != NULL)
                        channel->mBase->mParent = channel;
                }
                else
                {
                    channel->mBase = other;
                    channel->mParent = other->mParent;
                    other->mParent = channel;
                    if (channel->mParent != NULL)
                        channel->mParent->mBase = channel;
                    else
                        mRootChannel = channel;
                }
            }
            return true;
        }
    }
    return false;
}

/**
  \brief Plays animName on the channel after its current animation (a Sequence); starts the channel when
         it does not play yet.
  \return Whether the animation started.
*/
// 0x82873050
bool ChannelAnimatable::SequenceTo(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, tChannelParams params)
{
    return StartTransition(channelName, animName, 0.0f, params, Animatable::SEQUENCE);
}

/**
  \brief Blends the channel from its current animation to animName over transitionLength seconds (a
         TransitionBlend); starts the channel when it does not play yet.
  \return Whether the animation started.
*/
// 0x828730C8
bool ChannelAnimatable::TransitionTo(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, float transitionLength, tChannelParams params)
{
    return StartTransition(channelName, animName, transitionLength, params, Animatable::BLEND);
}

/**
  \brief Starts a transition on a channel to animName, built in a free tree; a channel that does not play
         yet is started with NewChannel instead.
  \param transitionLength  Blend time (TransitionBlend only).
  \param transType         Animatable::SEQUENCE for a Sequence, otherwise a TransitionBlend.
  \return                  Whether the animation started (false when it is unknown).
*/
// 0x82871938 (#line: the assert reports line 197, as in the binary)
bool ChannelAnimatable::StartTransition(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, float transitionLength, tChannelParams params, Animatable::eTransType transType)
{
    ChannelDict::iterator dictIt = mChannelDict->find(channelName);
    if (dictIt == mChannelDict->end())
        return NewChannel(channelName, animName, params);

    // A transition still running on the channel is completed first.
    Channel *channel = dictIt->second;
    if (channel->mIsTransitioning)
        CompleteTransition(channel);

#line 197
    XCORE_ASSERT_MSG(!mFreeTrees->empty(), "Out of Trees");
    channel->mTransitionTree = mFreeTrees->back();
    AnimTree::Animation *anim = Animatable::GetAnimTree(channel->mTransitionTree, animName);
    if (anim != NULL)
    {
        anim->SetSpeed(params.playBackSpeed);
        AnimTree::Animation *toAnim = AddBindPose(channel->mTransitionTree, anim);
        if (params.mirror)
        {
            AnimTree::Mirror *mirror = channel->mTransitionTree->Push<AnimTree::Mirror>();
            mirror->Init(toAnim, GetHierarchy(), AnimCmdSys::UseTrajectoryWithoutAdjtoChildren);
            toAnim = mirror;
        }

        // The transition goes from the channel's animation to the new one and takes its place under the
        // channel's blend node; CompleteTransition later swaps the trees.
        if (transType == Animatable::SEQUENCE)
        {
            channel->mSequence.Init(toAnim, channel->mNode.GetChannelAnim());
            channel->mTransition = &channel->mSequence;
        }
        else
        {
            channel->mTransitionBlend.Init(toAnim, channel->mNode.GetChannelAnim(), transitionLength, false);
            channel->mTransition = &channel->mTransitionBlend;
        }
        channel->mNode.SetChannelAnim(channel->mTransition);
        channel->mIsTransitioning = true;
        mFreeTrees->pop_back();
        return true;
    }
    return false;
}

/**
  \brief The time left in a channel's animation.
  \return As in the binary: 0 for a channel that plays; for any other name the end iterator is read as a
          channel. The difference is also clamped with Min, so it is never positive.
*/
// 0x8286FDC8
float ChannelAnimatable::TimeLeftInChannel(const Util::FastString<36> &channelName) const
{
    ChannelDict::const_iterator dictIt = mChannelDict->find(channelName);
    if (dictIt != mChannelDict->end())
        return 0.0f;

    AnimTree::Animation *channelAnim = dictIt->second->mNode.GetChannelAnim();
    return rw::math::fpu::Min(channelAnim->GetLength() - channelAnim->GetTime(), 0.0f);
}

/**
  \brief Blends a channel out from now, with its own blend-out settings (ChannelBlend::BlendOutNow).
*/
// 0x8286FEA0
void ChannelAnimatable::EndChannelPrematurely(const Util::FastString<36> &channelName)
{
    ChannelDict::iterator dictIt = mChannelDict->find(channelName);
    if (dictIt != mChannelDict->end())
        dictIt->second->mNode.BlendOutNow();
}

/**
  \brief Blends a channel out from now over blendOutLength seconds.
  \param blendOutFromCurrentFrame  Hold the channel animation on its current frame while it blends out.
*/
// 0x8286FF40
void ChannelAnimatable::EndChannelPrematurely(const Util::FastString<36> &channelName, float blendOutLength, bool blendOutFromCurrentFrame)
{
    ChannelDict::iterator dictIt = mChannelDict->find(channelName);
    if (dictIt != mChannelDict->end())
        dictIt->second->mNode.BlendOutNow(blendOutLength, blendOutFromCurrentFrame);
}

/**
  \brief Blends every channel out from now, with their own blend-out settings.
*/
// 0x8284E410
void ChannelAnimatable::EndAllChannelsPrematurely()
{
    ChannelDict::iterator itEnd = mChannelDict->end();
    for (ChannelDict::iterator it = mChannelDict->begin(); it != itEnd; ++it)
        it->second->mNode.BlendOutNow();
}

/**
  \brief Blends every channel out from now over blendOutLength seconds.
  \param blendOutFromCurrentFrames  Hold the channel animations on their current frames while they blend out.
*/
// 0x8284E4D8
void ChannelAnimatable::EndAllChannelsPrematurely(float blendOutLength, bool blendOutFromCurrentFrames)
{
    ChannelDict::iterator itEnd = mChannelDict->end();
    for (ChannelDict::iterator it = mChannelDict->begin(); it != itEnd; ++it)
        it->second->mNode.BlendOutNow(blendOutLength, blendOutFromCurrentFrames);
}

/**
  \brief Reads a channel's influence (the scale of its blend weight).
  \return Whether the channel plays.
*/
// 0x82870008
bool ChannelAnimatable::GetChannelInfluence(const Util::FastString<36> &channelName, float &influence) const
{
    ChannelDict::const_iterator dictIt = mChannelDict->find(channelName);
    if (dictIt == mChannelDict->end())
        return false;

    influence = dictIt->second->mNode.GetInfluence();
    return true;
}

/**
  \brief Sets a channel's influence (the scale of its blend weight).
  \return Whether the channel plays.
*/
// 0x828700A0
bool ChannelAnimatable::SetChannelInfluence(const Util::FastString<36> &channelName, float influence)
{
    ChannelDict::iterator dictIt = mChannelDict->find(channelName);
    if (dictIt == mChannelDict->end())
        return false;

    dictIt->second->mNode.SetInfluence(influence);
    return true;
}

/**
  \brief Removes the channels whose blend node has expired.
*/
// 0x82871C58
void ChannelAnimatable::RemoveExpiredChannels()
{
    if (mRootChannel == NULL)
        return;

    for (ChannelDict::iterator it = mChannelDict->begin(); it != mChannelDict->end(); )
    {
        // RemoveChannel erases the entry: step past it first.
        ChannelDict::iterator channelIt = it++;
        if (channelIt->second->mNode.ChannelExpired())
            RemoveChannel(channelIt->first);
    }
}

/**
  \brief Completes the channel transitions that have finished.
*/
// 0x8284E5B0
void ChannelAnimatable::UpdateTransitions()
{
    if (mRootChannel == NULL)
        return;

    for (ChannelDict::iterator it = mChannelDict->begin(); it != mChannelDict->end(); ++it)
    {
        Channel *channel = it->second;
        if (channel->mIsTransitioning && channel->mTransition->TransitionComplete())
            CompleteTransition(channel);
    }
}

/**
  \brief Ends a channel's transition: the new animation goes under the blend node directly, the old tree
         goes back on the free list and the transition tree becomes the channel's tree.
*/
// 0x8286A380 (#line: the assert reports line 362, as in the binary)
void ChannelAnimatable::CompleteTransition(ChannelAnimatable::Channel *channel)
{
    channel->mNode.SetChannelAnim(channel->mTransition->GetToAnim());
    channel->mChannelTree->Clear();
    mFreeTrees->push_back(channel->mChannelTree);
#line 362
    XCORE_ASSERT(static_cast<int>(mFreeTrees->size()) <= kMaxChannels * 2);
    channel->mChannelTree = channel->mTransitionTree;
    channel->mIsTransitioning = false;
}

/**
  \brief Ends a channel: it and its trees go back on the free lists, and it is unlinked from the stack (the
         channel above it is blended over the one below, or the base animation).
*/
// 0x82870138 (#line: the asserts report lines 378, 382 and 388, as in the binary)
void ChannelAnimatable::RemoveChannel(const Util::FastString<36> &channelName)
{
    ChannelDict::iterator dictIt = mChannelDict->find(channelName);
    if (dictIt == mChannelDict->end())
        return;

    Channel *channel = dictIt->second;
    mFreeChannels->push_back(channel);
#line 378
    XCORE_ASSERT(static_cast<int>(mFreeChannels->size()) <= kMaxChannels);

    channel->mChannelTree->Clear();
    mFreeTrees->push_back(channel->mChannelTree);
    XCORE_ASSERT(static_cast<int>(mFreeTrees->size()) <= kMaxChannels * 2);

    if (channel->mIsTransitioning)
    {
        channel->mTransitionTree->Clear();
        mFreeTrees->push_back(channel->mTransitionTree);
        XCORE_ASSERT(static_cast<int>(mFreeTrees->size()) <= kMaxChannels * 2);
    }

    mChannelDict->erase(dictIt);

    Channel *parent = channel->mParent;
    Channel *base = channel->mBase;
    if (parent == NULL)
    {
        // The top channel: the one below (if any) becomes the top.
        if (base == NULL)
        {
            mRootChannel = NULL;
        }
        else
        {
            base->mParent = NULL;
            mRootChannel = base;
        }
    }
    else if (base == NULL)
    {
        // The bottom channel: the one above now blends over the base animation.
        parent->mBase = NULL;
        parent->mNode.SetBaseAnim(GetBaseAnim());
    }
    else
    {
        parent->mBase = base;
        base->mParent = parent;
        parent->mNode.SetBaseAnim(&base->mNode);
    }

    channel->Clear();
}

/**
  \brief Draws the Animatable's debug text, then one line per channel from the top: name, blend
         coefficient and influence.
*/
// 0x82862048 (#line: the assert reports line 440, as in the binary)
void ChannelAnimatable::DebugDraw(int x, int y) const
{
    typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

    Animatable::DebugDraw(x, y);

    y += 20;
    TheDebugOverlay::Get().DrawText2DOutlined(x, y, xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, "Channels:");

    // One line per channel, from the top channel down, 17 pixels apart.
    for (const Channel *channel = mRootChannel; channel != NULL; channel = channel->mBase)
    {
        // The dictionary maps names to channels: look the name up by channel.
        ChannelDict::const_iterator it = mChannelDict->begin();
        ChannelDict::const_iterator itEnd = mChannelDict->end();
        for (; it != itEnd; ++it)
        {
            if (it->second == channel)
                break;
        }
#line 440
        XCORE_ASSERT(it != itEnd);

        char buff[37];
        it->first.ToUpperString(buff);
        TheDebugOverlay::Get().DrawText2DOutlined(x, y + 17, xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, "%s (%+.3f : %+.3f)", buff, it->second->mNode.GetBlendCoef(), it->second->mNode.GetInfluence());
        y += 17;
    }
}

} // namespace Anim
