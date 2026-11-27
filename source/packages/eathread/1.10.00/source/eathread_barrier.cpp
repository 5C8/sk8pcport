// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::Barrier: a rendezvous point built from two semaphores that alternate between rounds.

#include "eathread/eathread_barrier.h"

#include "eathread/eathread.h"

#include <new>
#include <string.h>

/**
  \brief Sets the counts to zero; the semaphores are constructed but not initialized (Barrier::Init
         does that once the height is known).
*/
// 0x83200188
EABarrierData::EABarrierData()
: mnCurrent(0),
  mnHeight(0),
  mnIndex(0),
  mSemaphore0(NULL, false),
  mSemaphore1(NULL, false)
{
}

namespace EA {
namespace Thread {

/**
  \brief Sets up the parameters of a barrier.
  \param height         Number of threads that must call Wait before all of them are released.
  \param bIntraProcess  Whether the barrier is used only within this process.
  \param pName          Name of the barrier (truncated to 15 characters), or NULL for none.
*/
// 0x831FD968
BarrierParameters::BarrierParameters(int height, bool bIntraProcess, const char *pName)
: mHeight(height),
  mbIntraProcess(bIntraProcess)
{
    if (pName != NULL)
    {
        strncpy(mName, pName, sizeof(mName) - 1);
        mName[sizeof(mName) - 1] = 0;
    }
    else
    {
        mName[0] = 0;
    }
}

/**
  \brief Constructs a barrier.
  \param pBarrierParameters  The parameters to initialize it with, or NULL.
  \param bDefaultParameters  With NULL parameters: whether to initialize it with default parameters
                             (height 0) or leave it for a later Init call.
*/
// 0x83200220
Barrier::Barrier(const BarrierParameters *pBarrierParameters, bool bDefaultParameters)
{
    if ((pBarrierParameters == NULL) && bDefaultParameters)
    {
        BarrierParameters parameters;
        Init(&parameters);
    }
    else
    {
        Init(pBarrierParameters);
    }
}

/**
  \brief Constructs an intra-process barrier.
  \param height  Number of threads that must call Wait before all of them are released.
*/
// 0x83200298
Barrier::Barrier(int height)
{
    BarrierParameters parameters(height);
    Init(&parameters);
}

/**
  \brief Destroys the barrier (the semaphores release their handles).
*/
// 0x831FED78
Barrier::~Barrier()
{
}

/**
  \brief Sets the height of the barrier and initializes its semaphores; a barrier can be
         initialized only once.
  \param pBarrierParameters  The parameters (height, intra-process flag).
  \return                    true if the barrier was initialized, false if pBarrierParameters is
                             NULL or the height was already set.
*/
// 0x831FEDC0
bool Barrier::Init(const BarrierParameters *pBarrierParameters)
{
    // The height cannot be changed once it has been set.
    EAT_ASSERT((mBarrierData.mnHeight == 0) && (mBarrierData.mnCurrent == 0));

    if ((pBarrierParameters != NULL) && (mBarrierData.mnHeight == 0))
    {
        // Set only once, before any thread waits on the barrier, so no lock is needed.
        mBarrierData.mnHeight = pBarrierParameters->mHeight;
        mBarrierData.mnCurrent = pBarrierParameters->mHeight;

        SemaphoreParameters semaphoreParameters(0, pBarrierParameters->mbIntraProcess);
        mBarrierData.mSemaphore0.Init(&semaphoreParameters);
        mBarrierData.mSemaphore1.Init(&semaphoreParameters);

        return true;
    }

    return false;
}

/**
  \brief Waits until the barrier's height of threads have called Wait.

  The last thread to arrive resets the count and releases the others. The barrier switches
  between its two semaphores each round, so threads that come back for the next round cannot take
  posts meant for the previous one.

  \param timeoutAbsolute  Absolute time to give up waiting at (kTimeoutNone waits forever).
  \return                 kResultPrimary for exactly one thread of the round (the one that switches
                          the round index), kResultSecondary for the others, kResultTimeout or
                          kResultError on failure.
*/
// 0x831FEE90
Barrier::Result Barrier::Wait(const ThreadTime &timeoutAbsolute)
{
    int result;
    const int nCurrentIndex = (int)mBarrierData.mnIndex;

    // More threads than the height have called Wait in this round.
    EAT_ASSERT(mBarrierData.mnCurrent > 0);

    if (--mBarrierData.mnCurrent == 0)
    {
        // The last thread to arrive: reset the count for the next round and release the others.
        // It does not wait on the semaphore itself.
        mBarrierData.mnCurrent = mBarrierData.mnHeight;

        if (mBarrierData.mnHeight > 1)
        {
            Semaphore *const pSemaphore = (nCurrentIndex == 0) ? &mBarrierData.mSemaphore0 : &mBarrierData.mSemaphore1;
            result = pSemaphore->Post(mBarrierData.mnHeight - 1);
        }
        else
        {
            result = 0;
        }
    }
    else
    {
        Semaphore *const pSemaphore = (nCurrentIndex == 0) ? &mBarrierData.mSemaphore0 : &mBarrierData.mSemaphore1;
        result = pSemaphore->Wait(timeoutAbsolute);

        if (result == Semaphore::kResultTimeout)
            return kResultTimeout;
    }

    if (result >= 0)
    {
        EAT_ASSERT((unsigned)nCurrentIndex <= 1);

        // Switch the round index; the one thread whose switch succeeds is the primary one.
        return mBarrierData.mnIndex.SetValueConditional(1 - nCurrentIndex, nCurrentIndex) ? kResultPrimary : kResultSecondary;
    }

    return kResultError;
}

/**
  \brief Allocates and constructs a barrier with default parameters.
  \return  The new barrier, or NULL if the allocation failed.
*/
// 0x832002F8
Barrier *BarrierFactory::CreateBarrier()
{
    return new Barrier;
}

/**
  \brief Destroys and frees a barrier made by CreateBarrier.
  \param pBarrier  The barrier, or NULL.
*/
// 0x83200370
void BarrierFactory::DestroyBarrier(Barrier *pBarrier)
{
    delete pBarrier;
}

/**
  \brief Returns the memory size ConstructBarrier needs.
*/
// 0x831FD9C8
unsigned int BarrierFactory::GetBarrierSize()
{
    return sizeof(Barrier);
}

/**
  \brief Constructs a barrier with default parameters in caller-provided memory.
  \param pMemory  At least GetBarrierSize() bytes.
  \return         The barrier (at pMemory), or NULL if pMemory is NULL.
*/
// 0x832003C8
Barrier *BarrierFactory::ConstructBarrier(void *pMemory)
{
    return new (pMemory) Barrier;
}

/**
  \brief Destroys a barrier made by ConstructBarrier without freeing its memory.
  \param pBarrier  The barrier.
*/
// 0x831FF070
void BarrierFactory::DestructBarrier(Barrier *pBarrier)
{
    pBarrier->~Barrier();
}

} // namespace Thread
} // namespace EA
