// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Futex, the EAThread fast user-space lock, with its factory and the AutoFutex scope guard.
///
/// On the Xbox 360 a Futex is a CRITICAL_SECTION, and its functions are inline wrappers around
/// the kernel's critical section calls (at the end of this file); only the factory has code of
/// its own (source/eathread_futex.cpp). In the original header AutoFutex is defined before the
/// Futex inlines (PDB lines 225/228 and 286-306), as here.

#ifndef EATHREAD_EATHREAD_FUTEX_H
#define EATHREAD_EATHREAD_FUTEX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"

#include <stddef.h>
#include <xtl.h>

namespace EA {
namespace Thread {

/**
  \brief A fast recursive lock: taking or releasing a Futex no other thread holds stays in user
         space; only a thread that has to wait goes to the kernel.

  The thread holding a Futex can lock it again and must unlock it as many times. Compared with
  a Mutex, a Futex has no timeout, no name and no lock count of its own, works only within the
  process, and cannot be waited on with a Condition.
*/
class Futex
{
public:
    Futex();
   ~Futex();

    void Lock();

    /// Takes the lock only if no other thread holds it; returns whether the caller now holds it.
    bool TryLock();

    void Unlock();

    // GetLockCount and HasLock have no code in the binary (nothing calls them), so their
    // definitions are not known.
    int GetLockCount() const;
    bool HasLock() const;

protected:
    unsigned __int64 mCRITICAL_SECTION[4]; ///< The CRITICAL_SECTION (28 bytes), 8-byte aligned.

private:
    // Not copyable.
    Futex(const Futex &) {}
    Futex &operator=(const Futex &) { return *this; }
};

/**
  \brief Creates and destroys Futexes for code that sees only this interface: with operator new
         and delete, or in memory the caller provides (GetFutexSize bytes).
*/
class FutexFactory
{
public:
    static Futex *CreateFutex();
    static void   DestroyFutex(Futex *pFutex);

    static size_t GetFutexSize();
    static Futex *ConstructFutex(void *pMemory);
    static void   DestructFutex(Futex *pFutex);
};

} // namespace Thread
} // namespace EA



///////////////////////////////////////////////////////////////////////
// AutoFutex
///////////////////////////////////////////////////////////////////////
//
// Example:
//
//     EA::Thread::Futex gListFutex;
//
//     void AddToList(Node *pNode)
//     {
//         EA::Thread::AutoFutex autoFutex(gListFutex);
//         gList.push_back(pNode);
//     }
//
// The futex is released when autoFutex goes out of scope, on every path out of the function.
//
///////////////////////////////////////////////////////////////////////

namespace EA {
namespace Thread {

/**
  \brief Holds a Futex for the duration of a scope: locks it on construction (waiting as long as
         it takes), unlocks it on destruction.
*/
class AutoFutex
{
public:
    // 0x82A8A8E0
    AutoFutex(Futex &futex)
        : mFutex(futex)
        { mFutex.Lock(); }
    // 0x82A8A928
   ~AutoFutex()
        { mFutex.Unlock(); }

protected:
    Futex &mFutex;

    // Not copyable: a copy would unlock the futex a second time.
    AutoFutex(const AutoFutex &);
    const AutoFutex &operator=(const AutoFutex &);
};



///////////////////////////////////////////////////////////////////////
// Futex inlines
///////////////////////////////////////////////////////////////////////
//
// mCRITICAL_SECTION is an RTL_CRITICAL_SECTION (xbox\winnt.h: the event a contended Lock waits
// on, then LockCount, RecursionCount and OwningThread). The XDK's winbase.h maps
// InitializeCriticalSection and the others onto the kernel's Rtl*CriticalSection functions and
// defines DeleteCriticalSection as nothing, which is why the destructor is empty in the binary.

// 0x82A89C58
inline Futex::Futex()
{
    InitializeCriticalSection((LPCRITICAL_SECTION)mCRITICAL_SECTION);
}

// 0x82A89C98
inline Futex::~Futex()
{
    EAT_LOCK_TRACE(kEAThreadLockDestroyed, this);
    DeleteCriticalSection((LPCRITICAL_SECTION)mCRITICAL_SECTION);
}

// 0x82A89CA0
inline void Futex::Lock()
{
    EAT_LOCK_TRACE(kEAThreadLockWait, this);
    EnterCriticalSection((LPCRITICAL_SECTION)mCRITICAL_SECTION);
    EAT_LOCK_TRACE(kEAThreadLockAcquired, this);
}

// Not in the binary (nothing calls it).
inline bool Futex::TryLock()
{
    const bool locked = TryEnterCriticalSection((LPCRITICAL_SECTION)mCRITICAL_SECTION) != 0;
    if (locked)
        EAT_LOCK_TRACE(kEAThreadLockAcquired, this);
    return locked;
}

// 0x82A89CA8
inline void Futex::Unlock()
{
    EAT_LOCK_TRACE(kEAThreadLockReleased, this);
    LeaveCriticalSection((LPCRITICAL_SECTION)mCRITICAL_SECTION);
}

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_FUTEX_H
