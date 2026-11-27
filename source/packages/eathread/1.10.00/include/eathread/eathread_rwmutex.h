// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RWMutex, the EAThread reader/writer lock: any number of readers can hold it at once, or a
/// single writer. With its creation parameters, its factory and the AutoRWMutex scope guard.
///
/// The Xbox 360 has no native reader/writer lock, so RWMutex is built from a Mutex and two
/// Conditions (EARWMutexData; the code is in source/eathread_rwmutex.cpp). Writers take
/// precedence: when the lock is released, a waiting writer is woken before any waiting readers.
///
/// The declarations below follow the layout of the original header: AutoRWMutex's functions are
/// on the lines the PDB gives them (207 and 210), as in the EAThread 1.09 header, which has the
/// same layout.

#ifndef EATHREAD_EATHREAD_RWMUTEX_H
#define EATHREAD_EATHREAD_RWMUTEX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"
#include "eathread/eathread_mutex.h"  // EA::Thread::Mutex
#include "eathread/eathread_condition.h" // EA::Thread::Condition

#include <stddef.h>

/**
  \brief The state of an RWMutex: the reader and writer bookkeeping, the mutex that guards it,
         and the conditions waiting readers and writers sleep on.
*/
struct EARWMutexData
{
    int                   mnReadWaiters;   ///< Readers waiting for the lock.
    int                   mnWriteWaiters;  ///< Writers waiting for the lock.
    int                   mnReaders;       ///< Readers holding the lock.
    EA::Thread::ThreadId  mThreadIdWriter; ///< The writer holding the lock, or kThreadIdInvalid.
    EA::Thread::Mutex     mMutex;          ///< Guards the members above.
    EA::Thread::Condition mReadCondition;  ///< Waiting readers sleep on it; broadcast when they may go.
    EA::Thread::Condition mWriteCondition; ///< Waiting writers sleep on it; signaled when one may go.

    EARWMutexData();

private:
    // Not copyable (declared, never defined).
    EARWMutexData(const EARWMutexData &);
    EARWMutexData &operator=(const EARWMutexData &);
};

namespace EA {
namespace Thread {

/**
  \brief How an RWMutex is created.
*/
struct RWMutexParameters
{
    bool mbIntraProcess; ///< Whether the lock is used within this process only (always the case here).
    char mName[16];      ///< Name for debugging (not used on this platform).

    /// \param bIntraProcess  Whether the lock is used within this process only.
    /// \param pName          Name for debugging; not copied on this platform.
    RWMutexParameters(bool bIntraProcess = true, const char *pName = NULL);
};

/**
  \brief A reader/writer lock: shared by readers, exclusive for a writer. Not recursive: a thread
         must not lock it again while it holds it.

  A reader waits while a writer holds the lock; a writer waits while anyone holds it. On
  release, the last reader or the writer wakes one waiting writer if there is one, else all
  waiting readers. The lock's own bookkeeping is guarded by a Mutex, which every Lock and
  Unlock takes briefly, so an RWMutex costs more than a Mutex for short critical sections and
  pays off when reads are long or many.
*/
class RWMutex
{
public:
    enum Result
    {
        kResultError   = -1, ///< The lock failed.
        kResultTimeout = -2  ///< The timeout passed before the lock could be taken.
    };

    enum LockType
    {
        kLockTypeNone  = 0,  ///< Neither: Lock does nothing.
        kLockTypeRead  = 1,  ///< Shared, with any number of other readers.
        kLockTypeWrite = 2   ///< Exclusive.
    };

    /**
      \brief Creates the lock.
      \param pRWMutexParameters  How to create it; NULL with bDefaultParameters for the defaults.
      \param bDefaultParameters  When pRWMutexParameters is NULL: true to initialize with the
                                 default parameters, false to leave initialization to Init.
    */
    RWMutex(const RWMutexParameters *pRWMutexParameters = NULL, bool bDefaultParameters = true);

    /// Destroys the lock, which must not be held.
   ~RWMutex();

    /**
      \brief Initializes the lock (the constructor does unless told not to).
      \param pRWMutexParameters  How to create it.
      \return                    Whether it was initialized (false when pRWMutexParameters is NULL).
    */
    bool Init(const RWMutexParameters *pRWMutexParameters);

    /**
      \brief Takes the lock for reading or writing, waiting while a writer (for a reader) or
             anyone (for a writer) holds it.
      \param lockType         kLockTypeRead or kLockTypeWrite.
      \param timeoutAbsolute  Until when to wait (absolute time), or kTimeoutNone.
      \return                 The number of readers now holding it (reading), 1 (writing), 0 for
                              kLockTypeNone, or kResultTimeout.
    */
    int Lock(LockType lockType, const ThreadTime &timeoutAbsolute = kTimeoutNone);

    /**
      \brief Releases the lock held by the calling thread.
      \return  The number of readers still holding it.
    */
    int Unlock();

    /**
      \brief How many hold the lock in the given way.
      \param lockType  kLockTypeRead or kLockTypeWrite.
      \return          The number of readers, or 1 / 0 for whether a writer holds it.
    */
    int GetLockCount(LockType lockType);

    /// The platform data (the EARWMutexData).
    void *GetPlatformData()
        { return &mRWMutexData; }

protected:
    EARWMutexData mRWMutexData;

private:
    // Not copyable.
    RWMutex(const RWMutex &) {}
    RWMutex &operator=(const RWMutex &) { return *this; }
};

/**
  \brief Creates and destroys RWMutexes for code that sees only this interface: with operator
         new and delete, or in memory the caller provides (GetRWMutexSize bytes).
*/
class RWMutexFactory
{
public:
    static RWMutex *CreateRWMutex();
    static void     DestroyRWMutex(RWMutex *pRWMutex);

    static size_t   GetRWMutexSize();
    static RWMutex *ConstructRWMutex(void *pMemory);
    static void     DestructRWMutex(RWMutex *pRWMutex);
};

} // namespace Thread
} // namespace EA



///////////////////////////////////////////////////////////////////////
// AutoRWMutex
///////////////////////////////////////////////////////////////////////
//
// Example: a table that many threads read and a few update.
//
//     EA::Thread::RWMutex gTableLock;
//
//     int ReadEntry(int index)
//     {
//         // Other readers may be here at the same time; writers wait.
//         EA::Thread::AutoRWMutex autoLock(gTableLock, EA::Thread::RWMutex::kLockTypeRead);
//         return gTable[index];
//     }
//
//     void WriteEntry(int index, int value)
//     {
//         // No one else is here.
//         EA::Thread::AutoRWMutex autoLock(gTableLock, EA::Thread::RWMutex::kLockTypeWrite);
//         gTable[index] = value;
//     }
//
// The lock is released when autoLock goes out of scope, on every path out of the function.
// A thread holding the lock for reading must not ask for it for writing: it would wait for
// itself.
//
///////////////////////////////////////////////////////////////////////

namespace EA {
namespace Thread {

/**
  \brief Holds an RWMutex for the duration of a scope: locks it on construction (waiting as long
         as it takes), unlocks it on destruction.
*/
class AutoRWMutex
{
public:
    // 0x82880820
    AutoRWMutex(RWMutex &mutex, RWMutex::LockType lockType)
        : mMutex(mutex)
        { mMutex.Lock(lockType); }
    // 0x82880878
   ~AutoRWMutex()
        { mMutex.Unlock(); }

protected:
    RWMutex &mMutex;

    // Not copyable: a copy would unlock the lock a second time.
    AutoRWMutex(const AutoRWMutex &);
    const AutoRWMutex &operator=(const AutoRWMutex &);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_RWMUTEX_H
