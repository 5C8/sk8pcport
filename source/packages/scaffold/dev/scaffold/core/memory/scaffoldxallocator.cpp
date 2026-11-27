// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's side of the xcore allocator: the heap, memory category and small block setups xcore
/// asks the application for, the map from category names to category indices, the operator new
/// overloads that allocate from a memory category, and the allocation hooks EASTL and the core
/// allocator interface call.

#include "scaffold/core/memory/memcategories.h"

#include "scaffold/core/memory/memsmallblocksetup.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/xallocator.h"
#include "coreallocator/icoreallocator_interface.h"
#include "EASTL/allocator.h"
#include "EASTL/fixed_hash_map.h"
#include "rw/core/hash/hash.h"

/// The xcore allocator singleton.
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

/// The allocation flag the array forms of operator new add to the caller's flags.
enum { kMemFlagArray = 0x1000000 };

/// Maps memory category names (by hash) to xcore category indices, and hands out the heap and
/// category setup records (memHeapSetups, memCategorySetups) the xcore allocator configures its
/// heaps and categories from. There is one, made on first use by Get().
class MemCategoryMap
{
    typedef unsigned int tHashID;
    typedef eastl::fixed_hash_map<unsigned int, unsigned int, 64, 65, true, eastl::hash<unsigned int>,
                                  eastl::equal_to<unsigned int>, false, eastl::allocator> cCategoryIDMap;

    cCategoryIDMap mCategoryIDMap;      ///< Category name hash to category index.
    unsigned int mNextCatID;            ///< Next record GetNextCategorySetup hands out.
    unsigned int mNextHeapID;           ///< Next record GetNextHeapSetup hands out.
    static xcore::tHeapSetup memHeapSetups[6];
    static xcore::tCategorySetup memCategorySetups[48];
    static MemCategoryMap *mThis;

public:
    static MemCategoryMap &Get();

    xcore::tHeapSetup *GetNextHeapSetup();

    xcore::tHeapSetup *GetHeapSetup(unsigned int heapId);

    xcore::tCategorySetup *GetNextCategorySetup();

    unsigned int GetMemCategoryIndex(const char *name);

private:
    MemCategoryMap();

    unsigned int GetHash(const char *s);

    void PopulateMap();
};

#include "scaffold/core/memory/memcategoriessetup.h"

MemCategoryMap *MemCategoryMap::mThis;

/**
  \brief The hash a category name is looked up by.
  \param s  The category name.
  \return   Its 32-bit RenderWare string hash (seeded with the low half of RWHASH64_INIT).
*/
// 0x837343F8
unsigned int MemCategoryMap::GetHash(const char *s)
{
    return rw::RwHash32String(s, static_cast<unsigned int>(rw::RWHASH64_INIT));
}

/**
  \brief The map, made on the first call.
  \return The map.
*/
// 0x83749180
MemCategoryMap &MemCategoryMap::Get()
{
    if (mThis == NULL)
    {
        static MemCategoryMap memCategoryMap;
        mThis = &memCategoryMap;
    }

    return *mThis;
}

/**
  \brief Makes the map: no setup record handed out yet, and every category's name hash mapped to its
         index.
*/
// 0x83748EC8
MemCategoryMap::MemCategoryMap()
    : mCategoryIDMap()
    , mNextCatID(0)
    , mNextHeapID(0)
#line 89
{
    XCORE_ASSERT(mThis==0);
    PopulateMap();
}

/// Maps the name hash of every category setup record to the record's index.
// 0x83748BC8
void MemCategoryMap::PopulateMap()
{
    for (unsigned int categoryIndex = 0; categoryIndex < _kCategoryIndex_Num; ++categoryIndex)
        mCategoryIDMap[GetHash(memCategorySetups[categoryIndex].mName)] = categoryIndex;
}

/**
  \brief The next heap setup record.
  \return The record, or NULL when all have been handed out.
*/
// 0x83734408
xcore::tHeapSetup *MemCategoryMap::GetNextHeapSetup()
{
    if (mNextHeapID < kHeapIndex_Num)
        return &memHeapSetups[mNextHeapID++];
    return NULL;
}

/**
  \brief The setup record of a heap.
  \param heapId  The heap (eHeapIDs).
  \return        The record, or NULL past the last heap.
*/
// 0x83734440
xcore::tHeapSetup *MemCategoryMap::GetHeapSetup(unsigned int heapId)
{
    if (heapId < kHeapIndex_Num)
        return &memHeapSetups[heapId];
    return NULL;
}

/**
  \brief The next category setup record.
  \return The record, or NULL when all have been handed out.
*/
// 0x83734468
xcore::tCategorySetup *MemCategoryMap::GetNextCategorySetup()
{
    if (mNextCatID < _kCategoryIndex_Num)
        return &memCategorySetups[mNextCatID++];
    return NULL;
}

/**
  \brief The xcore category index of a category name.
  \param name  The category name.
  \return      Its index, or the default category's when no category has that name.
*/
// 0x837437D0
unsigned int MemCategoryMap::GetMemCategoryIndex(const char *name)
{
    unsigned int categoryIndex = xcore::kMemCategoryID_Default.GetID();

    cCategoryIDMap::iterator it = mCategoryIDMap.find(GetHash(name));
    if (it != mCategoryIDMap.end())
        categoryIndex = it->second;

    return categoryIndex;
}

namespace xcore {

// The setup xcore asks the application for (xallocator.cpp), from the map.

/**
  \brief The next heap for xcore to set up.
  \return Its setup record, or NULL after the last heap.
*/
// 0x83749200
tHeapSetup *GetNextHeapSetup()
{
    return MemCategoryMap::Get().GetNextHeapSetup();
}

/**
  \brief The setup record of a heap.
  \param heapId  The heap (eHeapIDs).
  \return        The record, or NULL past the last heap.
*/
// 0x83749260
tHeapSetup *GetHeapSetup(unsigned int heapId)
{
    return MemCategoryMap::Get().GetHeapSetup(heapId);
}

/**
  \brief The next memory category for xcore to set up.
  \return Its setup record, or NULL after the last category.
*/
// 0x837492C0
tCategorySetup *GetNextCategorySetup()
{
    return MemCategoryMap::Get().GetNextCategorySetup();
}

/**
  \brief The category index of a category name (what MemCategoryID's name constructor calls).
  \param name  The category name.
  \return      Its index, or the default category's when no category has that name.
*/
// 0x83749328
unsigned int GetMemCategoryIndex(const char *name)
{
    return MemCategoryMap::Get().GetMemCategoryIndex(name);
}

/**
  \brief The block counts of the small block heap's size bins.
  \return The 128 counts, smallest bin first.
*/
// 0x837344A8
const int *GetSmallBlockSetup()
{
    return SmallBlockBinSizes;
}

} // namespace xcore

/**
  \brief Allocates size bytes from a memory category, named "Unnamed".
  \param size   Bytes to allocate.
  \param catID  The memory category.
  \param flags  Allocation flags (EA::Allocator::MEM_PERM etc.).
  \return       The block.
*/
// 0x83741708
void *operator new(size_t size, xcore::MemCategoryID catID, unsigned int flags)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, "Unnamed", flags);
}

/// The array form of operator new(size, catID, flags).
// 0x83741790
void *operator new[](size_t size, xcore::MemCategoryID catID, unsigned int flags)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, "Unnamed", flags | kMemFlagArray);
}

/**
  \brief Allocates size bytes from a memory category.
  \param size        Bytes to allocate.
  \param catID       The memory category.
  \param debug_name  Name of the block, for memory tracking.
  \param flags       Allocation flags (EA::Allocator::MEM_PERM etc.).
  \return            The block.
*/
// 0x83741818
void *operator new(size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, debug_name, flags);
}

/// The array form of operator new(size, catID, debug_name, flags).
// 0x837418A0
void *operator new[](size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, debug_name, flags | kMemFlagArray);
}

/**
  \brief Allocates size aligned bytes from a memory category, named "Unnamed".
  \param size         Bytes to allocate.
  \param catID        The memory category.
  \param flags        Allocation flags (EA::Allocator::MEM_PERM etc.).
  \param alignment    Alignment the block needs.
  \param alignOffset  Offset into the block at which that alignment applies.
  \return             The block.
*/
// 0x83741928
void *operator new(size_t size, xcore::MemCategoryID catID, unsigned int flags, int alignment, int alignOffset)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, "Unnamed", flags, alignment, alignOffset);
}

/// The array form of operator new(size, catID, flags, alignment, alignOffset).
// 0x837419C0
void *operator new[](size_t size, xcore::MemCategoryID catID, unsigned int flags, int alignment, int alignOffset)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, "Unnamed", flags | kMemFlagArray, alignment, alignOffset);
}

/**
  \brief Allocates size aligned bytes from a memory category.
  \param size         Bytes to allocate.
  \param catID        The memory category.
  \param debug_name   Name of the block, for memory tracking.
  \param flags        Allocation flags (EA::Allocator::MEM_PERM etc.).
  \param alignment    Alignment the block needs.
  \param alignOffset  Offset into the block at which that alignment applies.
  \return             The block.
*/
// 0x83741A58
void *operator new(size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags, int alignment, int alignOffset)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, debug_name, flags, alignment, alignOffset);
}

/// The array form of operator new(size, catID, debug_name, flags, alignment, alignOffset).
// 0x83741AF0
void *operator new[](size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags, int alignment, int alignOffset)
{
    return TheXAllocator::Instance().GetCoreAllocator(catID).Alloc(size, debug_name, flags | kMemFlagArray, alignment, alignOffset);
}

/**
  \brief EASTL's allocation function (eastl::allocator::allocate): size bytes from the EASTL memory
         category. The flags go through as they are (no array flag).
  \param size        Bytes to allocate.
  \param debug_name  Name of the block, for memory tracking.
  \param flags       Allocation flags (eastl::MEM_PERM etc.).
  \param debugFlags  Unused.
  \param file        Unused.
  \param line        Unused.
  \return            The block.
*/
// 0x83741B88
void *operator new[](size_t size, const char *debug_name, int flags, unsigned int debugFlags, const char *file, int line)
{
    return TheXAllocator::Instance().GetCoreAllocator(xcore::MemCategoryID(_kCategoryIndex_EASTL)).Alloc(size, debug_name, flags);
}

/**
  \brief EASTL's aligned allocation function: size aligned bytes from the EASTL memory category.
  \param size         Bytes to allocate.
  \param align        Alignment the block needs.
  \param alignOffset  Offset into the block at which that alignment applies.
  \param debug_name   Name of the block, for memory tracking.
  \param flags        Allocation flags (eastl::MEM_PERM etc.).
  \param debugFlags   Unused.
  \param file         Unused.
  \param line         Unused.
  \return             The block.
*/
// 0x83741C10
void *operator new[](size_t size, size_t align, size_t alignOffset, const char *debug_name, int flags, unsigned int debugFlags, const char *file, int line)
{
    return TheXAllocator::Instance().GetCoreAllocator(xcore::MemCategoryID(_kCategoryIndex_EASTL)).Alloc(size, debug_name, flags | kMemFlagArray, align, alignOffset);
}

/**
  \brief Allocates n bytes from a memory category for xcore's EASTL container allocators.
  \param n           Bytes to allocate.
  \param CategoryID  The memory category's index.
  \param debug_name  Name of the block, for memory tracking.
  \param flags       Allocation flags.
  \return            The block.
*/
// 0x83741CA8
void *XCore_EASTL_Category_Alloc(unsigned int n, int CategoryID, const char *debug_name, int flags)
{
    return TheXAllocator::Instance().GetCoreAllocator(xcore::MemCategoryID(CategoryID)).Alloc(n, debug_name, flags);
}

/**
  \brief Allocates n aligned bytes from a memory category for xcore's EASTL container allocators.
  \param n           Bytes to allocate.
  \param CategoryID  The memory category's index.
  \param alignment   Alignment the block needs.
  \param offset      Offset into the block at which that alignment applies.
  \param debug_name  Name of the block, for memory tracking.
  \param flags       Allocation flags.
  \return            The block.
*/
// 0x83741D30
void *XCore_EASTL_Category_AlignAlloc(unsigned int n, int CategoryID, unsigned int alignment, unsigned int offset, const char *debug_name, int flags)
{
    return TheXAllocator::Instance().GetCoreAllocator(xcore::MemCategoryID(CategoryID)).Alloc(n, debug_name, flags, alignment, offset);
}

/**
  \brief Frees a block of xcore's EASTL container allocators (the allocator must exist already).
  \param p           The block.
  \param n           Its size in bytes.
  \param CategoryID  The memory category's index it came from.
*/
// 0x83740520
void XCore_EASTL_Category_Free(void *p, unsigned int n, int CategoryID)
{
    TheXAllocator::Get().GetCoreAllocator(xcore::MemCategoryID(CategoryID)).Free(p, n);
}

namespace EA {
namespace Allocator {

/**
  \brief The allocator code without an allocator of its own uses: xcore's default core allocator.
  \return The allocator.
*/
// 0x83741DC8
ICoreAllocator *ICoreAllocator::GetDefaultAllocator()
{
    return &TheXAllocator::Instance().GetDefaultCoreAllocator();
}

} // namespace Allocator
} // namespace EA
