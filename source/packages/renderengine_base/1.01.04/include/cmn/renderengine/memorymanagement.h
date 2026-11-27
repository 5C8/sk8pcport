// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Render engine memory: the allocator its resources come from, and the byte size of a vertex element format.

#ifndef RENDERENGINE_MEMORYMANAGEMENT_H
#define RENDERENGINE_MEMORYMANAGEMENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/device.h"
#include "rw/core/resource/resourceallocator.h"

namespace renderengine {

/**
  \brief The allocator for render engine resources: the one SetRenderEngineAllocator set, otherwise the
         default allocator of rw::ResourceAllocatorRegistry. Locks the allocator against later changes.
*/
rw::IResourceAllocator *GetRenderEngineAllocator();

/**
  \brief The size in bytes of one vertex element of a format.
*/
unsigned int VertexFormatGetStride(VertexFormat vertexFormat);

} // namespace renderengine

#endif // RENDERENGINE_MEMORYMANAGEMENT_H
