// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptScriptFunction: script functions (DefineFunction, DefineFunction2, byte code blocks), the
/// shared register block of DefineFunction2 calls and the local scope of the running function.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary; Apt 3.02.02
/// AptObject/AptScriptFunction.cpp is the model (2.03 has no Function prototype on script
/// functions, no bRunningInitActions, no class names and no debugger hooks). The binary's asserts
/// name this file "AptObject\AptScriptFunction.cpp" (a relative path; #line gives it with the
/// binary's lines).

#include "_Apt.h"
#include "AptObject/AptScriptFunction.h"
#include "AptObject/AptGlobalObject.h"
#include "AptValue/AptCIH.h"
#include "AptValue/AptFrameStack.h"

AptValue **AptScriptFunctionBase::spRegBlockBase = NULL;
AptValue **AptScriptFunctionBase::spRegBlockCurrentFrameBase = NULL;
int AptScriptFunctionBase::snRegBlockCurrentFrameCount = 0;
int AptScriptFunctionBase::snRegisterBlockSize = 0;
AptFrameStack *AptScriptFunctionBase::spFrameStack = NULL;
const int AptScriptFunctionBase::MAX_REGISTERS_IN_FUNCTION = 256; // Defined by the Flash format spec.

/**
  \brief Allocates the register block (every register undefined); must be called before any
         ActionScript runs.
  \param pInitParams  The initialization parameters (iRegArraySize: registers in the block).
*/
// 0x83A02E98
void AptScriptFunctionBase::InitializeStaticData(const AptInitParmsT &pInitParams)
{
    snRegisterBlockSize = pInitParams.iRegArraySize;
    spRegBlockBase = (AptValue **)gpNonGCPoolManager->SizeVerifyAllocate(snRegisterBlockSize * sizeof(AptValue *));

    spRegBlockCurrentFrameBase = spRegBlockBase;

    for (int i = 0; i < snRegisterBlockSize; i++)
    {
        spRegBlockBase[i] = gpUndefinedValue;
    }

    snRegBlockCurrentFrameCount = 0;
}

/**
  \brief Frees the register block, asserting that every function call cleaned up after itself.
*/
// 0x83A02F30
void AptScriptFunctionBase::ShutdownStaticData()
{
#line 125 "AptObject\\AptScriptFunction.cpp"
    APT_ASSERT(spRegBlockCurrentFrameBase == spRegBlockBase);
    APT_ASSERT(snRegBlockCurrentFrameCount == 0);

#if defined(EA_DEBUG)
    for (int i = 0; i < snRegisterBlockSize; i++)
    {
        APT_ASSERT(spRegBlockBase[i] == gpUndefinedValue);
    }
#endif
    gpNonGCPoolManager->SizeVerifyDeallocate(spRegBlockBase, snRegisterBlockSize * sizeof(AptValue *));

    spRegBlockBase = NULL;
    spRegBlockCurrentFrameBase = NULL;
}

/**
  \brief Starts a new ActionScript sequence (an action or event entry point, not a nested
         function call): the registers in use stay, the sequence gets a fresh frame above them.
  \return  The value to pass to PopStaticData when the sequence is finished.
*/
// 0x839E5BB8
void *AptScriptFunctionBase::PushStaticData()
{
#line 169 "AptObject\\AptScriptFunction.cpp"
    APT_ASSERT(spRegBlockBase);
    APT_ASSERT(spRegBlockCurrentFrameBase);
    AptValue **pSaveBase = spRegBlockCurrentFrameBase;
    spRegBlockCurrentFrameBase += snRegBlockCurrentFrameCount;
    snRegBlockCurrentFrameCount = 0;
    return (void *)pSaveBase;
}

/**
  \brief Ends an ActionScript sequence: releases the registers it used and restores the frame
         from before PushStaticData.
  \param pPushValue  The value PushStaticData returned.
*/
// 0x839E5C50
void AptScriptFunctionBase::PopStaticData(void *pPushValue)
{
#line 205 "AptObject\\AptScriptFunction.cpp"
    APT_ASSERT(spRegBlockBase);
    // spFrameStack cannot be asserted NULL here: actions can recurse.
    AptValue **pSaveBase = (AptValue **)pPushValue;

    APT_ASSERT(pSaveBase >= spRegBlockBase && pSaveBase <= spRegBlockCurrentFrameBase);

    // Clean up the registers
    for (int i = 0; i < snRegBlockCurrentFrameCount; i++)
    {
        AptValue *pValue = spRegBlockCurrentFrameBase[i];
        spRegBlockCurrentFrameBase[i] = gpUndefinedValue;
        _APT_DEC(pValue);
    }

    snRegBlockCurrentFrameCount = spRegBlockCurrentFrameBase - pSaveBase;
    spRegBlockCurrentFrameBase = pSaveBase;
}

/**
  \brief Makes a new script function.
  \param eType             The function's value type.
  \param pCreatorFunction  The function that defines this one (its scope becomes this one's
                           creator scope), or NULL.
  \param pCurCIH           The movie clip the function is defined in.
  \param bNeedsPrototype   Whether the function gets its own prototype object (script functions
                           do, byte code blocks do not).
*/
// 0x83A17038
AptScriptFunctionBase::AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType, AptScriptFunctionBase *pCreatorFunction, AptCIH *pCurCIH, bool bNeedsPrototype)
    : AptObject(eType),
      mpCIH(pCurCIH),
      mpParentAnim(NULL),
      mpCreatorScope(NULL),
      mnFrameStackReserve(0)
{
#line 254 "AptObject\\AptScriptFunction.cpp"
    APT_ASSERT(spRegBlockBase);

    if (pCreatorFunction)
    {
        // The creator's scope must exist to be this function's parent scope
        pCreatorFunction->CreatingNestedFunction();
        mpCreatorScope = spFrameStack;
        if (mpCreatorScope)
        {
            _APT_INC(mpCreatorScope);
        }
    }

    if (pCurCIH->isCIH())
    {
        mpParentAnim = mpCIH->GetRootAnimation();
    }
    else
    {
        mpParentAnim = _AptGetAnimationAtLevel(0);
    }

    // Take care of reference counting; the root animation stays a zombie while functions of it live
    _APT_INC(mpCIH);
    _APT_INC(mpParentAnim);
    mpParentAnim->IncZombieCount();

    // Every function has a unique prototype (in Flash too)
    if (bNeedsPrototype)
    {
        AptPrototype *pConstructorPrototype = new AptPrototype();
        mNativeHash.SetPrototype(pConstructorPrototype);
        pConstructorPrototype->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    }
}

/**
  \brief Makes a copy of a script function bound to another movie clip (a pseudo copy
         constructor): the creator scope, prototype and __proto__ are shared with the original.
  \param eType      The function's value type.
  \param pOrigFunc  The function copied.
  \param pCurCIH    The movie clip the copy is bound to.
*/
// 0x83A30490
AptScriptFunctionBase::AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType, AptScriptFunctionBase *pOrigFunc, AptCIH *pCurCIH)
    : AptObject(eType),
      mpCIH(pCurCIH),
      mpParentAnim(NULL),
      mnFrameStackReserve(0)
{
#line 315 "AptObject\\AptScriptFunction.cpp"
    APT_ASSERT(spRegBlockBase);
    APT_ASSERT(pOrigFunc);

    mpCreatorScope = pOrigFunc->mpCreatorScope;

    if (mpCIH->isCIH())
    {
        mpParentAnim = mpCIH->GetRootAnimation();
    }
    else
    {
        mpParentAnim = _AptGetAnimationAtLevel(0);
    }

    // Take care of reference counting
    if (mpCreatorScope)
    {
        _APT_INC(mpCreatorScope);
    }
    _APT_INC(mpCIH);
    _APT_INC(mpParentAnim);
    mpParentAnim->IncZombieCount();

    // Take the prototype and the __proto__ of the original function
    AptValue *pTemp = pOrigFunc->mNativeHash.GetPrototype();
    mNativeHash.SetPrototype(pTemp);
    pTemp = pOrigFunc->mNativeHash.Get__Proto__();
    mNativeHash.Set__Proto__(pTemp);
}

// 0x83A17250
AptScriptFunctionBase::~AptScriptFunctionBase()
{
}

/**
  \brief Creates the local scope of the running function (spFrameStack), sized by the hash size
         the last call of this function needed, to save hash expansions.
*/
// 0x83A17260
void AptScriptFunctionBase::CreateFrameStack()
{
    if (mnFrameStackReserve)
    {
        spFrameStack = new AptFrameStack(mpCreatorScope, mnFrameStackReserve);
    }
    else
    {
        spFrameStack = new AptFrameStack(mpCreatorScope);
    }
    _APT_INC(spFrameStack);
}

/**
  \brief Called when this function defines another one: the local scope must exist to become the
         parent scope of the new function.
*/
// 0x83A172F8
void AptScriptFunctionBase::CreatingNestedFunction()
{
    if (spFrameStack == NULL)
    {
        CreateFrameStack();
    }
}

/**
  \brief Makes a function from a DefineFunction action.
  \param pCreatorFunction  The function the action runs in, or NULL.
  \param _pFunction        The action's operand (in the movie data).
  \param pCurCIH           The movie clip the function is defined in.
*/
// 0x83A17310
AptScriptFunction1::AptScriptFunction1(AptScriptFunctionBase *pCreatorFunction, const AptAction_DefineFunction *_pFunction, AptCIH *pCurCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction1, pCreatorFunction, pCurCIH, true),
      mpFunction(_pFunction)
{
}

/**
  \brief Copies a DefineFunction function for another movie clip.
  \param pOrigFunc  The function copied.
  \param pCurCIH    The movie clip the copy is bound to.
*/
// 0x83A30660
AptScriptFunction1::AptScriptFunction1(AptScriptFunction1 *pOrigFunc, AptCIH *pCurCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction1, pOrigFunc, pCurCIH),
      mpFunction(pOrigFunc->mpFunction)
{
}

/**
  \brief Makes a function from a DefineFunction2 action.
  \param pCreatorFunction  The function the action runs in, or NULL.
  \param _pFunction        The action's operand (in the movie data).
  \param pCurCIH           The movie clip the function is defined in.
*/
// 0x83A17430
AptScriptFunction2::AptScriptFunction2(AptScriptFunctionBase *pCreatorFunction, const AptAction_DefineFunction2 *_pFunction, AptCIH *pCurCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction2, pCreatorFunction, pCurCIH, true),
      mpFunction(_pFunction)
{
}

/**
  \brief Copies a DefineFunction2 function for another movie clip.
  \param pOrigFunc  The function copied.
  \param pCurCIH    The movie clip the copy is bound to.
*/
// 0x83A306C0
AptScriptFunction2::AptScriptFunction2(AptScriptFunction2 *pOrigFunc, AptCIH *pCurCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction2, pOrigFunc, pCurCIH),
      mpFunction(pOrigFunc->mpFunction)
{
}

// 0x83A17550
AptScriptFunction1::~AptScriptFunction1()
{
}

// 0x83A17560
AptScriptFunction2::~AptScriptFunction2()
{
}

/// Called before the function is destroyed: nothing to do.
// 0x839E5D38
void AptScriptFunctionBase::PreDestroy()
{
}

/**
  \brief Registers the garbage-collected values the function holds: its members, creator scope,
         movie clip and root animation.
*/
// 0x839FCF90
void AptScriptFunctionBase::RegisterReferences()
{
    AptObject::RegisterReferences();

    APT_REGISTER_REFERENCE_SAFE(mpCreatorScope, "ParentScope", APT_REFREG_IS_APTVALUE);
    APT_REGISTER_REFERENCE_SAFE(mpCIH, "CIH", APT_REFREG_IS_APTCIH);
    APT_REGISTER_REFERENCE_SAFE(mpParentAnim, "ParentAnim", APT_REFREG_IS_APTCIH);
    return;
}

/**
  \brief Releases the garbage-collected values the function holds (the root animation's zombie
         count drops too).
*/
// 0x83A2B730
void AptScriptFunctionBase::DestroyGCPointers()
{
    if (mpCreatorScope)
    {
        _APT_DEC(mpCreatorScope);
    }
    mpCreatorScope = NULL;
    _APT_DEC(mpCIH);
    mpCIH = NULL;
    mpParentAnim->DecZombieCount();
    _APT_DEC(mpParentAnim);
    mpParentAnim = NULL;
    AptObject::DestroyGCPointers();
}

/**
  \brief Prepares a call: saves the caller's local scope; the function's own is created on its
         first local variable.
  \param pState          Receives what CleanupAfterExecution restores.
  \param pContext        The object the function runs on (not used here).
  \param pOverrideThis   Not used here.
  \param pOverrideSuper  Not used here.
*/
// 0x839E5D40
void AptScriptFunctionBase::SetupBeforeExecution(AptScriptFunctionState *pState, AptValue *pContext, AptValue *pOverrideThis, AptValue *pOverrideSuper)
{
    // Swap out the current scope
    pState->mpFrameStack = spFrameStack;
    spFrameStack = NULL;
}

/**
  \brief Ends a call: releases the function's local scope (remembering its hash size for the next
         call) and restores the caller's.
  \param pState  What SetupBeforeExecution saved.
*/
// 0x839E5D58
void AptScriptFunctionBase::CleanupAfterExecution(AptScriptFunctionState *pState)
{
    if (spFrameStack)
    {
        mnFrameStackReserve = spFrameStack->GetNativeHashVirtual()->GetHashSize();
        _APT_DEC(spFrameStack);
    }

    // Replace the previous scope
    spFrameStack = pState->mpFrameStack;
}

/**
  \brief Reads a register of the running function's frame.
  \param nIndex  The register.
  \return        Its value (undefined if never set).
*/
// 0x839E5DB8
AptValue *AptScriptFunctionBase::GetRegisterValue(int nIndex)
{
#line 712 "AptObject\\AptScriptFunction.cpp"
    APT_ASSERT(nIndex < MAX_REGISTERS_IN_FUNCTION);
    APT_ASSERT(nIndex < ( snRegisterBlockSize - (spRegBlockCurrentFrameBase-spRegBlockBase)));
    APT_ASSERT(spRegBlockCurrentFrameBase[nIndex]);
    return spRegBlockCurrentFrameBase[nIndex];
}

/**
  \brief Sets a register of the running function's frame (the frame grows to include it).
  \param nIndex     The register.
  \param pNewValue  Its new value (referenced; the old one is released).
*/
// 0x839E5E78
void AptScriptFunctionBase::SetRegisterValue(int nIndex, AptValue *pNewValue)
{
#line 748 "AptObject\\AptScriptFunction.cpp"
    APT_ASSERT(pNewValue);
    APT_ASSERT(nIndex < MAX_REGISTERS_IN_FUNCTION);
    APT_ASSERT(nIndex < ( snRegisterBlockSize - (spRegBlockCurrentFrameBase-spRegBlockBase)));

    if ((nIndex + 1) > snRegBlockCurrentFrameCount)
    {
        snRegBlockCurrentFrameCount = nIndex + 1;
    }

    AptValue *pOldValue = spRegBlockCurrentFrameBase[nIndex];
    spRegBlockCurrentFrameBase[nIndex] = pNewValue;
    _APT_INC(pNewValue); // the new value first, in case both are the same value at refcount 1
    _APT_DEC(pOldValue);
}

/**
  \brief Prepares a DefineFunction2 call: the call gets its own register frame, and the values
         the function's flags ask for (this, arguments, super, _root, _parent, _global) are
         preloaded into the registers from 1 on.
  \param pState          Receives what CleanupAfterExecution restores.
  \param pContext        The object the function runs on (where super is looked up first).
  \param pOverrideThis   The object being constructed when this is a super constructor, else NULL.
  \param pOverrideSuper  The super object to use, or NULL.
*/
// 0x83A31DD8
void AptScriptFunction2::SetupBeforeExecution(AptScriptFunctionState *pState, AptValue *pContext, AptValue *pOverrideThis, AptValue *pOverrideSuper)
{
    AptScriptFunctionBase::SetupBeforeExecution(pState, pContext, pOverrideThis, pOverrideSuper);

    pState->mpRegBlockPreviousFrameBase = spRegBlockCurrentFrameBase;
    spRegBlockCurrentFrameBase += snRegBlockCurrentFrameCount;
    snRegBlockCurrentFrameCount = 0;

    AptValue *pTemp = NULL;
    int nStartReg = 1;

    if (mpFunction->getDF2Flag(DF2_PreloadThisFlag))
    {
        if (pOverrideThis)
        {
            // Inside a super constructor 'this' is the object being created, not the prototype
            // findChild would give
            pTemp = pOverrideThis;
        }
        else
        {
            pTemp = mpCIH->findChild(StringPool::GetString(SC_this), NULL);
        }
        SetRegisterValue(nStartReg++, pTemp);
    }

    if (mpFunction->getDF2Flag(DF2_PreloadArgumentsFlag))
    {
        // The arguments object is not implemented: the register gets undefined
#line 830 "AptObject\\AptScriptFunction.cpp"
        APT_ASSERT( false && "Arguments Array is unsupported in Apt at this time.");
        SetRegisterValue(nStartReg++, gpUndefinedValue);
    }

    if (mpFunction->getDF2Flag(DF2_PreloadSuperFlag))
    {
        if (pOverrideSuper)
        {
            pTemp = pOverrideSuper;
        }
        else
        {
            // Try the context first, then the movie clip
            pTemp = pContext->findChild(StringPool::GetString(SC_super), NULL);
        }

        if (pTemp == NULL || !pTemp->getIsDefined())
        {
            pTemp = mpCIH->findChild(StringPool::GetString(SC_super), NULL);
        }
        SetRegisterValue(nStartReg++, pTemp);
    }

    if (mpFunction->getDF2Flag(DF2_PreloadRootFlag))
    {
        EAStringC pTmpStr("_root");
        pTemp = mpCIH->findChild(&pTmpStr, NULL);
        SetRegisterValue(nStartReg++, pTemp);
    }

    if (mpFunction->getDF2Flag(DF2_PreloadParentFlag))
    {
        EAStringC pTmpStr("_parent");
        pTemp = mpCIH->findChild(&pTmpStr, NULL);
        if (pTemp == NULL)
        {
            pTemp = gpUndefinedValue;
        }
        SetRegisterValue(nStartReg++, pTemp);
    }

    if (mpFunction->getDF2Flag(DF2_PreloadGlobalFlag))
    {
        SetRegisterValue(nStartReg++, gpGlobalGlobalObject);
    }
}

/**
  \brief Ends a DefineFunction2 call: releases the local scope and the registers of the call's
         frame and returns to the caller's frame.
  \param pState  What SetupBeforeExecution saved.
*/
// 0x839E5F78
void AptScriptFunction2::CleanupAfterExecution(AptScriptFunctionState *pState)
{
    AptScriptFunctionBase::CleanupAfterExecution(pState);

    // Clean up the registers
    for (int i = 0; i < snRegBlockCurrentFrameCount; i++)
    {
        AptValue *pValue = spRegBlockCurrentFrameBase[i];
        spRegBlockCurrentFrameBase[i] = gpUndefinedValue;
        _APT_DEC(pValue);
    }

    snRegBlockCurrentFrameCount = spRegBlockCurrentFrameBase - pState->mpRegBlockPreviousFrameBase;
    spRegBlockCurrentFrameBase = pState->mpRegBlockPreviousFrameBase;
}

/**
  \brief Makes a function object for a block of byte code (clip event, frame actions), so that
         the block gets the scoping a function has.
  \param pBytecodeBase     The byte code.
  \param blockSize         Its size in bytes.
  \param constantPool      The constant pool it uses.
  \param pName             A name for debugging.
  \param pCurCIH           The movie clip the block runs in.
  \param pCreatorFunction  The function the block runs in, or NULL.
*/
// 0x83A17570
AptScriptFunctionByteCodeBlock::AptScriptFunctionByteCodeBlock(const unsigned char *pBytecodeBase, int blockSize, AptConstantPool constantPool,
                                                               const char *pName, AptCIH *pCurCIH, AptScriptFunctionBase *pCreatorFunction)
    : AptScriptFunctionBase(AptVFT_ScriptFunctionByteCodeBlock, pCreatorFunction, pCurCIH, false),
      mpByteCodeBase(pBytecodeBase),
      mnByteCodeSize(blockSize),
      mpName(pName),
      mConstantPool(constantPool)
{
}
