// (c) Electronic Arts. All Rights Reserved.

/// \file
/// WaitOnAny / WaitOnAll: block until any or all of a set of jobs or job instances are done.
///
/// The library shipped without debug info, so this header was rebuilt from the binary's mangled names
/// (the PDB file lists name it; parameter names are reconstructions). WaitOnControl, the wait
/// callback's answer, was in entry_point.h in the generated tree. Declared without including the
/// job headers (JobInstanceHandle's header includes this one for WaitOnControl).

#ifndef JOB_MANAGER_WAIT_ON_H
#define JOB_MANAGER_WAIT_ON_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Jobs {

class Job;
class JobInstanceHandle;

/// What a wait callback tells a wait (JobInstanceHandle::WaitOn, WaitOnAny/WaitOnAll) to do.
enum WaitOnControl
{
    WAIT_ON_CANCEL = 0,
    WAIT_ON_CONTINUE = 1,
    WAIT_ON_YIELD_THEN_CONTINUE = 2,
};

// Each takes an array of count handles or jobs (or an array of pointers to them), an optional wait
// callback with its context (asked between checks; WAIT_ON_CANCEL stops waiting), and the time to sleep
// between checks (negative: do not sleep).
void WaitOnAny(const JobInstanceHandle *handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);
void WaitOnAny(const JobInstanceHandle **handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);
void WaitOnAll(const JobInstanceHandle *handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);
void WaitOnAll(const JobInstanceHandle **handles, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);
void WaitOnAny(const Job *jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);
void WaitOnAny(const Job **jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);
void WaitOnAll(const Job *jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);
void WaitOnAll(const Job **jobs, int count, WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs);

namespace Detail {

/**
  \brief One step of a wait loop: asks the callback, sleeps, and reports a wait that looks deadlocked.
  \param waitOnCallback            The wait callback (NULL: keep waiting); WAIT_ON_CANCEL stops the wait.
  \param callbackContext           Its argument.
  \param sleepInMs                 Time to sleep before the next check (negative: no sleep).
  \param ticksAtStartOfWait        GetTicks() when the wait began.
  \param displayedDeadlockWarning  Set once the timeout callback has been told (kept between steps).
  \return                          true to keep waiting.
*/
bool WaitOnYieldHelper(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs, unsigned __int64 ticksAtStartOfWait, bool &displayedDeadlockWarning);

} // namespace Detail

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_WAIT_ON_H
