// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptLookup: the constant-pool index values of the action interpreter, one shared array of them.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptvalue\aptlookup.h) and the Apt 3.02.02 AptLookup.h.

#ifndef APTVALUE_APTLOOKUP_H
#define APTVALUE_APTLOOKUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"

/// Lookup value (12 bytes, AptVFT_Lookup): an index into the constant pool of the running action
/// block. Initialize allocates one per index (AptInitParmsT::iLookupArraySize) and Create hands
/// them out; they are shared, so AddRef and Release do nothing.
class AptLookup : public AptValueNoGC
{
public:
    /**
      \brief Allocates a lookup value from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a lookup value to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A02038
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    /// Allocates the shared array (its size is stored in front of it).
    // 0x83A08738
    static void *operator new[](unsigned int size)
    {
        return AptNonGCAllocSaveSize(size);
    }

    /// Frees the shared array.
    // 0x83A08778
    static void operator delete[](void *p)
    {
        AptValueNoGC::VerifyAptValueNoGC();
        AptNonGCFreeSavedSize(p);
    }

    int nLookup;

    // 0x839E8688
    static AptLookup *Create(int nVal);

    // 0x83A0A070
    static void Initialize();

    // 0x839F4590
    static void Shutdown();

    /// Does nothing (the lookup values are shared).
    // 0x83A02150
    virtual void AddRef()
    {
    }

    /// Does nothing (the lookup values are shared).
    // 0x83A02158
    virtual void Release()
    {
    }

    static AptLookup *s_LookupArray;
    static int s_nMaxLookups;

private:
    // 0x839E4700
    virtual ~AptLookup()
    {
    }

    // 0x83A020A0
    AptLookup()
        : AptValueNoGC(AptVFT_Lookup),
          nLookup(0)
    {
        setIsDefined(1);
        setRefCount(MAX_REFCOUNT);
    }
};

#endif // APTVALUE_APTLOOKUP_H
