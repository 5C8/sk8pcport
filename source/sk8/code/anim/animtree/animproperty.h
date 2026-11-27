// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AnimProperty, the playback state an animation node reports (playing, expired or looped).

#ifndef ANIM_ANIMTREE_ANIMPROPERTY_H
#define ANIM_ANIMTREE_ANIMPROPERTY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Anim {
namespace AnimTree {

/// Playback state of an animation: whether it plays, and whether/when it expires or loops.
class AnimProperty
{
public:
    bool mIsPlaying;
    bool mHasExpiredOrLooped;
    float mHasExpiredOrLoopedByTime;
    float mTimeToExpireOrLoop;

    AnimProperty()
    : mHasExpiredOrLoopedByTime(-1.0f),
      mIsPlaying(false),
      mTimeToExpireOrLoop(-1.0f),
      mHasExpiredOrLooped(false)
    {
    }

    ~AnimProperty()
    {
    }

    void Reset()
    {
        mHasExpiredOrLoopedByTime = -1.0f;
        mIsPlaying = false;
        mTimeToExpireOrLoop = -1.0f;
        mHasExpiredOrLooped = false;
    }
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_ANIMPROPERTY_H
