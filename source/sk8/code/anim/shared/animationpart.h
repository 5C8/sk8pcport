// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AnimationPart, the header of one bone group's packed SQT data in an animation clip.

#ifndef ANIM_SHARED_ANIMATIONPART_H
#define ANIM_SHARED_ANIMATIONPART_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Anim {

/// Header of one part of a packed animation: the bone masks of the group, a packed word and the
/// offset of the part's SQT frames (relative to the part). The channel coefficients follow it.
/// mBitField: bit 0 channel flag, bits 1-6 bone count - 1, bits 7-24 frame size, bits 25-29 name
/// index, bit 30 compressed translations, bit 31 uncompressed rotations.
struct AnimationPart
{
    unsigned int mMasks[6];
    unsigned int mBitField;
    unsigned int mSQTDataOffset;

    const unsigned int *GetMasks() const
    {
        return mMasks;
    }

    const int GetNameIndex() const
    {
        return (mBitField >> 25) & 0x1F;
    }

    void SetNameIndex(int index)
    {
        mBitField = (index << 25) & 0x3E000000 | mBitField & 0xC1FFFFFF;
    }

    const bool HasChannel() const;

    const unsigned int GetNbBones() const
    {
        return ((mBitField >> 1) & 0x3F) + 1;
    }

    const unsigned int GetFrameSize() const
    {
        return (mBitField >> 7) & 0x3FFFF;
    }

    const bool HasCompressedT() const
    {
        return (mBitField & 0x40000000) != 0;
    }

    const bool HasCompressedQ() const
    {
        return (mBitField & 0x80000000) == 0;
    }

    const void *GetSQTBuffer() const
    {
        return (char *)this + mSQTDataOffset;
    }

    const float *GetChannelCoefs() const
    {
        return (const float *)(this + 1);
    }
};

} // namespace Anim

#endif // ANIM_SHARED_ANIMATIONPART_H
