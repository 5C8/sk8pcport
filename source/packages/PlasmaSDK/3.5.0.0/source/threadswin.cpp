// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeslThreadsWin: the Windows Threads (the system's Sleep and tick count), and Threads::Instance (PC twin of
/// threadsxb360.cpp).

#include "fesl/threads.h"

#include <windows.h>

namespace Fesl {

/// Windows implementation of the Fesl Threads interface (Sleep and GetCurMillis); the single instance is gInstance.
class FeslThreadsWin : private Threads
{
    // Threads::Instance hands out gInstance as the Threads in use.
    friend class Threads;

    static FeslThreadsWin gInstance;

    FeslThreadsWin();

    virtual ~FeslThreadsWin();

    virtual void Sleep(long msecs);

    virtual unsigned long GetCurMillis();
};

/// Sleeps for msecs milliseconds (the system's Sleep).
void FeslThreadsWin::Sleep(long msecs)
{
    ::Sleep(msecs);
}

/// Milliseconds since the system started (the system's tick count).
unsigned long FeslThreadsWin::GetCurMillis()
{
    return GetTickCount();
}

// The Threads object of the platform, which Threads::Instance hands out.
FeslThreadsWin FeslThreadsWin::gInstance;

/// The Threads object in use: the Windows one.
Threads *Threads::Instance()
{
    return &FeslThreadsWin::gInstance;
}

FeslThreadsWin::FeslThreadsWin()
{
}

FeslThreadsWin::~FeslThreadsWin()
{
}

} // namespace Fesl
