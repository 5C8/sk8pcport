// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightSystem: the Lion light effects.
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them).

#ifndef LIONLIGHTSYSTEM_H
#define LIONLIGHTSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime

/// Singleton that sets up, updates and renders the light effects.
class cLionLightSystem
{
    static cLionLightSystem mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Set by AppInit (4 bytes to the next singleton in the map).

    // 0x83A443F0
    static cLionLightSystem *GetMe()
    {
        return &mSingleton;
    }

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    void Update(const cTime &, unsigned int);

    void Render(const cTime &, unsigned int, unsigned int, unsigned int);
};

#endif // LIONLIGHTSYSTEM_H
