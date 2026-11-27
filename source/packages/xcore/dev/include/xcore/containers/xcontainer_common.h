// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::eastl_allocator: the EASTL allocator of the xcore containers, which allocates from a memory
/// category through the application's XCore_EASTL_Category_* functions.

#ifndef XCORE_CONTAINERS_XCONTAINER_COMMON_H
#define XCORE_CONTAINERS_XCONTAINER_COMMON_H

#if defined _MSC_VER
    #pragma once
#endif

/// The memory functions of xcore::eastl_allocator. xcore only declares them: the application
/// implements them (Skate: scaffold's scaffoldxallocator.cpp), allocating from memory category
/// CategoryID of its xcore::XAllocator.
void *XCore_EASTL_Category_Alloc(unsigned int n, int CategoryID, const char *debug_name, int flags);

void *XCore_EASTL_Category_AlignAlloc(unsigned int n, int CategoryID, unsigned int alignment, unsigned int offset, const char *debug_name, int flags);

void XCore_EASTL_Category_Free(void *p, unsigned int n, int CategoryID);

/// The name of every xcore::eastl_allocator: what get_name() returns and the debug name its
/// allocations carry.
#define XCORE_EASTL_ALLOCATOR_NAME "xcore::eastl_alloc"

namespace xcore {

/**
  \brief The EASTL allocator of the xcore containers (xvector, xstring, xhash_map, xdeque ...).

  Stateless: every instance allocates from memory category categoryID through
  XCore_EASTL_Category_Alloc/AlignAlloc/Free (implemented by the application, scaffoldxallocator.cpp),
  so any two allocators of a type compare equal and names are ignored. The second template parameter
  (0 or 1 in the game) is used by no member; it only makes distinct allocator types.
*/
template <int categoryID, int variant>
class eastl_allocator
{
public:
    // 0x827FD580: eastl_allocator<1,1> (and 17 more)
    const char *get_name() const
    {
        return XCORE_EASTL_ALLOCATOR_NAME;
    }

    // 0x827FBD50: eastl_allocator<1,1> (and 17 more)
    void set_name(const char *pName)
    {
    }

    eastl_allocator(const eastl_allocator &x, const char *pName)
    {
    }

    // 0x82809928: eastl_allocator<1,1> (and 17 more)
    eastl_allocator(const char *pName = XCORE_EASTL_ALLOCATOR_NAME)
    {
    }

    // 0x82B85C30: eastl_allocator<26,0>
    // 0x82EF1B10: eastl_allocator<37,0>
    int GetCategoryID() const
    {
        return categoryID;
    }

    // 0x82B93930: eastl_allocator<26,0>
    // 0x82F03618: eastl_allocator<37,0>
    bool operator==(const eastl_allocator &rhs)
    {
        return true;
    }

    // 0x82981310: eastl_allocator<45,1> (and 15 more)
    void *allocate(unsigned int n, unsigned int alignment, unsigned int offset, int flags = 0)
    {
        return XCore_EASTL_Category_AlignAlloc(n, categoryID, alignment, offset, XCORE_EASTL_ALLOCATOR_NAME, flags);
    }

    // 0x8280AC20: eastl_allocator<1,1> (and 17 more)
    void *allocate(unsigned int n, int flags = 0)
    {
        return XCore_EASTL_Category_Alloc(n, categoryID, XCORE_EASTL_ALLOCATOR_NAME, flags);
    }

    // 0x827FD568: eastl_allocator<1,1> (and 17 more)
    void deallocate(void *p, unsigned int n)
    {
        XCore_EASTL_Category_Free(p, n, categoryID);
    }
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XCONTAINER_COMMON_H
