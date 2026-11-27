// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's internal mutex header: the opaque mutex functions the allocators lock with
/// (PPMMutexCreate, PPMMutexDestroy, PPMMutexLock, PPMMutexUnlock, PPMMutexGetLockCount; their
/// Xenon bodies are in mutex.inl) and PPMAutoMutex, which holds a lock for a scope.
///
/// The library shipped without debug info, so the PPMalloc part was rebuilt from the binary.
///
/// The generator declared EAThread's EA::Thread::Mutex here, and many headers include this one
/// for it; the class is declared in its EAThread header (eathread/eathread_mutex.h), included
/// below so that this header still declares it.

#ifndef PPMALLOC_INTERNAL_MUTEX_H
#define PPMALLOC_INTERNAL_MUTEX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_mutex.h" // EA::Thread::Mutex

namespace EA {
namespace Allocator {

/// Makes a recursive mutex in pData (32 bytes: GeneralAllocator::mpMutexData); returns it, or
/// NULL when pData is NULL.
void *PPMMutexCreate(void *pData);

/// Destroys a mutex made by PPMMutexCreate.
void PPMMutexDestroy(void *pMutex);

/// Locks a mutex (recursively); returns the new lock count.
int PPMMutexLock(void *pMutex);

/// Unlocks a mutex; returns the remaining lock count.
int PPMMutexUnlock(void *pMutex);

/// Returns how many times the mutex is locked.
int PPMMutexGetLockCount(const void *pMutex);

/// Locks a PPMalloc mutex for its lifetime; a NULL mutex (an allocator without thread safety) is
/// not locked.
struct PPMAutoMutex
{
    void *mpMutex;

    PPMAutoMutex(void *pMutex);

    ~PPMAutoMutex();
};

/**
  \brief Locks the mutex, if there is one.
  \param pMutex  The mutex (from PPMMutexCreate), or NULL.
*/
// 0x830CDAA0
inline PPMAutoMutex::PPMAutoMutex(void *pMutex)
    : mpMutex(pMutex)
{
    if (mpMutex)
        PPMMutexLock(mpMutex);
}

/**
  \brief Unlocks the mutex, if there is one.
*/
// 0x830CDAF8
inline PPMAutoMutex::~PPMAutoMutex()
{
    if (mpMutex)
        PPMMutexUnlock(mpMutex);
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_INTERNAL_MUTEX_H
