// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA's memory hooks for the IJG JPEG library: jmemansi.cpp allocates and frees through the
/// ICoreAllocator the application sets here.
/// The library shipped without debug info, so this file was rebuilt from the binary (layout and
/// the names of statics and locals are reconstructions).

#ifndef RWMOVIE_3RDPARTY_JPEG_JEAMEM_H
#define RWMOVIE_3RDPARTY_JPEG_JEAMEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace EA { namespace Allocator { class ICoreAllocator; } }

/// Sets the allocator the JPEG library uses (NULL: allocations fail).
void EAJPEGSetAllocator(EA::Allocator::ICoreAllocator *allocator);

/// Allocates size bytes from the allocator set by EAJPEGSetAllocator; NULL if none is set.
void *EAJPEGMalloc(size_t size);

/// Frees a block from EAJPEGMalloc; does nothing if no allocator is set.
void EAJPEGFree(void *block);

#endif // RWMOVIE_3RDPARTY_JPEG_JEAMEM_H
