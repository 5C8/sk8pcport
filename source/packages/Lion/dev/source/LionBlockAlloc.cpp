// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionBlockAlloc: Lion's pool of fixed-size items, with a bit per item marking it in use.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the bitmap allocation sits on the line the binary
/// passes). The definition order follows that line and the compiler's emission runs (Init, which
/// inlines Flush, is emitted last), not the code addresses.

#include "lionblockalloc.h"
#include "ext-include/coreallocator/itaggedallocator.h"

/// Items per word of the in-use bitmap (bit n of word w is item w * 32 + n).
enum { kITEMS_PER_BIT_BLOCK = 32 };

/**
  \brief Allocates the pool: aItemCount rounded up to whole bitmap words, all free.

         The bitmap comes from the file/line allocation, the items from one named, 16-byte aligned
         block. The pool never grows.

  \param apAllocator  The allocator.
  \param aItemSize    Bytes per item.
  \param aItemCount   Items wanted.
*/
// 0x831EB1E0
void cLionBlockAlloc::Init(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aItemSize, const unsigned int aItemCount)
{
    mItemSize = aItemSize;
    mpAllocator = apAllocator;
    mBitBlockCount = (int)(aItemCount + kITEMS_PER_BIT_BLOCK - 1) / kITEMS_PER_BIT_BLOCK;
    mIndexLast = 0;
    mAllocCount = 0;
    mItemCount = mBitBlockCount * kITEMS_PER_BIT_BLOCK;
    mpBits = static_cast<unsigned int *>(apAllocator->Alloc(mBitBlockCount * sizeof(unsigned int), __FILE__, __LINE__));
    mpData = static_cast<unsigned char *>(mpAllocator->Alloc(mItemSize * mItemCount, "cLionBlockAlloc::data::", 0, 16, 0));
    Flush();
}

// 0x831EAFF0
void cLionBlockAlloc::DeInit()
{
    if (mpBits != NULL)
    {
        mpAllocator->Free(mpBits, 0);
        mpBits = NULL;
    }
    if (mpData != NULL)
    {
        mpAllocator->Free(mpData, 0);
        mpData = NULL;
    }
}

// 0x831EB078: every item free.
void cLionBlockAlloc::Flush()
{
    unsigned int *pBits = mpBits;
    for (int block = 0; block < mBitBlockCount; ++block, ++pBits)
    {
        *pBits = 0;
    }
    mAllocCount = 0;
    mIndexLast = 0;
}

/**
  \brief Takes the lowest free item of the first bitmap word with one, searching from the word of the
         last allocation and wrapping around.
  \return  The item, or NULL when the pool is full.
*/
// 0x831EB0B8
void *cLionBlockAlloc::Alloc()
{
    int block = mIndexLast;
    for (int remaining = mBitBlockCount; remaining != 0; --remaining)
    {
        const unsigned int bits = mpBits[block];
        if (bits != 0xFFFFFFFF)
        {
            unsigned int bit = 1;
            int index = 0;
            while (bits & bit)
            {
                bit <<= 1;
                ++index;
            }
            mpBits[block] |= bit;
            ++mAllocCount;
            mIndexLast = block;
            return &mpData[(block * kITEMS_PER_BIT_BLOCK + index) * mItemSize];
        }
        if (++block >= mBitBlockCount)
        {
            block = 0;
        }
    }
    return NULL;
}

/**
  \brief Returns an item to the pool (pointers outside it are ignored).
  \param apItem  The item.
*/
// 0x831EB168
void cLionBlockAlloc::DeAlloc(void *apItem)
{
    if (apItem != NULL)
    {
        const int index = (static_cast<unsigned char *>(apItem) - mpData) / mItemSize;
        if (index >= 0 && index < mItemCount)
        {
            mpBits[index >> 5] &= ~(1 << (index & (kITEMS_PER_BIT_BLOCK - 1)));
            --mAllocCount;
        }
    }
}
