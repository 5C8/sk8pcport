// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptGlobalExtensionObject: the object holding the game's global extension values.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptobject\aptglobalextensionobject.h) and the Apt 3.02.02
/// AptGlobalExtensionObject.h.

#ifndef APTOBJECT_APTGLOBALEXTENSIONOBJECT_H
#define APTOBJECT_APTGLOBALEXTENSIONOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// The global extension object (32 bytes, AptVFT_GlobalExtension; gpGlobalExtensionObject, a GC
/// root): the names the game registers as globals for its movies (Set, UnSet, Lookup).
class AptGlobalExtensionObject : public AptObject
{
public:
    /**
      \brief Allocates the extension object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A029C8
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns the extension object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A15B28
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes the extension object; it is a GC root.
    // 0x83A15A48
    AptGlobalExtensionObject()
        : AptObject(AptVFT_GlobalExtension, APT_OBJECTHASHSIZE)
    {
        setGCRoot(1);
    }

    // 0x83A1D5C0
    void Set(const EAStringC *const pKey, AptValue *const pValue);

    // 0x83A10CD0
    void UnSet(const EAStringC *const pKey);

    // 0x839FCB70
    AptValue *Lookup(const EAStringC *const pKey);

protected:
    // 0x83A15B90
    virtual ~AptGlobalExtensionObject()
    {
    }
};

/// The global extension object (created by AptValueInitialize).
extern AptGlobalExtensionObject *gpGlobalExtensionObject;

#endif // APTOBJECT_APTGLOBALEXTENSIONOBJECT_H
