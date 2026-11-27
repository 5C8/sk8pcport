// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptGlobal: the ActionScript _global object.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptobject\aptglobalobject.h) and the Apt 3.02.02 AptGlobalObject.h.

#ifndef APTOBJECT_APTGLOBALOBJECT_H
#define APTOBJECT_APTGLOBALOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// The initial size of _global's member hash table.
#define APTGLOBAL_OBJECTHASHSIZE 11

/// The _global object (32 bytes, AptVFT_Global; gpGlobalGlobalObject, a GC root): holds the
/// built-in classes and global functions; Lookup and Set access its members directly.
class AptGlobal : public AptObject
{
public:
    /**
      \brief Allocates the global object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A029D8
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns the global object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A15CE0
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes the global object; it is a GC root.
    // 0x83A15C00
    AptGlobal()
        : AptObject(AptVFT_Global, APTGLOBAL_OBJECTHASHSIZE)
    {
        setGCRoot(1);
    }

    // 0x839FCB80
    virtual AptValue *objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const;

    // 0x83A1D5D0
    virtual bool objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue);

    // 0x839FCB78
    AptValue *Lookup(const EAStringC *const pKey) const;

    // 0x83A1D5C8
    void Set(const EAStringC *const pKey, AptValue *const pValue);

protected:
    // 0x83A15D48
    virtual ~AptGlobal()
    {
    }
};

#endif // APTOBJECT_APTGLOBALOBJECT_H
