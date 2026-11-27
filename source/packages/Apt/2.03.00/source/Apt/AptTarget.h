// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptTarget: one Apt instance ("target"): its animation target (the movie tree and input), file
/// loader and linker and render tree manager; plus the queue of render tree managers whose
/// release waits for the render thread.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, AptTarget layout) and the Apt 3.02.02 AptTarget.h. AptRenderManagerItem and
/// AptRenderManagerQueue are not in Skate 2 or 3.02.02; their inlines follow AptTarget's in the
/// binary, so they are placed here (a reconstruction, as are their member names).

#ifndef APT_APTTARGET_H
#define APT_APTTARGET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_Apt.h"
#include "DogmaAllocator.h"
// EA::Thread::ThreadLocalStorage (gTLSCurrentTarget, the simulation thread's current target),
// from EAThread's public header.
#include "eathread/eathread_storage.h"

class AptAnimationTarget;
class AptRenderTreeManager;
struct AptLoader;
struct AptLinker;

/// One Apt instance (48 bytes, from the non-GC pool): the init parameters it was made with, its
/// animation target, loader, linker and render tree manager, chained into the list of targets
/// (gpDefualtTarget is the first). The Apt entry points work on gpCurrentTargetSim /
/// gpCurrentTargetRender.
class AptTarget
{
public:
    /**
      \brief Allocates a target from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02B30
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a target to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A02B40
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptTarget(const AptTargetInitParams *);

    AptTarget(const AptInitParmsT *);

    ~AptTarget();

    void Shutdown();

    void Reset();

    // 0x839E4EF8
    AptAnimationTarget *GetAnimationTarget()
    {
        return mpPool;
    }

    // 0x839E4F00
    AptLoader *GetLoader()
    {
        return mpLoader;
    }

    // 0x839E4F08
    AptLinker *GetLinker()
    {
        return mpLinker;
    }

    // 0x839E4F10
    AptTarget *GetNext()
    {
        return mpNext;
    }

    // 0x839E4F18
    AptTarget *GetPrevious()
    {
        return mpPrev;
    }

    // 0x839E4F20
    void SetNext(AptTarget *pNew)
    {
        mpNext = pNew;
    }

    // 0x839E4F28
    void SetPrevious(AptTarget *pNew)
    {
        mpPrev = pNew;
    }

    // 0x839E4F30
    AptRenderTreeManager *GetRenderManager()
    {
        return mpRTMgr;
    }

private:
    AptTargetInitParams mInitParms;
    AptAnimationTarget *mpPool;
    AptLoader *mpLoader;
    AptLinker *mpLinker;
    AptTarget *mpNext;
    AptTarget *mpPrev;
    AptRenderTreeManager *mpRTMgr;
};

/// One render tree manager waiting in gRenderManagerQueue (8 bytes, from the non-GC pool).
class AptRenderManagerItem
{
public:
    /**
      \brief Allocates an item from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02BA8
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns an item to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A02BB8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    /// Makes an unlinked item for \a pManager.
    // 0x839E4F38
    AptRenderManagerItem(AptRenderTreeManager *pManager)
        : mpNext(NULL),
          mpManager(pManager)
    {
    }

    /// Releases the manager (Clean).
    // 0x83A08920
    ~AptRenderManagerItem()
    {
        Clean();
    }

    // 0x839E4F48
    void SetNext(AptRenderManagerItem *pNext)
    {
        mpNext = pNext;
    }

    // 0x839E4F50
    AptRenderManagerItem *GetNext()
    {
        return mpNext;
    }

    void Clean();

private:
    AptRenderManagerItem *mpNext;
    AptRenderTreeManager *mpManager;
};

/// Render tree managers of shut-down targets, released by the render thread (8 bytes, a singly
/// linked list with head and tail; one instance, gRenderManagerQueue).
class AptRenderManagerQueue
{
public:
    /// Makes an empty queue.
    // 0x839E4F58
    AptRenderManagerQueue()
        : mpHead(NULL),
          mpTail(NULL)
    {
    }

    /// \return  true if no manager is waiting.
    // 0x839E4F68
    bool IsEmpty()
    {
        return mpHead == NULL;
    }

    void Add(AptRenderTreeManager *);

    void Clean();

private:
    AptRenderManagerItem *mpHead;
    AptRenderManagerItem *mpTail;
};

extern AptRenderManagerQueue gRenderManagerQueue;

/// The target the calling thread runs Apt on (set by the AptTarget* wrappers; GetTarget reads it).
extern EA::Thread::ThreadLocalStorage gTLSCurrentTarget;

/// Targets made by AptCreateTargetInstance and not yet destroyed (AptCommonShutdown checks it is 0).
extern unsigned int nTargetsCreated;

// The AptTarget* wrappers run the plain API on a target: they make it the current simulation (or
// render) target, also in gTLSCurrentTarget, and restore the previous one afterwards. In this
// version both steps assert the thread (Apt 3.02.02's macros have no asserts and no TLS, and set
// the sim and render targets together).
#define APT_SETUP_SIM_TARGET_STATES(_)                          AptAssertIsSimulationThread();                              AptTarget *pPrevTargetSim = gpCurrentTargetSim;             gpCurrentTargetSim = (AptTarget *)(_);                      gTLSCurrentTarget.SetValue((AptTarget *)(_));

#define APT_TEARDOWN_SIM_TARGET_STATES                          AptAssertIsSimulationThread();                              gpCurrentTargetSim = pPrevTargetSim;                        gTLSCurrentTarget.SetValue(pPrevTargetSim);

#define APT_SETUP_RENDER_TARGET_STATES(_)                       AptAssertIsRenderThread();                                  AptTarget *pPrevTargetRender = gpCurrentTargetRender;       gpCurrentTargetRender = (AptTarget *)(_);                   gTLSCurrentTarget.SetValue((AptTarget *)(_));

#define APT_TEARDOWN_RENDER_TARGET_STATES                       AptAssertIsRenderThread();                                  gpCurrentTargetRender = pPrevTargetRender;                  gTLSCurrentTarget.SetValue(pPrevTargetRender);

#endif // APT_APTTARGET_H
