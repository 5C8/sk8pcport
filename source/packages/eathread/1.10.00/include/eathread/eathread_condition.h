// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Thread::Condition (a condition variable built from two semaphores and a mutex), its
/// parameters, factory and data (code in eathread_condition.cpp).
///
/// Declarations moved here by inc1 from source/eathread_condition.h
/// (no Skate 1 module lists that file; 40+ list this one).

#ifndef EATHREAD_EATHREAD_CONDITION_H
#define EATHREAD_EATHREAD_CONDITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"
#include "eathread/eathread_semaphore.h"

#include <stddef.h>

struct EAConditionData
{
    EA::Thread::AtomicInt<int> mnWaitersBlocked;
    int mnWaitersToUnblock;
    int mnWaitersDone;
    EA::Thread::Semaphore mSemaphoreBlockQueue;
    EA::Thread::Semaphore mSemaphoreBlockLock;
    EA::Thread::Mutex mUnblockLock;

    EAConditionData();

private:
    // Not copyable (declared, never defined). The destructor is the compiler's (PDB: compiler-generated).
    EAConditionData(const EAConditionData &);
    EAConditionData &operator=(const EAConditionData &);
};

namespace EA {
namespace Thread {

struct ConditionParameters;

class Condition
{
public:
    enum Result
    {
        kResultOK = 0,
        kResultError = -1,
        kResultTimeout = -2,
    };

protected:
    EAConditionData mConditionData;

public:
    Condition(const ConditionParameters *pConditionParameters = NULL, bool bDefaultParameters = true);

    ~Condition();

    bool Init(const ConditionParameters *pConditionParameters);

    Condition::Result Wait(Mutex *pMutex, const ThreadTime &timeoutAbsolute = kTimeoutNone);

    bool Signal(bool bBroadcast = false);

    void *GetPlatformData()
        { return &mConditionData; }

private:
    // Not copyable (the PDB lists both as private and user-declared).
    Condition(const Condition &);
    Condition &operator=(const Condition &);
};

class ConditionFactory
{
public:
    static Condition *CreateCondition();

    static void DestroyCondition(Condition *pCondition);

    static unsigned int GetConditionSize();

    static Condition *ConstructCondition(void *pMemory);

    static void DestructCondition(Condition *pCondition);
};

struct ConditionParameters
{
    bool mbIntraProcess;
    char mName[16];

    ConditionParameters(bool bIntraProcess = true, const char *pName = NULL);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_CONDITION_H
