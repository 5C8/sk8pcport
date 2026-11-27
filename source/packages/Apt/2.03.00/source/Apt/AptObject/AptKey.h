// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptKey: the ActionScript Key object (keyboard and controller state, key listeners).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptobject\aptkey.h) and the Apt 3.02.02 AptKey.h.

#ifndef APTOBJECT_APTKEY_H
#define APTOBJECT_APTKEY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// The global Key object (32 bytes, AptVFT_Key; gpGlobalKeyObject, a GC root): isDown, getCode,
/// the controller and analog stick queries and the key listeners.
class AptKey : public AptObject
{
public:
    /**
      \brief Allocates the key object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02E58
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns the key object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A15E98
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes the key object; it is a global object, so it is a GC root.
    // 0x83A15DB8
    AptKey()
        : AptObject(AptVFT_Key, APT_OBJECTHASHSIZE)
    {
        setGCRoot(1);
    }

    // 0x839FCC18
    static AptValue *sMethod_isDown(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_isDown;
    // 0x839F30E0
    static AptValue *sMethod_isToggled(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_isToggled;
    // 0x83A093F8
    static AptValue *sMethod_getCode(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getCode;
    // 0x83A094A8
    static AptValue *sMethod_getController(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getController;
    // 0x839FCCC8
    static AptValue *sMethod_addListener(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_addListener;
    // 0x839FCDA8
    static AptValue *sMethod_removeListener(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_removeListener;
    // 0x83A21178
    static AptValue *sMethod_getAnalogStickInfo(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getAnalogStickInfo;
    // 0x83A21330
    static AptValue *sMethod_getAnalogTriggerInfo(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getAnalogTriggerInfo;
    // 0x83A09468
    static AptValue *sMethod_getAscii(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getAscii;

    // 0x839E5910
    static void CleanNativeFunctions();

    // 0x83A23EC8
    virtual AptValue *objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const;

protected:
    // 0x83A15F00
    virtual ~AptKey()
    {
    }
};

#endif // APTOBJECT_APTKEY_H
