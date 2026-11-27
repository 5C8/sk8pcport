// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ReferenceCount: an atomic count that can only be raised while it is non-zero.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (class and
/// member names from the Skate 2 PDB, job_manager 2.05.02; that version adds IsZero).

#ifndef JOB_MANAGER_DETAIL_REFERENCE_COUNT_H
#define JOB_MANAGER_DETAIL_REFERENCE_COUNT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>    // InterlockedCompareExchange

namespace EA {
namespace Jobs {
namespace Detail {

/// A reference count changed with compare-and-swap: Increment fails once the count has dropped to
/// zero, Decrement never takes it below one, and only Zero takes the last reference (1 -> 0). The job
/// manager uses it to keep a job instance alive while a thread sleeps on it.
class ReferenceCount
{
public:
    /// Holds a reference for the lifetime of a scope, if one could be taken.
    class AutoScope
    {
        ReferenceCount &mReferenceCount;
        bool mValid;

        AutoScope(AutoScope &);

    public:
        // 0x83122D48
        AutoScope(ReferenceCount &referenceCount)
            : mReferenceCount(referenceCount), mValid(false)
        {
            mValid = mReferenceCount.Increment();
        }

        // 0x83122D90
        ~AutoScope()
        {
            if (mValid)
                mReferenceCount.Decrement();
        }

        // 0x8311ED80: whether the reference was taken.
        bool Valid() { return mValid; }

    private:
        AutoScope &operator=(AutoScope &);
    };

private:
    unsigned int mCount;

public:
    /**
      \brief Takes a reference, unless the count is already zero.
      \return true if a reference was taken.
    */
    // 0x83120FA0
    bool Increment()
    {
        while (mCount != 0)
        {
            const unsigned int count = mCount;
            if (AtomicCompareAndSwap(count, count + 1))
                return true;
        }
        return false;
    }

    /**
      \brief Drops a reference, unless only the last one is left (that one goes through Zero).
      \return true if a reference was dropped.
    */
    // 0x83121008
    bool Decrement()
    {
        while (mCount > 1)
        {
            const unsigned int count = mCount;
            if (AtomicCompareAndSwap(count, count - 1))
                return true;
        }
        return false;
    }

    // 0x83121070: drops the last reference (1 -> 0); false if others are still held.
    bool Zero() { return AtomicCompareAndSwap(1, 0); }

    // 0x8311ED88
    void Reset() { mCount = 1; }

private:
    ReferenceCount(ReferenceCount &);

public:
    // 0x8311ED98
    ReferenceCount(unsigned int count) : mCount(count) {}

private:
    ReferenceCount &operator=(ReferenceCount &);

    // 0x8311EDA0: sets the count to newValue if it is oldValue; true if it was.
    bool AtomicCompareAndSwap(unsigned int oldValue, unsigned int newValue)
    {
        return (unsigned int)InterlockedCompareExchange((LONG volatile *)&mCount, (LONG)newValue, (LONG)oldValue) == oldValue;
    }
};

} // namespace Detail
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_DETAIL_REFERENCE_COUNT_H
