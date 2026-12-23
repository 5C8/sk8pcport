// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System: creating and releasing the audio core system, the command buffer the game thread fills
/// and the mixer thread executes, the system locks, the debug features and the memory functions.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the code addresses and the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB,
/// and the names of locals are reconstructions.

#include "rw/audio/core/system.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/util.h"
#include "rw/audio/core/voice.h"
#include "eathread/eathread.h"
#include "eathread/eathread_mutex.h"
#include "coreallocator/icoreallocator_interface.h"
#include "ibase.h"

#if defined(SK8_PC)
#include "sk8pc/log.h"
#include <stdlib.h>
#include <string.h>
#endif

namespace rw {
namespace audio {
namespace core {

System *System::spInstance;

/**
  \brief Creates the audio core system, the singleton GetInstance returns. One allocation holds the system, its two
         mutexes and the two thread ids it points to.
  \param pAllocator         The allocator for the system and everything it allocates later.
  \param commandBufferSize  Bytes of the command buffer.
  \return                   The system, NULL when an allocation failed.
*/
// 0x8318AB10
System *System::CreateInstance(EA::Allocator::ICoreAllocator *pAllocator, int commandBufferSize)
{
    EA::Thread::MutexParameters mutexParameters;

    const unsigned int systemSize = AlignUp(sizeof(System), 8)
        + 2 * AlignUp(sizeof(EA::Thread::Mutex), 8)
        + AlignUp(sizeof(EA::Thread::ThreadId), 8)
        + sizeof(EA::Thread::ThreadId);

    void *pMemory = pAllocator->Alloc(systemSize, "rw::audio::core::System", EA::Allocator::MEM_PERM, 16, 0);
    if (!pMemory)
        return 0;

    System *pSystem = new (pMemory) System;

    pSystem->SetCpuFrequency(1.0f);
    pSystem->mpCommandBuffer = 0;
    pSystem->mpVoiceListNodes = 0;
    spInstance = pSystem;
    pSystem->mpAllocator = pAllocator;
    pSystem->mpPhysicalAlloc = 0;
    pSystem->mpPhysicalFree = 0;

    // The mutexes and thread ids live behind the object, each 8-byte aligned. The binary stores each mutex pointer
    // before constructing the mutex and again with the result of the placement new.
    EA::Thread::Mutex *pMutex = AlignUp(reinterpret_cast<EA::Thread::Mutex *>(pSystem + 1), 8);
    pSystem->mpMutex = pMutex;
    pSystem->mpMutex = new (pMutex) EA::Thread::Mutex;

    pMutex = AlignUp(pMutex + 1, 8);
    pSystem->mpExecuteCommandsMutex = pMutex;
    pSystem->mpExecuteCommandsMutex = new (pMutex) EA::Thread::Mutex;

    EA::Thread::ThreadId *pThreadId = AlignUp(reinterpret_cast<EA::Thread::ThreadId *>(pMutex + 1), 8);
    pSystem->mpLockThreadId = pThreadId;
    pSystem->mpRwAudioCoreThreadId = AlignUp(pThreadId + 1, 8);

    pSystem->mpMutex->Init(&mutexParameters);
    pSystem->mpExecuteCommandsMutex->Init(&mutexParameters);

    pSystem->EnableAllDebugFeatures();
    pSystem->mRefCount = 0;
    pSystem->mpMasteringSubMix = 0;
    pSystem->mpPlugInRegistry = 0;
    pSystem->mSampleRate = 0.0f;
    pSystem->mSystemTime = 0.0;
    pSystem->mCpuLoadLimit = 90.0f;

    pSystem->mpVoiceListNodes = static_cast<VoiceListNode *>(
        pAllocator->Alloc(sizeof(VoiceListNode), "rw::audio::core::System::mpVoiceListNodes", EA::Allocator::MEM_PERM, 16, 0));
    if (pSystem->mpVoiceListNodes)
    {
        pSystem->mNumActiveVoices = 0;
        pSystem->mMaxActiveVoices = 0;
        pSystem->mCommandBufferHighWater = 0;
        pSystem->mCommandIndex = 0;
        pSystem->mCommandBufferSize = commandBufferSize;
        pSystem->mCommandTimeStamp = 1;

        pSystem->mpCommandBuffer = static_cast<char *>(
            pAllocator->Alloc(commandBufferSize, "rw::audio::core::CommandBuffer", EA::Allocator::MEM_PERM, 4, 0));
        if (pSystem->mpCommandBuffer)
        {
            pSystem->mpDecoderRegistry = 0;
            pSystem->mpEncoderRegistry = 0;
            pSystem->mpProfiler = 0;
            pSystem->mpJobScheduler = 0;
            pSystem->mMutexLockFn = 0;
            pSystem->mMutexUnlockFn = 0;
            pSystem->mMutexIsLockedFn = 0;
            pSystem->mProcessor = 4;
            pSystem->mThreadPriority = 15;
            return pSystem;
        }
    }

    // An allocation failed: free what was allocated.
    if (pSystem->mpCommandBuffer)
        pSystem->Free(pSystem->mpCommandBuffer);
    if (pSystem->mpVoiceListNodes)
        pSystem->Free(pSystem->mpVoiceListNodes);
    pSystem->Free(pSystem);
    return 0;
}

// 0x831483B0
System *System::GetInstance()
{
    return spInstance;
}

// 0x831483C0
int System::GetCommandBufferHighWater()
{
    return mCommandBufferHighWater;
}

#if defined(SK8_PC)
/// PC: the command buffer from malloc (the allocator had no room for a larger one); Release frees it with free.
static bool sCommandBufferMalloced = false;

/**
  \brief PC: makes the command buffer at least bytesNeeded long (doubling), keeping the queued commands. The console
         wrote past the end of its 512 KB when more was queued between two mixer frames, which its 30 fps game never
         did; the PC queues once per rendered frame (hundreds of frames per second), so when the mixer misses frames
         for a moment while a world loads, the queue ran ~400 KB past the end and over whatever the heap had there
         (a scene graph list node: RenderMan::DebugRender read a NULL render object, 2 s into free skate). Called with
         the system locked, as every GetCommandSlot is. The old buffer is not freed: ExecuteCommands may be walking it
         (a command handler that queues a command).
  \param bytesNeeded  The command index after the command being queued.
*/
void System::GrowCommandBuffer(int bytesNeeded)
{
    int newSize = mCommandBufferSize;
    while (newSize < bytesNeeded)
        newSize *= 2;
    char *pNew = static_cast<char *>(Alloc(newSize, "rw::audio::core::CommandBuffer", 4));
    const bool malloced = pNew == 0;
    if (malloced)
        pNew = static_cast<char *>(malloc(newSize));
    memcpy(pNew, mpCommandBuffer, mCommandIndex);
    sk8pc::Logf("[sk8pc] audio: command buffer full (%d of %d bytes queued since mixer frame %u, %d at most before): "
                "now %d bytes%s\n",
                mCommandIndex, mCommandBufferSize, mCommandTimeStamp, mCommandBufferHighWater, newSize,
                malloced ? " (malloc)" : "");
    mpCommandBuffer = pNew;
    mCommandBufferSize = newSize;
    sCommandBufferMalloced = malloced;
}
#endif

// 0x831483C8
int System::GetProcessorsCount()
{
    return 6;
}

// 0x831483D0
void System::SetThreadProcessor(int processor)
{
    mProcessor = static_cast<unsigned char>(processor);
}

/// Locks the mutex that Release holds while it drains the command buffer.
// 0x831483D8
void System::ExecuteCommandsLock()
{
    mpExecuteCommandsMutex->Lock();
}

// 0x831483E8
void System::ExecuteCommandsUnlock()
{
    mpExecuteCommandsMutex->Unlock();
}

// 0x831483F0
void System::AddRef()
{
    mRefCount++;
}

// 0x83148400
void System::DecRef()
{
    mRefCount--;
}

/**
  \brief Releases the system: queues ReleaseHandler for the mixer thread, executes commands until the buffer is empty
         and no reference is left, then releases the registries and the profiler and frees the memory.
*/
// 0x83192890
void System::Release()
{
    Lock();
    SetHandler(ReleaseHandler, this);
    Unlock();

    ExecuteCommandsLock();
    while (!CommandBufferEmpty() || GetRefCount() > 0)
    {
        ExecuteCommands();
        EA::Thread::ThreadSleep(1);
    }
    ExecuteCommandsUnlock();

    Lock();
    EaXmaDec::DeallocateResources();
    if (mpPlugInRegistry)
        mpPlugInRegistry->Release();
    if (mpDecoderRegistry)
        mpDecoderRegistry->Release();
    if (mpEncoderRegistry)
        mpEncoderRegistry->Release();
    if (mpProfiler)
        mpProfiler->Release();
    mTimerManager.Release();
    Unlock();

#if defined(SK8_PC)
    if (mpCommandBuffer && sCommandBufferMalloced)
        free(mpCommandBuffer);
    else
#endif
    if (mpCommandBuffer)
        Free(mpCommandBuffer);
    if (mpVoiceListNodes)
        Free(mpVoiceListNodes);
    Free(this);
    spInstance = 0;
}

/**
  \brief Mixer thread side of Release: releases the active voices and the expelled voices at once.
  \param pCommand  The command; pObject is the system.
  \return          Bytes the command took in the command buffer.
*/
// 0x8317EF48
int System::ReleaseHandler(Command *pCommand)
{
    System *pThis = static_cast<System *>(pCommand->pObject);

    // Releasing a voice removes it from the active list, so the first entry is always the next one.
    while (pThis->mNumActiveVoices)
        pThis->mpVoiceListNodes[0].pVoice->ReleaseImmediate(false);

    ListDNode *pNode = pThis->mExpelledVoiceList.GetHead();
    while (pNode)
    {
        Voice *pVoice = pNode ? reinterpret_cast<Voice *>(reinterpret_cast<char *>(pNode) - offsetof(Voice, mExpelNode)) : 0;
        pNode = pNode->GetNext();
        pVoice->ReleaseImmediate(false);
    }

    return sizeof(Command);
}

// 0x83148410
int System::GetRefCount()
{
    return mRefCount;
}

// 0x83148418
void System::EnableDebugFeature(System::DEBUGFEATURE debugFeature)
{
    mDebugFeatures[debugFeature] = 1;
}

// 0x83148428
void System::EnableAllDebugFeatures()
{
    MemSet(mDebugFeatures, 1, DEBUGFEATURE_MAX);
}

// 0x83148438
void System::DisableAllDebugFeatures()
{
    MemSet(mDebugFeatures, 0, DEBUGFEATURE_MAX);
}

/**
  \brief Records the id of the thread that runs the audio core (the mixer thread).
  \param pThreadId  Points to the thread id.
*/
// 0x83148448
void System::SetRwAudioCoreThreadId(void *pThreadId)
{
    *static_cast<EA::Thread::ThreadId *>(mpRwAudioCoreThreadId) = *static_cast<EA::Thread::ThreadId *>(pThreadId);
}

// 0x83148458
void *System::GetRwAudioCoreThreadId()
{
    return mpRwAudioCoreThreadId;
}

/// Locks the system: through the lock function the mutex was vectored to (VectorToCsisMutex), else its own mutex.
// 0x83148460
void System::Lock()
{
    if (!mMutexLockFn)
        mpMutex->Lock();
    else
        mMutexLockFn();
}

// 0x83148488
void System::Unlock()
{
    if (!mMutexUnlockFn)
        mpMutex->Unlock();
    else
        mMutexUnlockFn();
}

/// Whether the vectored mutex is locked; always false for the system's own mutex.
// 0x831484A8
bool System::IsLocked()
{
    if (!mMutexIsLockedFn)
        return false;
    return mMutexIsLockedFn();
}

/**
  \brief Whether the mixer thread has executed the commands queued up to a time stamp.
  \param commandTimeStamp  A GetCommandTimeStamp value read when the commands were queued.
  \return                  true once ExecuteCommands has run past it.
*/
// 0x831484C8
bool System::IsCommandComplete(unsigned int commandTimeStamp)
{
    __lwsync();
    return commandTimeStamp < mCommandTimeStamp;
}

// 0x831484E0
bool System::IsMutexVectoredToCsis()
{
    return mMutexLockFn != 0;
}

// 0x831484F8
bool System::CommandBufferEmpty()
{
    return mCommandIndex == 0;
}

/**
  \brief Finishes the voices being expelled after their decay: once a voice's plug-ins have played out their decay it
         is removed from the active voices and pushed onto the expelled voice list.
*/
// 0x8317EFD0
void System::UpdateExpellingVoices()
{
    for (int i = 0; i < mNumActiveVoices; i++)
    {
        Voice *pVoice = mpVoiceListNodes[i].pVoice;

        if (pVoice->mState == Voice::STATE_EXPELLING)
        {
            if (pVoice->mExpelAfterDecaySamples < pVoice->mDecaySamples)
                pVoice->mExpelAfterDecaySamples = pVoice->mDecaySamples;

            if (pVoice->mDecayEatenSamples >= pVoice->mExpelAfterDecaySamples)
            {
                pVoice->mCpuCycleAverager.OverRide(0.0f);
                pVoice->mState = Voice::STATE_EXPELLED;
                pVoice->RemoveActiveVoice();
                pVoice->mpSystem->mExpelledVoiceList.Push(&pVoice->mExpelNode);
            }
        }
    }
}

/**
  \brief Runs one mixer frame's system work on the mixer thread: the timer tasks, the timer clients before the
         events, the expelling voices, the commands queued since the last frame (then the time stamp advances), and
         the timer clients before the processing. Each step runs with the system locked.
*/
// 0x8318ADA8
void System::ExecuteCommands()
{
    Lock();
    ITask *pTask = ITask::GetITaskFromNode(mTimerList.GetHead());
    while (pTask)
    {
        ITask *pNextTask = ITask::GetITaskFromNode(pTask->listDNode.GetNext());
        pTask->RwAudioCoreTimer(mSystemTimerPeriod);
        pTask = pNextTask;
    }
    Unlock();

    Lock();
    mTimerManager.ExecuteTimers(TimerClient::STAGE_BEFORE_EVENTS);
    Unlock();

    UpdateExpellingVoices();

    Lock();
    // Each handler returns the bytes its command took.
    char *pCommand = mpCommandBuffer;
    char *pEnd = pCommand + mCommandIndex;
    while (pCommand < pEnd)
        pCommand += reinterpret_cast<Command *>(pCommand)->handler(reinterpret_cast<Command *>(pCommand));

    if (mCommandIndex > mCommandBufferHighWater)
        mCommandBufferHighWater = mCommandIndex;
    mCommandIndex = 0;
    // The commands' results must be visible before the new time stamp (IsCommandComplete).
    __lwsync();
    mCommandTimeStamp++;
    Unlock();

    Lock();
    mTimerManager.ExecuteTimers(TimerClient::STAGE_BEFORE_PROCESS);
    mTimerManager.Defragment();
    Unlock();
}

/**
  \brief Allocates memory (permanent) from an allocator.
  \param size        Bytes to allocate.
  \param name        Name of the allocation.
  \param alignment   Alignment.
  \param pAllocator  Allocator to use; NULL for the system's.
  \return            The memory, NULL on failure.
*/
// 0x83148508
void *System::Alloc(unsigned int size, const char *name, unsigned int alignment, EA::Allocator::ICoreAllocator *pAllocator)
{
    if (!pAllocator)
        pAllocator = mpAllocator;
    return pAllocator->Alloc(size, name, EA::Allocator::MEM_PERM, alignment, 0);
}

/**
  \brief Frees memory allocated with Alloc.
  \param pMemory     The memory.
  \param pAllocator  Allocator it came from; NULL for the system's.
*/
// 0x83148538
void System::Free(void *pMemory, EA::Allocator::ICoreAllocator *pAllocator)
{
    if (!pAllocator)
        pAllocator = mpAllocator;
    pAllocator->Free(pMemory, 0);
}

/**
  \brief Sets the functions that allocate and free physical memory; NULL keeps the defaults (XPhysicalAlloc).
  \param pPhysicalAlloc  The allocation function.
  \param pPhysicalFree   The free function.
*/
// 0x83148560
void System::SetPhysicalAllocators(void *(*pPhysicalAlloc)(unsigned int, unsigned int, unsigned int, const char *), void (*pPhysicalFree)(void *))
{
    mpPhysicalAlloc = pPhysicalAlloc;
    mpPhysicalFree = pPhysicalFree;
}

/**
  \brief Allocates physical memory, with the default allocators when none were set.
  \param size       Bytes to allocate.
  \param alignment  Alignment.
  \param flags      PhysicalMemoryFlags (page protection).
  \param name       Name of the allocation.
  \return           The memory, NULL on failure.
*/
// 0x8316E408
void *System::PhysicalAlloc(unsigned int size, unsigned int alignment, unsigned int flags, const char *name)
{
    if (!mpPhysicalAlloc)
    {
        mpPhysicalAlloc = DefaultPhysicalAlloc;
        mpPhysicalFree = DefaultPhysicalFree;
    }
    return mpPhysicalAlloc(size, alignment, flags, name);
}

// 0x83148570
void System::PhysicalFree(void *pMemory)
{
    mpPhysicalFree(pMemory);
}

/// The default physical allocation: XPhysicalAlloc at any physical address.
// 0x83148588
void *System::DefaultPhysicalAlloc(unsigned int size, unsigned int alignment, unsigned int flags, const char *)
{
    return XPhysicalAlloc(size, MAXULONG_PTR, alignment, flags);
}

// 0x83148598
void System::DefaultPhysicalFree(void *pMemory)
{
    XPhysicalFree(pMemory);
}

// 0x831485A0
void System::SetJobScheduler(EA::Jobs::JobScheduler *pJobScheduler)
{
    mpJobScheduler = pJobScheduler;
}

// 0x831485A8
void System::SetAssertHandler(bool (*pAssertHandler)(const char *))
{
    mpAssertHandler = pAssertHandler;
}

// GetEncoderRegistry follows UpdateExpellingVoices in its address run and comes before timermanager.cpp; whether it
// is in this file or in one of the system*.cpp files between it and timermanager.cpp is not proven.

/// The encoder registry, created on first use.
// 0x8317F0A0
EncoderRegistry *System::GetEncoderRegistry()
{
    if (!mpEncoderRegistry)
        mpEncoderRegistry = EncoderRegistry::CreateInstance(spInstance);
    return mpEncoderRegistry;
}

} // namespace core
} // namespace audio
} // namespace rw
