// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::Mutex on Windows/Xbox 360: a recursive critical section, with the owner thread and lock
/// count kept for asserts, GetLockCount and HasLock.

#include "eathread/eathread_mutex.h"

#include "eathread/eathread.h"

#include <string.h>
#include <xtl.h>

#if defined(SK8_PC)
extern "C" void (*gEAThreadLockTraceHook)(int, const void *, void *) = NULL;
#endif

/**
  \brief Clears the critical section storage; the mutex is unlocked and owned by no thread.
*/
// 0x831FDB30
EAMutexData::EAMutexData()
: mnLockCount(0),
  mbIntraProcess(true),
  mThreadId(NULL)
{
    memset(mData, 0, sizeof(mData));
}

namespace EA {
namespace Thread {

/**
  \brief Sets up mutex parameters.
  \param bIntraProcess  Whether the mutex is used only within this process.
  \param pName          Name of the mutex (NULL: none); truncated to 15 characters.
*/
// 0x831FDB58
MutexParameters::MutexParameters(bool bIntraProcess, const char *pName)
: mbIntraProcess(bIntraProcess)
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
  \brief Constructs the mutex.
  \param pMutexParameters    Parameters to initialize with, or NULL.
  \param bDefaultParameters  With NULL parameters: whether to initialize with default parameters
                             (otherwise Init must be called before use).
*/
// 0x831FF380
Mutex::Mutex(const MutexParameters *pMutexParameters, bool bDefaultParameters)
{
    if ((pMutexParameters == NULL) && bDefaultParameters)
    {
        MutexParameters parameters;
        Init(&parameters);
    }
    else
        Init(pMutexParameters);
}

/**
  \brief Destroys the mutex, which must not be locked.
*/
// 0x831FDBB8
Mutex::~Mutex()
{
    EAT_ASSERT(mMutexData.mnLockCount == 0);
    EAT_LOCK_TRACE(kEAThreadLockDestroyed, this);

    // The XDK defines DeleteCriticalSection as nothing: a critical section needs no cleanup there.
    DeleteCriticalSection((CRITICAL_SECTION *)mMutexData.mData);
}

/**
  \brief Initializes the critical section.
  \param pMutexParameters  The parameters (not otherwise used on this platform), or NULL.
  \return                  false if pMutexParameters is NULL (nothing is initialized), else true.
*/
// 0x831FDBD8
bool Mutex::Init(const MutexParameters *pMutexParameters)
{
    if (pMutexParameters != NULL)
    {
        mMutexData.mnLockCount = 0;
        InitializeCriticalSection((CRITICAL_SECTION *)mMutexData.mData);
        return true;
    }
    return false;
}

/**
  \brief Locks the mutex; the thread that holds it may lock it again (recursive).
  \param timeoutAbsolute  Absolute time (GetThreadTime) to give up at, or kTimeoutNone to wait as long
                          as it takes.
  \return                 The new lock count, or kResultTimeout.
*/
// 0x831FF3F8
int Mutex::Lock(const ThreadTime &timeoutAbsolute)
{
    EAT_ASSERT(mMutexData.mnLockCount < 100000);

    EAT_LOCK_TRACE(kEAThreadLockWait, this);
    if (timeoutAbsolute == kTimeoutNone)
        EnterCriticalSection((CRITICAL_SECTION *)mMutexData.mData);
    else
    {
        // Critical sections have no timed wait: poll until the timeout passes.
        while (!TryEnterCriticalSection((CRITICAL_SECTION *)mMutexData.mData))
        {
            if (GetThreadTime() >= timeoutAbsolute)
                return kResultTimeout;
            Sleep(1);
        }
    }

    // Intentionally = instead of ==: records the owner for the asserts and HasLock (only call of
    // GetThreadId here), and asserts it is valid.
    EAT_ASSERT(mMutexData.mThreadId = EA::Thread::GetThreadId());
    EAT_ASSERT(mMutexData.mnLockCount >= 0);
    EAT_LOCK_TRACE(kEAThreadLockAcquired, this);
    return ++mMutexData.mnLockCount; // Safe: this thread holds the lock.
}

/**
  \brief Unlocks the mutex once; the calling thread must hold it.
  \return  The remaining lock count.
*/
// 0x831FF4D0
int Mutex::Unlock()
{
    EAT_ASSERT(mMutexData.mThreadId == EA::Thread::GetThreadId());
    EAT_ASSERT(mMutexData.mnLockCount > 0);

    EAT_LOCK_TRACE(kEAThreadLockReleased, this);
    const int lockCount = --mMutexData.mnLockCount; // Safe: this thread still holds the lock.
    LeaveCriticalSection((CRITICAL_SECTION *)mMutexData.mData);
    return lockCount;
}

/**
  \brief Returns how many times the holding thread has locked the mutex (0: unlocked).
*/
// 0x831FDC20
int Mutex::GetLockCount() const
{
    return mMutexData.mnLockCount;
}

/**
  \brief Returns whether the calling thread holds the mutex.
*/
// 0x831FF550
bool Mutex::HasLock() const
{
    return (mMutexData.mnLockCount > 0) && (mMutexData.mThreadId == EA::Thread::GetThreadId());
}

} // namespace Thread
} // namespace EA
