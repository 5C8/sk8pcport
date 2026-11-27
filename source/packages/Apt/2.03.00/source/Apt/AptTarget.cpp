// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptTarget: the Apt instances ("targets") and the multiple-instance API, which runs the plain
/// Apt API on a given target.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (its asserts name
/// source\Apt\AptTarget.cpp), with the Apt 3.02.02 AptTarget.cpp as the model; names of locals
/// are reconstructions. In this version the wrappers assert the calling thread and keep the
/// current target in gTLSCurrentTarget too (see the macros in AptTarget.h); there is no update
/// lock, no render list and no filter preload.

#include <string.h>
#include <stdarg.h>

#include "_Apt.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptRenderTree.h"
#include "_AptLoad.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
// Globals
////////////////////////////////////////////////////////////////////////////////////////////////////

/// The first target created (the default one; the targets form a list from it).
AptTarget *gpDefualtTarget = NULL;
/// The target the simulation API works on.
AptTarget *gpCurrentTargetSim = NULL;
/// The target the render API works on.
AptTarget *gpCurrentTargetRender = NULL;
/// Number of live targets.
unsigned int nTargetsCreated = 0;
/// The target of the calling thread (map: 0x8460C588, .bss of Apt-xenon-BulkBuild.obj; not in Apt
/// 3.02.02).
EA::Thread::ThreadLocalStorage gTLSCurrentTarget;

////////////////////////////////////////////////////////////////////////////////////////////////////
// AptTarget
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Makes a target from the library's init parameters: its animation target, loader, linker
  and render tree manager.
  \param aptInitParms  The init parameters.
*/
// 0x83A2EA00
AptTarget::AptTarget(const AptInitParmsT *aptInitParms)
{
    mInitParms.CopyAptInitParms(aptInitParms);
    mpPool = new AptAnimationTarget(&mInitParms);
    mpLoader = new AptLoader();
    mpLinker = new AptLinker();
    mpRTMgr = new AptRenderTreeManager();

    mpNext = NULL;
    mpPrev = NULL;
}

/**
  \brief Makes a target from target init parameters.
  \param aptInitParms  The target's parameters.
*/
// 0x83A2EB70
AptTarget::AptTarget(const AptTargetInitParams *aptInitParms)
{
    memcpy(&mInitParms, aptInitParms, sizeof(AptTargetInitParams));
    mpPool = new AptAnimationTarget(&mInitParms);
    mpLoader = new AptLoader();
    mpLinker = new AptLinker();
    mpRTMgr = new AptRenderTreeManager();

    mpNext = NULL;
    mpPrev = NULL;
}

/// Shuts the target down.
// 0x83A303A8
AptTarget::~AptTarget()
{
    Shutdown();
}

/**
  \brief Shuts the target down: destroys its movies (with the zombies), loader, linker and
  animation target, then its render tree manager, which the render thread releases (now when
  called on the render thread or during shutdown, else through gRenderManagerQueue).
*/
// 0x83A2F4B8
void AptTarget::Shutdown()
{
    APT_SETUP_SIM_TARGET_STATES(this);
    APT_SETUP_RENDER_TARGET_STATES(this);

    bool bPrevState = gAptActionInterpreter.bShutDown;
    gAptActionInterpreter.bShutDown = true;

    if (mpPool != NULL)
    {
        // Before deleting the loader and linker; the pool itself goes after them.
        mpPool->PreDestroy();
        mpPool->CleanRemList();
    }

    // Zombies can be shared across targets, but they must all go before the movies do.
    AptUpdateZombieVector(true);

    if (mpLoader != NULL)
    {
        delete mpLoader;
    }
    if (mpLinker != NULL)
    {
        delete mpLinker;
    }
    if (mpPool != NULL)
    {
        delete mpPool;
    }

    gAptActionInterpreter.bShutDown = bPrevState;

    mpPool = NULL;
    mpLoader = NULL;
    mpLinker = NULL;

    if (mpRTMgr != NULL)
    {
        if (bPrevState || AptIsRenderThread())
        {
            // On the render thread, or shutting down: release the render tree now.
            mpRTMgr->Render_Shutdown();
            delete mpRTMgr;
        }
        else
        {
            // The render thread may still be drawing it: it releases the manager later.
            gRenderManagerQueue.Add(mpRTMgr);
        }
        mpRTMgr = NULL;
    }

    APT_TEARDOWN_RENDER_TARGET_STATES;
    APT_TEARDOWN_SIM_TARGET_STATES;
}

/// Shuts the target down, then makes it anew with the same parameters.
// 0x83A2F6F8
void AptTarget::Reset()
{
    Shutdown();
    mpRTMgr = new AptRenderTreeManager();
    mpPool = new AptAnimationTarget(&mInitParms);
    mpLoader = new AptLoader();
    mpLinker = new AptLinker();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// AptTarget API
////////////////////////////////////////////////////////////////////////////////////////////////////

/// \return The target of the calling thread.
// 0x839F0738
AptTarget *GetTarget()
{
    return (AptTarget *)gTLSCurrentTarget.GetValue();
}

/**
  \brief Creates a target and appends it to the list of targets (the first one becomes the
  default).
  \param aptInitParms  The target's parameters.
  \return              The new target.
*/
// 0x83A2ED28
AptTargetInstance AptCreateTargetInstance(const AptTargetInitParams *aptInitParms)
{
    nTargetsCreated++;
    AptTarget *pNew = new AptTarget(aptInitParms);
    AptTarget *pTmp = gpDefualtTarget;

    if (pTmp != NULL)
    {
        while (pTmp->GetNext() != NULL)
        {
            pTmp = pTmp->GetNext();
        }
        pTmp->SetNext(pNew);
        pNew->SetPrevious(pTmp);
    }
    else
    {
        gpDefualtTarget = pNew;
    }
    return (AptTargetInstance)pNew;
}

/**
  \brief Makes \a Target the current simulation and render target.
  \param Target  The target.
*/
// 0x839F0748
void AptChangeTargetInstance(AptTargetInstance Target)
{
#line 411
    APT_ASSERT((AptTarget *)Target != NULL);
    gpCurrentTargetSim = (AptTarget *)Target;
    gpCurrentTargetRender = (AptTarget *)Target;
}

/**
  \brief Makes \a Target the current simulation target.
  \param Target  The target.
*/
// 0x839F07B0
void AptChangeSimTargetInstance(AptTargetInstance Target)
{
#line 440
    APT_ASSERT((AptTarget *)Target != NULL);
    gpCurrentTargetSim = (AptTarget *)Target;
}

/**
  \brief Makes \a Target the current render target.
  \param Target  The target.
*/
// 0x839F0810
void AptChangeRenderTargetInstance(AptTargetInstance Target)
{
#line 468
    APT_ASSERT((AptTarget *)Target != NULL);
    gpCurrentTargetRender = (AptTarget *)Target;
}

/**
  \brief Unlinks a target from the list (the current and default targets move to the next one)
  and destroys it.
  \param Target  The target.
*/
// 0x83A31C50
void AptDestroyTargetInstance(AptTargetInstance Target)
{
    nTargetsCreated--;

    AptTarget *pTmp = (AptTarget *)Target;
    AptTarget *pNext = pTmp->GetNext();
    AptTarget *pPrev = pTmp->GetPrevious();

    if (pTmp == gpCurrentTargetSim)
    {
        gpCurrentTargetSim = pNext;
    }
    if (pTmp == gpCurrentTargetRender)
    {
        gpCurrentTargetRender = pNext;
    }
    if (pTmp == gpDefualtTarget)
    {
        gpDefualtTarget = pNext;
    }
    if (pPrev != NULL)
    {
        pPrev->SetNext(pNext);
    }
    if (pNext != NULL)
    {
        pNext->SetPrevious(pPrev);
    }

    delete pTmp;
}

/**
  \brief Resets a target (see AptTarget::Reset).
  \param Target  The target.
*/
// 0x83A2F808
void AptResetTargetInstance(AptTargetInstance Target)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    ((AptTarget *)Target)->Reset();
    APT_TEARDOWN_SIM_TARGET_STATES;
}

/// Makes the default target the current simulation and render target.
// 0x839F0870
void AptSetDefaultTargetInstance()
{
    gpCurrentTargetSim = gpDefualtTarget;
    gpCurrentTargetRender = gpDefualtTarget;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// The plain API on a target: each runs its namesake with Target as the current target.
////////////////////////////////////////////////////////////////////////////////////////////////////

// 0x83A2C490
void AptTargetCompleteAnimationAsyncLoad(AptTargetInstance Target, AptFilePtr file, void *pData, void *pConstTable, void *pUserData)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptCompleteAnimationAsyncLoad(file, pData, pConstTable, pUserData);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x839FB218
void AptTargetGetAnimationSize(AptTargetInstance Target, int *pnWidth, int *pnHeight)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptGetAnimationSize(pnWidth, pnHeight);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A3B5E8
void AptTargetLoadAnimation(AptTargetInstance Target, const char *szBaseName, const char *szTarget)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptLoadAnimation(szBaseName, szTarget);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A1CE70
AptFilePtr AptTargetPreloadAnimation(AptTargetInstance Target, const char *szBaseName)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptFilePtr pTmp = AptPreloadAnimation(szBaseName);
    APT_TEARDOWN_SIM_TARGET_STATES;
    return pTmp;
}

// 0x83A2B368
void AptTargetCancelPreloadedAnimation(AptTargetInstance Target, const char *szBaseName)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptCancelPreloadedAnimation(szBaseName);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x839FB2D8
bool AptTargetIsFileLoaded(AptTargetInstance Target, AptFilePtr file)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    bool bRet = AptIsFileLoaded(file);
    APT_TEARDOWN_SIM_TARGET_STATES;
    return bRet;
}

// 0x83A41B48
void AptUpdateTarget(AptTargetInstance Target, unsigned int nDeltaTimeMS, AptAnimLevelE eAnimLevels, int nParam)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptUpdate(nDeltaTimeMS, eAnimLevels, nParam);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A1CF38
void AptRenderTarget(AptTargetInstance Target, unsigned int nDeltaTimeMS, AptAnimLevelE eAnimLevels)
{
    APT_SETUP_RENDER_TARGET_STATES(Target);
    AptRender(nDeltaTimeMS, eAnimLevels);
    APT_TEARDOWN_RENDER_TARGET_STATES;
}

// 0x839FB400
void AptTargetSetMousePosition(AptTargetInstance Target, int nX, int nY)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptSetMousePosition(nX, nY);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x839FB4C0
void AptTargetAddToInputQueue(AptTargetInstance Target, AptInputType eType, AptInputState eState, AptInputController eController)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptAddToInputQueue(eType, eState, eController);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A00860
void AptTargetAddToInputAnalogQueue(AptTargetInstance Target, AptAnalogStickInfo stickInfo)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptAddToInputAnalogQueue(stickInfo);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A3B6A8
void AptTargetSetInternalVariable(AptTargetInstance Target, const char *szVariable, const char *szValue)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    // The binary passes szValue for both arguments (szVariable is unused): kept as shipped.
    AptSetInternalVariable(szValue, szValue);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A3B768
void AptTargetGetInternalVariable(AptTargetInstance Target, const char *szVariable, char *szValue)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptGetInternalVariable(szVariable, szValue);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// The function-call wrappers assert the thread once more before the call; the variadic ones end
// without va_end (the binary never clears args).

// 0x83A3B828
void AptTargetCallFunction(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, ...)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptAssertIsSimulationThread();
    va_list args;
    va_start(args, nNumParams);
    AptCallFunctionV(szFunction, szReturnValue, szThisObject, nNumParams, args);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A3B940
void AptTargetCallFunctionOpti(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, ...)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptAssertIsSimulationThread();
    va_list args;
    va_start(args, nNumParams);
    AptCallFunctionVOpti(szFunction, szReturnValue, szThisObject, nNumParams, args);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A3BA58
void AptTargetCallFunctionV(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, char *&args)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptAssertIsSimulationThread();
    AptCallFunctionV(szFunction, szReturnValue, szThisObject, nNumParams, args);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

// 0x83A3BB58
void AptTargetCallFunctionVOpti(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, char *&args)
{
    APT_SETUP_SIM_TARGET_STATES(Target);
    AptAssertIsSimulationThread();
    AptCallFunctionVOpti(szFunction, szReturnValue, szThisObject, nNumParams, args);
    APT_TEARDOWN_SIM_TARGET_STATES;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Render tree managers released later by the render thread (strip95: placed with their class in
// AptTarget.h; UNPROVEN file, the binary's DogmaAllocator.cpp __FILE__ is the inlined
// SizeVerifyDeallocate)
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Releases the manager's render tree and the manager, and unlinks the item.
*/
// 0x83A07410
void AptRenderManagerItem::Clean()
{
    mpManager->Render_Shutdown();
    delete mpManager;
    mpManager = NULL;
    mpNext = NULL;
}

/// The render tree managers waiting for the render thread to release them (the map has it in
/// Apt-xenon-BulkBuild.obj, next to the queue's code).
AptRenderManagerQueue gRenderManagerQueue;

/**
  \brief Queues a render tree manager for the render thread to release.
  \param pManager  The manager.
*/
// 0x83A074A0
void AptRenderManagerQueue::Add(AptRenderTreeManager *pManager)
{
    AptRenderManagerItem *pItem = new AptRenderManagerItem(pManager);
    if (mpHead == NULL)
    {
        mpHead = pItem;
    }
    else
    {
        mpTail->SetNext(pItem);
        pItem = mpTail->GetNext();
    }
    mpTail = pItem;
}

/**
  \brief Releases every queued render tree manager (render thread).
*/
// 0x83A14B00
void AptRenderManagerQueue::Clean()
{
    AptRenderManagerItem *pItem = mpHead;
    mpHead = NULL;
    mpTail = NULL;
    while (pItem != NULL)
    {
        AptRenderManagerItem *pNext = pItem->GetNext();
        delete pItem;
        pItem = pNext;
    }
}
