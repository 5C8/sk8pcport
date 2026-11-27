// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptNativeFunction: a script function object implemented by a C++ function.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01) and the Apt 3.02.02 AptNativeFunction.h.

#ifndef APTOBJECT_APTNATIVEFUNCTION_H
#define APTOBJECT_APTNATIVEFUNCTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// A native function: called with the context object ("this") and the number of parameters on
/// the action interpreter's stack, returns the result value.
typedef AptValue *(*AptNativeFunctionPointer)(AptValue *pThis, int nParams);

/// Script function object calling a C++ function (36 bytes, AptVFT_NativeFunction, garbage
/// collected): the built-in methods (psMethod_*) and the functions extension objects register.
class AptNativeFunction : public AptObject
{
public:
    AptValue *(*pFunc)(AptValue *, int);

    /**
      \brief Allocates a function object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02208
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a function object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A15650
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /**
      \brief Makes a function object calling \a _pFunc.
      \param _pFunc  The C++ function.
    */
    // 0x83A155C0
    AptNativeFunction(AptValue *(*_pFunc)(AptValue *, int))
        : AptObject(AptVFT_NativeFunction),
          pFunc(_pFunc)
    {
        // Native functions do not need to go on the deferred release vector.
        SetAllowDelayedDeletion(false);
    }

protected:
    // 0x83A156B8
    virtual ~AptNativeFunction()
    {
    }
};

#endif // APTOBJECT_APTNATIVEFUNCTION_H
