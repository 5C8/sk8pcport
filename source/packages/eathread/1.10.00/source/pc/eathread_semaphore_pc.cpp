// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::Semaphore on Windows/Xbox 360: a kernel semaphore, with a fast user-space count in
/// front of it for intra-process semaphores.

#include "eathread/eathread_semaphore.h"

#include "eathread/eathread.h"

#include <string.h>
#include <xtl.h>

// The maximum count the kernel semaphore is created with.
enum { kSemaphoreMaxCount = 0x3FFFFFFF };

/**
  \brief Sets up an uninitialized intra-process semaphore (no handle, count 0).
*/
// 0x831FDCD8
EASemaphoreData::EASemaphoreData()
: mhSemaphore(NULL),
  mnCount(0),
  mnCancelCount(0),
  mbIntraProcess(true)
{
}

/**
  \brief Accounts for waits that timed out on the fast (intra-process) path.

  Each such waiter had decremented mnCount but will never take the post meant for it. As long as
  mnCount is negative (threads are counted as waiting), the canceled waits are given back to it,
  without raising it above 0; whatever cannot be given back yet is kept in mnCancelCount for a later
  Post.

  \param cancelCount  Number of canceled waits.
*/
// 0x831FDCF8
void EASemaphoreData::UpdateCancelCount(int cancelCount)
{
    if (cancelCount > 0)
    {
        int count = mnCount;

        while (count < 0)
        {
            int newCount = count + cancelCount;
            if (newCount > 0)
                newCount = 0;

            // On failure another thread changed mnCount: retry with the value it holds now.
            const int expectedCount = count;
            count = InterlockedCompareExchange((LONG volatile *)&mnCount, newCount, expectedCount);

            if (count == expectedCount)
            {
                cancelCount -= newCount - count;
                break;
            }
        }

        if (cancelCount > 0)
            InterlockedExchangeAdd((LONG volatile *)&mnCancelCount, cancelCount);
    }
}

namespace EA {
namespace Thread {

/**
  \brief Sets up semaphore parameters.
  \param initialCount   Initial count (a negative count is used as 0).
  \param bIntraProcess  Whether the semaphore is used only within this process.
  \param pName          Name of the semaphore (NULL: none; used only between processes), truncated to
                        15 characters.
*/
// 0x831FDDA0
SemaphoreParameters::SemaphoreParameters(int initialCount, bool bIntraProcess, const char *pName)
: mInitialCount(initialCount),
  mbIntraProcess(bIntraProcess)
{
    if (pName != NULL)
    {
        strncpy(mName, pName, sizeof(mName) - 1);
        mName[sizeof(mName) - 1] = 0;
    }
    else
        mName[0] = 0;
}

/**
  \brief Constructs the semaphore.
  \param pSemaphoreParameters  Parameters to initialize with, or NULL.
  \param bDefaultParameters    With NULL parameters: whether to initialize with default parameters
                               (otherwise Init must be called before use).
*/
// 0x831FF8C0
Semaphore::Semaphore(const SemaphoreParameters *pSemaphoreParameters, bool bDefaultParameters)
{
    if ((pSemaphoreParameters == NULL) && bDefaultParameters)
    {
        SemaphoreParameters parameters;
        Init(&parameters);
    }
    else
        Init(pSemaphoreParameters);
}

/**
  \brief Constructs an intra-process semaphore with the given initial count.
  \param initialCount  Initial count.
*/
// 0x831FF930
Semaphore::Semaphore(int initialCount)
{
    SemaphoreParameters parameters(initialCount);
    Init(&parameters);
}

/**
  \brief Closes the kernel semaphore, if one was created.
*/
// 0x831FDE00
Semaphore::~Semaphore()
{
    if (mSemaphoreData.mhSemaphore != NULL)
        CloseHandle(mSemaphoreData.mhSemaphore);
}

/**
  \brief Creates the kernel semaphore.

  An intra-process semaphore keeps its count in mnCount and creates the kernel semaphore with count 0:
  only threads that have to wait use it. Otherwise the kernel semaphore holds the count and mnCount
  only follows it.

  \param pSemaphoreParameters  The parameters, or NULL.
  \return                      Whether the semaphore was created (false if pSemaphoreParameters is NULL
                               or the semaphore was already initialized).
*/
// 0x831FDE18
bool Semaphore::Init(const SemaphoreParameters *pSemaphoreParameters)
{
    if ((pSemaphoreParameters != NULL) && (mSemaphoreData.mhSemaphore == NULL))
    {
        mSemaphoreData.mnCount = pSemaphoreParameters->mInitialCount;
        if (mSemaphoreData.mnCount < 0)
            mSemaphoreData.mnCount = 0;

        mSemaphoreData.mbIntraProcess = pSemaphoreParameters->mbIntraProcess;

        if (mSemaphoreData.mbIntraProcess)
            mSemaphoreData.mhSemaphore = CreateSemaphoreA(NULL, 0, kSemaphoreMaxCount, NULL);
        else
        {
            const char *pName = (pSemaphoreParameters->mName[0] != 0) ? pSemaphoreParameters->mName : NULL;
            mSemaphoreData.mhSemaphore = CreateSemaphoreA(NULL, mSemaphoreData.mnCount, kSemaphoreMaxCount, pName);
        }

        EAT_ASSERT(mSemaphoreData.mhSemaphore != 0);
        return (mSemaphoreData.mhSemaphore != 0);
    }

    return false;
}

/**
  \brief Waits until the count is positive and decrements it.
  \param timeoutAbsolute  Absolute time (GetThreadTime) to give up at, kTimeoutNone to wait as long as
                          it takes, or kTimeoutImmediate not to wait.
  \return                 The new count (intra-process: at least 0), kResultTimeout, or kResultError.
*/
// 0x831FDEF8
int Semaphore::Wait(const ThreadTime &timeoutAbsolute)
{
    // Catches relative times passed by mistake (absolute times start at 10000, see GetThreadTime).
    EAT_ASSERT((timeoutAbsolute == kTimeoutImmediate) || (timeoutAbsolute > 10000));

    DWORD timeoutRelative;

    if ((timeoutAbsolute == kTimeoutNone) || (timeoutAbsolute == kTimeoutImmediate))
        timeoutRelative = timeoutAbsolute; // The same values as INFINITE and 0.
    else
    {
        const ThreadTime timeCurrent = GetThreadTime();
        timeoutRelative = (timeoutAbsolute > timeCurrent) ? (DWORD)(timeoutAbsolute - timeCurrent) : 0;
    }

    // Catches a timeout that wrapped around.
    EAT_ASSERT((timeoutRelative == INFINITE) || (timeoutRelative < 100000000));
    EAT_ASSERT(mSemaphoreData.mhSemaphore != 0);

    if (mSemaphoreData.mbIntraProcess)
    {
        // Fast path: only a thread that takes the count below zero waits on the kernel semaphore.
        if (InterlockedDecrement((LONG volatile *)&mSemaphoreData.mnCount) < 0)
        {
            if (WaitForSingleObject(mSemaphoreData.mhSemaphore, timeoutRelative) != WAIT_OBJECT_0)
            {
                // Timed out: this thread is no longer waiting, but its decrement stays in mnCount.
                mSemaphoreData.UpdateCancelCount(1);
                return kResultTimeout;
            }
        }

        __lwsync(); // Read barrier before reading the count.
        const int count = mSemaphoreData.mnCount;
        return (count > 0) ? count : 0;
    }
    else
    {
        const DWORD result = WaitForSingleObject(mSemaphoreData.mhSemaphore, timeoutRelative);

        if (result == WAIT_OBJECT_0)
            return InterlockedDecrement((LONG volatile *)&mSemaphoreData.mnCount);

        return (result == WAIT_TIMEOUT) ? kResultTimeout : kResultError;
    }
}

/**
  \brief Increments the count, releasing up to count waiting threads.
  \param count  How much to add (nothing is done unless it is positive).
  \return       The new count (intra-process: at least 0), or kResultError.
*/
// 0x831FE080
int Semaphore::Post(int count)
{
    EAT_ASSERT(mSemaphoreData.mhSemaphore != 0);

    if (count > 0)
    {
        if (mSemaphoreData.mbIntraProcess)
        {
            __lwsync(); // Read barrier before reading the counts.

            // Give the waits that timed out back to the count first, so they are not released below.
            if ((mSemaphoreData.mnCancelCount > 0) && (mSemaphoreData.mnCount < 0))
                mSemaphoreData.UpdateCancelCount(InterlockedExchange((LONG volatile *)&mSemaphoreData.mnCancelCount, 0));

            const int previousCount = InterlockedExchangeAdd((LONG volatile *)&mSemaphoreData.mnCount, count);

            // A negative count is the number of waiting threads: release as many of them as count allows.
            if (previousCount < 0)
                ReleaseSemaphore(mSemaphoreData.mhSemaphore, (count < -previousCount) ? count : -previousCount, NULL);

            const int newCount = mSemaphoreData.mnCount;
            return (newCount > 0) ? newCount : 0;
        }
        else
        {
            InterlockedExchangeAdd((LONG volatile *)&mSemaphoreData.mnCount, count);

            const BOOL result = ReleaseSemaphore(mSemaphoreData.mhSemaphore, count, NULL);

            if (!result)
            {
                InterlockedExchangeAdd((LONG volatile *)&mSemaphoreData.mnCount, -count);
                EAT_ASSERT(result);
                return kResultError;
            }
        }
    }

    return mSemaphoreData.mnCount;
}

/**
  \brief Returns the current count (0 while threads are waiting).
*/
// 0x831FE1F0
int Semaphore::GetCount() const
{
    const int count = mSemaphoreData.mnCount;
    return (count > 0) ? count : 0;
}

} // namespace Thread
} // namespace EA
