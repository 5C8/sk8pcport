// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore threading helpers: a stopwatch, a single-thread watchdog, and thread sleep / thread ID
/// forwards to EAThread.

#ifndef XCORE_IMPL_THREAD_H
#define XCORE_IMPL_THREAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assert.h"
#include "eathread/eathread.h"
#include "rw/core/timer/stopwatch.h"

namespace xcore {

/// A RenderWare stopwatch that does not start on construction.
class StopWatch : public rw::core::timer::Stopwatch
{
public:
    // 0x828809B8
    StopWatch(int units)
        : rw::core::timer::Stopwatch(static_cast<rw::core::timer::Stopwatch::Units>(units), false)
    {
    }
};

/// Guards code that only one thread may run at a time: for the watchdog's lifetime the guard
/// variable holds the ID of the thread inside (0 when none), and entering from another thread
/// while it is held asserts.
class WatchDog
{
    volatile unsigned __int64 &mId;

public:
    /**
      \brief Enters the guarded code: asserts that no other thread holds the guard, then holds it.
      \param id  The guard variable (0 when free).
    */
    // 0x82B74BA0
    WatchDog(volatile unsigned __int64 &id)
        : mId(id)
    {
        // The pointer-sized thread ID widens to 64 bits sign-extended (the binary's extsw).
        const unsigned __int64 threadId = (unsigned __int64)EA::Thread::GetThreadId();
#line 92
        XCORE_ASSERT_MSG(mId == 0 || mId == threadId, "Watchdog asset failed! Code being accessed by %d and %d", mId, (unsigned int)threadId);
        mId = threadId;
    }

    /// Leaves the guarded code: frees the guard.
    // 0x82B74C38
    ~WatchDog()
    {
        mId = 0;
    }
};

/**
  \brief Sleeps the calling thread.
  \param threadTime  Time to sleep (EAThread units).
*/
// 0x82880980
inline void ThreadSleep(unsigned int threadTime)
{
    EA::Thread::ThreadSleep(threadTime);
}

/// The calling thread's ID.
// 0x827EEB18
inline void *GetThreadId()
{
    return EA::Thread::GetThreadId();
}

} // namespace xcore

#endif // XCORE_IMPL_THREAD_H
