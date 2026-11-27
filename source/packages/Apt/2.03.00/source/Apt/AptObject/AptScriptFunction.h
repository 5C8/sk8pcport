// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptScriptFunction: ActionScript functions defined by script (DefineFunction, DefineFunction2)
/// and byte code blocks run like functions, with their local scopes and register frames.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptobject\aptscriptfunction.h) and the Apt 3.02.02 AptScriptFunction.h.
/// 2.03 has no GetClassName, SetClassName or GetArgumentName (the vtables end at
/// CreatingNestedFunction). The asserts sit on the lines the binary passes (#line).

#ifndef APTOBJECT_APTSCRIPTFUNCTION_H
#define APTOBJECT_APTSCRIPTFUNCTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_Apt.h"
#include "AptObject/AptObject.h"
#include "AptValue/AptFrameStack.h"
#include "_aptactions.h"
#include "_AptValue.h"

class AptCIH;

/// What a script function saves across a call (8 bytes): the caller's local scope and register
/// frame base, restored by CleanupAfterExecution (so functions can recurse).
typedef struct _AptScriptFunctionState
{
protected:
    AptFrameStack *mpFrameStack;
    AptValue **mpRegBlockPreviousFrameBase;
    friend class AptScriptFunctionBase;
    friend class AptScriptFunction2;
} AptScriptFunctionState;

/**
  \brief The base of script functions (48 bytes): the movie clip a function was defined in, its
  local scope chain and the register block shared by all DefineFunction2 calls.

  The local scope of the running function is the static spFrameStack, created on the first local
  variable (CreateFrameStack) and chained to the scope the function was created in.
*/
class AptScriptFunctionBase : public AptObject
{
public:
    /**
      \brief Allocates a script function from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a script function to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A171E8
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptCIH *mpCIH;
    AptCIH *mpParentAnim;

    /// Pseudo copy constructor: the same function bound to another movie clip.
    virtual AptScriptFunctionBase *Duplicate(AptCIH *pCurCIH) = 0;

    virtual void RegisterReferences();
    virtual void DestroyGCPointers();
    virtual void PreDestroy();

    virtual const char *GetName() const = 0;
    virtual unsigned int GetNumArguments() = 0;
    virtual const unsigned char *GetByteCodeBase() = 0;
    virtual unsigned int GetByteCodeSize() = 0;
    virtual AptConstantPool GetConstantPool() = 0;

    virtual void SetupBeforeExecution(AptScriptFunctionState *pState, AptValue *pContext, AptValue *pOverrideThis, AptValue *pOverrideSuper);
    virtual void SetArgument(AptValue *pValue, int nIndex) = 0;
    virtual void CleanupAfterExecution(AptScriptFunctionState *pState);

    static void InitializeStaticData(const AptInitParmsT &pInitParams);
    static void ShutdownStaticData();
    static void *PushStaticData();
    static void PopStaticData(void *pPushValue);

    static AptValue *GetRegisterValue(int nIndex);
    static void SetRegisterValue(int nIndex, AptValue *pNewValue);

    /**
      \brief Checks whether the running function's own scope has a variable.
      \param pVarName  The variable's name.
      \return          true if it is defined there (before the first local, the creator's scope).
    */
    // 0x839FC7D8
    bool ExistsInLocalScope(EAStringC *pVarName)
    {
        if (spFrameStack == NULL)
        {
            // Nothing has been put into this frame yet. Check the parent if we have one.
            if (mpCreatorScope != NULL)
            {
                return mpCreatorScope->ExistsInLocalScope(pVarName);
            }
            return false;
        }

        return spFrameStack->ExistsInLocalScope(pVarName);
    }

    /**
      \brief Sets a local variable of the running function, creating its scope on the first one.
      \param pVarName  The variable's name.
      \param pValue    Its new value.
    */
    // 0x83A1D3D0
    void SetInLocalScope(EAStringC *pVarName, AptValue *pValue)
    {
        if (!spFrameStack)
        {
            CreateFrameStack();
        }

        spFrameStack->SetInLocalScope(pVarName, pValue);
    }

    /**
      \brief Sets a variable in the nearest scope of the chain that has it.
      \param pVarName  The variable's name.
      \param pValue    Its new value.
      \return          true if a scope had the variable.
    */
    // 0x83A1D418
    bool SetWhereExistsInScopeChain(EAStringC *pVarName, AptValue *pValue)
    {
        if (spFrameStack == NULL)
        {
            if (mpCreatorScope != NULL)
            {
                return mpCreatorScope->SetWhereExistsInScopeChain(pVarName, pValue);
            }
            return false;
        }

        return spFrameStack->SetWhereExistsInScopeChain(pVarName, pValue);
    }

    /**
      \brief Looks a variable up along the running function's scope chain.
      \param pVarName  The variable's name.
      \return          Its value, or NULL.
    */
    // 0x839FC838
    AptValue *GetInScopeChain(EAStringC *pVarName)
    {
        if (spFrameStack == NULL)
        {
            if (mpCreatorScope != NULL)
            {
                return mpCreatorScope->GetInScopeChain(pVarName);
            }
            return NULL;
        }

        return spFrameStack->GetInScopeChain(pVarName);
    }

protected:
    AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType, AptScriptFunctionBase *pCreatorFunction, AptCIH *pCurCIH, bool bNeedsPrototype);
    AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType, AptScriptFunctionBase *pOrigFunc, AptCIH *pCurCIH);

    void CreateFrameStack();

    virtual void CreatingNestedFunction();

    AptFrameStack *mpCreatorScope;
    unsigned short mnFrameStackReserve;

    virtual ~AptScriptFunctionBase();

    static AptValue **spRegBlockBase;
    static int snRegisterBlockSize;
    static AptValue **spRegBlockCurrentFrameBase;
    static int snRegBlockCurrentFrameCount;

    static AptFrameStack *spFrameStack;

    static const int MAX_REGISTERS_IN_FUNCTION;

private:
    // don't copy
    AptScriptFunctionBase(const AptScriptFunctionBase &);
    AptScriptFunctionBase &operator=(const AptScriptFunctionBase &);
};

/// Function from a DefineFunction action (52 bytes, AptVFT_ScriptFunction1): its arguments become
/// local variables.
class AptScriptFunction1 : public AptScriptFunctionBase
{
public:
    /**
      \brief Allocates a function from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A022A0
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a function to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A173C8
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptScriptFunction1(AptScriptFunctionBase *pCreatorFunction, const AptAction_DefineFunction *_pFunction, AptCIH *pCurCIH);

    // 0x83A17368
    virtual const char *GetName() const
    {
        return mpFunction->szName;
    }

    // 0x83A17378
    virtual unsigned int GetNumArguments()
    {
        return mpFunction->nParams;
    }

    // 0x83A17388
    virtual const unsigned char *GetByteCodeBase()
    {
        return (const unsigned char *)(mpFunction + 1); // the byte code follows the definition
    }

    // 0x83A17398
    virtual unsigned int GetByteCodeSize()
    {
        return mpFunction->nCodeSize;
    }

    // 0x83A173A8
    virtual AptConstantPool GetConstantPool()
    {
        return mpFunction->constantPool;
    }

    /**
      \brief Stores an argument as the local variable named by the parameter.
      \param pValue  The argument.
      \param nIndex  The parameter's index.
    */
    // 0x83A1D448
    virtual void SetArgument(AptValue *pValue, int nIndex)
    {
        if (!spFrameStack)
        {
            CreateFrameStack();
        }
        EAStringC strParam(mpFunction->aszParams[nIndex]);
        spFrameStack->SetInLocalScope(&strParam, pValue);
    }

    /// \return  A copy of this function bound to \a pCurCIH.
    // 0x83A31CF8
    virtual AptScriptFunctionBase *Duplicate(AptCIH *pCurCIH)
    {
        return new AptScriptFunction1(this, pCurCIH);
    }

protected:
    AptScriptFunction1(AptScriptFunction1 *pOrigFunc, AptCIH *pCurCIH);

    virtual ~AptScriptFunction1();

    const AptAction_DefineFunction *mpFunction;
};

/// Function from a DefineFunction2 action (52 bytes, AptVFT_ScriptFunction2): arguments and
/// this/super/_root/... can be preloaded into registers of a frame of the shared register block.
class AptScriptFunction2 : public AptScriptFunctionBase
{
public:
    /**
      \brief Allocates a function from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A022B0
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a function to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A174E8
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptScriptFunction2(AptScriptFunctionBase *pCreatorFunction, const AptAction_DefineFunction2 *_pFunction, AptCIH *pCurCIH);

    // 0x83A17488
    virtual const char *GetName() const
    {
        return mpFunction->szName;
    }

    // 0x83A17498
    virtual unsigned int GetNumArguments()
    {
        return mpFunction->nParams;
    }

    // 0x83A174A8
    virtual const unsigned char *GetByteCodeBase()
    {
        return (const unsigned char *)(mpFunction + 1); // the byte code follows the definition
    }

    // 0x83A174B8
    virtual unsigned int GetByteCodeSize()
    {
        return mpFunction->nCodeSize;
    }

    // 0x83A174C8
    virtual AptConstantPool GetConstantPool()
    {
        return mpFunction->constantPool;
    }

    /**
      \brief Stores an argument in its register, or as a local variable if it has none.
      \param pValue  The argument.
      \param nIndex  The parameter's index.
    */
    // 0x83A1D4B8
    virtual void SetArgument(AptValue *pValue, int nIndex)
    {
        if (mpFunction->aszParams[nIndex].nRegister != 0)
        {
            SetRegisterValue(mpFunction->aszParams[nIndex].nRegister, pValue);
        }
        else
        {
            if (!spFrameStack)
            {
                CreateFrameStack();
            }

            EAStringC sName(mpFunction->aszParams[nIndex].szParamName);
            spFrameStack->SetInLocalScope(&sName, pValue);
        }
    }

    virtual void SetupBeforeExecution(AptScriptFunctionState *pState, AptValue *pContext, AptValue *pOverrideThis, AptValue *pOverrideSuper);
    virtual void CleanupAfterExecution(AptScriptFunctionState *pState);

    /// \return  A copy of this function bound to \a pCurCIH.
    // 0x83A31D68
    virtual AptScriptFunctionBase *Duplicate(AptCIH *pCurCIH)
    {
        return new AptScriptFunction2(this, pCurCIH);
    }

protected:
    AptScriptFunction2(AptScriptFunction2 *pOrigFunc, AptCIH *pCurCIH);

    virtual ~AptScriptFunction2();

    const AptAction_DefineFunction2 *mpFunction;
};

/// A block of byte code (clip events, frame actions) run like a function so that it has local
/// variables (68 bytes, AptVFT_ScriptFunctionByteCodeBlock); takes no arguments.
class AptScriptFunctionByteCodeBlock : public AptScriptFunctionBase
{
public:
    /**
      \brief Allocates a block from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A022C0
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a block to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A17678
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptScriptFunctionByteCodeBlock(const unsigned char *pBytecodeBase, int blockSize, AptConstantPool constantPool,
                                   const char *pName, AptCIH *pCurCIH, AptScriptFunctionBase *pCreatorFunction = NULL);

    // 0x83A175D0
    virtual const char *GetName() const
    {
        return mpName;
    }

    // 0x83A175D8
    virtual unsigned int GetNumArguments()
    {
        return 0;
    }

    // 0x83A175E0
    virtual const unsigned char *GetByteCodeBase()
    {
        return mpByteCodeBase;
    }

    // 0x83A175E8
    virtual unsigned int GetByteCodeSize()
    {
        return mnByteCodeSize;
    }

    // 0x83A175F0
    virtual AptConstantPool GetConstantPool()
    {
        return mConstantPool;
    }

    /// A byte code block takes no arguments: asserts.
    // 0x83A17608
    virtual void SetArgument(AptValue *pValue, int nIndex)
    {
#line 453
        APT_ASSERT(false);
        return;
    }

    /// A byte code block cannot be reached from script, so it is never duplicated: asserts.
    // 0x83A17630
    virtual AptScriptFunctionBase *Duplicate(AptCIH *pCurCIH)
    {
#line 461
        APT_ASSERT(false);
        return NULL;
    }

protected:
    const unsigned char *mpByteCodeBase;
    const int mnByteCodeSize;
    const char *mpName;
    AptConstantPool mConstantPool;

    // 0x83A1D550
    virtual ~AptScriptFunctionByteCodeBlock()
    {
    }
};

#endif // APTOBJECT_APTSCRIPTFUNCTION_H
