// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealMemCard system interface: the platform services the memory card library is created with
/// (MemcardInterface::CreateInstance).

#ifndef REALMEMCARD_SYSTEM_H
#define REALMEMCARD_SYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>  // NULL

namespace EA
{
    namespace Allocator { class ICoreAllocator; }
    namespace Thread { struct ThreadParameters; }
}

namespace Realmc {

/// The services the game passes to the memory card library: the allocator, a string lookup
/// callback (string id to text) and the parameters of the library's worker thread.
struct SystemInterface
{
    EA::Allocator::ICoreAllocator *mAllocator;
    const char *(*mGetStrCallback)(int);
    EA::Thread::ThreadParameters *mThreadParameters;

    static void SetMemoryAllocator(EA::Allocator::ICoreAllocator *allocator);

    SystemInterface(SystemInterface *);

    // 0x838F12C0
    SystemInterface()
    {
        Clear();
    }

    // 0x838F12F0
    void Clear()
    {
        mAllocator = NULL;
        mGetStrCallback = NULL;
        mThreadParameters = NULL;
    }
};

} // namespace Realmc

#endif // REALMEMCARD_SYSTEM_H
