// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueGC_PoolManager: the DOGMA pool manager of the garbage-collected values. It marks
/// allocated blocks in the value's flag word, so the collector can walk every pool (allocated and
/// free blocks) and the outside allocations.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptValueGCAllocator.cpp is the model and gives the definition
/// order. The binary's asserts name this file "AptValueGCAllocator.cpp" without a path; the #line
/// directives give that name and the binary's lines. Version 2.03 differences from 3.02.02: block
/// sizes are not rounded with ToNextValidSize while walking, GetFirstAptValue does not return the
/// outside allocations, StaticInitialize has no size assert (AptDebugVersionString is in
/// AptVersion.cpp, strip98).

#include <stdio.h>
#include <stdlib.h>

#include "_Apt.h"
#include "DogmaAllocator.h"
#include "AptValueGCAllocator.h"

unsigned char AptValueGC_PoolManager::snOffsetToStoreNext;
unsigned char AptValueGC_PoolManager::snOffsetToStoreSize;
unsigned char AptValueGC_PoolManager::snMinAllocation;
unsigned int AptValueGC_PoolManager::snMaxAllocation;

/**
  \brief Allocates a value's block and marks it allocated (checking the shared flag bit is where
         the value's mbIsAllocated reads it).
  \param nAllocatedSize  The value's size.
  \return                The block.
*/
// 0x83A00920
AptValueGC *AptValueGC_PoolManager::AllocateAptValueGC(unsigned int nAllocatedSize)
{
    AptValueGC *pValue = (AptValueGC *)DOGMA_PoolManager::Allocate(nAllocatedSize);
    AptValueGC_MemItem *pItem = (AptValueGC_MemItem *)pValue;

    // toggle the shared bit and read it back as the value's flag
    pItem->SetIsAllocated(snOffsetToStoreSize, false);         // clear as a free item
#line 113 "AptValueGCAllocator.cpp"
    APT_ASSERT(pValue->mValueBitfield.mbIsAllocated == false);  // read as AptValue

    pItem->SetIsAllocated(snOffsetToStoreSize, true);          // set as an allocated item
#line 117 "AptValueGCAllocator.cpp"
    APT_ASSERT(pValue->mValueBitfield.mbIsAllocated == true);   // verify as AptValue

    return pValue;
}

/**
  \brief Frees a value's block (the size must be the value's).
  \param pNowFree        The value.
  \param nAllocatedSize  Its size.
*/
// 0x83A009C8
void AptValueGC_PoolManager::DeallocateAptValueGC(AptValueGC *pNowFree, unsigned int nAllocatedSize)
{
#line 149 "AptValueGCAllocator.cpp"
    APT_ASSERT(AptGetSizeOfAptValue(pNowFree) == nAllocatedSize && "MemFree was passed the wrong size for this object!");

    // The free block's size overwrites the allocated flag, so nothing is cleared afterwards.
    DOGMA_PoolManager::Deallocate(pNowFree, nAllocatedSize);
}

/**
  \brief The allocated value after another: the next allocated block of its pool or the
         following pools, then the outside allocations.
  \param pPrevious  The value.
  \return           The next value, or NULL.
*/
// 0x839FB588
AptValue *AptValueGC_PoolManager::GetNextAptValue(const AptValue *pPrevious)
{
    DOGMA_MemPool *pPool = mpFirstPool;

    // find the pool it is in
    do
    {
        if (pPool->PtrIsInThisPool(pPrevious))
            break;
    } while ((pPool = pPool->GetNextPool()) != NULL);

    if (pPool == NULL)
    {
        // not a pool block: an outside allocation
        return (AptValue *)GetNextOutsideAllocation(pPrevious);
    }
    else
    {
        // step past this block first
        AptValueGC_MemItem *pItem = (AptValueGC_MemItem *)pPrevious;
        unsigned int nItemSize;

        if (pItem->IsAllocated(snOffsetToStoreSize))
            nItemSize = AptGetSizeOfAptValue((AptValue *)pItem);
        else
            nItemSize = pItem->GetSize(snOffsetToStoreSize);

        pItem = (AptValueGC_MemItem *)(((unsigned int)pItem) + nItemSize);

        if (!pPool->PtrIsInThisPool(pItem))
        {
            pPool = pPool->GetNextPool();
            if (pPool)
            {
                pItem = (AptValueGC_MemItem *)pPool->GetFirstItem();
            }
        }

        while (pPool != NULL)
        {
            // the next allocated block of this pool
            while (pPool->PtrIsInThisPool(pItem))
            {
                if (pItem->IsAllocated(snOffsetToStoreSize))
                {
                    return (AptValue *)pItem;
                }
                pItem = (AptValueGC_MemItem *)(((unsigned int)pItem) + pItem->GetSize(snOffsetToStoreSize));
            }

            pPool = pPool->GetNextPool();
            if (pPool)
            {
                pItem = (AptValueGC_MemItem *)pPool->GetFirstItem();
            }
        }
    }

    // the last pool value: continue with the outside allocations
    return (AptValue *)GetFirstOutsideAllocation();
}

/**
  \brief The first allocated value of the pools.
  \return  The value, or NULL.
*/
// 0x839FB790
AptValue *AptValueGC_PoolManager::GetFirstAptValue()
{
    DOGMA_MemPool *pPool = mpFirstPool;

    do
    {
        AptValueGC_MemItem *pItem = (AptValueGC_MemItem *)pPool->GetFirstItem();

        while (pPool->PtrIsInThisPool(pItem))
        {
            if (pItem->IsAllocated(snOffsetToStoreSize))
            {
                return (AptValue *)pItem;
            }
            pItem = (AptValueGC_MemItem *)(((unsigned int)pItem) + pItem->GetSize(snOffsetToStoreSize));
        }
    } while ((pPool = pPool->GetNextPool()) != NULL);

    return NULL;
}

/**
  \brief An array of every allocated value (pools, then outside allocations); free it with
         ReleaseAllocatedAptValuesArray.
  \return  The array (mnItemsAllocated entries).
*/
// 0x839FB888
AptValue **AptValueGC_PoolManager::GetAllAllocatedAptValues()
{
    AptValue **pAptValuesArray = (AptValue **)gAptFuncs.pfnMemAlloc(mnItemsAllocated * sizeof(AptValue *));
#line 358 "AptValueGCAllocator.cpp"
    APT_ASSERT(pAptValuesArray != NULL)

    memset((void *)pAptValuesArray, 0, mnItemsAllocated * sizeof(AptValue *));

    // walk all the pools and collect their values
    int nArrayIndex = 0;

    DOGMA_MemPool *pPool = mpFirstPool;
    do
    {
        AptValueGC_MemItem *pItem = (AptValueGC_MemItem *)pPool->GetFirstItem();

        while (pPool->PtrIsInThisPool(pItem))
        {
            unsigned int nItemSize;
            if (pItem->IsAllocated(snOffsetToStoreSize))
            {
                pAptValuesArray[nArrayIndex++] = (AptValue *)pItem;
                nItemSize = AptGetSizeOfAptValue((AptValue *)pItem);
            }
            else
            {
                nItemSize = pItem->GetSize(snOffsetToStoreSize);
            }
            pItem = (AptValueGC_MemItem *)(((unsigned int)pItem) + nItemSize);
        }
    } while ((pPool = pPool->GetNextPool()) != NULL);

    AptValue *pOutsideValues = (AptValue *)GetFirstOutsideAllocation();
    if (pOutsideValues != NULL)
    {
        while (pOutsideValues != NULL)
        {
            pAptValuesArray[nArrayIndex++] = (AptValue *)pOutsideValues;
            pOutsideValues = (AptValue *)GetNextOutsideAllocation(pOutsideValues);
        }
    }

#line 400 "AptValueGCAllocator.cpp"
    APT_ASSERT(nArrayIndex == (int) mnItemsAllocated);

    return pAptValuesArray;
}

/**
  \brief Frees an array from GetAllAllocatedAptValues.
  \param pAptValuesArray  The array (may be NULL).
  \param nItemsInArray    Its entry count.
*/
// 0x839F08A8
void AptValueGC_PoolManager::ReleaseAllocatedAptValuesArray(AptValue **pAptValuesArray, int nItemsInArray)
{
    if (pAptValuesArray)
    {
        gAptFuncs.pfnMemFreeSize(pAptValuesArray, nItemsInArray * sizeof(AptValue *));
    }
}

/**
  \brief Checks that walking the values finds mnItemsAllocated of them.
*/
// 0x839FBA70
void AptValueGC_PoolManager::VerifyList()
{
    unsigned int nItemsFound = 0;

    AptValue *pValue = GetFirstAptValue();

    while (pValue != NULL)
    {
        nItemsFound++;
        pValue = GetNextAptValue(pValue);
    }

#line 446 "AptValueGCAllocator.cpp"
    APT_ASSERT(nItemsFound == mnItemsAllocated);
    return;
}

/**
  \brief Sets where free blocks keep their link and size (sharing the value's flag word) and the
         smallest and biggest value sizes, before the manager is made.
*/
// 0x839F08D0
void AptValueGC_PoolManager::StaticInitialize()
{
    extern const unsigned char AptValueSizesByVType[];

    AptValue *pTemp = 0;

    // Where is the vtable? (offsetof is not reliable across platforms.)
    if ((unsigned int)&pTemp->mnValueData - (unsigned int)pTemp == 0)
    {
        // the vtable is at the end: the shared word is at the beginning
        snOffsetToStoreNext = sizeof(void *);
        snOffsetToStoreSize = 0;
    }
    else if ((unsigned int)&pTemp->mnValueData - (unsigned int)pTemp == sizeof(void *))
    {
        // the vtable is at the beginning: the link goes before the shared word
        snOffsetToStoreNext = 0;
        snOffsetToStoreSize = sizeof(void *);
    }

    // the smallest and biggest value sizes
    unsigned int maxSizeSoFar = 0;
    unsigned int minSizeSoFar = 1000000;

    for (int i = (AptVFT_xxx + 1); i < AptVFT_NumVFTs; i++)
    {
        if (AptValueSizesByVType[i] > maxSizeSoFar)
        {
            maxSizeSoFar = AptValueSizesByVType[i];
        }

        if (AptValueSizesByVType[i] < minSizeSoFar)
        {
            minSizeSoFar = AptValueSizesByVType[i];
        }
    }

    snMaxAllocation = maxSizeSoFar;
    snMinAllocation = (unsigned char)minSizeSoFar;
}
