// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::RWMutex: a reader/writer lock built from a Mutex and two Conditions, writers first.

#include "eathread/eathread_rwmutex.h"

#include "eathread/eathread.h"

#include <new>

/**
  \brief Sets the counts to zero and constructs (and initializes) the mutex and the conditions.
*/
// 0x83200ED0
EARWMutexData::EARWMutexData()
: mnReadWaiters(0),
  mnWriteWaiters(0),
  mnReaders(0),
  mThreadIdWriter(EA::Thread::kThreadIdInvalid),
  mMutex(NULL),
  mReadCondition(NULL),
  mWriteCondition(NULL)
{
}

namespace EA {
namespace Thread {

/**
  \brief Sets up the parameters of a reader/writer lock.
  \param bIntraProcess  Whether the lock is used only within this process.
  \param pName          Name of the lock; not used on this platform.
*/
// 0x831FDC98
RWMutexParameters::RWMutexParameters(bool bIntraProcess, const char *pName)
: mbIntraProcess(bIntraProcess)
{
    (void)pName;
}

/**
  \brief Constructs a reader/writer lock.
  \param pRWMutexParameters  The parameters to initialize it with, or NULL.
  \param bDefaultParameters  With NULL parameters: whether to initialize it with default parameters
                             or leave it for a later Init call.
*/
// 0x83200F70
RWMutex::RWMutex(const RWMutexParameters *pRWMutexParameters, bool bDefaultParameters)
{
    if ((pRWMutexParameters == NULL) && bDefaultParameters)
    {
        RWMutexParameters parameters;
        Init(&parameters);
    }
    else
    {
        Init(pRWMutexParameters);
    }
}

/**
  \brief Destroys the lock, which must not be held.
*/
// 0x831FF7E8
RWMutex::~RWMutex()
{
}

/**
  \brief Initializes the mutex and the conditions of the lock.
  \param pRWMutexParameters  The parameters (intra-process flag).
  \return                    true, or false if pRWMutexParameters is NULL.
*/
// 0x831FF7F0
bool RWMutex::Init(const RWMutexParameters *pRWMutexParameters)
{
    if (pRWMutexParameters != NULL)
    {
        MutexParameters mup(pRWMutexParameters->mbIntraProcess);
        mRWMutexData.mMutex.Init(&mup);

        ConditionParameters mop(pRWMutexParameters->mbIntraProcess);
        mRWMutexData.mReadCondition.Init(&mop);
        mRWMutexData.mWriteCondition.Init(&mop);

        return true;
    }

    return false;
}

/**
  \brief Takes the lock for reading or writing, waiting while a writer (for a reader) or anyone
         (for a writer) holds it.
  \param lockType         kLockTypeRead or kLockTypeWrite (kLockTypeNone does nothing).
  \param timeoutAbsolute  Absolute time to give up waiting at (kTimeoutNone waits forever).
  \return                 The number of readers now holding the lock (reading), 1 (writing), 0
                          (kLockTypeNone) or kResultTimeout.
*/
// 0x83200FD8
int RWMutex::Lock(LockType lockType, const ThreadTime &timeoutAbsolute)
{
    int result = 0;

    // The internal mutex is only ever held briefly, so this lock is quick.
    mRWMutexData.mMutex.Lock();
    EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);

    // A writer locking again would wait for itself forever.
    EAT_ASSERT(mRWMutexData.mThreadIdWriter != GetThreadId());

    // There can never be readers and a writer at the same time.
    EAT_ASSERT(!((mRWMutexData.mThreadIdWriter != kThreadIdInvalid) && mRWMutexData.mnReaders));

    if (lockType == kLockTypeRead)
    {
        while (mRWMutexData.mThreadIdWriter != kThreadIdInvalid)
        {
            EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);

            mRWMutexData.mnReadWaiters++;
            const Condition::Result mresult = mRWMutexData.mReadCondition.Wait(&mRWMutexData.mMutex, timeoutAbsolute);
            mRWMutexData.mnReadWaiters--;

            EAT_ASSERT(mresult != EA::Thread::Condition::kResultError);
            EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);

            if (mresult == Condition::kResultTimeout)
            {
                mRWMutexData.mMutex.Unlock();
                return kResultTimeout;
            }
        }

        // Not atomic: the counts are guarded by the internal mutex.
        result = ++mRWMutexData.mnReaders;
    }
    else if (lockType == kLockTypeWrite)
    {
        // Wait while anyone holds the lock, for reading or for writing.
        while ((mRWMutexData.mnReaders > 0) || (mRWMutexData.mThreadIdWriter != kThreadIdInvalid))
        {
            EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);

            mRWMutexData.mnWriteWaiters++;
            const Condition::Result mresult = mRWMutexData.mWriteCondition.Wait(&mRWMutexData.mMutex, timeoutAbsolute);
            mRWMutexData.mnWriteWaiters--;

            EAT_ASSERT(mresult != EA::Thread::Condition::kResultError);
            EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);

            if (mresult == Condition::kResultTimeout)
            {
                mRWMutexData.mMutex.Unlock();
                return kResultTimeout;
            }
        }

        result = 1;
        mRWMutexData.mThreadIdWriter = GetThreadId();
    }

    EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);
    mRWMutexData.mMutex.Unlock();

    return result;
}

/**
  \brief Releases the lock held by the calling thread. When nobody holds it any more, wakes one
         waiting writer if there is one, else all waiting readers.
  \return  The number of readers still holding the lock.
*/
// 0x83201280
int RWMutex::Unlock()
{
    mRWMutexData.mMutex.Lock();
    EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);

    if (mRWMutexData.mThreadIdWriter != kThreadIdInvalid)
    {
        // The calling thread holds the write lock.
        EAT_ASSERT(mRWMutexData.mThreadIdWriter == GetThreadId());
        mRWMutexData.mThreadIdWriter = kThreadIdInvalid;
    }
    else
    {
        // The calling thread holds a read lock.
        EAT_ASSERT(mRWMutexData.mnReaders >= 1);

        const int nNewReaders = --mRWMutexData.mnReaders;
        if (nNewReaders > 0)
        {
            EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);
            mRWMutexData.mMutex.Unlock();
            return nNewReaders;
        }
    }

    if (mRWMutexData.mnWriteWaiters > 0)
        mRWMutexData.mWriteCondition.Signal(false);
    else if (mRWMutexData.mnReadWaiters > 0)
        mRWMutexData.mReadCondition.Signal(true);

    EAT_ASSERT(mRWMutexData.mMutex.GetLockCount() == 1);
    mRWMutexData.mMutex.Unlock();

    return 0;
}

/**
  \brief Returns how many hold the lock in the given way.
  \param lockType  kLockTypeRead or kLockTypeWrite.
  \return          The number of readers, or 1 / 0 for whether a writer holds the lock.
*/
// 0x831FDCA0
int RWMutex::GetLockCount(LockType lockType)
{
    if (lockType == kLockTypeRead)
        return mRWMutexData.mnReaders;
    else if ((lockType == kLockTypeWrite) && (mRWMutexData.mThreadIdWriter != kThreadIdInvalid))
        return 1;

    return 0;
}

/**
  \brief Allocates and constructs a reader/writer lock with default parameters.
  \return  The new lock, or NULL if the allocation failed.
*/
// 0x83201390
RWMutex *RWMutexFactory::CreateRWMutex()
{
    return new RWMutex;
}

/**
  \brief Destroys and frees a lock made by CreateRWMutex.
  \param pRWMutex  The lock, or NULL.
*/
// 0x83201400
void RWMutexFactory::DestroyRWMutex(RWMutex *pRWMutex)
{
    delete pRWMutex;
}

/**
  \brief Returns the memory size ConstructRWMutex needs.
*/
// 0x831FDCD0
size_t RWMutexFactory::GetRWMutexSize()
{
    return sizeof(RWMutex);
}

/**
  \brief Constructs a reader/writer lock with default parameters in caller-provided memory.
  \param pMemory  At least GetRWMutexSize() bytes.
  \return         The lock (at pMemory), or NULL if pMemory is NULL.
*/
// 0x83201440
RWMutex *RWMutexFactory::ConstructRWMutex(void *pMemory)
{
    return new (pMemory) RWMutex;
}

/**
  \brief Destroys a lock made by ConstructRWMutex without freeing its memory.
  \param pRWMutex  The lock.
*/
// 0x831FF8B8
void RWMutexFactory::DestructRWMutex(RWMutex *pRWMutex)
{
    pRWMutex->~RWMutex();
}

} // namespace Thread
} // namespace EA
