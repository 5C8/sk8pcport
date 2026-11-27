// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptFloat: the pooled floating-point value of the Apt (Flash) interpreter.

#ifndef APTVALUE_APTFLOAT_H
#define APTVALUE_APTFLOAT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"  // AptValueNoGC
#include "aptdefine.h"

/// Floating-point value of the Apt interpreter (12 bytes), not garbage collected. Instances are recycled through a
/// free list: Create pops spFirstFree (asserting the recycled value is an AptVFT_Float with no references) or
/// allocates from the non-GC pool, DeleteThis, ForceDelete and Destroy push an instance back (the value storage then
/// holds the link to the next free instance, mpNextFree), ClearPool destroys the list.
class AptFloat : public AptValueNoGC
{
    union
    {
        float mfValue;
        AptFloat *mpNextFree;
    };
    static AptFloat *spFirstFree;

public:
    /**
      \brief Allocates an instance from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A01CD8
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns an instance to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A01E10
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int size);

    static void operator delete[](void *p);

    /// \return  The value.
    // 0x839E46B0
    float GetFloat() const
    {
        return mfValue;
    }

    static AptFloat *Create(const float fValue);

APT_ACCESS_INTERNAL:
    static void ClearPool();

    /// Returns the value to the free list.
    // 0x83A01DE0
    virtual void DeleteThis()
    {
        Destroy();
    }

    /// Returns the value to the free list.
    // 0x83A01DF8
    virtual void ForceDelete()
    {
        Destroy();
    }

    void Destroy();

protected:
    /// Destroyed only through ClearPool.
    // 0x83A01D98
    virtual ~AptFloat()
    {
    }

private:
    /**
      \brief Makes a defined float value.
      \param fValue  The value.
    */
    // 0x83A01CE8
    explicit AptFloat(const float fValue)
        : AptValueNoGC(AptVFT_Float),
          mfValue(fValue)
    {
    }

    AptFloat();
};

#endif // APTVALUE_APTFLOAT_H
