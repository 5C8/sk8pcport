// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionBlockAlloc: Lion's fixed-size block allocator.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // NULL
#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator

#ifndef LIONBLOCKALLOC_H
#define LIONBLOCKALLOC_H

#if defined _MSC_VER
    #pragma once
#endif

/// Allocator of mItemCount fixed-size items from one block, with a bit per item marking it in use.
class cLionBlockAlloc
{
    EA::Allocator::ITaggedAllocator *mpAllocator;
    unsigned int *mpBits;
    unsigned char *mpData;
    int mItemCount;
    int mItemSize;
    int mAllocCount;
    int mIndexLast;
    int mBitBlockCount;

public:
    void Init(EA::Allocator::ITaggedAllocator *, const unsigned int, const unsigned int);

    void DeInit();

    void Flush();

    void *Alloc();

    void DeAlloc(void *);

    int GetAllocCount() const;

    int GetItemCount() const;
};

// Inline members (map: inline; rebuilt from the copies the compiler emitted).

// 0x831D3640: items allocated now.
inline int cLionBlockAlloc::GetAllocCount() const
{
    return mAllocCount;
}

// 0x831D3648: items the pool holds.
inline int cLionBlockAlloc::GetItemCount() const
{
    return mItemCount;
}

#endif // LIONBLOCKALLOC_H
