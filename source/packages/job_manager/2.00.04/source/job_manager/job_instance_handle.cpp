// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobInstanceHandle: forwards to the handle's scheduler backend (enable, wait, events, barriers).
///
/// The library shipped without debug info, so this file was rebuilt from the binary (parameter and
/// local names from the Skate 2 PDB, job_manager 2.05.02).

#include "job_manager/job_instance_handle.h"
#include "job_manager/detail/scheduler_backend.h"
#include "job_manager/timer.h"
#include "job_manager/wait_on.h"

namespace EA {
namespace Jobs {

/**
  \brief Tells whether the job instance has finished.
*/
// 0x8311E988
bool JobInstanceHandle::IsDone() const
{
    return mSchedulerBackend->IsDone(*this);
}

/**
  \brief Gets the write that enables the job instance: storing value at location enables it.
  \param location  Receives the address to write.
  \param value     Receives the value to write there.
*/
// 0x8311E9A8
void JobInstanceHandle::GetEnabler(unsigned int *&location, unsigned int &value) const
{
    mSchedulerBackend->GetEnabler(*this, location, value);
}

/**
  \brief Adds an event run when the job instance begins or ends.
  \param event  The event.
  \param when   When it runs.
*/
// 0x8311E9D0
void JobInstanceHandle::AddEvent(const Event &event, Event::When when)
{
    mSchedulerBackend->AddEvent(*this, event, when);
}

/**
  \brief Adds a barrier to the job instance: the returned event, when added to other jobs, holds this
         one back until they have run it.
  \return The barrier event.
*/
// 0x8311E9F8
Event JobInstanceHandle::AddBarrier()
{
    return mSchedulerBackend->AddBarrier(*this);
}

/**
  \brief Sleeps the calling thread until the job instance is done (the job must allow it).
*/
// 0x8311EA48
void JobInstanceHandle::SleepOn() const
{
    mSchedulerBackend->SleepOn(*this);
}

/**
  \brief Enables the job instance (writes its enabler) and wakes the job threads.
*/
// 0x8311EA68
void JobInstanceHandle::Enable()
{
    unsigned int *location;
    unsigned int value;
    GetEnabler(location, value);
    *location = value;
    mSchedulerBackend->WakeThreads();
}

/**
  \brief Waits until the job instance is done (or the handle is invalid, or the callback cancels).
  \param waitOnCallback   Asked between checks; WAIT_ON_CANCEL stops the wait (NULL: wait).
  \param callbackContext  Its argument.
  \param sleepInMs        Time to sleep between checks (negative: do not sleep).
*/
// 0x83120EC0
void JobInstanceHandle::WaitOn(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs) const
{
    bool printedDeadlockWarning = false;
    const unsigned __int64 startTicks = GetTicks();
    while (Valid() && !IsDone()
           && Detail::WaitOnYieldHelper(waitOnCallback, callbackContext, sleepInMs, startTicks, printedDeadlockWarning))
    {
    }
}

} // namespace Jobs
} // namespace EA
