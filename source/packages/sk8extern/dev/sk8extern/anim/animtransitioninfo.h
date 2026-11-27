// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tAnimTransitionInfo: the attribute type describing a transition into an animation clip.

#ifndef SK8EXTERN_ANIM_ANIMTRANSITIONINFO_H
#define SK8EXTERN_ANIM_ANIMTRANSITIONINFO_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Anim {

/// A transition into a clip (the living world entity animation attributes, e.g. the walk turns):
/// the clip, the window in which it may branch, the blend time and the time offset into the clip.
/// Defaults to the test clip with a 0.1 s blend.
struct tAnimTransitionInfo
{
    const char *Clip;
    float BranchWindow;
    float TransitionBlendTime;
    float TargetOffsetTime;
    static const tAnimTransitionInfo kDefaultInfoBlock;

    // 0x82B20270
    tAnimTransitionInfo()
    : Clip("HIP_TEST_01"),
          BranchWindow(0.0),
          TransitionBlendTime(0.1f),
          TargetOffsetTime(0.0)
    {
    }
};

} // namespace Anim

#endif // SK8EXTERN_ANIM_ANIMTRANSITIONINFO_H
