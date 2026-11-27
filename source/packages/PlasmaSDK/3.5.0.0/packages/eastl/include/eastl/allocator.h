// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): the default allocator. PlasmaSDK implements the
/// allocator itself (in source/alloc.cpp: through Fesl::AllocatorImpl when one is installed, else
/// malloc/free), as EASTL lets an application do; this header only declares it. The one function
/// defined here is allocate_memory, the dispatch the containers allocate through.

#ifndef PLASMA_EASTL_ALLOCATOR_H
#define PLASMA_EASTL_ALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"

#include <stddef.h>

/// PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME: the name of an allocator that is given none (also what
/// alloc.cpp substitutes for a NULL name).
#ifndef PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME
    #define PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME "PLASMA_EASTL"
#endif

namespace plasma_eastl {

/// allocator
///
/// This allocator is not templated on a type: it allocates blocks of memory much as malloc and
/// free do, and can be thought of as std::allocator<char>. The flags are passed on to the memory
/// system, whose implementation gives them their meaning.
///
/// Containers keep a copy of their allocator. All allocators compare equal, since they all
/// allocate from the same memory system; a container that is to use another memory source is
/// given an allocator class of its own (with this interface) as its Allocator.
///
class allocator
{
public:
    allocator(const char *pName = PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME);

    allocator(const allocator &x);

    allocator(const allocator &x, const char *pName);

    allocator &operator=(const allocator &x);

    void *allocate(size_t n, int flags = 0);

    void *allocate(size_t n, size_t alignment, size_t offset, int flags = 0);

    void deallocate(void *p, size_t n);

    const char *get_name() const;

    void set_name(const char *pName);

protected:
    const char *mpName;     ///< Debug name, used to track memory.
};

bool operator==(const allocator &a, const allocator &b);

bool operator!=(const allocator &a, const allocator &b);

/// allocate_memory
///
/// The allocation dispatch the containers use: through the aligned allocate only when the
/// alignment asked for is more than every block gets anyway (8 bytes). Going through here rather
/// than calling allocate() directly lets an Allocator class without an aligned allocate still
/// serve the usual alignments.
///
/// \param a                The container's allocator.
/// \param n                Size in bytes.
/// \param alignment        Alignment the block needs.
/// \param alignmentOffset  Offset into the block at which that alignment applies.
/// \return                 The block.
///
// 0x83288200: allocate_memory<allocator> (and the other 16, for the fixed_vector_allocator,
//             fixed_hashtable_allocator and fixed_node_pool instantiations)
template <typename Allocator>
inline void *allocate_memory(Allocator &a, size_t n, size_t alignment, size_t alignmentOffset)
{
    if (alignment <= 8)
        return a.allocate(n);
    return a.allocate(n, alignment, alignmentOffset);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_ALLOCATOR_H
