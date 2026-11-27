// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SpinLock, the lightest EAThread lock: a busy-waiting lock on an atomic integer, with its
/// factory and the AutoSpinLock scope guard.
///
/// A spin lock is not recursive (a thread must not lock it twice) and is meant for short
/// critical sections: a thread waiting for it uses its processor all the while. Beware of
/// priorities: a high-priority thread spinning on a lock held by a lower-priority thread on the
/// same processor can keep that thread from ever releasing it.

#ifndef EATHREAD_EATHREAD_SPINLOCK_H
#define EATHREAD_EATHREAD_SPINLOCK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"
#include "eathread/eathread_atomic.h"

#include <stddef.h>

namespace EA {
namespace Thread {

/**
  \brief A busy-waiting lock: 0 when free, 1 when held.
*/
class SpinLock
{
protected:
    AtomicInt<int> mAI;

public:
    /// Creates the lock free.
    SpinLock();

    /// Takes the lock, spinning until it is free.
    void Lock();

    /// Takes the lock if it is free. \return  Whether it was taken.
    bool TryLock();

    /// Whether some thread holds the lock (a snapshot: it may change at once).
    bool IsLocked();

    /// Releases the lock; the calling thread must hold it.
    void Unlock();

    /// The platform data: the lock's atomic integer.
    void *GetPlatformData();
};

// 0x82A1F970
inline SpinLock::SpinLock()
    : mAI(0)
{
}

// 0x828BD3C0
inline void SpinLock::Lock()
{
    // Take the lock if it is free; otherwise wait until it looks free, then try again (another
    // waiter may get it first).
    if (!mAI.SetValueConditional(1, 0))
    {
        do
        {
            while (mAI.GetValue() != 0)
                { }
        } while (!mAI.SetValueConditional(1, 0));
    }
}

inline bool SpinLock::TryLock()
{
    return mAI.SetValueConditional(1, 0);
}

// 0x828CD330
inline bool SpinLock::IsLocked()
{
    return mAI.GetValueRaw() != 0;
}

// 0x828CD350
inline void SpinLock::Unlock()
{
    EAT_ASSERT(IsLocked());
    mAI.SetValue(0);
}

inline void *SpinLock::GetPlatformData()
{
    return &mAI;
}

/**
  \brief Creates and destroys SpinLocks for code that sees only this interface: with operator
         new and delete, or in memory the caller provides (GetSpinLockSize bytes).
*/
class SpinLockFactory
{
public:
    static SpinLock *CreateSpinLock();
    static void      DestroySpinLock(SpinLock *pSpinLock);

    static size_t    GetSpinLockSize();
    static SpinLock *ConstructSpinLock(void *pMemory);

    static void      DestructSpinLock(SpinLock *pSpinLock);
};

/**
  \brief Holds a SpinLock for the duration of a scope: locks it on construction, unlocks it on
         destruction.
*/
class AutoSpinLock
{
public:
    // 0x828BD490
    AutoSpinLock(SpinLock &spinLock)
        : mSpinLock(spinLock)
        { mSpinLock.Lock(); }

    // 0x828CD400
   ~AutoSpinLock()
        { mSpinLock.Unlock(); }

protected:
    SpinLock &mSpinLock;

    // Not copyable: a copy would unlock the lock a second time.
    AutoSpinLock(const AutoSpinLock &);
    const AutoSpinLock &operator=(const AutoSpinLock &);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_SPINLOCK_H
