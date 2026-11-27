// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptError: the ActionScript Error class.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptobject\apterror.h) and the Apt 3.02.02 AptError.h.

#ifndef APTOBJECT_APTERROR_H
#define APTOBJECT_APTERROR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// Error object (40 bytes, AptVFT_Error): the message and name properties (both "Error" by
/// default) and toString.
class AptError : public AptObject
{
public:
    /**
      \brief Allocates an error object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02E78
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns an error object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A16208
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    EAStringC msMessage;
    EAStringC msName;

    // 0x83A16128
    AptError()
        : AptObject(AptVFT_Error),
          msMessage("Error"),
          msName("Error")
    {
    }

    // 0x83A16270
    AptError(EAStringC sMessage)
        : AptObject(AptVFT_Error),
          msMessage(sMessage),
          msName("Error")
    {
    }

    // 0x83A24888
    static AptValue *sMethod_toString(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_toString;

    // 0x83A27E48
    virtual AptValue *objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const;

    // 0x83A24758
    virtual bool objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue);

    // 0x839E5AA8
    static void CleanNativeFunctions();

protected:
    // 0x83A16EE8
    virtual ~AptError();
};

#endif // APTOBJECT_APTERROR_H
