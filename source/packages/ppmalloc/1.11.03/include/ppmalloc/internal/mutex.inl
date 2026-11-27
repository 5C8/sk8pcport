// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xenon implementation of PPMalloc's mutex functions (declared in mutex.h): a recursive critical
/// section with a lock count, built in place in the caller's buffer.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout, names
/// of statics and locals are reconstructions); member names from the Skate 2 PDB (PPMalloc 1.13.01).

#ifndef PPMALLOC_INTERNAL_MUTEX_INL
#define PPMALLOC_INTERNAL_MUTEX_INL

#include <new>
#include <xtl.h>

#include "ppmalloc/internal/mutex.h"

namespace EA {
namespace Allocator {

/// The mutex behind PPMMutexCreate's opaque pointer: a critical section and how many times the
/// owning thread holds it.
struct PPMMutex
{
    CRITICAL_SECTION mCS;
    int mnLockCount;

    PPMMutex();

    ~PPMMutex();
};

/// Spin count of the mutex's critical section.
enum { kPPMMutexSpinCount = 10 };

/**
  \brief Initializes the critical section, unlocked.
*/
// 0x830C7E88
inline PPMMutex::PPMMutex()
    : mnLockCount(0)
{
    InitializeCriticalSectionAndSpinCount(&mCS, kPPMMutexSpinCount);
}

/**
  \brief Deletes the critical section (nothing to do on Xenon).
*/
// 0x830C7EC8
inline PPMMutex::~PPMMutex()
{
    DeleteCriticalSection(&mCS);
}

/**
  \brief Makes a mutex in a buffer.
  \param pData  At least sizeof(PPMMutex) bytes, or NULL.
  \return       The mutex, or NULL when pData is NULL.
*/
// 0x830C7ED0
inline void *PPMMutexCreate(void *pData)
{
    return new (pData) PPMMutex;
}

/**
  \brief Destroys a mutex made by PPMMutexCreate.
  \param pMutex  The mutex.
*/
// 0x830CDBC0
inline void PPMMutexDestroy(void *pMutex)
{
    static_cast<PPMMutex *>(pMutex)->~PPMMutex();
}

/**
  \brief Locks a mutex.
  \param pMutex  The mutex.
  \return        The lock count after locking.
*/
// 0x830C7F70
inline int PPMMutexLock(void *pMutex)
{
    PPMMutex *const pPPMMutex = static_cast<PPMMutex *>(pMutex);
    EnterCriticalSection(&pPPMMutex->mCS);
    return ++pPPMMutex->mnLockCount;
}

/**
  \brief Unlocks a mutex.
  \param pMutex  The mutex.
  \return        The lock count after unlocking.
*/
// 0x830C7FA8
inline int PPMMutexUnlock(void *pMutex)
{
    PPMMutex *const pPPMMutex = static_cast<PPMMutex *>(pMutex);
    const int nLockCount = --pPPMMutex->mnLockCount;
    LeaveCriticalSection(&pPPMMutex->mCS);
    return nLockCount;
}

/**
  \brief Returns how many times a mutex is locked.
  \param pMutex  The mutex.
  \return        The lock count.
*/
// 0x830C7FE0
inline int PPMMutexGetLockCount(const void *pMutex)
{
    return static_cast<const PPMMutex *>(pMutex)->mnLockCount;
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_INTERNAL_MUTEX_INL
