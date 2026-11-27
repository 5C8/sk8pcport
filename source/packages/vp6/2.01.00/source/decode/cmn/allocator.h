// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The allocator of the vp6 libraries: every allocation of the decoder and encoder goes through vp6::Alloc and
/// vp6::Free, to the ICoreAllocator the application sets (malloc and free when none is set).
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (vp6
/// 2.02.01 allocator.cpp and duck_mem.cpp include it); the declarations are those of allocator.cpp's functions.

#ifndef VP6_ALLOCATOR_H
#define VP6_ALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace vp6 {

void SetAllocator(EA::Allocator::ICoreAllocator *allocator);
EA::Allocator::ICoreAllocator *GetAllocator();

void *Alloc(unsigned int size);
void Free(void *ptr);

} // namespace vp6

#endif // VP6_ALLOCATOR_H
