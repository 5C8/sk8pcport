// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptStringObject: the object wrapper of a string value (new String(...)).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptobject\aptstringobject.h) and the Apt 3.02.02 AptStringObject.h.

#ifndef APTOBJECT_APTSTRINGOBJECT_H
#define APTOBJECT_APTSTRINGOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"
#include "AptValue/aptstring.h"
#include "AptObject/AptObject.h"

/// String object (36 bytes, AptVFT_StringObject): an object holding a reference to a string
/// value; its members forward to the string's methods.
class AptStringObject : public AptObject
{
public:
    /**
      \brief Allocates a string object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02E88
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a string object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A16428
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes a string object referencing \a pString.
    // 0x83A16358
    AptStringObject(AptString *pString)
        : AptObject(AptVFT_StringObject),
          mpStringObject(NULL)
    {
        setString(pString);
    }

    // 0x83A16F40
    virtual ~AptStringObject();

    // 0x839E5AF8
    void setString(AptString *pString);

    // 0x839FCE70
    virtual AptValue *objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const;

    AptString *mpStringObject;
};

#endif // APTOBJECT_APTSTRINGOBJECT_H
