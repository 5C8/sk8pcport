// (c) Electronic Arts. All Rights Reserved.

/// \file
/// WaitOnAny / WaitOnAll over jobs or job instances, and the wait step every job manager wait uses.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (helper names
/// from the mangled names of the binary's anonymous-namespace functions; names of locals are
/// reconstructions). The unity build defines gTimeOutCallback earlier (job_scheduler.cpp), which
/// GetTimeOutCallback here inlines to.

#include "job_manager/wait_on.h"
#include "job_manager/job.h"
#include "job_manager/job_instance_handle.h"
#include "job_manager/job_scheduler.h"
#include "job_manager/timer.h"
#include "eathread/eathread.h"

#include <xtl.h>

namespace EA {
namespace Jobs {

namespace {

// IsDone for each kind of wait list element; a NULL pointer element counts as valueIfNull.

// 0x8311F360
bool IsDone(const JobInstanceHandle *jih, bool valueIfNull)
{
    return jih ? jih->IsDone() : valueIfNull;
}

// 0x8311F390
bool IsDone(const JobInstanceHandle &jih, bool)
{
    return jih.IsDone();
}

// 0x831213D0
bool IsDone(const Job *job, bool valueIfNull)
{
    return job ? job->IsDone() : valueIfNull;
}

// 0x831213E8
bool IsDone(const Job &job, bool)
{
    return job.IsDone();
}

// The ways WaitOnImpl combines the elements' states: all done, any done.

// 0x8311F3B0
bool And(bool a, bool b)
{
    return a && b;
}

// 0x8311F3D8
bool Or(bool a, bool b)
{
    return a || b;
}

} // namespace

namespace Detail {

/**
  \brief One step of a wait loop: asks the callback, sleeps, yields if asked, and after 8 seconds asks
         the time-out callback whether the wait (which looks deadlocked) may go on.
  \param waitOnCallback            The wait callback (NULL: keep waiting); WAIT_ON_CANCEL stops the wait.
  \param callbackContext           Its argument.
  \param sleepInMs                 Time to sleep before the next check (negative: no sleep).
  \param ticksAtStartOfWait        GetTicks() when the wait began.
  \param displayedDeadlockWarning  Skips the time-out check when set (this version never sets it).
  \return                          true to keep waiting.
*/
// 0x8311F400
bool WaitOnYieldHelper(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs, unsigned __int64 ticksAtStartOfWait, bool &displayedDeadlockWarning)
{
    WaitOnControl control = WAIT_ON_YIELD_THEN_CONTINUE;

    if (waitOnCallback)
    {
        control = waitOnCallback(callbackContext);
        if (control == WAIT_ON_CANCEL)
            return false;
    }

    if (sleepInMs >= 0)
        EA::Thread::ThreadSleep((EA::Thread::ThreadTime)sleepInMs);

    if (control == WAIT_ON_YIELD_THEN_CONTINUE)
    {
        // Let the other hardware thread of the core run for a while (16 yield hints; a loop of them
        // is not unrolled by this compiler).
        YieldProcessor(); YieldProcessor(); YieldProcessor(); YieldProcessor();
        YieldProcessor(); YieldProcessor(); YieldProcessor(); YieldProcessor();
        YieldProcessor(); YieldProcessor(); YieldProcessor(); YieldProcessor();
        YieldProcessor(); YieldProcessor(); YieldProcessor(); YieldProcessor();
    }

    if (!displayedDeadlockWarning && (TicksToSeconds(GetTicks() - ticksAtStartOfWait) > 8.0f) && GetTimeOutCallback() && !GetTimeOutCallback()())
        return false;

    return true;
}

} // namespace Detail

namespace {

/**
  \brief Waits until the elements' done states, combined, say done (or the wait is cancelled).
  \tparam kStartValue  The combination of no element (false for any, true for all).
  \tparam Combine      Or (any) or And (all).
  \tparam T            The element: a job or job instance handle, or a pointer to one.
*/
// 0x83120608: <false, Or, const JobInstanceHandle>
// 0x831206D8: <false, Or, const JobInstanceHandle *>
// 0x831207C0: <true, And, const JobInstanceHandle>
// 0x83120890: <true, And, const JobInstanceHandle *>
// 0x83122378: <false, Or, const Job>
// 0x83122438: <false, Or, const Job *>
// 0x83122508: <true, And, const Job>
// 0x831225C8: <true, And, const Job *>
template <bool kStartValue, bool (*Combine)(bool, bool), typename T>
void WaitOnImpl(T *items, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    bool displayedDeadlockWarning = false;
    const unsigned __int64 startTicks = GetTicks();

    bool done;
    bool keepWaiting;
    do
    {
        done = kStartValue;
        for (int i = 0; i < count; ++i)
            done = Combine(done, IsDone(items[i], done));

        // The wait step runs even when the elements are done.
        keepWaiting = Detail::WaitOnYieldHelper(waitOnCallback, callbackContext, sleepInMs, startTicks, displayedDeadlockWarning);
    }
    while (!done && keepWaiting);
}

} // namespace

// 0x831213F0
void WaitOnAny(const JobInstanceHandle *handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<false, Or>(handles, count, waitOnCallback, callbackContext, sleepInMs);
}

// 0x831213F8
void WaitOnAny(const JobInstanceHandle **handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<false, Or>(handles, count, waitOnCallback, callbackContext, sleepInMs);
}

// 0x83121400
void WaitOnAll(const JobInstanceHandle *handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<true, And>(handles, count, waitOnCallback, callbackContext, sleepInMs);
}

// 0x83121408
void WaitOnAll(const JobInstanceHandle **handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<true, And>(handles, count, waitOnCallback, callbackContext, sleepInMs);
}

// 0x83123600
void WaitOnAny(const Job *jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<false, Or>(jobs, count, waitOnCallback, callbackContext, sleepInMs);
}

// 0x83123608
void WaitOnAny(const Job **jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<false, Or>(jobs, count, waitOnCallback, callbackContext, sleepInMs);
}

// 0x83123610
void WaitOnAll(const Job *jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<true, And>(jobs, count, waitOnCallback, callbackContext, sleepInMs);
}

// 0x83123618
void WaitOnAll(const Job **jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs)
{
    WaitOnImpl<true, And>(jobs, count, waitOnCallback, callbackContext, sleepInMs);
}

} // namespace Jobs
} // namespace EA
