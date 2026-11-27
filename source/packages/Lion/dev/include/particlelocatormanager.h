// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleLocatorManager: block allocator of the Lion particle locators.

#ifndef PARTICLELOCATORMANAGER_H
#define PARTICLELOCATORMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "lionblockalloc.h"  // cLionBlockAlloc
class cParticleLocator;

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

/// Singleton that hands out the named particle locators from a cLionBlockAlloc (AppInit: 0xB0-byte items)
/// and keeps the time of the last Update for them.
class cParticleLocatorManager
{
    static cParticleLocatorManager mSingleton;
    cLionBlockAlloc mAllocator;
    cTime mTime;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *, const unsigned int);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    cParticleLocator *RegisterLocator(const char *);

    void UnRegisterLocator(cParticleLocator *);

    // 0x82A3CA88
    void Update(const cTime &aTime)
    {
        mTime = aTime;
    }

    // 0x831F2FD0: the time of the last Update (the locators interpolate their matrices to it).
    const cTime &GetTime() const
    {
        return mTime;
    }

    cParticleLocator *GetpFirstLocator();

    int GetLocatorCount() const;

    int GetLocatorLimit() const;

    // 0x82A3CA98
    static cParticleLocatorManager *GetMe()
    {
        return &cParticleLocatorManager::mSingleton;
    }
};

#endif // PARTICLELOCATORMANAGER_H
