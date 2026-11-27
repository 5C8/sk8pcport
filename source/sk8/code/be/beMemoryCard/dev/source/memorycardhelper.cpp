// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The game's memory card allocation hooks and EA::Memcard::MemcardAllocator, both drawing on the "Memcard" memory
/// category of the xcore allocator.
#include "be/beMemoryCard/dev/include/memorycardhelper.hpp"


#include "coreallocator/icoreallocator_interface.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/xallocator.h"

namespace Sk8 {

/**
  \brief Allocates permanent memory card memory from the "Memcard" memory category.
  \param size        Bytes to allocate.
  \param debug_name  Name the allocation is tracked under.
  \return            The block.
*/
// 0x838E3A38
void *UserMemcardAlloc(unsigned int size, const char *debug_name)
{
    return TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard).Alloc(size, debug_name, EA::Allocator::MEM_PERM);
}

/**
  \brief Frees a block UserMemcardAlloc gave out.
  \param ptr  The block.
*/
// 0x838E3AA8
void UserMemcardFree(void *ptr)
{
    TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard).Free(ptr, 0);
}

} // namespace Sk8

namespace EA {
namespace Memcard {

// 0x838E3B10
MemcardAllocator::MemcardAllocator()
{
    mpDefaultAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);
}

// 0x838E3B78
MemcardAllocator::~MemcardAllocator()
{
}

// 0x838E3BB0
void *MemcardAllocator::Alloc(unsigned int size, const char *debug_name, unsigned int flags)
{
    return mpDefaultAllocator->Alloc(size, debug_name, flags);
}

/// Aligned allocation; the binary ignores align and alignOffset and always asks for 16-byte alignment, offset 0.
// 0x838E3C08
void *MemcardAllocator::Alloc(unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
    return mpDefaultAllocator->Alloc(size, debug_name, flags, 16, 0);
}

// 0x838E3C70
void MemcardAllocator::Free(void *block, unsigned int size)
{
    mpDefaultAllocator->Free(block, size);
}

// 0x838E3CC0
unsigned int MemcardAllocator::GetBlockSize(void *ptr)
{
    return mpDefaultAllocator->GetBlockSize(ptr);
}

} // namespace Memcard
} // namespace EA
