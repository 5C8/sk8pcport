// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptFrameStack: the local variable scope of a running script function, chained to the scope of
/// the function that created it.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptvalue\aptframestack.h) and the Apt 3.02.02 AptFrameStack.h. Only the
/// members the binary has are declared (3.02.02's Set, Lookup, ClearScope and GetHashSize are not
/// in it).

#ifndef APTVALUE_APTFRAMESTACK_H
#define APTVALUE_APTFRAMESTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_AptValue.h"
#include "AptObject/AptObject.h"

/// Initial hash size of a frame stack whose function has no size from an earlier call.
#define FRAME_STACK_DEFAULT_HASH_SIZE 4

/// Local variable scope (32 bytes, AptVFT_FrameStack): an AptValueWithHash holding a function
/// call's local variables, with the scope it chains up to (the creating function's).
class AptFrameStack : public AptValueWithHash
{
public:
    /**
      \brief Allocates a frame stack from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02218
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a frame stack to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A15850
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /**
      \brief Makes an empty scope of the default hash size.
      \param pParentScope  The scope to chain up to (referenced), or NULL.
    */
    // 0x83A15728
    explicit AptFrameStack(AptFrameStack *pParentScope)
        : AptValueWithHash(AptVFT_FrameStack, FRAME_STACK_DEFAULT_HASH_SIZE),
          mpParentScope(pParentScope)
    {
        if (mpParentScope)
            mpParentScope->AddRef();
    }

    /**
      \brief Makes an empty scope with a hash of the given size.
      \param pParentScope  The scope to chain up to (referenced), or NULL.
      \param nHashSize     Initial hash size (the function's scope size on its last call).
    */
    // 0x83A158B8
    explicit AptFrameStack(AptFrameStack *pParentScope, int nHashSize)
        : AptValueWithHash(AptVFT_FrameStack, nHashSize),
          mpParentScope(pParentScope)
    {
        if (mpParentScope)
            mpParentScope->AddRef();
    }

    /**
      \brief Checks whether this scope itself (not its parents) has a variable.
      \param pVarName  The variable's name.
      \return          true if the variable is defined here.
    */
    // 0x839FC748
    bool ExistsInLocalScope(EAStringC *pVarName)
    {
        return mNativeHash.Lookup(pVarName) != NULL;
    }

    /**
      \brief Sets a variable in this scope.
      \param pVarName  The variable's name.
      \param pValue    Its new value.
    */
    // 0x83A1D360
    void SetInLocalScope(EAStringC *pVarName, AptValue *pValue)
    {
        mNativeHash.Set(pVarName, pValue);
    }

    /**
      \brief Sets a variable in the nearest scope of the chain that has it.
      \param pVarName  The variable's name.
      \param pValue    Its new value.
      \return          true if a scope had the variable; false if none did (nothing is set).
    */
    // 0x83A1D368
    bool SetWhereExistsInScopeChain(EAStringC *pVarName, AptValue *pValue)
    {
        AptFrameStack *pF = this;
        while (pF)
        {
            if (pF->mNativeHash.Lookup(pVarName) != NULL)
            {
                pF->mNativeHash.Set(pVarName, pValue);
                return true;
            }
            pF = pF->mpParentScope;
        }

        return false;
    }

    /**
      \brief Looks a variable up along the scope chain.
      \param pVarName  The variable's name.
      \return          Its value in the nearest scope that has it, or NULL.
    */
    // 0x839FC778
    AptValue *GetInScopeChain(EAStringC *pVarName)
    {
        AptFrameStack *pF = this;

        while (pF)
        {
            AptValue *pValue = pF->mNativeHash.Lookup(pVarName);
            if (pValue != NULL)
            {
                return pValue;
            }
            pF = pF->mpParentScope;
        }

        return NULL;
    }

    /// Releases the parent scope, then the variables.
    // 0x83A15980
    virtual void DestroyGCPointers()
    {
        if (mpParentScope)
            mpParentScope->Release();
        AptValueWithHash::DestroyGCPointers();
    }

    /// Reports the parent scope and the variables to the reference registration callback.
    // 0x83A157F0
    virtual void RegisterReferences()
    {
        if (mpParentScope)
            AptValue::sReferenceRegistrationCb(this, (AptValue *&)mpParentScope, "ParentScope", APT_REFREG_IS_APTVALUE);
        AptValueWithHash::RegisterReferences();
    }

protected:
    // 0x83A159D8
    virtual ~AptFrameStack()
    {
    }

    AptFrameStack *mpParentScope;
};

#endif // APTVALUE_APTFRAMESTACK_H
