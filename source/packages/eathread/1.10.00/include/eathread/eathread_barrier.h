// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Thread::Barrier (a rendezvous point: Wait blocks until the barrier's height of threads
/// have arrived), its data, factory and parameters (code in eathread_barrier.cpp).
///
/// Holds what the generator put in source\eathread_barrier.h (hp3, pre-final header placement): the Skate 1 EAThread
/// bulk unit lists include\eathread\eathread_barrier.h next to eathread_barrier.cpp and no source header, and
/// EAThread declares each public class in its eathread/eathread_<name>.h (as eathread_condition.h, moved by inc1).

#ifndef EATHREAD_EATHREAD_BARRIER_H
#define EATHREAD_EATHREAD_BARRIER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_semaphore.h"

#include <stddef.h>

struct EABarrierData
{
    EA::Thread::AtomicInt<int> mnCurrent;
    int mnHeight;
    EA::Thread::AtomicInt<int> mnIndex;
    EA::Thread::Semaphore mSemaphore0;
    EA::Thread::Semaphore mSemaphore1;

    EABarrierData();

private:
    // Not copyable (declared, never defined). The destructor is the compiler's (PDB: compiler-generated).
    EABarrierData(const EABarrierData &);
    EABarrierData &operator=(const EABarrierData &);
};

namespace EA {
namespace Thread {

struct BarrierParameters;

class Barrier
{
public:
    enum Result
    {
        kResultPrimary = 0,
        kResultSecondary = 1,
        kResultError = -1,
        kResultTimeout = -2,
    };

protected:
    EABarrierData mBarrierData;

public:
    Barrier(const BarrierParameters *pBarrierParameters = NULL, bool bDefaultParameters = true);

    Barrier(int height);

    ~Barrier();

    bool Init(const BarrierParameters *pBarrierParameters);

    Barrier::Result Wait(const ThreadTime &timeoutAbsolute = kTimeoutNone);

    void *GetPlatformData()
        { return &mBarrierData; }

private:
    // Not copyable (the PDB lists both as private and user-declared).
    Barrier(const Barrier &);
    Barrier &operator=(const Barrier &);
};

class BarrierFactory
{
public:
    static Barrier *CreateBarrier();

    static void DestroyBarrier(Barrier *pBarrier);

    static unsigned int GetBarrierSize();

    static Barrier *ConstructBarrier(void *pMemory);

    static void DestructBarrier(Barrier *pBarrier);
};

struct BarrierParameters
{
    int mHeight;
    bool mbIntraProcess;
    char mName[16];

    BarrierParameters(int height = 0, bool bIntraProcess = true, const char *pName = NULL);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_BARRIER_H
