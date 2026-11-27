// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA's memory hooks for the IJG JPEG library: allocation through an application-supplied
/// ICoreAllocator (jmemansi.cpp's jpeg_get_small/large and jpeg_free_small/large call these).
/// The library shipped without debug info, so this file was rebuilt from the binary (layout and
/// the names of statics and locals are reconstructions).

#include "jeamem.h"
#include "coreallocator/icoreallocator_interface.h"

/// The allocator all JPEG library memory comes from.
static EA::Allocator::ICoreAllocator *sJPEGAllocator;

// 0x831979D8
void EAJPEGSetAllocator(EA::Allocator::ICoreAllocator *allocator)
{
    sJPEGAllocator = allocator;
}

// 0x831979E8
void *EAJPEGMalloc(size_t size)
{
    if (sJPEGAllocator != NULL)
        return sJPEGAllocator->Alloc(size, "", EA::Allocator::MEM_PERM);
    return NULL;
}

// 0x83197A28
void EAJPEGFree(void *block)
{
    if (sJPEGAllocator != NULL)
        sJPEGAllocator->Free(block, 0);
}
