// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionConvert: converter of Lion text effect files into Lion chunk data.

#ifndef LIONCONVERT_H
#define LIONCONVERT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

/// Singleton that converts the text form of a Lion effect file into chunk groups (behaviours,
/// descriptors, materials, waveforms, effects), with the allocator it was initialized with.
class cLionConvert
{
public:
    enum
    {
        eCHUNK_NONE = 0,
        eCHUNK_BEHAVIOUR = 1,
        eCHUNK_DESCRIPTOR = 2,
        eCHUNK_MATERIAL = 3,
        eCHUNK_WAVEFORM = 4,
        eCHUNK_EFFECT = 5,
        eCHUNK_LIMIT = 6,
    };

private:
    static cLionConvert mSingleton;
    EA::Allocator::ITaggedAllocator *mpAllocator;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    char *TextConvert(const char *, const unsigned int);

    void TextFree(char *);

    // Not in the binary (inlined everywhere: the library reads mSingleton.mpAllocator directly).
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x82A3CA18
    static cLionConvert *GetMe()
    {
        return &cLionConvert::mSingleton;
    }
};

#endif // LIONCONVERT_H
