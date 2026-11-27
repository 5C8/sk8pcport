// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tAnimClipBlock: the attribute type naming the clips of a three-part animation.

#ifndef SK8EXTERN_ANIM_ANIMCLIPBLOCK_H
#define SK8EXTERN_ANIM_ANIMCLIPBLOCK_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Anim {

/// The clips of an animation played in three parts (into it, cycling, out of it): the living
/// world entity animation attributes' blocks (conversations, spectating). Defaults to the test clip.
struct tAnimClipBlock
{
    const char *IntoClip;
    const char *CycleClip;
    const char *OutClip;
    static const tAnimClipBlock kDefaultClipBlock;

    // 0x82B20250
    tAnimClipBlock()
    : IntoClip("HIP_TEST_01"),
          CycleClip("HIP_TEST_01"),
          OutClip("HIP_TEST_01")
    {
    }
};

} // namespace Anim

#endif // SK8EXTERN_ANIM_ANIMCLIPBLOCK_H
