// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore memory: memory category IDs, and the global operator new/delete, which send every
/// allocation to an EA::Allocator::ICoreAllocator.
///
/// The MemCategoryID members sit on the lines the PDB gives them (53-59).

#ifndef XCORE_IMPL_MEMORY_H
#define XCORE_IMPL_MEMORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace xcore {

/// The category index of no category: what a default-constructed MemCategoryID holds.
enum { kMemCategoryIndex_Undefined = 0xFFFFFFFF };

/**
  \brief Looks up a memory category by name. The application implements it (scaffold's
         MemCategoryMap looks the hash of the name up in its category table).
  \param name  Category name, e.g. "AssMan".
  \return      The index of the category, or that of the default category
               (kMemCategoryID_Default) when no category has that name.
*/
unsigned int GetMemCategoryIndex(const char *name);

/**
  \brief A memory category, which the allocator accounts allocations to: it holds the
         category's index. It is built from the index, or from the category's name (looked up
         with GetMemCategoryIndex); a default-constructed ID holds kMemCategoryIndex_Undefined.
         It is passed by value.
*/
class MemCategoryID
{
public:
    // One-liners, each on its original line: an ID from a category name, an undefined
    // ID, an ID from an index, and the index back. (Not explicit: the PDB does not record
    // it, and callers may rely on the conversions.)
    // 0x829071A0
    MemCategoryID(const char *name) : mCatId(GetMemCategoryIndex(name)) {}
    // 0x83837000
    MemCategoryID() : mCatId(kMemCategoryIndex_Undefined) {}
    // 0x827EEAA8
    MemCategoryID(unsigned int catId) : mCatId(catId) {}
    // 0x82EB6CC0
    unsigned int GetID() const { return mCatId; }

private:
    unsigned int mCatId;    ///< Index of the category.
};

/// The undefined category (kMemCategoryIndex_Undefined) and the default category (index 0),
/// which the default allocators use and unknown category names map to.
extern const MemCategoryID kMemCategoryID_Undefined;
extern const MemCategoryID kMemCategoryID_Default;

/// Allocation constants (named in the binary's assert strings; no symbols of their own).
enum
{
    kDEFAULT_ALIGN = 16,        ///< Default block alignment: the alignment XAllocator gives blocks
                                ///< when none is asked for, and the least the stomp allocators take.
    kMB_ALLOW_FAIL = 0x200      ///< Allocation flag: the allocation may fail (return NULL) instead
                                ///< of asserting.
};

} // namespace xcore


///////////////////////////////////////////////////////////////////////
// The global allocation functions, replaced by xcore (memory.cpp) so that every new and delete
// goes through an EA::Allocator::ICoreAllocator.
//
// Without an allocator argument, blocks come from ICoreAllocator::GetDefaultAllocator() and
// are named "Unnamed", with the flags EA::Allocator::MEM_PERM. The array forms (new[]) add
// the flag 0x1000000 to the flags they pass on.
///////////////////////////////////////////////////////////////////////

/**
  \brief Allocates size bytes from the default allocator ("Unnamed", MEM_PERM).
*/
void *operator new(size_t size);

/**
  \brief Allocates an array of size bytes from the default allocator ("Unnamed",
         MEM_PERM | 0x1000000).
*/
void *operator new[](size_t size);

/**
  \brief Frees ptr through the default allocator (size 0: unknown).
*/
void operator delete(void *ptr);

void operator delete[](void *ptr);

/**
  \brief Frees ptr, size bytes, through the default allocator.
*/
void operator delete(void *ptr, size_t size);

void operator delete[](void *ptr, size_t size);

/**
  \brief Allocates size bytes from the given allocator.
  \param size        Bytes to allocate.
  \param debug_name  Name of the block, for memory tracking.
  \param flags       Allocation flags (EA::Allocator::MEM_TEMP, MEM_PERM); new[] adds 0x1000000.
  \param allocator   Allocator to take the block from.
  \return            The block.
*/
void *operator new(size_t size, const char *debug_name, unsigned int flags, EA::Allocator::ICoreAllocator *allocator);

void *operator new[](size_t size, const char *debug_name, unsigned int flags, EA::Allocator::ICoreAllocator *allocator);

/**
  \brief Allocates size bytes from the given allocator, aligned.
  \param size         Bytes to allocate.
  \param debug_name   Name of the block, for memory tracking.
  \param flags        Allocation flags (EA::Allocator::MEM_TEMP, MEM_PERM); new[] adds 0x1000000.
  \param alignment    Alignment the block needs.
  \param alignOffset  Offset into the block at which that alignment applies.
  \param allocator    Allocator to take the block from.
  \return             The block.
*/
void *operator new(size_t size, const char *debug_name, unsigned int flags, int alignment, int alignOffset, EA::Allocator::ICoreAllocator *allocator);

void *operator new[](size_t size, const char *debug_name, unsigned int flags, int alignment, int alignOffset, EA::Allocator::ICoreAllocator *allocator);

#endif // XCORE_IMPL_MEMORY_H
