// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptInteger: the pooled integer value of the Apt (Flash) interpreter.
/// Apt.lib shipped without debug info: the inline bodies were rebuilt from the binary (names of locals are
/// reconstructions; the Apt 3.02.02 AptInteger.h is the model).

#ifndef APTVALUE_APTINTEGER_H
#define APTVALUE_APTINTEGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"  // AptValueNoGC
#include "aptdefine.h"

/// Integer value of the Apt interpreter (12 bytes), not garbage collected. Instances are recycled through a free list:
/// Create pops spFirstFree or allocates from the non-GC pool, DeleteThis, ForceDelete and Destroy push an instance
/// back (the value storage then holds the link to the next free instance, mpNextFree), ClearPool destroys the list.
class AptInteger : public AptValueNoGC
{
    union
    {
        int mnValue;
        AptInteger *mpNextFree;
    };
    static AptInteger *spFirstFree;

public:
    /**
      \brief Allocates an instance from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A018C0
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns an instance to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A019D8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int size);

    static void operator delete[](void *p);

    /// \return  The value.
    // 0x839E46A8
    int GetInt() const
    {
        return mnValue;
    }

    static AptInteger *Create(const int nValue);

APT_ACCESS_INTERNAL:
    static void ClearPool();

    /// Returns the value to the free list.
    // 0x83A019A8
    virtual void DeleteThis()
    {
        Destroy();
    }

    /// Returns the value to the free list.
    // 0x83A019C0
    virtual void ForceDelete()
    {
        Destroy();
    }

    void Destroy();

protected:
    /// Destroyed only through ClearPool.
    // 0x83A01960
    virtual ~AptInteger()
    {
    }

private:
    /**
      \brief Makes a defined integer value.
      \param nValue  The value.
    */
    // 0x83A018D0
    explicit AptInteger(const int nValue)
        : AptValueNoGC(AptVFT_Integer),
          mnValue(nValue)
    {
    }

    AptInteger();
};

#endif // APTVALUE_APTINTEGER_H
