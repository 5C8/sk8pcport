// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobThread: starting, ending and joining a local job thread, and its run loop.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (function order
/// from Skate It's job_manager 2.02.00); the #line directive puts Run's assert on the binary's line 66.

#include "local_job_thread.h"
#include "local_backend.h"
#include "eaassert/eaassert.h"

namespace EA {
namespace Jobs {
namespace LocalBackend {

/**
  \brief Makes a free thread slot (no thread started, default parameters).
*/
// 0x83121B40
JobThread::JobThread()
    : mBackend(0),
      mNotInUse(true),
      mEndRequested(false)
{
}

/**
  \brief Starts the thread with the given parameters, running jobs of backend.
  \param jtp      The thread's parameters (stack, priority, processor, name, job affinity).
  \param backend  The backend whose jobs it runs.
*/
// 0x8311FA98
void JobThread::Start(const JobThreadParameters &jtp, LocalBackend &backend)
{
    mJtp = jtp;
    mBackend = &backend;
    mNotInUse = false;
    mEndRequested = false;

    EA::Thread::ThreadParameters eaTp;
    eaTp.mpName = mJtp.ptrToName;
    eaTp.mnProcessor = mJtp.processor;
    eaTp.mnPriority = mJtp.priority;
    eaTp.mnStackSize = mJtp.stackSize;
    mHandle.Begin(this, NULL, &eaTp, EA::Thread::Thread::GetGlobalRunnableClassUserWrapper());
}

// 0x8311FB38
JobThreadParameters JobThread::GetParameters() const
{
    return mJtp;
}

/**
  \brief Asks the thread to end after its current job.
*/
// 0x8311FB60
void JobThread::RequestEnd()
{
    mEndRequested = true;
}

/**
  \brief Waits for a started thread to end, then frees the slot.
*/
// 0x8311FB70
void JobThread::WaitForEnd()
{
    if (!mNotInUse)
        mHandle.WaitForEnd();
    mNotInUse = true;
}

#line 58
/**
  \brief The thread's loop: runs ready jobs of its affinity until the end is requested, napping on
         the backend's thread event (1 ms) whenever there is none.
  \return 0.
*/
// 0x8311FBC0
int JobThread::Run(void *)
{
    EA_ASSERT(0 != mBackend);

    while (!mEndRequested)
    {
        if (!mBackend->RunSingleJob(mJtp.affinity))
            mBackend->PutMeToSleep(1);
    }

    return 0;
}

} // namespace LocalBackend
} // namespace Jobs
} // namespace EA
