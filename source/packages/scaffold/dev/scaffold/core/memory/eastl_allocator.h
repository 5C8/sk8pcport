// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::eastl_alloc and xcore::eastl_flag_alloc: scaffold's EASTL allocators, which allocate from the
/// core allocator of one memory category of the xcore::XAllocator singleton.

#ifndef SCAFFOLD_CORE_MEMORY_EASTL_ALLOCATOR_H
#define SCAFFOLD_CORE_MEMORY_EASTL_ALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/singletonholder.h"
#include "xcore/impl/xallocator.h"

namespace xcore {

/// Base of scaffold's EASTL allocators: the allocator name is fixed ("xcore::eastl_alloc", also the
/// debug name of every allocation) and set_name ignores the name it is given.
class east_alloc_base
{
public:
    // 0x827F1718
    const char *get_name() const
    {
        return "xcore::eastl_alloc";
    }

    // 0x827F1728
    void set_name(const char *pName)
    {
    }
};

/**
  \brief EASTL allocator that allocates from the core allocator of memory category categoryID
         (the game uses categories 1, 18, 34 and 39).

  Stateless: the name passed to the constructors is ignored, and every call looks the category's
  allocator up in the XAllocator singleton.
*/
template <int categoryID>
class eastl_alloc : public east_alloc_base
{
public:
    eastl_alloc(const eastl_alloc &, const char *);

    // 0x827FB610: eastl_alloc<1>
    // 0x82EED1A0: eastl_alloc<18>
    // 0x82F57A48: eastl_alloc<39>
    // 0x82F84128: eastl_alloc<34>
    eastl_alloc(const char *pName)
    {
    }

    // 0x8280AF58: eastl_alloc<1>
    // 0x82F036C0: eastl_alloc<18>
    // 0x82F5C658: eastl_alloc<39>
    // 0x82F84528: eastl_alloc<34>
    void *allocate(unsigned int n, unsigned int alignment, unsigned int offset, int flags = 0)
    {
        XAllocator &xallocator = SingletonHolder<XAllocator, StaticMemorySingletonTypeTraits<XAllocator> >::Get();
        return xallocator.GetCoreAllocator(MemCategoryID(categoryID)).Alloc(n, get_name(), flags, alignment, offset);
    }

    // 0x8280AEC0: eastl_alloc<1>
    // 0x82F03628: eastl_alloc<18>
    // 0x82F5B478: eastl_alloc<39>
    // 0x82F84490: eastl_alloc<34>
    void *allocate(unsigned int n, int flags = 0)
    {
        XAllocator &xallocator = SingletonHolder<XAllocator, StaticMemorySingletonTypeTraits<XAllocator> >::Get();
        return xallocator.GetCoreAllocator(MemCategoryID(categoryID)).Alloc(n, get_name(), flags);
    }

    // 0x8280AA90: eastl_alloc<1>
    // 0x82F02CF8: eastl_alloc<18>
    // 0x82F5B510: eastl_alloc<39>
    // 0x82F85368: eastl_alloc<34>
    void deallocate(void *p, unsigned int n)
    {
        XAllocator &xallocator = SingletonHolder<XAllocator, StaticMemorySingletonTypeTraits<XAllocator> >::Get();
        xallocator.GetCoreAllocator(MemCategoryID(categoryID)).Free(p, n);
    }
};

/**
  \brief EASTL allocator like eastl_alloc, with its own get_name/set_name (the same fixed name).

  The second template parameter is used by no member: the game's only instantiation is
  eastl_flag_alloc<26,0>, so what a nonzero value would change cannot be seen in the binary.
*/
template <int categoryID, int variant>
class eastl_flag_alloc : public east_alloc_base
{
public:
    // 0x82AD29E0: eastl_flag_alloc<26,0>
    const char *get_name() const
    {
        return "xcore::eastl_alloc";
    }

    // 0x82ACCB28: eastl_flag_alloc<26,0>
    void set_name(const char *pName)
    {
    }

    eastl_flag_alloc(const eastl_flag_alloc &, const char *);

    // 0x82AD8E78: eastl_flag_alloc<26,0>
    eastl_flag_alloc(const char *pName)
    {
    }

    // 0x82ADDF38: eastl_flag_alloc<26,0>
    void *allocate(unsigned int n, unsigned int alignment, unsigned int offset, int flags = 0)
    {
        XAllocator &xallocator = SingletonHolder<XAllocator, StaticMemorySingletonTypeTraits<XAllocator> >::Get();
        return xallocator.GetCoreAllocator(MemCategoryID(categoryID)).Alloc(n, get_name(), flags, alignment, offset);
    }

    // 0x82ADDEA0: eastl_flag_alloc<26,0>
    void *allocate(unsigned int n, int flags = 0)
    {
        XAllocator &xallocator = SingletonHolder<XAllocator, StaticMemorySingletonTypeTraits<XAllocator> >::Get();
        return xallocator.GetCoreAllocator(MemCategoryID(categoryID)).Alloc(n, get_name(), flags);
    }

    // 0x82ADC848: eastl_flag_alloc<26,0>
    void deallocate(void *p, unsigned int n)
    {
        XAllocator &xallocator = SingletonHolder<XAllocator, StaticMemorySingletonTypeTraits<XAllocator> >::Get();
        xallocator.GetCoreAllocator(MemCategoryID(categoryID)).Free(p, n);
    }
};

} // namespace xcore

#endif // SCAFFOLD_CORE_MEMORY_EASTL_ALLOCATOR_H
