// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The profiler's public header: the profile markers of impl/profileimpl.h and AutoMutexTemplate,
/// a scoped mutex lock that profiles the wait for the lock.

#ifndef SCAFFOLD_PROFILING_PROFILE_H
#define SCAFFOLD_PROFILING_PROFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/profiling/impl/profileimpl.h"

namespace Profile {

/// Holds a mutex (any type with Lock() and Unlock(), e.g. EA::Thread::Mutex) locked for its
/// lifetime; the wait for the lock is profiled as the scope "<constructor>::AcquireLock".
template <typename T>
class AutoMutexTemplate
{
public:
    /**
      \brief Locks the mutex, profiling the wait for it.
      \param mutex  The mutex to hold until this object is destroyed.
    */
    // 0x8383C5F0: AutoMutexTemplate<EA::Thread::Mutex>
#line 72
    AutoMutexTemplate(T &mutex) : mMutex(mutex)
    {
        PROFILE_SCOPE(AcquireLock);
        mMutex.Lock();
    }

    /// Unlocks the mutex.
    // 0x8383C668: AutoMutexTemplate<EA::Thread::Mutex>
#line 78
    ~AutoMutexTemplate()
    {
        mMutex.Unlock();
    }

private:
    T &mMutex;

    AutoMutexTemplate(const AutoMutexTemplate &);

    const AutoMutexTemplate &operator=(const AutoMutexTemplate &);
};

} // namespace Profile

#endif // SCAFFOLD_PROFILING_PROFILE_H
