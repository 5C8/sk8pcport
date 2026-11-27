// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueGC_PoolManager: the DOGMA pool manager of Apt's garbage-collected values, able to walk
/// its pools block by block to find every allocated value.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 1 PDB
/// types (moved here from the former global PDB type header), the Skate 2 PDB (Apt 2.07.01 aptvaluegcallocator.h) and
/// the Apt 3.02.02 AptValueGCAllocator.h. The asserts sit on the lines the binary passes (#line).
///
/// A free block keeps its size in the word that holds an allocated AptValue's flags, and both
/// reserve the same bit to say "allocated", so a walk can tell allocated values from free blocks
/// and step to the next block.

#ifndef APT_APTVALUEGCALLOCATOR_H
#define APT_APTVALUEGCALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "DogmaAllocator.h"
#include "aptinputkeycode.h"  // AptInputType, AptInputType_LeftAnalogStick, AptInputType_PadL, AptInputType_PadR, AptInputType_RightAnalogStick
#include "AptValue/AptValue.h"

class AptValueGC;

/// Pool manager of garbage-collected values (60 bytes): StaticInitialize must run first, it sets
/// the offsets of the next pointer and size in free blocks and the size range from AptValueGC.
class AptValueGC_PoolManager : public DOGMA_PoolManager
{
protected:
    static unsigned char snOffsetToStoreNext;
    static unsigned char snOffsetToStoreSize;
    static unsigned char snMinAllocation;
    static unsigned int snMaxAllocation;

public:
    /**
      \brief Allocates the manager from the game's allocator.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x839E2E80
    static void *operator new(unsigned int size)
    {
        return gAptFuncs.pfnMemAlloc(size);
    }

    /**
      \brief Returns the manager to the game's allocator.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x839E2E90
    static void operator delete(void *p, unsigned int size)
    {
        gAptFuncs.pfnMemFreeSize(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /**
      \brief Makes the manager with the value-sized configuration from StaticInitialize (free
      block sizes stored, outside allocations tracked).
      \param mainPoolSizeBytes      Size of the main pool.
      \param overflowPoolSizeBytes  Size of each overflow pool.
    */
    // 0x839F2C00
    AptValueGC_PoolManager(unsigned int mainPoolSizeBytes, unsigned int overflowPoolSizeBytes)
        : DOGMA_PoolManager(mainPoolSizeBytes, overflowPoolSizeBytes, snMinAllocation, snMaxAllocation,
                            snOffsetToStoreNext, true, snOffsetToStoreSize, true)
    {
    }

    AptValueGC *AllocateAptValueGC(unsigned int);

    void DeallocateAptValueGC(AptValueGC *, unsigned int);

    AptValue *GetNextAptValue(const AptValue *);

    AptValue *GetFirstAptValue();

    void VerifyList();

    AptValue **GetAllAllocatedAptValues();

    void ReleaseAllocatedAptValuesArray(AptValue **, int);

    static void StaticInitialize();
};

/// A block of a GC pool seen as a free block (12 bytes): the allocated bit and the size share a
/// word with the next pointer either after it (Type1, size word at offset 4) or before it (Type2,
/// size word at offset 0), whichever matches the AptValue flag word.
struct _AptValueGC_MemItem
{
    union
    {
        struct
        {
            _AptValueGC_MemItem *pNextItem;
            unsigned int bIsAllocated : 1;
            unsigned int nSize : 31;
            _AptValueGC_MemItem *pPrevItem;
        } Type1;
        struct
        {
            unsigned int bIsAllocated : 1;
            unsigned int nSize : 31;
            _AptValueGC_MemItem *pNextItem;
            _AptValueGC_MemItem *pPrevItem;
        } Type2;
    };

    /**
      \brief Reads the allocated bit (shared with AptValue).
      \param nSizeOffset  Offset of the size word in the block: sizeof(void *) or 0.
      \return             true if the block is allocated.
    */
    // 0x839E2EA8
    bool IsAllocated(unsigned int nSizeOffset)
    {
        if (nSizeOffset == sizeof(void *))
        {
            return Type1.bIsAllocated ? true : false;
        }
        else if (nSizeOffset == 0)
        {
            return Type2.bIsAllocated ? true : false;
        }
        else
        {
#line 244
            APT_ASSERT(false);
            return false;
        }
    }

    /**
      \brief Sets the allocated bit.
      \param nSizeOffset  Offset of the size word in the block: sizeof(void *) or 0.
      \param newValue     true = allocated.
    */
    // 0x839E2F30
    void SetIsAllocated(unsigned int nSizeOffset, bool newValue)
    {
        if (nSizeOffset == sizeof(void *))
        {
            Type1.bIsAllocated = (unsigned int)(newValue ? 1 : 0);
        }
        else if (nSizeOffset == 0)
        {
            Type2.bIsAllocated = (unsigned int)(newValue ? 1 : 0);
        }
        else
        {
#line 281
            APT_ASSERT(false);
        }
    }

    /**
      \brief Reads the size of a free block (the block must be free).
      \param nSizeOffset  Offset of the size word in the block: sizeof(void *) or 0.
      \return             The block's size in bytes.
    */
    // 0x839E2FB0
    unsigned int GetSize(unsigned int nSizeOffset)
    {
#line 307
        APT_ASSERT(!IsAllocated(nSizeOffset));
        // DOGMA stores the size as a plain word. The Xbox compiler allocates bit-fields from the top
        // bit, so nSize is the word's low 31 bits: no shift. Compilers that allocate from the low
        // bit (the PC, and 3.02.02 on little-endian systems) put bIsAllocated in bit 0 and nSize in
        // bits 1-31, so the field is the size shifted down by one (sizes are multiples of 4, so bit 0
        // of a free block's size word is 0 = free either way).
#if defined(EA_PLATFORM_XENON)
        if (nSizeOffset == sizeof(void *))
        {
            return Type1.nSize;
        }
        else if (nSizeOffset == 0)
        {
            return Type2.nSize;
        }
#else
        if (nSizeOffset == sizeof(void *))
        {
            return Type1.nSize << 1;
        }
        else if (nSizeOffset == 0)
        {
            return Type2.nSize << 1;
        }
#endif
        else
        {
#line 329
            APT_ASSERT(false);
            return 0;
        }
    }
};

typedef struct _AptValueGC_MemItem AptValueGC_MemItem;

#endif // APT_APTVALUEGCALLOCATOR_H
