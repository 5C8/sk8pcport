// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Thread::Semaphore, its parameters and its Windows/Xbox 360 data (code in eathread_semaphore_pc.cpp).
///
/// Declarations moved here by inc1 from source/pc/eathread_semaphore_pc.h
/// (no Skate 1 module lists that file; 40+ list this one).

#ifndef EATHREAD_EATHREAD_SEMAPHORE_H
#define EATHREAD_EATHREAD_SEMAPHORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"

#include <stddef.h>

#include <xtl.h>

// winbase.h defines CreateSemaphore as CreateSemaphoreA, which would rename
// SemaphoreFactory::CreateSemaphore (xtl.h is included first so that the #undef holds for every
// includer, also one that includes xtl.h later).
#ifdef CreateSemaphore
    #undef CreateSemaphore
#endif

struct EASemaphoreData
{
    void *mhSemaphore;
    int mnCount;
    int mnCancelCount;
    bool mbIntraProcess;

    EASemaphoreData();

    void UpdateCancelCount(int cancelCount);
};

namespace EA {
namespace Thread {

struct SemaphoreParameters;

class Semaphore
{
public:
    enum Result
    {
        kResultError = -1,
        kResultTimeout = -2,
    };

protected:
    EASemaphoreData mSemaphoreData;

public:
    Semaphore(int initialCount);

    Semaphore(const SemaphoreParameters *pSemaphoreParameters = NULL, bool bDefaultParameters = true);

    ~Semaphore();

    bool Init(const SemaphoreParameters *pSemaphoreParameters);

    int Wait(const ThreadTime &timeoutAbsolute = kTimeoutNone);

    int Post(int count = 1);

    int GetCount() const;

    void *GetPlatformData()
        { return &mSemaphoreData; }

private:
    // Not copyable (the PDB lists both as private and user-declared).
    Semaphore(const Semaphore &);
    Semaphore &operator=(const Semaphore &);
};

struct SemaphoreParameters
{
    int mInitialCount;
    bool mbIntraProcess;
    char mName[16];

    SemaphoreParameters(int initialCount = 0, bool bIntraProcess = true, const char *pName = NULL);
};

/// Creates and destroys Semaphore objects, in memory of their own or in memory the caller gives
/// (code in eathread_semaphore.cpp).
class SemaphoreFactory
{
public:
    static Semaphore *CreateSemaphore();

    static void DestroySemaphore(Semaphore *pSemaphore);

    static unsigned int GetSemaphoreSize();

    static Semaphore *ConstructSemaphore(void *pMemory);

    static void DestructSemaphore(Semaphore *pSemaphore);
};

/**
  \brief Holds a Semaphore count for the duration of a scope: waits on the semaphore on
         construction (as long as it takes), posts it on destruction.
*/
class AutoSemaphore
{
public:
    AutoSemaphore(Semaphore &semaphore)
        : mSemaphore(semaphore)
        { mSemaphore.Wait(); }

   ~AutoSemaphore()
        { mSemaphore.Post(1); }

protected:
    Semaphore &mSemaphore;

    // Not copyable: a copy would post the semaphore a second time.
    AutoSemaphore(const AutoSemaphore &);
    const AutoSemaphore &operator=(const AutoSemaphore &);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_SEMAPHORE_H
