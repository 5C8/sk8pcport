// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptAnimationTarget: what runs a target's movies each frame: the queue of pending actions and
/// function calls, the interval timers (setInterval), the input queue with its listener and input
/// sets, and the root display list.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its asserts name
/// AptAnimationTarget.h and pass the lines the #line directives restore), the Skate 2 PDB
/// (Apt 2.07.01) and the Apt 3.02.02 AptAnimationTarget.h. Apt was built without APT_USE_BUTTONS
/// (AptSetValidFocusButton only asserts), so there are no button members (0x58 bytes, Skate 2: 0x68),
/// and with the debug action type parameter (int eAptActionType) of the Add* functions.

#ifndef APT_APTANIMATIONTARGET_H
#define APT_APTANIMATIONTARGET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_Apt.h"
#include "_aptset.h"
#include "_aptvalueptrstack.h"
#include "AptStd/aptmatrix.h"
#include "Display/AptDisplayList.h"
#include "DogmaAllocator.h"

class AptCIH;
struct AptActionBlock;

typedef AptValueSet<AptCIH *> AptAnimationInputSet;
typedef AptValueSet<AptValue *> AptAnimationListenerSet;   // keeps track of listener objects

/// One setInterval timer (36 bytes, allocated as an array of AptAnimationTarget::GetMaxIntervalTimers()):
/// the function to call with its this object and parameters, its period and the time left.
struct AptIntervalTimer
{
    static void *operator new(unsigned int);

    /**
      \brief Returns a timer to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A02C20
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    /// Allocates a timer array (its size is stored in front of it).
    // 0x83A08928
    static void *operator new[](unsigned int size)
    {
        return AptNonGCAllocSaveSize(size);
    }

    /// Frees a timer array.
    // 0x83A08968
    static void operator delete[](void *p)
    {
        AptNonGCFreeSavedSize(p);
    }

    int bValid;
    AptValue *pCBFunction;
    float fInterval;
    float fCurTime;
    AptValue *pContext;
    AptValuePtrStack<AptValue> pParams;
    int nIntervalId;

    /// Makes an unused timer with room for 6 parameters (pContext and nIntervalId are set when it starts).
    // 0x83A02C88
    AptIntervalTimer()
        : bValid(false),
          pCBFunction(NULL),
          fInterval(0.0f),
          fCurTime(0.0f),
          pParams(6)
    {
    }

    void CleanParams();

    /// Releases the parameters.
    // 0x83A02D30
    ~AptIntervalTimer()
    {
        CleanParams();
    }

    static int GenerateId();
};

/**
  \brief The queue of actions (frame action blocks) and function calls waiting to run, a ring
  buffer of miActionPoolSize entries (20 bytes, from the non-GC pool).

  mpStartDeque is the first queued entry and mpEndDeque the free entry after the last; the queue
  is empty when they are equal.
*/
class AptActionQueueC
{
public:
    /**
      \brief Allocates a queue from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02D68
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a queue to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A02D78
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// What a queue entry holds.
    enum APT_ACTION_TYPE
    {
        AAT_NONE,
        AAT_ACTION,
        AAT_FUNCTION
    };

    /// A frame action block of a sprite instance.
    struct AptAction
    {
        int nFrame;                 // the frame of the sprite this action block runs from
        AptActionBlock *pBlock;
        AptCIH *pCIH;
    };

    /// A call of a function value on a this object, with nParams parameters on the interpreter stack.
    struct AptFunction
    {
        AptCIH *pContext;
        AptValue *pFuncDef;
        int nParams;
    };

    /// One queue entry (24 bytes).
    struct AptActionPool
    {
        static void *operator new(unsigned int);

        static void operator delete(void *, unsigned int);

        /// Allocates an entry array (its size is stored in front of it).
        // 0x83A089D0
        static void *operator new[](unsigned int size)
        {
            return AptNonGCAllocSaveSize(size);
        }

        /// Frees an entry array.
        // 0x83A08A10
        static void operator delete[](void *p)
        {
            AptNonGCFreeSavedSize(p);
        }

        APT_ACTION_TYPE eActionType;
        AptActionType eAptActionType;
        AptInput input;
        union
        {
            AptAction action;
            AptFunction function;
        };
    };

    /**
      \brief Makes an empty queue.
      \param nSize  The number of entries (must not be 0).
    */
    // 0x83A08A78
    AptActionQueueC(unsigned int nSize)
    {
#line 204
        APT_ASSERT(nSize != 0);
        miActionPoolSize = nSize;
        maActionPool = new AptActionPool[miActionPoolSize];
        mpStartDeque = mpEndDeque = &maActionPool[0];
        ClearActions();
    }

    // 0x83A08B38
    ~AptActionQueueC()
    {
        delete[] maActionPool;
    }

    void AddActionBack(AptActionBlock *pActionBlock, AptCIH *pCIH, int eAptActionType, AptInput input = gNullInput);

    void AddActionFront(AptActionBlock *pActionBlock, AptCIH *pCIH, int eAptActionType, AptInput input = gNullInput);

    void AddFunctionBack(AptCIH *pContext, AptValue *pFuncDef, int nParams, int eAptActionType, AptInput input);

    void AddFunctionFront(AptCIH *pContext, AptValue *pFuncDef, int nParams, int eAptActionType, AptInput input);

    void RemoveActionFor(AptCIH *pCIH);

    void ClearActions();

    void RegisterReferences();

    /// \return  The first queued entry.
    // 0x839F3030
    AptActionPool *GetFirstItem()
    {
        CheckDequeueBounds(mpStartDeque);
        return mpStartDeque;
    }

    /// \return  The entry after \a pItem (wrapping around the ring buffer).
    // 0x839F3068
    AptActionPool *GetNextItem(AptActionPool *pItem)
    {
        return IncrementDequeLocation(pItem);
    }

    /// \return  Whether \a pItem is the end of the queue (the free entry after the last).
    // 0x839E4F78
    bool IsLastItem(AptActionPool *pItem)
    {
        return (pItem == mpEndDeque);
    }

    /// \return  Whether \a pItem is outside the used part of the ring buffer.
    // 0x839E4F90
    bool IsLastItemOrBeyond(AptActionPool *pItem)
    {
        if (mpStartDeque <= mpEndDeque)
        {
            return (pItem >= mpEndDeque);
        }
        else
        {
            return ((pItem >= mpEndDeque) && (pItem < mpStartDeque));
        }
    }

    // not in the binary
    AptActionPool *GetLastItem()
    {
        return mpEndDeque;
    }

    // 0x839E4FD0
    AptActionPool *GetCurItem()
    {
        return mpCurDeque;
    }

    // 0x839E4FD8
    void SetCurItem(AptActionPool *pItem)
    {
        mpCurDeque = pItem;
    }

    /// Asserts that \a pCur points into the ring buffer.
    // 0x839E4FE0
    void CheckDequeueBounds(AptActionPool *pCur)
    {
#line 295
        APT_ASSERT(pCur >= &maActionPool[0]);
        APT_ASSERT(pCur < &maActionPool[miActionPoolSize]);
    }

    int GetDequeSize() const;

private:
    /// \return  The entry after \a curr, wrapping to the start of the ring buffer.
    // 0x839E5070
    AptActionPool *IncrementDequeLocation(AptActionPool *curr)
    {
        AptActionPool *ret = curr + 1;

        if (ret == &maActionPool[miActionPoolSize])
        {
            ret = &maActionPool[0];
        }
        CheckDequeueBounds(ret);
        return ret;
    }

    /// \return  The entry before \a curr, wrapping to the end of the ring buffer.
    // 0x839E50C8
    AptActionPool *DecrementDequeLocation(AptActionPool *curr)
    {
        AptActionPool *ret = curr - 1;

        if (ret < &maActionPool[0])
        {
            ret = &maActionPool[miActionPoolSize - 1];
        }
        CheckDequeueBounds(ret);
        return ret;
    }

    AptActionPool *GetDequeLocation(const int iIndex) const;

    AptActionPool *maActionPool;
    AptActionPool *mpStartDeque;
    AptActionPool *mpEndDeque;
    AptActionPool *mpCurDeque;      // the entry being run, for the remove check
    int miActionPoolSize;
};

/// The per-target runtime of the movies (0x58 bytes, from the non-GC pool): action queue, interval
/// timers, queued inputs with their listener and input sets, mouse press/roll-over/drag state and
/// the root display list. The analog stick state, the new-instance and delayed-release lists are
/// shared by all targets (statics).
class AptAnimationTarget
{
public:
    /**
      \brief Allocates an animation target from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02DE0
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns an animation target to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A02DF0
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptAnimationTarget(const AptTargetInitParams *aptInitParms);

    ~AptAnimationTarget();

    void RemoveTimerFunctions(AptCIH *pAnimCIH);

    void AddInput(AptInputType eInput, AptInputState eState, AptInputController eController);

    void AddAnalogInput(AptAnalogStickInfo nInput);

    bool AddInput(unsigned int nInput);

    void TickIntervalTimers(int nMilliseconds);

    void RunActions();

    void TickNewInsts();

    void ProcessInputs();

    void SetInputMask(AptCIH *pMask);

    bool IsInputMasked(AptCIH *pCIH);

    // 0x839E5120
    int GetMaxNewMovieClips()
    {
        return siMaxNewMovieClips;
    }

    // 0x839E5130
    int GetMaxIntervalTimers()
    {
        return miMaxIntervalTimers;
    }

    void PreDestroy();

    void Reset();

    void RegisterReferences();

    void RemoveCIHReferences();

    void CleanRemList();

    void AddToRemList(AptCIH *pItem);

    // 0x839E5138
    AptActionQueueC *GetActionPool()
    {
        return mpAptActionPool;
    }

    // 0x839F30C0
    void AddActionBack(AptActionBlock *pActionBlock, AptCIH *pCIH, int eAptActionType, AptInput input = gNullInput)
    {
        GetActionPool()->AddActionBack(pActionBlock, pCIH, eAptActionType, input);
    }

    // 0x839F30C8
    void AddActionFront(AptActionBlock *pActionBlock, AptCIH *pCIH, int eAptActionType, AptInput input = gNullInput)
    {
        GetActionPool()->AddActionFront(pActionBlock, pCIH, eAptActionType, input);
    }

    // 0x839F30D0
    void AddFunctionBack(AptCIH *pContext, AptValue *pFuncDef, int nParams, int eAptActionType, AptInput input)
    {
        GetActionPool()->AddFunctionBack(pContext, pFuncDef, nParams, eAptActionType, input);
    }

    // 0x839F30D8
    void AddFunctionFront(AptCIH *pContext, AptValue *pFuncDef, int nParams, int eAptActionType, AptInput input)
    {
        GetActionPool()->AddFunctionFront(pContext, pFuncDef, nParams, eAptActionType, input);
    }

    // 0x839E5140
    AptCIH **GetNewInsts()
    {
        return sapNewInsts;
    }

    // 0x839E5150
    int GetNewInstSize()
    {
        return snNewInsts;
    }

    /// \return  The number of new instances before this one was added.
    // 0x839E5160
    int IncNewInstSize()
    {
        return snNewInsts++;
    }

    // 0x839E5178
    static AptCIH **GetDelayedReleaseList()
    {
        return sapDelayedReleaseList;
    }

    // 0x839E5188
    static int GetDelayedReleaseListSize()
    {
        return snDelayedReleaseCount;
    }

    // 0x839E5198
    AptCIH **GetCIHMatrixHelper()
    {
        return sapCIHMatrixHelper;
    }

    // 0x839E51A8
    AptAnimationListenerSet *GetListenerSet()
    {
        return &mListenerSet;
    }

    // 0x839E51B0
    AptAnimationInputSet *GetInputSet()
    {
        return &mInputSet;
    }

    // 0x839E51B8
    AptDisplayList *GetDisplayList()
    {
        return &mDisplayList;
    }

    // 0x839E51C0
    AptIntervalTimer *GetIntervalTimers()
    {
        return maIntervalTimers;
    }

    // 0x839E51C8
    void SetQueuedInputsSize(int nSize)
    {
        mnQueuedInputs = nSize;
    }

    // not in the binary
    int GetQueuedInputsSize()
    {
        return mnQueuedInputs;
    }

    // 0x839E51D0
    void SetDragMC(AptValue *pValue)
    {
        mpDragMC = pValue;
    }

    // 0x839E51D8
    AptValue *GetDragMC()
    {
        return mpDragMC;
    }

    // 0x839E51E0
    AptMatrix *GetDragPos()
    {
        return &mDragPos;
    }

    // 0x839E51E8
    AptValue *GetOnPressObject()
    {
        return mpOnPress;
    }

    // 0x839E51F0
    void SetOnPressObject(AptValue *pValue)
    {
        mpOnPress = pValue;
    }

    // 0x839E51F8
    AptValue *GetOnRollOverObject()
    {
        return mpOnRollOver;
    }

    // 0x839E5200
    void SetOnRollOverObject(AptValue *pValue)
    {
        mpOnRollOver = pValue;
    }

    // not in the binary
    AptValue *GetTopMostSprite()
    {
        return mpTopMostSprite;
    }

    // 0x839E5208
    AptAnalogStickInfo *GetAStickLeft(int Controller)
    {
        return &sgAStickLeft[Controller];
    }

    // 0x839E5220
    AptAnalogStickInfo *GetAStickRight(int Controller)
    {
        return &sgAStickRight[Controller];
    }

    // 0x839E5238
    AptAnalogStickInfo *GetATriggers(int Controller)
    {
        return &sgATriggers[Controller];
    }

    // 0x839E5250
    int GetXMousePos()
    {
        return snXMousePos;
    }

    // 0x839E5260
    int GetYMousePos()
    {
        return snYMousePos;
    }

    static void SetupStaticData(const AptInitParmsT &aptInitParms);

    static void CleanupStaticData();

private:
    void AddListenerToQueue(AptValue *pValue, int nEventFlags, AptInput input);

    void ProcessListenerEvents(AptInputType eType, AptInputState eState, AptInput input, AptInputController eController);

    void ProcessInputSet(AptInputType eType, AptInputState eState, AptInput input, AptInputController eController, bool bCheckTop);

    void ProcessAptInput(AptInput input, bool bCheckTop);

    bool PointHits(AptCIH *pCIH, AptInput input);

    AptCIH *mpInputMask;
    int miMaxIntervalTimers;
    int miMaxQueuedInputs;

    AptActionQueueC *mpAptActionPool;
    AptAnimationListenerSet mListenerSet;
    AptAnimationInputSet mInputSet;
    AptDisplayList mDisplayList;
    AptIntervalTimer *maIntervalTimers;

    int mnQueuedInputs;             // queued inputs
    AptInput *maQueuedInputs;       // allocated in the constructor (miMaxQueuedInputs)

    AptValue *mpOnPress;            // the movie clip being pressed
    AptValue *mpOnRollOver;         // the movie clip rolled over
    AptValue *mpTopMostSprite;      // the highest sprite

    // Only the latest analog positions matter (no queue).
    static AptAnalogStickInfo sgAStickLeft[AptInputController_NumControllers];
    static AptAnalogStickInfo sgAStickRight[AptInputController_NumControllers];
    static AptAnalogStickInfo sgATriggers[AptInputController_NumControllers];

    static int snXMousePos;
    static int snYMousePos;

    AptValue *mpDragMC;
    AptMatrix mDragPos;

    static AptCIH **sapCIHMatrixHelper;
    static int siMaxNewMovieClips;
    static AptCIH **sapNewInsts;              // instances made this frame, processed at its end
    static int snNewInsts;
    static AptCIH **sapDelayedReleaseList;    // instances to destroy at the end of the frame
    static int snDelayedReleaseCount;
};

#endif // APT_APTANIMATIONTARGET_H
