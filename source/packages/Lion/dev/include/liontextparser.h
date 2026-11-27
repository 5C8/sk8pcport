// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionTextParser: loads Lion effect definitions from their text form.
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them).

#ifndef LIONTEXTPARSER_H
#define LIONTEXTPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "lioneffect.h"  // cLionEffectDefinition
class iLionTokeniserWriter;

/// Singleton parser of Lion effect text files (version 3 and later; older text goes through cLionConvert first).
class cLionTextParser
{
    static cLionTextParser mSingleton;
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Set by AppInit, otherwise unused (strip73: from the code).

public:
    // 0x83A442D8
    static cLionTextParser *GetMe()
    {
        return &mSingleton;
    }

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionEffectDefinition *TextLoad(const char *, unsigned int);

    void TextUnLoad(const char *, unsigned int);

    void UnLoad(cLionEffectDefinition *);

    void TextSave(cLionEffectDefinition *, iLionTokeniserWriter *);

    float GetVersion(const char *, unsigned int);
};

#endif // LIONTEXTPARSER_H
