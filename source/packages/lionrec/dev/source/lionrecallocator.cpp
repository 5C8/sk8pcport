// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECAllocator: allocates the Lion particle renderer's memory in the particles memory category.

#include "lionrec/lionrecallocator.h"
#include "xcore/impl/memory.h"
#include "scaffold/core/memory/memcategories.h"

// 0x837AF030
LionRECAllocator::LionRECAllocator()
{
}

// 0x837AC400
LionRECAllocator::~LionRECAllocator()
{
}

/**
  \brief Allocates a named block in the particles memory category.
  \param size   Size of the block in bytes.
  \param name   Debug name of the allocation.
  \param flags  Allocation flags; ignored (the block is always EA::Allocator::MEM_PERM).
  \return       The block.
*/
// 0x837AC428
void *LionRECAllocator::Alloc(unsigned int size, const char *name, unsigned int flags)
{
    return operator new[](size, kMemCategory_Particles, name, EA::Allocator::MEM_PERM);
}

/**
  \brief Allocates a named block in the particles memory category; the alignment is not honoured
         beyond the category allocator's default.
  \param size         Size of the block in bytes.
  \param name         Debug name of the allocation.
  \param flags        Allocation flags; ignored (the block is always EA::Allocator::MEM_PERM).
  \param align        Requested alignment; ignored.
  \param alignOffset  Requested alignment offset; ignored.
  \return             The block.
*/
// 0x837AC440
void *LionRECAllocator::Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
    return operator new[](size, kMemCategory_Particles, name, EA::Allocator::MEM_PERM);
}

/**
  \brief Allocates a block in the particles memory category, named "nameless".
  \param size  Size of the block in bytes.
  \param flags  Allocation tags; ignored.
  \return      The block.
*/
// 0x837AC458
void *LionRECAllocator::Alloc(unsigned int size, const EA::TagValuePair &flags)
{
    return operator new[](size, kMemCategory_Particles, "nameless", EA::Allocator::MEM_PERM);
}

/**
  \brief Frees a block allocated by Alloc.
  \param block  The block.
  \param size   Size of the block; unused.
*/
// 0x837AC478
void LionRECAllocator::Free(void *block, unsigned int size)
{
    operator delete[](block);
}

// 0x837AC480
void LionRECAllocator::Validate()
{
}

/// No reference counting (the allocator is LionRECManager::mLionAllocator, a member). Returns 0.
// 0x837AC488
int LionRECAllocator::AddRef()
{
    return 0;
}

/// No reference counting (the allocator is LionRECManager::mLionAllocator, a member). Returns 0.
// 0x837AC490
int LionRECAllocator::Release()
{
    return 0;
}
