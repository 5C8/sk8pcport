// (c) Electronic Arts. All Rights Reserved.
/// \file
/// RealmcCore memory: the library's allocator setting, its allocation functions and its named EASTL allocator.
/// The library shipped without debug info: rebuilt from the binary (asserts on the binary's lines; names are guesses).
#include "realmemcard_core/memalloc.h"
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"

namespace RealmcCore {

// The allocator every RealmcCore allocation goes through, set by GetMemAllocator (named by the
// binary's assert expression; Skate 2 calls it gMemcardAllocator).
static EA::Allocator::ICoreAllocator *memcard_allocator = NULL;

/** \brief Set the library's allocator when one is given; return the current one (asserted to be set). */
// 0x83A4ECA0
EA::Allocator::ICoreAllocator *GetMemAllocator(EA::Allocator::ICoreAllocator *allocator)
{
    if (allocator != NULL) memcard_allocator = allocator;
    EA_ASSERT(memcard_allocator);
    return memcard_allocator;
}

/**
  \brief Allocate a block from the library's allocator.
  \param pBlockName  Name of the block for the memory tracking.
  \param size        Size in bytes.
  \return            The block.
*/
// 0x83A4ED28
void *AllocateMem(const char *pBlockName, unsigned int size)
{
    // GetMemAllocator asserts too; this assert tells how to fix it.
    EA_ASSERT_MSG(GetMemAllocator(), "Error in AllocateMem: memory allocation function pointer not initialized!\nCall GetMemAllocator with valid ICoreAllocator pointer as a parameter to set memory allocator.\n");
    // Through the aligned Alloc, with no flags and no alignment.
    return GetMemAllocator()->Alloc(size, pBlockName, 0, 0, 0);
}

/**
  \brief Free a block allocated by AllocateMem, size unknown (0 is passed to the allocator).
  \param pBlock  The block (a pointer AllocateMem
                 returned).
*/
// 0x83A4EE50
void FreeMem(void *pBlock)
{
    // No size is known here: the allocator is passed 0.
    // The message is AllocateMem's, as in the binary.
    EA_ASSERT_MSG(GetMemAllocator(), "Error in AllocateMem: memory allocation function pointer not initialized!\nCall GetMemAllocator with valid ICoreAllocator pointer as a parameter to set memory allocator.\n");
    GetMemAllocator()->Free(pBlock, 0);
}

/**
  \brief Free a block allocated by AllocateMem.
  \param pBlock  The block.
  \param size    Its size in bytes (passed on
                 to ICoreAllocator::Free).
*/
// 0x83A4EF68
void FreeMemSize(void *pBlock, unsigned int size)
{
    // The message is AllocateMem's, as in the binary.
    EA_ASSERT_MSG(GetMemAllocator(), "Error in AllocateMem: memory allocation function pointer not initialized!\nCall GetMemAllocator with valid ICoreAllocator pointer as a parameter to set memory allocator.\n");
    GetMemAllocator()->Free(pBlock, size);
}

/** \brief Allocate n bytes from the library's allocator under this allocator's name. */
// 0x83A4F080
void *allocator::allocate(unsigned int n, int flags)
{
    return GetMemAllocator()->Alloc(n, mpName, flags);
}

/** \brief Aligned allocation; the alignment offset is not passed on (the binary passes 0). */
// 0x83A4F110
void *allocator::allocate(unsigned int n, unsigned int alignment, unsigned int offset, int flags)
{
    return GetMemAllocator()->Alloc(n, mpName, flags, alignment, 0);
}

/** \brief Free a block allocated by allocate. */
// 0x83A4F1B0
void allocator::deallocate(void *p, unsigned int size)
{
    GetMemAllocator()->Free(p, size);
}

/** \brief Name the allocator (the EASTL default name when none is given). */
// 0x83A4F238
allocator::allocator(const char *pName)
{
    mpName = pName ? pName : EASTL_ALLOCATOR_DEFAULT_NAME;
}

// 0x83A4F260
allocator::allocator(const allocator &alloc)
{
    mpName = alloc.mpName;
}

// 0x83A4F278
allocator::allocator(const allocator &, const char *pName)
{
    mpName = pName ? pName : EASTL_ALLOCATOR_DEFAULT_NAME;
}

/** \brief Allocators keep their own name: assignment copies nothing. */
// 0x83A4F2A0
allocator &allocator::operator=(const allocator &)
{
    return *this;
}

} // namespace RealmcCore
