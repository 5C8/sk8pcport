// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomSystem: the Lion geometry effects (cube, cylinder, quad and sphere plugins).
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them, names UNPROVEN).

#ifndef LIONGEOMSYSTEM_H
#define LIONGEOMSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime

/// Singleton that sets up, updates and renders the geometry effect plugins.
class cLionGeomSystem
{
    static cLionGeomSystem mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Set by AppInit (4 bytes to the next singleton in the map).

    // 0x83A443E0
    static cLionGeomSystem *GetMe()
    {
        return &mSingleton;
    }

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    void Update(const cTime &, unsigned int);

    void Render(const cTime &, unsigned int, unsigned int, unsigned int);
};

#endif // LIONGEOMSYSTEM_H
