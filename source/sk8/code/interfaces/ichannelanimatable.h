// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IChannelAnimatable, the UCOM interface of an entity animated on named channels, and tChannelParams, the playback parameters of a channel.

#ifndef INTERFACES_ICHANNELANIMATABLE_H
#define INTERFACES_ICHANNELANIMATABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/animformats.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Anim {

struct tChannelParams;

/// UCOM interface of an entity whose animations play on named channels (Anim::ChannelAnimatable, the
/// skater's SkaterAnim): starting an animation on a channel directly, by transition or in sequence,
/// channel queries, ending channels early, channel influence, debug drawing.
struct IChannelAnimatable : public UCOM::IUnknown
{
    // 0x8283E1E0
    static const char *_IName()
    {
        return "IChannelAnimatable";
    }

    // 0x8283E1F0
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x828455B0
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IChannelAnimatable()
    {
    }

private:
    IChannelAnimatable(const IChannelAnimatable &);

protected:
    // 0x828455D0
    // Registers the interface with owner under _IName.
    IChannelAnimatable(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IChannelAnimatable &operator=(const IChannelAnimatable &);

public:
    virtual void InitChannelAnimatable(int maxChannelTreeSize, int maxChannels) = 0;

    virtual void ResetChannelAnimatable() = 0;

    virtual bool NewChannel(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, tChannelParams params) = 0;

    virtual bool TransitionTo(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, float transitionLength, tChannelParams params) = 0;

    virtual bool SequenceTo(const Util::FastString<36> &channelName, const Util::FastString<36> &animName, tChannelParams params) = 0;

    virtual bool HasChannel(const Util::FastString<36> &channelName) const = 0;

    virtual float TimeLeftInChannel(const Util::FastString<36> &channelName) const = 0;

    virtual void EndChannelPrematurely(const Util::FastString<36> &channelName) = 0;

    virtual void EndChannelPrematurely(const Util::FastString<36> &channelName, float blendOutLength, bool blendOutFromCurrentFrame) = 0;

    virtual void EndAllChannelsPrematurely() = 0;

    virtual void EndAllChannelsPrematurely(float blendOutLength, bool blendOutFromCurrentFrames) = 0;

    virtual bool GetChannelInfluence(const Util::FastString<36> &channelName, float &influence) const = 0;

    virtual bool SetChannelInfluence(const Util::FastString<36> &channelName, float influence) = 0;

    virtual void DebugDraw(int x, int y) const = 0;
};

/// Playback parameters of an animation channel: priority, looping, mirroring, speed and the blend in
/// and out (length, or from the first / to the last frame). Defaults: low priority, speed 1, 0.2 s
/// blends.
struct tChannelParams
{
    eChannelPriority priority;
    bool cycle;
    bool mirror;
    float playBackSpeed;
    float blendInLength;
    bool blendInToFirstFrame;
    float blendOutLength;
    bool blendOutFromLastFrame;

    // 0x82B20508
    tChannelParams()
        : priority(eChannelPriority_Low)
        , cycle(false)
        , mirror(false)
        , playBackSpeed(1.0f)
        , blendInLength(0.2f)
        , blendInToFirstFrame(false)
        , blendOutLength(0.2f)
        , blendOutFromLastFrame(false)
    {
    }

    // 0x82B20550
    void SetDefaults()
    {
        playBackSpeed = 1.0f;
        priority = eChannelPriority_Low;
        cycle = false;
        mirror = false;
        blendInToFirstFrame = false;
        blendOutFromLastFrame = false;
        blendInLength = 0.2f;
        blendOutLength = 0.2f;
    }
};

} // namespace Anim

#endif // INTERFACES_ICHANNELANIMATABLE_H
