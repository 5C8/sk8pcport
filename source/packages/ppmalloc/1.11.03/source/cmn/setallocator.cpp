// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The library's default general allocator (gpEAGeneralAllocator, used by the fixed and stack
/// allocators' default core functions) and SetGeneralAllocator, which sets it.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names follow
/// the PPMalloc 1.23.04 reference).

#include "ppmalloc/EAGeneralAllocator.h"
#include "ppmalloc/EAGeneralAllocatorDebug.h"

namespace EA {
namespace Allocator {

/// The default general allocator (BB_runtime.obj, 0x84597188).
GeneralAllocator *gpEAGeneralAllocator = NULL;

/// The default general allocator as a GeneralAllocatorDebug, or NULL when it is not one
/// (BB_runtime.obj, 0x8459718C).
GeneralAllocatorDebug *gpEAGeneralAllocatorDebug = NULL;

/**
  \brief Sets the library's default general allocator; a library cannot rely on the application
         defining it, so the application calls this.
  \param pAllocator  The allocator, or NULL.
*/
// 0x830CD540
void SetGeneralAllocator(GeneralAllocator *pAllocator)
{
    gpEAGeneralAllocator = pAllocator;

    // AsInterface returns NULL when pAllocator is a plain GeneralAllocator.
    if (pAllocator)
        gpEAGeneralAllocatorDebug = (GeneralAllocatorDebug *)pAllocator->AsInterface(GeneralAllocatorDebug::kTypeId);
    else
        gpEAGeneralAllocatorDebug = NULL;
}

} // namespace Allocator
} // namespace EA
