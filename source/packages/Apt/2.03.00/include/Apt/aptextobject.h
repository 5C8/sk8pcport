// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptExtObject: the base class of the C++ extension objects of the Apt (Flash) interpreter.

#ifndef APTEXTOBJECT_H
#define APTEXTOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"  // AptValueGC
#include "AptValueGCAllocator.h"  // AptValueGC_PoolManager
#include "aptinputkeycode.h"  // AptInputType

class AptValue;
class EAStringC;

/// The garbage collector's pool manager (defined with the Apt globals; declared in AptDefine.h in later Apt versions).
extern AptValueGC_PoolManager *gpGCPoolManager;

/// Base of the extension objects a game gives Apt (16 bytes, garbage collected): an object ActionScript sees under
/// GetName(), whose members (mpNativeHash) Initialize fills, mostly with C++ functions through SetFunction.
class AptExtObject : public AptValueGC
{
    AptNativeHash *mpNativeHash;
    unsigned int mnObjectSize;

public:
    static void *operator new(unsigned int);

    // 0x83831098
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptExtObject(const int);

    virtual ~AptExtObject();

    AptValue *Lookup(const EAStringC *const) const;

    void Set(const EAStringC *const, AptValue *const);

    virtual const char *GetName() = 0;

    virtual void Initialize() = 0;

    virtual AptValue *objectMemberLookup(AptValue *const, const EAStringC *const) const;

    virtual bool objectMemberSet(AptValue *const, const EAStringC *const, AptValue *const);

    // 0x83831018
    virtual bool IsGarbageCollected() const
    {
        return true;
    }

    virtual AptNativeHash *GetNativeHashVirtual();

    virtual bool ContainsNativeHashVirtual() const;

    virtual void RegisterReferences();

    virtual void DestroyGCPointers();

    /// \return  The size of the extension object in bytes (as the derived class passed it).
    // 0x839E9B40
    unsigned int GetSize() const
    {
        return mnObjectSize;
    }

protected:
    void SetFunction(const char *, AptNativeFunction *);

    static AptValue *GetUndefinedValue();

    static AptValue *GetParam(const int);

    static AptValue *CreateNewAptObject(const int);

    static AptValue *CreateNewAptObject();

    static AptNativeFunction *CreateNewAptFunction(void *);

    static AptValue *GetVariable(AptValue *, const EAStringC *const);

    static bool SetVariable(AptValue *, const EAStringC *const, AptValue *const);
};

#endif // APTEXTOBJECT_H
