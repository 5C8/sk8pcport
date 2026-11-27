// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptBoolean: the boolean value of the Apt (Flash) interpreter; only two instances exist.

#ifndef APTVALUE_APTBOOLEAN_H
#define APTVALUE_APTBOOLEAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL, acosf, asinf, atan2f, atanf, ceilf, ...
#include "AptValue/AptValue.h"  // APT_ASSERT, AptValueNoGC
#include "aptinputkeycode.h"  // AptInputType, AptInputType_ASCII126, AptInputType_ASCII32, AptInputType_LeftAnalogStick, AptInputType_RightAnalogStick
#include "aptdefine.h"
#include "DogmaAllocator.h"

/// Boolean value of the Apt interpreter (12 bytes), not garbage collected. Only two instances exist, spBooleanFalse and
/// spBooleanTrue: Initialize allocates them from the non-GC pool, Create returns the one for the value, Shutdown deletes
/// them; AddRef and Release do nothing.
class AptBoolean : public AptValueNoGC
{
    bool mbValue;
    static AptBoolean *spBooleanFalse;
    static AptBoolean *spBooleanTrue;

public:
    // 0x83A01AD8: from the non-GC pool
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    // 0x83A01BD8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    bool GetBool() const;

    static AptBoolean *Create(const bool bValue);

private:
    /**
      \brief Makes one of the two booleans: defined, with the maximum reference count, so it is never
      deleted by a release.
      \param bVal  The value.
    */
    // 0x83A01AE8
    AptBoolean(bool bVal)
        : AptValueNoGC(AptVFT_Boolean)
    {
        mbValue = bVal;
        setIsDefined(1);
        setRefCount(MAX_REFCOUNT);
    }

protected:
    AptBoolean();

    // Public in the library (the binary's symbols), protected for the game.
APT_ACCESS_INTERNAL:
    static void Initialize();

    static void Shutdown();

    /// Does nothing: the two booleans are shared and never deleted by reference counting.
    // 0x83A01B80
    virtual void AddRef()
    {
    }

    // 0x83A01B88
    virtual void Release()
    {
    }

protected:
    // 0x83A01B90
    virtual ~AptBoolean()
    {
    }
};

#endif // APTVALUE_APTBOOLEAN_H
