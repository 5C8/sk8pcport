// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::MemStore: pool of fixed-size memory blocks with a stack of free block indices.

#include "memstore.h"

#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

#include <string.h>

namespace Sk8 {

// 0x830A38D0
MemStore::MemStore()
    : m_maxMemberSizeof(0), m_maxNumMembers(0), m_freeList(NULL), pManagedMem(NULL)
{
}

// 0x830B3CE8
MemStore::~MemStore()
{
    DeInit();
}

/// Frees the free list and the blocks (cleared first) and forgets the block size and count.
// 0x830A3900
void MemStore::DeInit()
{
    if (m_freeList != NULL)
    {
        delete[] m_freeList;
        m_freeList = NULL;
    }
    if (pManagedMem != NULL)
    {
        rw::core::stdc::MemFill8(pManagedMem, 0, m_maxNumMembers * m_maxMemberSizeof);
        delete[] pManagedMem;
        pManagedMem = NULL;
    }
    m_maxMemberSizeof = 0;
    m_maxNumMembers = 0;
}

/**
  \brief Allocates maxMemberCount zeroed blocks of maxMemberSize bytes and the free list (all
         blocks free, block 0 on top); releases an earlier pool first. Does nothing for size 0.
  \param maxMemberSize   Size of one block in bytes.
  \param maxMemberCount  Number of blocks.
  \param catID           Memory category of both allocations.
  \param debug_name      Allocation name of the blocks.
*/
// 0x830A39A0
void MemStore::Init(unsigned int maxMemberSize, unsigned int maxMemberCount, xcore::MemCategoryID catID, const char *debug_name)
{
    if (pManagedMem != NULL)
        DeInit();
    if (maxMemberSize != 0)
    {
        m_maxMemberSizeof = maxMemberSize;
        m_maxNumMembers = maxMemberCount;
        pManagedMem = new (catID, debug_name, EA::Allocator::MEM_PERM) char[maxMemberSize * maxMemberCount];
        m_freeList = new (catID, "MemStore Free List Indices", EA::Allocator::MEM_PERM) unsigned int[m_maxNumMembers];
        rw::core::stdc::MemFill8(pManagedMem, 0, m_maxNumMembers * m_maxMemberSizeof);
        // Stack of free indices, highest first, so the first request gets block 0.
        for (unsigned int i = 0; i < m_maxNumMembers; ++i)
            m_freeList[i] = m_maxNumMembers - i - 1;
        m_freeListIdx = m_maxNumMembers - 1;
    }
}

/**
  \brief Clears every block and marks them all free again.
*/
// 0x830A3AD8
void MemStore::Reset()
{
    if (pManagedMem != NULL)
    {
        rw::core::stdc::MemFill8(pManagedMem, 0, m_maxMemberSizeof * m_maxNumMembers);
        for (unsigned int i = 0; i < m_maxNumMembers; ++i)
            m_freeList[i] = m_maxNumMembers - i - 1;
        m_freeListIdx = m_maxNumMembers - 1;
    }
}

/**
  \brief Takes a free block off the free list.
  \return The block, or NULL when none is free.
*/
// 0x830A3B90
char *MemStore::RequestBlock()
{
    if (m_freeListIdx < 0)
        return NULL;
    const unsigned int index = m_freeList[m_freeListIdx];
    m_freeList[m_freeListIdx] = 0xDEADBEEF;    // marks the popped slot
    --m_freeListIdx;
    return &pManagedMem[m_maxMemberSizeof * index];
}

// 0x830A3BF0
void MemStore::PreFetch()
{
    __dcbt(0, pManagedMem);
}

/**
  \brief Clears a block and puts it back on the free list.
  \param pMem  The block.
  \return      false when pMem is not in this pool.
*/
// 0x830A3C00
bool MemStore::FreeBlock(void *pMem)
{
    if (pMem >= &pManagedMem[m_maxMemberSizeof * m_maxNumMembers] || pMem < pManagedMem)
        return false;
    memset(pMem, 0, m_maxMemberSizeof);
    m_freeList[++m_freeListIdx] = (static_cast<char *>(pMem) - pManagedMem) / m_maxMemberSizeof;
    XCORE_ASSERT_MSG(m_freeListIdx < (signed int)m_maxNumMembers, "Too Many Frees!");
    return true;
}

} // namespace Sk8
