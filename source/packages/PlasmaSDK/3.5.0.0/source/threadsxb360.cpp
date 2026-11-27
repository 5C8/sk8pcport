// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeslThreadsXbox: the Xbox 360 Threads (the system's Sleep and tick count), and Threads::Instance.

#include "fesl/threads.h"

#include <xtl.h>

namespace Fesl {

/// Xbox 360 implementation of the Fesl Threads interface (Sleep and GetCurMillis); the single instance is gInstance.
class FeslThreadsXbox : private Threads
{
    // Threads::Instance hands out gInstance as the Threads in use.
    friend class Threads;

    static FeslThreadsXbox gInstance;

    FeslThreadsXbox();

    virtual ~FeslThreadsXbox();

    virtual void Sleep(long msecs);

    virtual unsigned long GetCurMillis();
};







/// Sleeps for msecs milliseconds (the system's Sleep).
// 0x832738C8
void FeslThreadsXbox::Sleep(long msecs)
{
    ::Sleep(msecs);
}


/// Milliseconds since the console started (the system's tick count).
// 0x832738F8
unsigned long FeslThreadsXbox::GetCurMillis()
{
    return GetTickCount();
}


// The Threads object of the platform, which Threads::Instance hands out.
FeslThreadsXbox FeslThreadsXbox::gInstance;





/// The Threads object in use: the Xbox 360 one.
// 0x8323FB90
Threads *Threads::Instance()
{
    return &FeslThreadsXbox::gInstance;
}

// 0x8323FBC0
FeslThreadsXbox::FeslThreadsXbox()
{
}

// 0x8323FC08
FeslThreadsXbox::~FeslThreadsXbox()
{
}

} // namespace Fesl
