// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProSystem: the Lion post-processing effects (bloom, blur, depth of field, fog, gloom, motion blur, palette, warp).
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them).

#ifndef LIONPOSTPROSYSTEM_H
#define LIONPOSTPROSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime

/// Singleton that sets up, updates and renders the post-processing plugins.
class cLionPostProSystem
{
    static cLionPostProSystem mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Set by AppInit (8 bytes to the next symbol in the map).

    // 0x83A44400
    static cLionPostProSystem *GetMe()
    {
        return &mSingleton;
    }

    void AppInit(EA::Allocator::ITaggedAllocator *, unsigned int);

    void AppDeInit();

    void Update(const cTime &, unsigned int);

    void Render(const cTime &, unsigned int, unsigned int, unsigned int);
};

#endif // LIONPOSTPROSYSTEM_H
