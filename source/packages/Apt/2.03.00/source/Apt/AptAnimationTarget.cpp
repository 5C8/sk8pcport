// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptAnimationTarget: the per-target runtime of the movies: queued inputs and the listener and
/// input sets they go to, setInterval timers, the action queue (AptActionQueueC) and running it,
/// new instances ticked at the end of a frame, and instances whose release is delayed.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptAnimationTarget.cpp is the model and gives
/// the definition order (the binary's assert lines rise in that order). Asserts sit on the
/// binary's lines (#line). Version 2.03 differences from 3.02.02: no mouse, button, gesture or
/// alternate input support, no memory metrics (a full queue prints a debug message, a full input
/// queue drops the input), fixed-size new-instance and delayed-release arrays (and a 20-entry
/// CIH matrix helper array), CleanRemList replaces the references of each remaining object with
/// ReplaceReferences, and queued function calls do not tick the new instances.

#include <string.h>

#include "eathread/eathread_atomic.h"
#include "_Apt.h"
#include "AptAnimationTarget.h"
#include "AptCharacterInst.h"
#include "AptGC.h"
#include "AptValueGCAllocator.h"
#include "AptValue/AptCIH.h"
#include "AptObject/AptScriptFunction.h"
#include "Display/AptDisplayListState.h"
#include "string/StringPool.h"

// The size of a saved input record (AptSavedInputRecordInput).
#define APT_SAVEINPUTS_RECORD_SIZE  8

// The entries of sapCIHMatrixHelper (name reconstructed).
enum { kCIHMatrixHelperSize = 20 };

/// A listener event: its AptEventActionFlag and the name of its handler (Skate 2 PDB, 8 bytes).
struct ListenerEventType
{
    int nFlag;
    StringCode eName;
};

// The events a Key/Mouse listener object can handle.
static ListenerEventType _aListenerEvents[] =
{
    { AptEventActionFlag_KeyUp,     SC_onKeyUp      },
    { AptEventActionFlag_KeyDown,   SC_onKeyDown    },
    { AptEventActionFlag_MouseDown, SC_onMouseDown  },
    { AptEventActionFlag_MouseUp,   SC_onMouseUp    },
    { AptEventActionFlag_MouseMove, SC_onMouseMove  },
    { AptEventActionFlag_Wheel,     SC_onMouseWheel }
};

AptAnalogStickInfo AptAnimationTarget::sgAStickLeft[AptInputController_NumControllers];
AptAnalogStickInfo AptAnimationTarget::sgAStickRight[AptInputController_NumControllers];
AptAnalogStickInfo AptAnimationTarget::sgATriggers[AptInputController_NumControllers];

int AptAnimationTarget::snXMousePos = 0;
int AptAnimationTarget::snYMousePos = 0;

AptCIH **AptAnimationTarget::sapCIHMatrixHelper = NULL;
int AptAnimationTarget::siMaxNewMovieClips = 0;
AptCIH **AptAnimationTarget::sapNewInsts = NULL;
int AptAnimationTarget::snNewInsts = 0;
AptCIH **AptAnimationTarget::sapDelayedReleaseList = NULL;
int AptAnimationTarget::snDelayedReleaseCount = 0;

/**
  \brief Queues the handlers a listener object has for the events in nEventFlags.

  A handler whose function was defined on another movie clip is duplicated with this listener
  as its context; the copy keeps the defining clip as its parent animation.
  \param pValue       The listener (a movie clip or a Key/Mouse listener object).
  \param nEventFlags  The AptEventActionFlag events that happened.
  \param input        The input that caused them.
*/
// 0x83A31798
void AptAnimationTarget::AddListenerToQueue(AptValue *pValue, int nEventFlags, AptInput input)
{
    // (LEO) jump out early if the sprite doesn't handle the event.
#line 118
    APT_ASSERT(pValue->ContainsNativeHashVirtual());
    if (pValue->isCIH() && !pValue->c_cih(false)->HasEvent(nEventFlags))
    {
        return;
    }
    // Added extra check for mp__proto__
    AptNativeHash *pHash = pValue->GetNativeHashVirtual();
    if (!pValue->isCIH() && !pHash->HasEventHandler(nEventFlags) &&
        (pHash->Get__Proto__() && !pHash->Get__Proto__()->GetNativeHashVirtual()->HasEventHandler(nEventFlags)))
    {
        return;
    }

    for (int i = 0; i < (int)(sizeof(_aListenerEvents) / sizeof(_aListenerEvents[0])); i++)
    {
        if (_aListenerEvents[i].nFlag & nEventFlags)
        {
            AptValue *pValue1 = pValue->findChild(StringPool::GetString(_aListenerEvents[i].eName), NULL);
            if (pValue1 && pValue1->getIsDefined() && pValue1->isScriptFunction())
            {
                AptScriptFunctionBase *pFuncBase = pValue1->c_scriptfunction();
                if (pFuncBase->mpCIH != pValue)
                {
                    // $bug734: the copy runs on the listener, but keeps the clip that created the
                    // function as its parent animation (whose zombie count it holds).
                    AptCIH *pTempCIH = pFuncBase->mpCIH;
                    pFuncBase = pFuncBase->Duplicate((AptCIH *)pValue);
                    pFuncBase->mpParentAnim->DecZombieCount();
                    pFuncBase->mpParentAnim->Release();
                    pFuncBase->mpParentAnim = pTempCIH;
                    pFuncBase->mpParentAnim->IncZombieCount();
                    pFuncBase->mpParentAnim->AddRef();

                    pFuncBase->setGCRoot(1);
                }

                // The action type is taken from _aClipEvents with the listener table's index (as
                // in 3.02.02; kept as it is).
                AddFunctionBack((AptCIH *)pValue,
                    pFuncBase,
                    pFuncBase->GetNumArguments(),
                    _aClipEvents[i].nFlag,
                    input);
            }
        }
    }
}

/**
  \brief Queues the key handlers of every object in the listener set for a key input.
  \param eType        The input type.
  \param eState       The input state (only Pressed and Released reach the listeners).
  \param input        The input.
  \param eController  The controller it came from.
*/
// 0x83A31A70
void AptAnimationTarget::ProcessListenerEvents(AptInputType eType, AptInputState eState, AptInput input, AptInputController eController)
{
#line 196
    APT_ASSERT(eState == AptInputState_Pressed || eState == AptInputState_Released || eState == AptInputState_WheelUp || eState == AptInputState_WheelDown || eState == AptInputState_MouseMove);
    AptValue *pValue = NULL;
    int nCount = 0;

    if (eState == AptInputState_Pressed || eState == AptInputState_Released)
    {
        // ok now queue up the clipevent actions that need keydown/up events
        for (int i = 0; i < mListenerSet.capacity(); i++)
        {
            if (nCount == mListenerSet.mnElements)
            {
                break;
            }
            if (mListenerSet.maElements[i] == NULL)
            {
                continue;
            }
            pValue = mListenerSet.maElements[i];

            switch (eState)
            {
                case AptInputState_Pressed:
                    AddListenerToQueue(pValue, AptEventActionFlag_KeyDown, input);
                    break;
                case AptInputState_Released:
                    AddListenerToQueue(pValue, AptEventActionFlag_KeyUp, input);
                    break;
                default:
                    break;
            }
            nCount++;
        }
    }
}

/**
  \brief Queues the key clip events of every movie clip in the input set (not input masked).
  \param eType        The input type.
  \param eState       The input state.
  \param input        The input.
  \param eController  The controller it came from (unused: no mouse support).
  \param bCheckTop    Unused (no mouse support).
*/
// 0x83A2BE30
void AptAnimationTarget::ProcessInputSet(AptInputType eType, AptInputState eState, AptInput input, AptInputController eController, bool bCheckTop)
{
    AptCIH *pSprInst = NULL;
    bool bQueuedKeyPress = false;
    int nCount = 0;

    for (int i = 0; i < mInputSet.capacity(); i++)
    {
        if (nCount == mInputSet.mnElements)
        {
            break;
        }
        if (mInputSet.maElements[i] == NULL)
        {
            continue;
        }
        pSprInst = mInputSet.maElements[i];

        if (IsInputMasked(pSprInst))
        {
            continue;
        }
#line 342
        APT_ASSERT(mInputSet.maElements[i]->isCIH());

        switch (eState)
        {
            case AptInputState_Pressed:
                if (INPUT_IS_ANALOG(&input))
                {
#line 399
                    APT_ASSERT((eType==AptInputType_LeftAnalogStick) || (eType==AptInputType_RightAnalogStick));
                    pSprInst->queueClipEvents(AptEventActionFlag_KeyDown, input, false);
                }
                else if (INPUT_IS_KEY(&input))
                {
                    pSprInst->queueClipEvents(AptEventActionFlag_KeyDown, input, false);
                    if (!bQueuedKeyPress)
                    {
                        bQueuedKeyPress = pSprInst->queueClipEvents(AptEventActionFlag_KeyPress, input);
                    }
                }
                break;
            case AptInputState_Released:
                if (INPUT_IS_KEY(&input))
                {
                    pSprInst->queueClipEvents(AptEventActionFlag_KeyUp, input, false);
                }
                break;
            default:
#line 424
                APT_ASSERT(NOT_REACHED);
                break;
        }
        nCount++;
    }
}

/**
  \brief Hands one queued input to the input set and the listeners.
  \param input   The input.
  \param bCheck  Passed on to ProcessInputSet (true for the first input of the frame).
*/
// 0x83A31B60
void AptAnimationTarget::ProcessAptInput(AptInput input, bool bCheck)
{
    AptInputType eType;
    AptInputState eState;
    AptInputController eController;

    GET_INPUT(input, eType, eState, eController);

    ProcessInputSet(eType, eState, input, eController, bCheck);
    ProcessListenerEvents(eType, eState, input, eController);
}

/**
  \brief Processes the inputs queued this frame and empties the queue.
*/
// 0x83A31BB8
void AptAnimationTarget::ProcessInputs()
{
    int i;

    for (i = 0; i < mnQueuedInputs; i++)
    {
        ProcessAptInput(maQueuedInputs[i], i == 0 ? true : false);
    }

    mnQueuedInputs = 0;
}

/**
  \brief Hit-tests the mouse position against an instance's global bounding rectangle.
  \param pCIH   The instance.
  \param input  Unused.
  \return       Whether the mouse position is inside it.
*/
// 0x83A06538
bool AptAnimationTarget::PointHits(AptCIH *pCIH, AptInput input)
{
    AptRect rect;
    pCIH->GetGlobalBoundingRect(&rect);

    float fX = (float)snXMousePos;
    if (fX < rect.fLeft || fX > rect.fRight)
    {
        return false;
    }
    float fY = (float)snYMousePos;
    if (fY < rect.fTop || fY > rect.fBottom)
    {
        return false;
    }
    return true;
}

/**
  \brief Makes the runtime of a target: its sets, action queue, interval timers and input queue.
  \param aptInitParms  The target's init parameters.
*/
// 0x83A2E578
AptAnimationTarget::AptAnimationTarget(const AptTargetInitParams *aptInitParms)
    :
        miMaxIntervalTimers(aptInitParms->iMaxIntervalFunctions),
        miMaxQueuedInputs(aptInitParms->iMaxQueuedInputs),
        mListenerSet(aptInitParms->iListenerSetSize),
        mInputSet(aptInitParms->iInputSetSize),
        mDisplayList()
{
#line 1493
    APT_ASSERT(gAptFuncs.pfnMemAlloc);

    mpAptActionPool = new AptActionQueueC(aptInitParms->iActionPoolSize);

    maIntervalTimers = new AptIntervalTimer[miMaxIntervalTimers];
#line 1498
    APT_ASSERT(maIntervalTimers != 0);

    APT_ASSERT(miMaxQueuedInputs != 0);
    maQueuedInputs = (AptInput *)gpNonGCPoolManager->SizeVerifyAllocate(miMaxQueuedInputs * sizeof(AptInput));
    APT_ASSERT(maQueuedInputs != NULL);

    mnQueuedInputs = 0;

    mpInputMask = NULL;
    mpDragMC = gpUndefinedValue;
    mpOnPress = gpUndefinedValue;
    mpOnRollOver = gpUndefinedValue;
    mpTopMostSprite = gpUndefinedValue;
}

/**
  \brief Allocates the arrays shared by all targets (new instances, delayed releases, the CIH
         matrix helper).
  \param aptInitParms  Apt's init parameters.
*/
// 0x83A065D0
void AptAnimationTarget::SetupStaticData(const AptInitParmsT &aptInitParms)
{
    sapCIHMatrixHelper = (AptCIH **)gpNonGCPoolManager->SizeVerifyAllocate(kCIHMatrixHelperSize * sizeof(AptCIH *));
    memset(sapCIHMatrixHelper, 0, kCIHMatrixHelperSize * sizeof(AptCIH *));

    siMaxNewMovieClips = aptInitParms.iMaxNewMovieClipsPerFrame;
#line 1538
    APT_ASSERT(siMaxNewMovieClips != 0);
    sapNewInsts = (AptCIH **)gpNonGCPoolManager->SizeVerifyAllocate(aptInitParms.iMaxNewMovieClipsPerFrame * sizeof(AptCIH *));
    sapDelayedReleaseList = (AptCIH **)gpNonGCPoolManager->SizeVerifyAllocate(aptInitParms.iMaxNewMovieClipsPerFrame * sizeof(AptCIH *));
    memset(sapDelayedReleaseList, 0, aptInitParms.iMaxNewMovieClipsPerFrame * sizeof(AptCIH *));
    APT_ASSERT(sapNewInsts != NULL);

    snNewInsts = 0;
    snDelayedReleaseCount = 0;
}

/**
  \brief Frees the arrays SetupStaticData allocated.
*/
// 0x83A066D0
void AptAnimationTarget::CleanupStaticData()
{
    gpNonGCPoolManager->SizeVerifyDeallocate(sapNewInsts, siMaxNewMovieClips * sizeof(AptCIH *));
    gpNonGCPoolManager->SizeVerifyDeallocate(sapDelayedReleaseList, siMaxNewMovieClips * sizeof(AptCIH *));
    gpNonGCPoolManager->SizeVerifyDeallocate(sapCIHMatrixHelper, kCIHMatrixHelperSize * sizeof(AptCIH *));
}

/**
  \brief Puts an instance on the delayed release list (with a reference), cleaning the list
         first when it is full.
  \param pItem  The instance (not on the list yet, or nothing is done).
*/
// 0x83A2CEE0
void AptAnimationTarget::AddToRemList(AptCIH *pItem)
{
    if (pItem->GetInRemList())  // if it is already in the rem list, return.
    {
        return;
    }

    if (snDelayedReleaseCount >= siMaxNewMovieClips)
    {
        CleanRemList();
    }

    // reuse the first free entry
    int i;
    for (i = 0; i < snDelayedReleaseCount; i++)
    {
        if (sapDelayedReleaseList[i] == NULL)
        {
            break;
        }
    }
#line 1603
    APT_ASSERT(sapDelayedReleaseList[i] == NULL);

    pItem->AddRef();
    pItem->SetInRemList(true);
    sapDelayedReleaseList[i] = pItem;

    if (i == snDelayedReleaseCount)
    {
        snDelayedReleaseCount++;
    }
}

/**
  \brief Releases the instances on the delayed release list. An instance still referenced
         elsewhere is destroyed (PreDestroy, DestroyGCPointers); one that keeps other references
         after that has them replaced (ReplaceReferences over all GC values) and is deleted.
*/
// 0x83A2C018
void AptAnimationTarget::CleanRemList()
{
    int nActualItemsToBeReplaced = 0;

    for (int i = 0; i < snDelayedReleaseCount; i++)
    {
        AptCIH *pObj = sapDelayedReleaseList[i];
#line 1650
        APT_ASSERT(pObj->GetInRemList());
        sapDelayedReleaseList[i] = NULL;

        if (!pObj->isCIH(true))
        {
            continue;
        }
        if (pObj->c_cih(true)->GetCIHState() == AptCIH::AptCIHState_Zombie || pObj->isNone())
        {
            continue;
        }
        if (pObj->getRefCount() > 1)
        {
            pObj->PreDestroy();
            pObj->DestroyGCPointers();

            if (!pObj->isCIH(true))
            {
                continue;
            }
            if (pObj->getRefCount() == 1)
            {
                pObj->Release();    // All done, it can go away now.
            }
            else
            {
                // still referenced: replace the references below
                sapDelayedReleaseList[nActualItemsToBeReplaced++] = pObj;
            }
        }
        else if (pObj->getRefCount() == 1)
        {
            pObj->Release();
        }
        else
        {
#line 1706
            APT_ASSERT(0 && "Reference counting issue encountered");
        }
    }

    if (nActualItemsToBeReplaced > 0)
    {
        AptValue **pAllocatedValues = gpGCPoolManager->GetAllAllocatedAptValues();
        unsigned int nItemsInArray = gpGCPoolManager->mnItemsAllocated;

        for (int j = 0; j < nActualItemsToBeReplaced; j++)
        {
            AptCIH *pObj = sapDelayedReleaseList[j];
            sapDelayedReleaseList[j] = NULL;

            ReplaceReferences(pObj, NULL, pAllocatedValues, nItemsInArray);
            if (pObj->getRefCount() == 1)
            {
                pObj->Release();
            }
            else
            {
                pObj->ForceDelete();
            }
        }

        if (pAllocatedValues != NULL)
        {
            gAptFuncs.pfnMemFreeSize(pAllocatedValues, nItemsInArray * sizeof(AptValue *));
        }
    }

    snDelayedReleaseCount = 0;
}

/**
  \brief Frees the input queue, the interval timers and the action queue.
*/
// 0x83A2E798
AptAnimationTarget::~AptAnimationTarget()
{
    gpNonGCPoolManager->SizeVerifyDeallocate(maQueuedInputs, miMaxQueuedInputs * sizeof(AptInput));
    delete[] maIntervalTimers;
    delete mpAptActionPool;
}

/**
  \brief Clears the interval timers, the listener set and the display list (before the
         destructor frees the pools).
*/
// 0x83A2E320
void AptAnimationTarget::PreDestroy()
{
    // clear the interval timers
    for (int i = 0; i < GetMaxIntervalTimers(); i++)
    {
        if (maIntervalTimers[i].bValid == false)
        {
            continue;
        }
        maIntervalTimers[i].pCBFunction->Release();
        if (maIntervalTimers[i].pContext)
        {
            maIntervalTimers[i].pContext->Release();
        }
        for (int j = 0; j < maIntervalTimers[i].pParams.size(); ++j)
        {
            maIntervalTimers[i].CleanParams();
        }
        maIntervalTimers[i].bValid = false;
    }

    // clear listener events (the remove functionality, done here for all elements)
    for (int i = 0; i < mListenerSet.capacity(); i++)
    {
        if (mListenerSet.maElements[i] == NULL)
        {
            continue;
        }
        mListenerSet.maElements[i]->Release();
        mListenerSet.maElements[i] = 0;
    }

    mDisplayList.PreDestroy();
}

/**
  \brief Resets the input state (AptReset, after PreDestroy).
*/
// 0x839EC1E0
void AptAnimationTarget::Reset()
{
    mnQueuedInputs = 0;
    snXMousePos = 0;
    snYMousePos = 0;

    mpInputMask = NULL;
    mpDragMC = gpUndefinedValue;
    mpOnPress = gpUndefinedValue;
    mpOnRollOver = gpUndefinedValue;
    mpTopMostSprite = gpUndefinedValue;
}

/**
  \brief Counts down the interval timers and calls the functions of those that expire (a timer
         whose function can no longer run is removed).
  \param nMilliseconds  The time since the last call.
*/
// 0x83A1B650
void AptAnimationTarget::TickIntervalTimers(int nMilliseconds)
{
    for (int i = 0; i < GetMaxIntervalTimers(); ++i)
    {
        if (maIntervalTimers[i].bValid == false)
        {
            continue;
        }

        maIntervalTimers[i].fCurTime -= nMilliseconds;

        if (maIntervalTimers[i].fCurTime < 0)
        {
            AptValue *pFuncValue = maIntervalTimers[i].pCBFunction;
            AptCIH *pScriptCIH = pFuncValue->isScriptFunction() ? pFuncValue->c_scriptfunction()->mpCIH : NULL;

            if (pFuncValue && (pFuncValue->isNativeFunction() || (pScriptCIH && !pScriptCIH->isUndefined() && !pScriptCIH->IsLevelInst())))
            {
                AptValue *pContext = maIntervalTimers[i].pContext != gpUndefinedValue ? maIntervalTimers[i].pContext : pScriptCIH;
                int nParams = maIntervalTimers[i].pParams.size();

                pContext->AddRef();

                APT_DEFINE_ACTION_SETUP(pContext, pFuncValue, "AptTimerFunc", AptActionType_Timer);
                void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

                // push the timer's parameters
                for (int j = 0; j < nParams; j++)
                {
                    gAptActionInterpreter.stackPush(maIntervalTimers[i].pParams.at(j));
                }

                // (PDS) moved following line above the function call for bug #1008
                maIntervalTimers[i].fCurTime += maIntervalTimers[i].fInterval;

                gAptActionInterpreter.callFunction(pContext, pFuncValue, nParams, NULL, NULL);

                gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

                // Should only have one Item left on the stack.
#line 2009
                APT_ASSERT(gAptActionInterpreter.stack.GetSize() == 1);

                // Either way we clear out the stack elements.
                gAptActionInterpreter.stack.Pop(gAptActionInterpreter.stack.GetSize());

                pContext->Release();
            }
            else
            {
                // ONA 2004/3/23: The function can't be handled by the tickIntervalTimers
                //  We need to remove it from the list
                maIntervalTimers[i].pCBFunction->Release();
                if (maIntervalTimers[i].pContext)
                {
                    maIntervalTimers[i].pContext->Release();
                }
                maIntervalTimers[i].CleanParams();
                maIntervalTimers[i].bValid = false;
            }
        }
    }
}

/**
  \brief Ticks the movie clips created this frame that have not run a frame yet, and releases
         the list's references.
*/
// 0x83A3F9A0
void AptAnimationTarget::TickNewInsts()
{
    for (int i = 0; i < snNewInsts; i++)
    {
        if (sapNewInsts[i] == NULL)
        {
            continue;
        }
        if (sapNewInsts[i]->IsSpriteInst())
        {
            AptCharacterSpriteInst *pSprInst = sapNewInsts[i]->GetSpriteInst();
            if (pSprInst->mnFrame == -1)
            {
                sapNewInsts[i]->tick();
            }
        }
        if (sapNewInsts[i])
        {
            sapNewInsts[i]->Release();
        }
        sapNewInsts[i] = NULL;
    }
    snNewInsts = 0;
}

/**
  \brief Runs the queued frame actions and function calls, then clears the queue.
*/
// 0x83A3FAE0
void AptAnimationTarget::RunActions()
{
    CleanRemList();

    AptActionQueueC *pCurrentPool = GetActionPool();
    AptActionQueueC::AptActionPool *pCur = pCurrentPool->GetFirstItem();

    // Runs all the actions in the display list action pool.
    while (!pCurrentPool->IsLastItem(pCur))
    {
        pCurrentPool->SetCurItem(pCur); // $bug846 - MCB - Save off current pointer so we don't remove it from the action pool underneath ourselves.
        if (pCur->eActionType == AptActionQueueC::AAT_ACTION)
        {
            // the classic action
            gAptActionInterpreter.input = pCur->input;

            // A negative nFrame is the frame of the sprite the action was queued for: run it
            // only while the sprite is still on that frame.
            if (pCur->action.pCIH->IsSkipEval() == false &&
                !pCur->action.pCIH->isUndefined() &&
                !pCur->action.pCIH->IsLevelInst() &&
                pCur->action.pCIH->GetCIHState() != AptCIH::AptCIHState_Unloaded &&
                !(pCur->action.nFrame < 0 && (pCur->action.pCIH->GetCharacterInst() != NULL && (pCur->action.nFrame * -1) != pCur->action.pCIH->GetSpriteInstBase()->mnFrame)))
            {
                APT_DEFINE_ACTION_SETUP(pCur->action.pCIH, NULL, "AptRun-Actions", (AptActionType)pCur->eAptActionType);
                void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

                AptCharacterInst *pCharacterInst = (pCur->action.pCIH && !pCur->action.pCIH->isNone()) ? pCur->action.pCIH->GetRootAnimation()->GetAnimationInst() : NULL;

                gAptActionInterpreter.runStream(pCur->action.pBlock->aActionStream, pCur->action.pCIH, -1, pCharacterInst);

                gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

                TickNewInsts();
            }
        }
        else if (pCur->eActionType == AptActionQueueC::AAT_FUNCTION)
        {
            // queued function
            gAptActionInterpreter.input = pCur->input;
            gAptActionInterpreter.thisStack.push(pCur->function.pContext);

            APT_DEFINE_ACTION_SETUP(pCur->function.pContext, pCur->function.pFuncDef, "AptRun-Functions", (AptActionType)pCur->eAptActionType);
            void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

            gAptActionInterpreter.callFunction(pCur->function.pContext, pCur->function.pFuncDef, pCur->function.nParams, NULL, NULL);

            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

            gAptActionInterpreter.thisStack.pop();
            gAptActionInterpreter.stack.Pop();
        }
        else
        {
#line 2251
            APT_ASSERT(0); // unknown action/function type
        }
        if (gAptActionInterpreter.stack.GetSize() > 0)
        {
            // In the case of a premature return we need to pop off the item here
            gAptActionInterpreter.stackPop();
#line 2258
            APT_ASSERT(gAptActionInterpreter.stack.GetSize() == 0);
        }
#line 2261
        APT_ASSERT(gAptActionInterpreter.debugCallStack.GetSize() == 0);

        if (pCurrentPool->IsLastItemOrBeyond(pCur))
        {
            // Check pCur is within the action array boundaries, if not break.
            break;
        }

        pCur = pCurrentPool->GetNextItem(pCur);
    }

    TickNewInsts();
    pCurrentPool->ClearActions();
    CleanRemList();
}

/**
  \brief Stores the state of an analog stick or trigger; a stick also queues an input for it.
  \param analogInput  The stick or trigger state.
*/
// 0x839F82B0
void AptAnimationTarget::AddAnalogInput(AptAnalogStickInfo analogInput)
{
    bool bAdd = false;

    switch (analogInput.nSide)
    {
        case AptInputType_LeftAnalogStick:
            bAdd = true;
            sgAStickLeft[analogInput.nController] = analogInput;
            break;
        case AptInputType_RightAnalogStick:
            bAdd = true;
            sgAStickRight[analogInput.nController] = analogInput;
            break;
        case AptInputType_PadL:
            // A trigger only stores its value (Key.getAnalogTriggerInfo reads it); the key
            // down/up comes as a normal input.
            if (analogInput.fXAxisValue != 0.0f)
            {
                sgATriggers[analogInput.nController].fXAxisValue = analogInput.fXAxisValue;
                sgATriggers[analogInput.nController].fYAxisValue = 0.0f;
                if (gbSavedInputsEnabled)
                {
                    AptSavedInputRecordTriggers triggerInfo;
                    triggerInfo.nTick = gnCurTick;
                    triggerInfo.nInput = SET_TRIGGER_INPUT();
                    // big endian: the record type goes in the first byte
                    triggerInfo.nInput = APT_SAVEDINPUT_TYPE_WORD(triggerInfo.nInput);
                    triggerInfo.mAnalogTriggerInfo = analogInput;
                    gAptFuncs.pfnDebugAddSavedInput(&triggerInfo, sizeof(AptSavedInputRecordTriggers));
                }
            }
            break;
        case AptInputType_PadR:
            sgATriggers[analogInput.nController].fYAxisValue = analogInput.fYAxisValue;
            sgATriggers[analogInput.nController].fXAxisValue = 0.0f;
            if (analogInput.fYAxisValue != 0.0f)
            {
                if (gbSavedInputsEnabled)
                {
                    AptSavedInputRecordTriggers triggerInfo;
                    triggerInfo.nTick = gnCurTick;
                    triggerInfo.nInput = SET_TRIGGER_INPUT();
                    triggerInfo.nInput = APT_SAVEDINPUT_TYPE_WORD(triggerInfo.nInput);
                    triggerInfo.mAnalogTriggerInfo = analogInput;
                    gAptFuncs.pfnDebugAddSavedInput(&triggerInfo, sizeof(AptSavedInputRecordTriggers));
                }
            }
            break;
        default:
            break;
    }

    if (bAdd)
    {
        unsigned int nInput = SET_ANALOG_INPUT(analogInput.nSide, AptInputState_Pressed, analogInput.nController);
        bool bAdded = AddInput(nInput);

        if (gbSavedInputsEnabled && bAdded)
        {
            // AddInput saved nInput; this adds the analog data after it.
            gAptFuncs.pfnDebugAddSavedInput((AptSavedInputRecord *)&analogInput, sizeof(AptAnalogStickInfo));
        }
    }
}

/**
  \brief Adds an input to the input queue (and to the saved inputs when recording).
  \param nInput  The input word.
  \return        Whether it was added (false when the queue is full).
*/
// 0x839EC228
bool AptAnimationTarget::AddInput(unsigned int nInput)
{
    if (mnQueuedInputs >= miMaxQueuedInputs)
    {
        return false;
    }

    maQueuedInputs[mnQueuedInputs] = nInput;
    mnQueuedInputs++;

    if (gbSavedInputsEnabled)
    {
        AptSavedInputRecordInput inputRecord;
        inputRecord.nTick = gnCurTick;

        // Byte swap nInput
        volatile unsigned int temp = nInput;

        char *buf = (char *)&temp;

        for (int i = 0; APT_SAVEDINPUT_REVERSE_WORDS && i < 4; i += 2)
        {
            buf[i]   ^= buf[i + 1];
            buf[i + 1] ^= buf[i];
            buf[i]   ^= buf[i + 1];
        }

        short *buf2 = (short *)buf;

        for (int i = 0; APT_SAVEDINPUT_REVERSE_WORDS && i < 2; i += 2)
        {
            buf2[i]   ^= buf2[i + 1];
            buf2[i + 1] ^= buf2[i];
            buf2[i]   ^= buf2[i + 1];
        }
        nInput = temp;
        inputRecord.nInput = nInput;

        gAptFuncs.pfnDebugAddSavedInput(&inputRecord, APT_SAVEINPUTS_RECORD_SIZE);
    }
    return true;
}

/**
  \brief Adds a key input to the input queue.
  \param eType        The input type.
  \param eState       The input state.
  \param eController  The controller it came from.
*/
// 0x839EC340
void AptAnimationTarget::AddInput(AptInputType eType, AptInputState eState, AptInputController eController)
{
    unsigned int nInput = SET_KEYBOARD_INPUT(eType, eState, eController);
    AddInput(nInput);
}

/**
  \brief Removes the interval timers whose function belongs to a movie clip instance.
  \param pAnimCIH  The instance.
*/
// 0x839FE310
void AptAnimationTarget::RemoveTimerFunctions(AptCIH *pAnimCIH)
{
    // go through the list and remove timers belonging to the movie clip instance
    for (int i = 0; i < GetMaxIntervalTimers(); i++)
    {
        if (maIntervalTimers[i].bValid)
        {
            // if we're a valid script function belonging to the movie clip instance, remove us
            if ((pAnimCIH->GetCharacterInst() != NULL) &&
                ((maIntervalTimers[i].pCBFunction->isScriptFunction() &&
                (maIntervalTimers[i].pCBFunction->c_scriptfunction()->mpCIH->GetCharacterInst() == NULL ||
                (maIntervalTimers[i].pCBFunction->c_scriptfunction()->mpCIH->GetCharacterInst() == pAnimCIH->GetCharacterInst())))))
            {
                maIntervalTimers[i].pCBFunction->Release();
                if (maIntervalTimers[i].pContext)
                {
                    maIntervalTimers[i].pContext->Release();
                }
                maIntervalTimers[i].CleanParams();
                maIntervalTimers[i].bValid = false;
            }
        }
    }
}

/**
  \brief Limits input to an instance and its children (no reference is kept).
  \param pMask  The instance, or NULL for no limit.
*/
// 0x839EC358
void AptAnimationTarget::SetInputMask(AptCIH *pMask)
{
    mpInputMask = pMask;
}

/**
  \brief Checks whether input to an instance is masked (it is not the input mask or one of its
         children).
  \param pCIH  The instance.
  \return      Whether its input is masked.
*/
// 0x839EC360
bool AptAnimationTarget::IsInputMasked(AptCIH *pCIH)
{
    if (mpInputMask == NULL)
    {
        return false;
    }

    AptCIH *pTemp = pCIH;

    while (pTemp != NULL)
    {
        if (pTemp == mpInputMask)
        {
            return false;
        }
        else
        {
            pTemp = pTemp->GetDisplayListParent();
        }
    }
    return true;
}

/**
  \brief Registers every GC reference the target holds.
*/
// 0x839F87E8
void AptAnimationTarget::RegisterReferences()
{
    APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(mpInputMask, "AptAnimationTarget::mpInputMask", APT_REFREG_IS_APTCIH);

    for (int i = 0; i < snNewInsts; i++)
    {
        if (sapNewInsts[i])
        {
            APT_REGISTER_REFERENCE_ANONYMOUS(sapNewInsts[i], "AptAnimationTarget::mapNewInsts", APT_REFREG_IS_APTCIH);
        }
    }

    int nLoopCount = 0;

    nLoopCount = mListenerSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(mListenerSet.maElements[i], "AptAnimationTarget::mListenerSet.aElements", APT_REFREG_IS_APTVALUE);
    }

    nLoopCount = mInputSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(mInputSet.maElements[i], "AptAnimationTarget::inputSet.aElements", APT_REFREG_IS_APTVALUE);
    }

    //  mDisplayList
    if (mDisplayList.pState)
    {
        mDisplayList.pState->RegisterReferences(NULL);
    }

    //  aActionPool
    mpAptActionPool->RegisterReferences();

    //  maIntervalTimers
    for (int i = 0; i < GetMaxIntervalTimers(); ++i)
    {
        if (maIntervalTimers[i].bValid == false)
        {
            continue;
        }

        APT_REGISTER_REFERENCE_ANONYMOUS(maIntervalTimers[i].pCBFunction, "AptAnimationTarget::maIntervalTimers[i].pCBFunction", APT_REFREG_IS_APTVALUE);
        APT_REGISTER_REFERENCE_ANONYMOUS(maIntervalTimers[i].pContext, "AptAnimationTarget::maIntervalTimers[i].pContext", APT_REFREG_IS_APTVALUE);

        nLoopCount = maIntervalTimers[i].pParams.size();
        for (int j = 0; j < nLoopCount; j++)
        {
            AptValue *pValue = maIntervalTimers[i].pParams.at(j);
            APT_REGISTER_REFERENCE_ANONYMOUS(pValue, "AptAnimationTarget::maIntervalTimers[i].pParams", APT_REFREG_IS_APTVALUE);
        }
    }
    for (int i = 0; i < snDelayedReleaseCount; i++)
    {
        AptValue *pValue = sapDelayedReleaseList[i];
        if (pValue != NULL)
        {
            APT_REGISTER_REFERENCE_ANONYMOUS(pValue, "apDelayedReleaseList[i]", APT_REFREG_IS_APTVALUE);
        }
    }
}

/**
  \brief Passes the references the target holds to the reference replacement callback (the
         delayed-release instances are being removed); a timer parameter that was replaced
         becomes undefined.
*/
// 0x839F8AC8
void AptAnimationTarget::RemoveCIHReferences()
{
    APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(mpInputMask, "AptAnimationTarget::mpInputMask", APT_REFREG_IS_APTCIH);

    for (int i = 0; i < snNewInsts; i++)
    {
        APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(sapNewInsts[i], "mapNewInsts Element", APT_REFREG_IS_APTVALUE);
    }

    int nLoopCount = 0;

    nLoopCount = mListenerSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(mListenerSet.maElements[i], "mListenerSet Element", APT_REFREG_IS_APTVALUE);
    }

    nLoopCount = mInputSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(mInputSet.maElements[i], "inputSet Element", APT_REFREG_IS_APTVALUE);
    }

    //  maIntervalTimers
    for (int i = 0; i < GetMaxIntervalTimers(); ++i)
    {
        if (maIntervalTimers[i].bValid == false)
        {
            continue;
        }

        maIntervalTimers[i].pCBFunction->RegisterReferences();
        maIntervalTimers[i].pContext->RegisterReferences();

        nLoopCount = maIntervalTimers[i].pParams.size();
        for (int j = 0; j < nLoopCount; j++)
        {
            AptValue *pValue = maIntervalTimers[i].pParams.at(j);
            APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(pValue, "IntervalTimerParam", APT_REFREG_IS_APTVALUE);
            if (pValue != maIntervalTimers[i].pParams.at(j))
            {
#line 3144
                APT_ASSERT(pValue == gpUndefinedValue);
                maIntervalTimers[i].pParams.SetAt(j, gpUndefinedValue);
            }
        }
    }
}

/**
  \brief Releases the timer's parameters.
*/
// 0x839F8DF8
void AptIntervalTimer::CleanParams()
{
    int i;
    int nP = pParams.size();
    for (i = 0; i < nP; i++)
    {
        pParams.pop();
    }
}

/**
  \brief Makes a new setInterval id.
  \return  The id (1, 2, ...).

  The counter is an AtomicInt; the binary increments it with a plain load/add/store and reads it
  atomically (an older EAThread operator++; our build's increment is atomic).
*/
// 0x839F8E98
int AptIntervalTimer::GenerateId()
{
    static EA::Thread::AtomicInt<int> snId = 0;
    snId++;
    return snId;
}

/**
  \brief Clears all actions from the queue (releasing their references).
*/
// 0x839F8F10
void AptActionQueueC::ClearActions()
{
    AptActionPool *pCur = GetFirstItem();
    while (!IsLastItem(pCur))
    {
        if (pCur->eActionType == AAT_ACTION)
        {
            pCur->action.pCIH->Release();
        }
        else if (pCur->eActionType == AAT_FUNCTION)
        {
            pCur->function.pContext->Release();
            pCur->function.pFuncDef->Release();
        }
        else
        {
#line 3370
            APT_ASSERT(0);
        }
        pCur->eActionType = AAT_NONE;
        pCur = GetNextItem(pCur);
    }
    mpStartDeque = mpEndDeque = &maActionPool[0];
}

/**
  \brief Queues a frame action block at the back (prints a message when the queue is full).
  \param pActionBlock    The action block.
  \param pCIH            The sprite instance it runs on.
  \param eAptActionType  The AptActionType (debug).
  \param input           The input that caused it.
*/
// 0x839EC3A0
void AptActionQueueC::AddActionBack(AptActionBlock *pActionBlock, AptCIH *pCIH, int eAptActionType, AptInput input)
{
#line 3437
    APT_ASSERT(pCIH->getIsDefined());

    AptActionPool *pTempItem = IncrementDequeLocation(mpEndDeque);
    if (pTempItem != mpStartDeque)
    {
        mpEndDeque->eActionType = AAT_ACTION;
        mpEndDeque->action.nFrame = pCIH->GetSpriteInstBase()->mnGotoAnded;     // Set the frame this action was execute on to the queued obj
        mpEndDeque->action.pBlock = pActionBlock;
        mpEndDeque->action.pCIH = pCIH;
        pCIH->AddRef();
        mpEndDeque->input = input;
        mpEndDeque->eAptActionType = (AptActionType)eAptActionType;
        mpEndDeque = pTempItem;
    }
    else
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "!!!!!!!!!!!!! AptAnimationPoolData:  Dequeue is full !!!!!!!!");
    }
}

/**
  \brief Queues a frame action block at the front (prints a message when the queue is full).
  \param pActionBlock    The action block.
  \param pCIH            The sprite instance it runs on.
  \param eAptActionType  The AptActionType (debug).
  \param input           The input that caused it.
*/
// 0x839EC4B8
void AptActionQueueC::AddActionFront(AptActionBlock *pActionBlock, AptCIH *pCIH, int eAptActionType, AptInput input)
{
#line 3488
    APT_ASSERT(pCIH->getIsDefined());

    AptActionPool *pTempItem = DecrementDequeLocation(mpStartDeque);
    if (pTempItem != mpEndDeque)
    {
        mpStartDeque = pTempItem;
        mpStartDeque->action.nFrame = pCIH->GetSpriteInstBase()->mnGotoAnded;   // Set the frame this action was execute on to the queued obj
        mpStartDeque->eActionType = AAT_ACTION;
        mpStartDeque->action.pBlock = pActionBlock;
        mpStartDeque->action.pCIH = pCIH;
        pCIH->AddRef();
        mpStartDeque->input = input;
        mpStartDeque->eAptActionType = (AptActionType)eAptActionType;
    }
    else
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "!!!!!!!!!!!!! AptAnimationPoolData:  Dequeue is full !!!!!!!!");
    }
}

/**
  \brief Queues a function call at the back (prints a message when the queue is full).
  \param pContext        The this object of the call.
  \param pFuncDef        The function.
  \param nParams         The number of parameters on the interpreter stack.
  \param eAptActionType  The AptActionType (debug).
  \param input           The input that caused it.
*/
// 0x839EC5D0
void AptActionQueueC::AddFunctionBack(AptCIH *pContext, AptValue *pFuncDef, int nParams, int eAptActionType, AptInput input)
{
#line 3540
    APT_ASSERT(pContext->getIsDefined());

    AptActionPool *pTempItem = IncrementDequeLocation(mpEndDeque);
    if (pTempItem != mpStartDeque)
    {
        mpEndDeque->eActionType = AAT_FUNCTION;
        mpEndDeque->input = input;
        mpEndDeque->function.pContext = pContext;
        mpEndDeque->function.pContext->AddRef();
        mpEndDeque->function.pFuncDef = pFuncDef;
        mpEndDeque->function.pFuncDef->AddRef();
        mpEndDeque->function.nParams = nParams;
        mpEndDeque->eAptActionType = (AptActionType)eAptActionType;
        mpEndDeque = pTempItem;
    }
    else
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "!!!!!!!!!!!!! AptAnimationPoolData:  Dequeue is full !!!!!!!!");
    }
}

/**
  \brief Queues a function call at the front (prints a message when the queue is full).
  \param pContext        The this object of the call.
  \param pFuncDef        The function.
  \param nParams         The number of parameters on the interpreter stack.
  \param eAptActionType  The AptActionType (debug).
  \param input           The input that caused it.
*/
// 0x839EC6F8
void AptActionQueueC::AddFunctionFront(AptCIH *pContext, AptValue *pFuncDef, int nParams, int eAptActionType, AptInput input)
{
#line 3593
    APT_ASSERT(pContext->getIsDefined());

    AptActionPool *pTempItem = DecrementDequeLocation(mpStartDeque);
    if (pTempItem != mpEndDeque)
    {
        mpStartDeque = pTempItem;
        mpStartDeque->eActionType = AAT_FUNCTION;
        mpStartDeque->input = input;
        mpStartDeque->function.pContext = pContext;
        mpStartDeque->function.pContext->AddRef();
        mpStartDeque->function.pFuncDef = pFuncDef;
        mpStartDeque->function.pFuncDef->AddRef();
        mpStartDeque->function.nParams = nParams;
        mpStartDeque->eAptActionType = (AptActionType)eAptActionType;
    }
    else
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "!!!!!!!!!!!!! AptAnimationPoolData:  Dequeue is full !!!!!!!!");
    }
}

/**
  \brief Removes the first pending frame action of an instance from the queue (not the one
         being run: it removes itself at the end of RunActions).
  \param pCIH  The instance.
*/
// 0x839F9080
void AptActionQueueC::RemoveActionFor(AptCIH *pCIH)
{
    AptActionPool *pCur = GetFirstItem();
    while (!IsLastItem(pCur))
    {
        if (pCur->eActionType == AAT_ACTION)
        {
            if (pCur->action.pCIH == pCIH)
            {
                if (pCur == GetCurItem()) // $bug846 - MCB - if pCur is the CIH that is in runActions, don't remove it. It will remove itself at the end of runActions.
                {
                    pCur = GetNextItem(pCur);
                    continue;
                }
                if (pCur < mpEndDeque)
                {
                    // close the gap from the back
                    pCIH->Release();
                    memmove(pCur, pCur + 1, (mpEndDeque - pCur - 1) * sizeof(AptActionPool));
                    mpEndDeque = DecrementDequeLocation(mpEndDeque);
                    break;
                }
                else if (pCur > mpStartDeque)
                {
                    // the queue wraps around: close the gap from the front
                    pCIH->Release();
                    memmove(mpStartDeque + 1, mpStartDeque, (pCur - mpStartDeque) * sizeof(AptActionPool));
                    mpStartDeque = IncrementDequeLocation(mpStartDeque);
                    break;
                }
                else if (pCur == mpStartDeque)
                {
                    // the first entry is dropped without releasing its reference (as in
                    // 3.02.02; kept)
                    mpStartDeque = IncrementDequeLocation(mpStartDeque);
                    break;
                }
                else
                {
#line 3675
                    APT_ASSERT(NOT_REACHED);
                }
            }
        }
        pCur = GetNextItem(pCur);
    }
}

/**
  \brief Gets the number of queued entries.
  \return  The deque size.
*/
// 0x839EC818
int AptActionQueueC::GetDequeSize() const
{
    int iDelta = mpEndDeque - mpStartDeque;
    if (iDelta >= 0)
    {
        return iDelta;
    }

    //  Add the roll-over size
    iDelta = miActionPoolSize + iDelta;
#line 3709
    APT_ASSERT(iDelta > 0);             //  iDelta should be now positive
    return iDelta;
}

/**
  \brief Gets the entry at an index relative to the start of the deque.
  \param iIndex  The index.
  \return        The entry.
*/
// 0x839EC8A8
AptActionQueueC::AptActionPool *AptActionQueueC::GetDequeLocation(const int iIndex) const
{
    int iOffset = mpStartDeque - maActionPool;
#line 3733
    APT_ASSERT((iOffset >= 0) && (iOffset < miActionPoolSize));
    iOffset += iIndex;
    iOffset %= miActionPoolSize;
    if (iOffset >= 0)
    {
        return &maActionPool[iOffset];
    }
    iOffset += miActionPoolSize;
    return &maActionPool[iOffset];
}

/**
  \brief Registers the GC references of the queued entries.
*/
// 0x839EC988
void AptActionQueueC::RegisterReferences()
{
    int nLoopCount = GetDequeSize();
    for (int i = 0; i < nLoopCount; i++)
    {
        AptActionPool *pActionPool;
        pActionPool = GetDequeLocation(i);
        if (pActionPool->eActionType == AAT_ACTION)
        {
            APT_REGISTER_REFERENCE_ANONYMOUS(pActionPool->action.pCIH, "AptAnimationPoolData::action.pCIH", APT_REFREG_IS_APTCIH);
        }
        else if (pActionPool->eActionType == AAT_FUNCTION)
        {
            APT_REGISTER_REFERENCE_ANONYMOUS(pActionPool->function.pContext, "AptAnimationPoolData::function.pContext", APT_REFREG_IS_APTCIH);
            APT_REGISTER_REFERENCE_ANONYMOUS(pActionPool->function.pFuncDef, "AptAnimationPoolData::function.pFuncDef", APT_REFREG_IS_APTVALUE);
        }
        else
        {
#line 3791
            APT_ASSERT(NOT_REACHED && "Encountered invalid pActionPool->eActionType");
        }
    }
}
