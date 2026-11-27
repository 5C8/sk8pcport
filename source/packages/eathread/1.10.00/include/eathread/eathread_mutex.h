// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Mutex, the EAThread recursive lock, with its platform data, creation parameters, factory and
/// the AutoMutex scope guard.
///
/// On the Xbox 360 a Mutex is a CRITICAL_SECTION plus the bookkeeping EAThread keeps for its
/// asserts and for GetLockCount/HasLock (EAMutexData; the code is in source/pc/eathread_mutex_pc.cpp,
/// the factory in source/eathread_mutex.cpp). The generator had spread these declarations over
/// source/pc/eathread_mutex_pc.h (EAMutexData, MutexParameters), ppmalloc/internal/mutex.h (Mutex)
/// and source/eathread_mutex.h (MutexFactory); those headers include this one.

#ifndef EATHREAD_EATHREAD_MUTEX_H
#define EATHREAD_EATHREAD_MUTEX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"

#include <stddef.h>
#include <xtl.h>

// winbase.h defines CreateMutex as CreateMutexA, which would rename MutexFactory::CreateMutex.
#ifdef CreateMutex
    #undef CreateMutex
#endif

/**
  \brief The state of a Mutex: the critical section, how many times the holding thread has
         locked it, and which thread that is.
*/
struct EAMutexData
{
    unsigned __int64     mData[4];       ///< The CRITICAL_SECTION (28 bytes), 8-byte aligned.
    int                  mnLockCount;    ///< Locks the holding thread has on the mutex.
    bool                 mbIntraProcess; ///< Always true: only intra-process mutexes exist here.
    EA::Thread::ThreadId mThreadId;      ///< The thread holding the mutex (asserts, HasLock).

    EAMutexData();
};

namespace EA {
namespace Thread {

/**
  \brief How a Mutex is created.
*/
struct MutexParameters
{
    bool mbIntraProcess; ///< Whether the mutex is used within this process only (always the case here).
    char mName[16];      ///< Name for debugging (not used on this platform).

    MutexParameters(bool bIntraProcess = true, const char *pName = NULL);
};

/**
  \brief A recursive lock: the thread holding it can lock it again and must unlock it as many
         times. Lock can give up at a timeout; the mutex counts its locks and knows its holder.
*/
class Mutex
{
public:
    enum Result
    {
        kResultError   = -1, ///< The lock failed.
        kResultTimeout = -2  ///< The timeout passed before the mutex could be locked.
    };

    /// pMutexParameters NULL with bDefaultParameters true initializes with the default
    /// parameters; with bDefaultParameters false, initialization is left to Init.
    Mutex(const MutexParameters *pMutexParameters = NULL, bool bDefaultParameters = true);
   ~Mutex();

    /// Returns false (and does nothing) when pMutexParameters is NULL.
    bool Init(const MutexParameters *pMutexParameters);

    /// Locks the mutex, waiting until timeoutAbsolute (an absolute time, or kTimeoutNone to wait
    /// as long as it takes). Returns the new lock count, or kResultTimeout.
    int Lock(const ThreadTime &timeoutAbsolute = kTimeoutNone);

    /// Releases one lock the calling thread holds. Returns the remaining lock count.
    int Unlock();

    int GetLockCount() const;
    bool HasLock() const;

    void *GetPlatformData()
        { return &mMutexData; }

protected:
    EAMutexData mMutexData;

private:
    // Not copyable.
    Mutex(const Mutex &) {}
    Mutex &operator=(const Mutex &) { return *this; }
};

/**
  \brief Creates and destroys Mutexes for code that sees only this interface: with operator new
         and delete, or in memory the caller provides (GetMutexSize bytes).
*/
class MutexFactory
{
public:
    static Mutex *CreateMutex();
    static void   DestroyMutex(Mutex *pMutex);

    static size_t GetMutexSize();
    static Mutex *ConstructMutex(void *pMemory);
    static void   DestructMutex(Mutex *pMutex);
};

} // namespace Thread
} // namespace EA



///////////////////////////////////////////////////////////////////////
// AutoMutex
///////////////////////////////////////////////////////////////////////
//
// Example:
//
//     EA::Thread::Mutex gCacheMutex;
//
//     void AddToCache(const Entry &entry)
//     {
//         EA::Thread::AutoMutex autoMutex(gCacheMutex);
//         gCache.push_back(entry);
//     }
//
// The mutex is released when autoMutex goes out of scope, on every path out of the function.
//
///////////////////////////////////////////////////////////////////////

namespace EA {
namespace Thread {

/**
  \brief Holds a Mutex for the duration of a scope: locks it on construction (waiting as long as
         it takes), unlocks it on destruction.
*/
class AutoMutex
{
public:
    // 0x827EEAB8
    AutoMutex(Mutex &mutex)
        : mMutex(mutex)
        { mMutex.Lock(); }
    // 0x827EEB08
   ~AutoMutex()
        { mMutex.Unlock(); }

protected:
    Mutex &mMutex;

    // Not copyable: a copy would unlock the mutex a second time.
    AutoMutex(const AutoMutex &);
    const AutoMutex &operator=(const AutoMutex &);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_MUTEX_H
