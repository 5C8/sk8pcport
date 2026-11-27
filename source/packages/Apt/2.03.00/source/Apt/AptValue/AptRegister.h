// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRegister: the register number values of the action interpreter, one shared array of them.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptvalue\aptregister.h) and the Apt 3.02.02 AptRegister.h.

#ifndef APTVALUE_APTREGISTER_H
#define APTVALUE_APTREGISTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"

/// Register value (12 bytes, AptVFT_Register): the number of an interpreter register.
/// Initialize allocates one per register (AptInitParmsT::iRegArraySize) and Create hands them
/// out; they are shared, so AddRef and Release do nothing.
class AptRegister : public AptValueNoGC
{
public:
    /**
      \brief Allocates a register value from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a register value to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A01F10
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    /// Allocates the shared array (its size is stored in front of it).
    // 0x83A08690
    static void *operator new[](unsigned int size)
    {
        return AptNonGCAllocSaveSize(size);
    }

    /// Frees the shared array.
    // 0x83A086D0
    static void operator delete[](void *p)
    {
        AptValueNoGC::VerifyAptValueNoGC();
        AptNonGCFreeSavedSize(p);
    }

    int nVal;

    // 0x839E8710
    static AptRegister *Create(int nVal);

    // 0x83A0A2B0
    static void Initialize();

    // 0x839F4648
    static void Shutdown();

    /// Does nothing (the register values are shared).
    // 0x83A02028
    virtual void AddRef()
    {
    }

    /// Does nothing (the register values are shared).
    // 0x83A02030
    virtual void Release()
    {
    }

    static AptRegister *s_RegisterArray;
    static int s_nMaxRegisters;

protected:
    // 0x839E46B8
    virtual ~AptRegister()
    {
    }

    // 0x83A01F78
    AptRegister()
        : AptValueNoGC(AptVFT_Register),
          nVal(0)
    {
        setIsDefined(1);
        setRefCount(MAX_REFCOUNT);
    }
};

#endif // APTVALUE_APTREGISTER_H
