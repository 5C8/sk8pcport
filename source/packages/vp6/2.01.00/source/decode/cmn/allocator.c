// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The allocator of the vp6 libraries: the ICoreAllocator the application sets, used by vp6::Alloc and vp6::Free.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the static's name
/// is Skate It's, vp6::gAllocator; the Skate 2 and Skate It versions of the file give the order).

#include "vp6/type_aliases.h"
#include "allocator.h"

#include <stdlib.h>

#include "coreallocator/icoreallocator.h"

namespace vp6 {

/// The allocator set by SetAllocator; NULL until then (and after SetAllocator(NULL)).
static EA::Allocator::ICoreAllocator *gAllocator;

/**
  \brief Sets the allocator the vp6 libraries allocate from.
  \param allocator  The allocator, or NULL to use malloc and free.
*/
// 0x839CA8F8
void SetAllocator(EA::Allocator::ICoreAllocator *allocator)
{
    gAllocator = allocator;
}

/**
  \brief The allocator set by SetAllocator.
  \return  The allocator, or NULL when none is set.
*/
// 0x839CA908
EA::Allocator::ICoreAllocator *GetAllocator()
{
    return gAllocator;
}

/**
  \brief Allocates a block for the codec.
  \param size  Size in bytes.
  \return      The block, from the allocator ("VP6", permanent memory) or from malloc when none is set.
*/
// 0x839CA918
void *Alloc(unsigned int size)
{
    if (gAllocator)
    {
        return gAllocator->Alloc(size, "VP6", EA::Allocator::MEM_PERM);
    }

    return malloc(size);
}

/**
  \brief Frees a block Alloc returned.
  \param ptr  The block.
*/
// 0x839CA950
void Free(void *ptr)
{
    if (gAllocator)
    {
        gAllocator->Free(ptr, 0);
        return;
    }

    free(ptr);
}

} // namespace vp6
