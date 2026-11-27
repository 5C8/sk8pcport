// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL's default allocator. It hands out blocks of bytes, which it gets from the operator new[]
/// overloads the application defines, passing along a name, flags, and the file and line of the
/// request for memory tracking.
///
/// The functions below sit on the lines they had in the original file (the PDB records them), so
/// __LINE__ in allocate() still yields the 207 and 227 the game passes to operator new[].

#ifndef EASTL_ALLOCATOR_H
#define EASTL_ALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"

#include <stddef.h>

///////////////////////////////////////////////////////////////////////
// Configuration used here (see EASTL/internal/config.h)
///////////////////////////////////////////////////////////////////////
//
// EASTL_NAME_ENABLED (1)
//     Allocators keep a debug name (mpName). It goes with every allocation, so that memory
//     reports can tell which container a block belongs to.
//
// EASTL_NAME(x), EASTL_NAME_VAL(x)
//     A parameter name, or a default value, that goes away when names are disabled.
//
// EASTL_ALLOCATOR_DEFAULT_NAME ("EASTL")
//     The name of an allocator that is given none.
//
// EASTL_DEBUGPARAMS_LEVEL (2)
//     What allocate() passes to operator new[] besides the size and flags: 0 nothing, 1 the
//     name, 2 the name and the file and line of the request. The file and line are those of
//     allocate() in this header, not of its caller; blocks are told apart by name.
//
// EASTL_USER_DEFINED_ALLOCATOR
//     Defined by an application that implements the allocator class itself; the definitions
//     at the end of this file are then left out, and the application provides them.
//
// The operator new[] overloads that allocate() calls are declared further down; the game's
// memory system defines them. Blocks come back to operator delete[] (deallocate), which needs
// no size or name.
//
// Keep the line count of this block: the definitions below must stay on their original lines.
//
///////////////////////////////////////////////////////////////////////

namespace eastl {

/// allocator
///
/// This allocator is not templated on a type: it allocates blocks of memory much as malloc and
/// free do, and can be thought of as std::allocator<char>. The flags are passed on to
/// operator new[], whose implementation gives them their meaning.
///
/// Containers keep a copy of their allocator. All allocators compare equal, since they all
/// allocate from the same global operator new[]; a container that is to use another memory
/// source is given an allocator class of its own (with this interface) as its Allocator.
///
class allocator
{
public:
    allocator(const char *pName = EASTL_NAME_VAL(EASTL_ALLOCATOR_DEFAULT_NAME));

    allocator(const allocator &x);

    allocator(const allocator &x, const char *pName);

    void *allocate(size_t n, int flags = 0);

    void *allocate(size_t n, size_t alignment, size_t offset, int flags = 0);

    void deallocate(void *p, size_t n);

    const char *get_name() const;

    void set_name(const char *pName);

protected:
    const char *mpName;     ///< Debug name, used to track memory.
};

bool operator==(const allocator &a, const allocator &b);

/// GetDefaultAllocator, SetDefaultAllocator
///
/// The allocator used when none is given. SetDefaultAllocator returns the previous one.
///
allocator *GetDefaultAllocator();

allocator *SetDefaultAllocator(allocator *pAllocator);

/// allocate_memory
///
/// The allocation dispatch the containers use: through the aligned allocate only when the
/// alignment asked for is more than operator new[] gives every block anyway (8 bytes). Going
/// through here rather than calling allocate() directly lets an Allocator class without an
/// aligned allocate still serve the usual alignments.
///
/// \param a                The container's allocator.
/// \param n                Size in bytes.
/// \param alignment        Alignment the block needs.
/// \param alignmentOffset  Offset into the block at which that alignment applies.
/// \return                 The block.
///
/// (The alignment test is the only code of its own; the rest is the allocator's.)
///
// 0x827E4128: allocate_memory<fixed_vector_allocator<4,256,4,0,1,allocator> > (and the other 910); stripped libraries: 0x83A4FFA8: allocate_memory<RealmcCore::allocator>
template <typename Allocator>
inline void *allocate_memory(Allocator &a, size_t n, size_t alignment, size_t alignmentOffset)
{
    if (alignment <= 8)
        return a.allocate(n);
    return a.allocate(n, alignment, alignmentOffset);
}

} // namespace eastl


#ifndef EASTL_USER_DEFINED_ALLOCATOR    // unless the application provides an allocator implementation of its own

    #include <new>

    // The application defines these overloads (the game's memory system does); every allocation
    // of the default allocator goes through them.
    //   size             Bytes to allocate.
    //   alignment        Alignment the block needs (aligned overload).
    //   alignmentOffset  Offset into the block at which that alignment applies.
    //   pName            Name of the allocator (the owning container's, usually).
    //   flags            Allocation flags; their meaning is up to the implementation.
    //   debugFlags       Always 0 from here.
    //   file, line       Where the allocation was requested: here, allocator.h.
    // allocate() reaches them through the placement form ::new(arguments...) char[n], which
    // passes the size and the arguments on to the matching overload.
    void *operator new[](size_t size, const char *pName, int flags, unsigned debugFlags, const char *file, int line);
    void *operator new[](size_t size, size_t alignment, size_t alignmentOffset, const char *pName, int flags, unsigned debugFlags, const char *file, int line);


    // The inline definitions of allocator's members, each on the line it had in the original.
    namespace eastl {

    // 0x827F0FF0
    inline allocator::allocator(const char *EASTL_NAME(pName))
    {
        #if EASTL_NAME_ENABLED
            mpName = pName ? pName : EASTL_ALLOCATOR_DEFAULT_NAME;
        #endif
    }

    // 0x827F1018
    inline allocator::allocator(const allocator &EASTL_NAME(alloc))
    {
        #if EASTL_NAME_ENABLED
            mpName = alloc.mpName;
        #endif
    }

    // 0x82CBE1A0
    inline allocator::allocator(const allocator &, const char *EASTL_NAME(pName))
    {
        #if EASTL_NAME_ENABLED
            mpName = pName ? pName : EASTL_ALLOCATOR_DEFAULT_NAME;
        #endif
    }


    // The name goes with every allocation (see allocate), so that memory reports can tell
    // which container a block belongs to. Containers give their allocator a name of their own
    // unless they are given one.
    //
    // set_name only changes the pointer: the string must outlive the allocator (a literal,
    // usually).

    inline const char *allocator::get_name() const
    {
        #if EASTL_NAME_ENABLED
            return mpName;
        #else
            return EASTL_ALLOCATOR_DEFAULT_NAME;
        #endif
    }

    // 0x82842670
    inline void allocator::set_name(const char *EASTL_NAME(pName))
    {
        #if EASTL_NAME_ENABLED
            mpName = pName;
        #endif
    }

    // 0x827A71E0
    inline void *allocator::allocate(size_t n, int flags)
    {
        #if EASTL_NAME_ENABLED
            #define pName mpName
        #else
            #define pName EASTL_ALLOCATOR_DEFAULT_NAME
        #endif

        #if (EASTL_DEBUGPARAMS_LEVEL >= 2)
            // The memory system records the name, file and line of every block.
            return ::new(pName, flags, 0, __FILE__, __LINE__) char[n];
        #elif (EASTL_DEBUGPARAMS_LEVEL == 1)
            return ::new(pName, flags, 0, (char *)0, 0) char[n];
        #else
            return ::new((char *)0, flags, 0, (char *)0, 0) char[n];
        #endif
    }
    // 0x827A7208
    inline void *allocator::allocate(size_t n, size_t alignment, size_t offset, int flags)
    {
        // operator new[] places the block so that the address offset bytes into it is a
        // multiple of alignment (e.g. the elements that follow a container's header). pName
        // is defined in allocate(n, flags) above. Flags are passed on as they are; their
        // meaning is up to operator new[].

        #if (EASTL_DEBUGPARAMS_LEVEL <= 0)
            return ::new(alignment, offset, (char *)0, flags, 0, (char *)0, 0) char[n];
        #elif (EASTL_DEBUGPARAMS_LEVEL == 1)
            return ::new(alignment, offset, pName, flags, 0, (char *)0, 0) char[n];
        #else
            return ::new(alignment, offset, pName, flags, 0, __FILE__, __LINE__) char[n];
        #endif

        #undef pName    // See allocate(n, flags) for its definition.
    }


    // 0x827A7240
    inline void allocator::deallocate(void *p, size_t)
    {
        delete[] (char *)p;
    }

    // 0x829B2810
    inline bool operator==(const allocator &, const allocator &)
    {
        return true; // All allocators are considered equal, as they merely use global new/delete.
    }

    inline bool operator!=(const allocator &, const allocator &)
    {
        return false; // All allocators are considered equal, as they merely use global new/delete.
    }

    } // namespace eastl

#endif // EASTL_USER_DEFINED_ALLOCATOR


namespace eastl {

/// alloc_flags
///
/// Allocation flags, for the flags argument of allocate(); operator new[] gives them their
/// meaning. (EASTL has them at the top of this header; they are down here so that the
/// definitions above keep their original lines.)
///
enum alloc_flags
{
    MEM_TEMP = 0,   ///< Low memory, not necessarily actually temporary.
    MEM_PERM = 1    ///< High memory, for things that won't be unloaded.
};

} // namespace eastl

#endif // EASTL_ALLOCATOR_H
