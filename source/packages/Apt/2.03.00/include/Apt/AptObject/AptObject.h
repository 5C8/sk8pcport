// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptObject: ActionScript's "Object", the base of most classes Apt can instantiate as objects,
/// with AptValueWithHash (a garbage-collected value with a member hash) and AptPrototype (the
/// prototype objects that implement ActionScript classes).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, include\apt\aptobject\aptobject.h) and the Apt 3.02.02 AptObject.h.
///
/// Members are looked up in the object's own hash, then along its __proto__ chain (the
/// prototypes of its class and its super classes); a prototype's __constructor__ is the super
/// class's constructor function (what super() calls).

#ifndef APTOBJECT_APTOBJECT_H
#define APTOBJECT_APTOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"
#include "aptnativehash.h"

/// Initial size of an object's member hash table.
#define APT_OBJECTHASHSIZE 8

/// Garbage-collected value with a member hash (28 bytes): the base of objects and prototypes,
/// implementing the hash functions they share.
class AptValueWithHash : public AptValueGC
{
protected:
    AptNativeHash mNativeHash;

public:
    /**
      \brief Makes the value with an empty member hash.
      \param eType      The value's type.
      \param nHashSize  The initial size of the hash table.
    */
    // 0x83A15208
    AptValueWithHash(AptVirtualFunctionTable_Indices eType, int nHashSize)
        : AptValueGC(eType),
          mNativeHash(nHashSize)
    {
    }

    virtual AptNativeHash *GetNativeHashVirtual();

    virtual bool ContainsNativeHashVirtual() const;

    virtual void RegisterReferences();

    virtual void DestroyGCPointers();

    AptValue *Lookup(const EAStringC *const) const;

    void Set(const EAStringC *const, AptValue *const);
};

/// Prototype object (32 bytes, AptVFT_Prototype): the implementation of an ActionScript class;
/// prototypes are chained through __proto__ into class hierarchies, and mp__constructor__ is the
/// super class's constructor.
class AptPrototype : public AptValueWithHash
{
    AptValue *mp__constructor__;

public:
    /**
      \brief Allocates a prototype from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A021D8
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a prototype to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A15368
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes an empty prototype with no super constructor; prototypes are never deleted late
    /// (no delayed deletion).
    // 0x83A152F0
    AptPrototype()
        : AptValueWithHash(AptVFT_Prototype, APT_OBJECTHASHSIZE),
          mp__constructor__(NULL)
    {
        SetAllowDelayedDeletion(false);
    }

    virtual void DestroyGCPointers();

    virtual void RegisterReferences();

    virtual AptValue *objectMemberLookup(AptValue *const, const EAStringC *const) const;

    virtual bool objectMemberSet(AptValue *const, const EAStringC *const, AptValue *const);

    /// \return  The super class's constructor (__constructor__).
    // 0x839E47A0
    AptValue *GetSuperConstructor() const
    {
        return mp__constructor__;
    }

    void SetSuperConstructor(AptValue *);

protected:
    // 0x83A153D0
    virtual ~AptPrototype()
    {
    }
};

/// The basic dynamic script object (32 bytes): its members in the hash, plus the number of
/// interfaces it implements (kept as an array in the hash) and two flags.
class AptObject : public AptValueWithHash
{
protected:
    unsigned int mnImplementedObjects : 8;
    unsigned int mbHasClass : 1;
    unsigned int mbIsInMainInst : 1;

public:
    /**
      \brief Allocates an object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A021E8
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns an object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A154E8
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /**
      \brief Makes an empty object.
      \param eType  The value's type (AptVFT_Object, or the type of a derived class).
      \param nSize  The initial size of the member hash table.
    */
    // 0x83A15440
    AptObject(AptVirtualFunctionTable_Indices eType, int nSize = APT_OBJECTHASHSIZE)
        : AptValueWithHash(eType, nSize),
          mnImplementedObjects(0),
          mbHasClass(0),
          mbIsInMainInst(0)
    {
    }

    // 0x83A154B8
    virtual void SetHasClass(int bHasClass)
    {
        mbHasClass = bHasClass ? 1u : 0u;
    }

    // 0x83A154D8
    virtual bool GetHasClass() const
    {
        return mbHasClass != 0u;
    }

    // 0x839E47A8
    void setInMainInst(int bInMainInst)
    {
        mbIsInMainInst = bInMainInst ? 1u : 0u;
    }

    // 0x839E47C8
    int getInMainInst() const
    {
        return (int)mbIsInMainInst;
    }

    virtual AptValue *objectMemberLookup(AptValue *const, const EAStringC *const) const;

    virtual void RegisterReferences();

    virtual void DestroyGCPointers();

    void Set__Proto__(AptValue *const);

    void SetPrototype(AptValue *const);

    void SetImplementedObjects(AptArray *, int);

    AptArray *GetImplementedObjects(int *) const;

    bool DoesImplementObject(AptValue *) const;

protected:
    // 0x83A15550
    virtual ~AptObject()
    {
    }
};

#endif // APTOBJECT_APTOBJECT_H
