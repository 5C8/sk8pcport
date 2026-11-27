// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::AudioAllocator: the ICoreAllocator the audio libraries allocate through.

#ifndef AUDIO_AUDIOALLOCATOR_H
#define AUDIO_AUDIOALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator.h"
#include "xcore/impl/xallocator.h"

namespace Sk8 {
namespace Audio {

/// An ICoreAllocator over an xcore allocator that forces the flags, alignment and alignment
/// offset given at construction (where they are not 0) on every allocation.
class AudioAllocator : public EA::Allocator::ICoreAllocator
{
    xcore::Allocator &mAllocator;
    unsigned int mFlags;
    unsigned int mAlign;
    unsigned int mAlignOffset;

public:
    AudioAllocator(xcore::Allocator &xcoreallocator, unsigned int flags, unsigned int align, unsigned int alignOffset)
    : mAllocator(xcoreallocator),
      mFlags(flags),
      mAlign(align),
      mAlignOffset(alignOffset)
    {
    }

    virtual ~AudioAllocator()
    {
    }

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags)
    {
        if (mFlags != 0)
            flags = mFlags;
        return mAllocator.Alloc(size, name, flags);
    }

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset)
    {
        if (mFlags != 0)
            flags = mFlags;
        if (mAlign != 0)
            align = mAlign;
        if (mAlignOffset != 0)
            alignOffset = mAlignOffset;
        return mAllocator.Alloc(size, name, flags, align, alignOffset);
    }

    virtual void Free(void *block, unsigned int size)
    {
        mAllocator.Free(block, size);
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_AUDIOALLOCATOR_H
