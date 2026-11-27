// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::Condition: a condition variable built from two semaphores, a mutex and waiter counts.

#include "eathread/eathread_condition.h"

#include "eathread/eathread.h"

#include <limits.h>
#include <new>
#include <string.h>

/**
  \brief Sets the waiter counts to zero; the semaphores and the mutex are constructed but not
         initialized (Condition::Init does that).
*/
// 0x83200438
EAConditionData::EAConditionData()
: mnWaitersBlocked(0),
  mnWaitersToUnblock(0),
  mnWaitersDone(0),
  mSemaphoreBlockQueue(NULL, false),
  mSemaphoreBlockLock(NULL, false),
  mUnblockLock(NULL, false)
{
}

namespace EA {
namespace Thread {

/**
  \brief Sets up the parameters of a condition variable.
  \param bIntraProcess  Whether the condition is used only within this process.
  \param pName          Name of the condition (truncated to 15 characters), or NULL for none.
*/
// 0x831FD9D0
ConditionParameters::ConditionParameters(bool bIntraProcess, const char *pName)
: mbIntraProcess(bIntraProcess)
{
    if (pName != NULL)
    {
        strncpy(mName, pName, sizeof(mName) - 1);
        mName[sizeof(mName) - 1] = 0;
    }
    else
    {
        mName[0] = 0;
    }
}

/**
  \brief Constructs a condition variable.
  \param pConditionParameters  The parameters to initialize it with, or NULL.
  \param bDefaultParameters    With NULL parameters: whether to initialize it with default
                               parameters or leave it for a later Init call.
*/
// 0x832004D0
Condition::Condition(const ConditionParameters *pConditionParameters, bool bDefaultParameters)
{
    if ((pConditionParameters == NULL) && bDefaultParameters)
    {
        ConditionParameters parameters;
        Init(&parameters);
    }
    else
    {
        Init(pConditionParameters);
    }
}

/**
  \brief Destroys the condition variable (its semaphores and mutex clean up after themselves).
*/
// 0x831FF118
Condition::~Condition()
{
}

/**
  \brief Initializes the semaphores and the mutex of the condition variable.
  \param pConditionParameters  The parameters (intra-process flag, name).
  \return                      true on success, false if pConditionParameters is NULL or a
                               semaphore could not be created.
*/
// 0x831FF178
bool Condition::Init(const ConditionParameters *pConditionParameters)
{
    if (pConditionParameters != NULL)
    {
        const char *const pName = (pConditionParameters->mName[0] != 0) ? pConditionParameters->mName : NULL;
        const bool bIntraProcess = pConditionParameters->mbIntraProcess;

        // The queue semaphore blocks the waiters (initially closed); the lock semaphore guards
        // the waiter counts between Wait and Signal (initially open).
        SemaphoreParameters semaphoreParametersQueue(0, bIntraProcess, pName);
        SemaphoreParameters semaphoreParametersLock(1, bIntraProcess, pName);
        MutexParameters mutexParameters(bIntraProcess, pName);

        if (mConditionData.mSemaphoreBlockQueue.Init(&semaphoreParametersQueue) &&
            mConditionData.mSemaphoreBlockLock.Init(&semaphoreParametersLock) &&
            mConditionData.mUnblockLock.Init(&mutexParameters))
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Releases pMutex, waits until the condition is signaled (or the timeout passes), then
         locks pMutex again.
  \param pMutex           The mutex protecting the condition's state; the caller must hold it
                          exactly once.
  \param timeoutAbsolute  Absolute time to give up waiting at (kTimeoutNone waits forever).
  \return                 The result of the semaphore wait (0 or more on success, kResultTimeout),
                          the negative result of unlocking pMutex, or kResultError if pMutex
                          could not be locked again.
*/
// 0x83200540
Condition::Result Condition::Wait(Mutex *pMutex, const ThreadTime &timeoutAbsolute)
{
    int lockResult;
    int result;

    EAT_ASSERT(pMutex);

    ++mConditionData.mnWaitersBlocked;

    EAT_ASSERT(pMutex->GetLockCount() == 1);
    lockResult = pMutex->Unlock();
    if (lockResult < 0)
        return (Result)lockResult;

    result = mConditionData.mSemaphoreBlockQueue.Wait(timeoutAbsolute);
    EAT_ASSERT(result != EA::Thread::Semaphore::kResultError);
    // Whatever the wait returned, the waiter counts must be updated below.

    mConditionData.mUnblockLock.Lock();

    const int nWaitersToUnblock = mConditionData.mnWaitersToUnblock;

    if (nWaitersToUnblock != 0)
    {
        mConditionData.mnWaitersToUnblock--;
    }
    else if (++mConditionData.mnWaitersDone == (INT_MAX / 2))
    {
        // Only waiters that timed out (and so were not signaled) count as done. Once that count
        // gets this large, take them out of the blocked count.
        EAT_ASSERT(false);
        mConditionData.mSemaphoreBlockLock.Wait();
        mConditionData.mnWaitersBlocked -= mConditionData.mnWaitersDone;
        mConditionData.mSemaphoreBlockLock.Post();
        mConditionData.mnWaitersDone = 0;
    }

    mConditionData.mUnblockLock.Unlock();

    // The last of the signaled waiters lets Signal run again.
    if (nWaitersToUnblock == 1)
        mConditionData.mSemaphoreBlockLock.Post();

    // No timeout here: the caller expects to hold the mutex on return, even after a timeout.
    if (pMutex->Lock() == Mutex::kResultError)
        return kResultError;

    return (Result)result;
}

/**
  \brief Wakes one waiting thread, or all of them.
  \param bBroadcast  true to wake every thread waiting on the condition, false to wake one.
  \return            false if the condition's locks failed, else true (also when no thread was
                     waiting).
*/
// 0x832006A8
bool Condition::Signal(bool bBroadcast)
{
    int nSignalsToIssue;

    if (mConditionData.mUnblockLock.Lock() < 0)
        return false;

    if (mConditionData.mnWaitersToUnblock != 0)
    {
        // A signal is still being delivered (the lock semaphore is taken): add to it.
        if (mConditionData.mnWaitersBlocked == 0)
        {
            mConditionData.mUnblockLock.Unlock();
            return true;
        }

        if (bBroadcast)
        {
            nSignalsToIssue = (int)mConditionData.mnWaitersBlocked.SetValue(0);
            mConditionData.mnWaitersToUnblock += nSignalsToIssue;
        }
        else
        {
            nSignalsToIssue = 1;
            mConditionData.mnWaitersToUnblock++;
            mConditionData.mnWaitersBlocked--;
        }
    }
    else if (mConditionData.mnWaitersBlocked > mConditionData.mnWaitersDone)
    {
        // Start a new signal: take the lock semaphore, which the last woken waiter posts.
        if (mConditionData.mSemaphoreBlockLock.Wait() == Semaphore::kResultError)
        {
            mConditionData.mUnblockLock.Unlock();
            return false;
        }

        // Waiters that timed out are no longer blocked.
        if (mConditionData.mnWaitersDone != 0)
        {
            mConditionData.mnWaitersBlocked -= mConditionData.mnWaitersDone;
            mConditionData.mnWaitersDone = 0;
        }

        if (bBroadcast)
        {
            nSignalsToIssue = mConditionData.mnWaitersToUnblock = (int)mConditionData.mnWaitersBlocked.SetValue(0);
        }
        else
        {
            nSignalsToIssue = mConditionData.mnWaitersToUnblock = 1;
            mConditionData.mnWaitersBlocked--;
        }
    }
    else
    {
        // No thread is waiting.
        mConditionData.mUnblockLock.Unlock();
        return true;
    }

    mConditionData.mUnblockLock.Unlock();
    mConditionData.mSemaphoreBlockQueue.Post(nSignalsToIssue);

    return true;
}

/**
  \brief Allocates and constructs a condition variable with default parameters.
  \return  The new condition, or NULL if the allocation failed.
*/
// 0x83200888
Condition *ConditionFactory::CreateCondition()
{
    return new Condition;
}

/**
  \brief Destroys and frees a condition variable made by CreateCondition.
  \param pCondition  The condition, or NULL.
*/
// 0x83200900
void ConditionFactory::DestroyCondition(Condition *pCondition)
{
    delete pCondition;
}

/**
  \brief Returns the memory size ConstructCondition needs.
*/
// 0x831FDA30
unsigned int ConditionFactory::GetConditionSize()
{
    return sizeof(Condition);
}

/**
  \brief Constructs a condition variable with default parameters in caller-provided memory.
  \param pMemory  At least GetConditionSize() bytes.
  \return         The condition (at pMemory), or NULL if pMemory is NULL.
*/
// 0x83200970
Condition *ConditionFactory::ConstructCondition(void *pMemory)
{
    return new (pMemory) Condition;
}

/**
  \brief Destroys a condition variable made by ConstructCondition without freeing its memory.
  \param pCondition  The condition.
*/
// 0x831FF310
void ConditionFactory::DestructCondition(Condition *pCondition)
{
    pCondition->~Condition();
}

} // namespace Thread
} // namespace EA
