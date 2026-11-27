// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::MemStore: pool of fixed-size memory blocks handed out through a stack of free block indices.

#ifndef UTIL_MEMSTORE_H
#define UTIL_MEMSTORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"

namespace Sk8 {

/// Fixed-size block pool (24 bytes): Init allocates maxMemberCount zeroed blocks of maxMemberSize bytes plus an
/// index stack ("MemStore Free List Indices"); RequestBlock pops a free block (nullptr when empty), FreeBlock
/// zeroes a block and pushes it back (asserts "Too Many Frees!"), Reset frees every block again.
class MemStore
{
    unsigned int m_maxMemberSizeof;
    unsigned int m_maxNumMembers;
    unsigned int *m_freeList;
    char *pManagedMem;
    int m_freeListIdx;

public:
    MemStore();

    virtual ~MemStore();

    void Init(unsigned int maxMemberSize, unsigned int maxMemberCount, xcore::MemCategoryID catID, const char *debug_name);

    void DeInit();

    void Reset();

    char *RequestBlock();

    bool FreeBlock(void *pMem);

    void PreFetch();
};

} // namespace Sk8

#endif // UTIL_MEMSTORE_H
