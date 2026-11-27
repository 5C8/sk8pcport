// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexBuffer on Xbox 360: setting up the D3D vertex buffer header over the vertices in
/// physical memory, releasing it, and its arena callbacks (while unfixed, the address bits of the
/// vertex fetch constant hold the arena object id of the vertex data instead of its physical address).
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/device.h"
#include "renderengine/memorymanagement.h"
#include "renderengine/vertexbuffer.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/objecttypes.h"

#include <d3d9.h>
#include <d3d9gpu.h>
#include <xgraphics.h>
#include <xtl.h>

namespace renderengine {

/**
  \brief The size of a vertex element of a format.
  \param vertexFormat  The vertex format.
  \return              Its size in bytes.
*/
// 0x83403630
unsigned int VertexBuffer::GetVertexFormatSize(VertexFormat format)
{
    return VertexFormatGetStride(format);
}

/**
  \brief The size of the vertex data in physical memory: the buffer size, which the vertex fetch
  constant can describe up to (1 << 24) dwords.
  \param params  The creation parameters.
  \return        The size in bytes.
*/
// 0x833FCD10
unsigned int VertexBuffer::Xbox2GetPhysicalMemorySize(const VertexBuffer::Parameters &params)
{
#line 62
    rwASSERT(params.bufferSize <= ((1<<24) * 4));
    return params.bufferSize;
}

/**
  \brief Describe the memory a vertex buffer needs: the VertexBuffer header in main memory, the
  vertices in physical memory.
  \param params  The creation parameters: a buffer type below TYPE_MAX and a non-zero size.
  \return        The resource descriptor to allocate the vertex buffer's resource with.
*/
// 0x834064E0
rw::ResourceDescriptor VertexBuffer::GetResourceDescriptor(const VertexBuffer::Parameters &params)
{
#line 71
    rwASSERT(params.bufferSize > 0);
    rwASSERTM(params.type < TYPE_MAX, ("Invalid type specification"));

    rw::ResourceDescriptor resourceDescriptor(sizeof(VertexBuffer), 4);
    resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() =
        rw::Xbox2PhysicalResourceDescriptor(Xbox2GetPhysicalMemorySize(params), D3DVERTEXBUFFER_ALIGNMENT);
    return resourceDescriptor;
}

/**
  \brief Set up a vertex buffer in its resource: the D3D header with one reference and the vertex
  fetch constant over the vertices in physical memory.
  \param resource  The memory of the vertex buffer (see GetResourceDescriptor).
  \param params    The creation parameters: a buffer type below TYPE_MAX and a non-zero size.
  \return          The vertex buffer (in the resource's main memory).
*/
// 0x83403638
VertexBuffer *VertexBuffer::Initialize(const rw::Resource &resource, const VertexBuffer::Parameters &params)
{
#line 92
    rwASSERT(resource.GetMemoryResource() != NULL);
    rwASSERT(resource.Xbox2GetPhysicalResource() != NULL);
    rwASSERT(params.bufferSize > 0);
    rwASSERTM(params.type < TYPE_MAX, ("Invalid type specification"));

    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(resource.GetMemoryResource());
    memset(vertexBuffer, 0, sizeof(VertexBuffer));

    vertexBuffer->Common = D3DCOMMON_TYPE_VERTEXBUFFER;
    vertexBuffer->ReferenceCount = 1;
    vertexBuffer->Fence = 0;
    vertexBuffer->ReadFence = 0;
    vertexBuffer->BaseFlush = D3DFLUSH_INITIAL_VALUE;
    vertexBuffer->Format.Type = GPUCONSTANTTYPE_VERTEX;
    vertexBuffer->m_bufferSize = params.bufferSize;
    // The type is kept as a byte value.
    vertexBuffer->m_type = static_cast<unsigned char>(params.type);

    void *buffer = resource.Xbox2GetPhysicalResource();
#line 112
    rwASSERT(buffer != NULL);

    const unsigned int streamsize = params.bufferSize;
#line 115
    rwASSERT(streamsize <= ((1 << 24) * 4));

    XGSetVertexBufferHeader(streamsize, 0, D3DPOOL_MANAGED, reinterpret_cast<UINT>(buffer), vertexBuffer);
#line 123
    rwASSERT(streamsize == vertexBuffer->Format.Size * 4);

    vertexBuffer->Xbox2CheckPhysicalMemoryFlags();
    return vertexBuffer;
}

/**
  \brief The creation parameters of the vertex buffer.
  \param params  Receives the buffer type and size.
*/
// 0x833FCD88
void VertexBuffer::GetParameters(VertexBuffer::Parameters &params) const
{
    params.type = m_type;
    params.bufferSize = m_bufferSize;
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the vertex buffer from the device and,
  unless it is still set, waits until the GPU is done with it and invalidates the GPU cache over the
  vertices.
  \param vertexBuffer  The vertex buffer.
*/
// 0x83403918
void VertexBuffer::Destruct(VertexBuffer *vertexBuffer)
{
    D3DDevice *device = Device::GetD3DDevice();

    Device::UnSetResource(vertexBuffer);

    if (!vertexBuffer->IsSet(device))
    {
        if (vertexBuffer->Fence != 0)
        {
            vertexBuffer->BlockUntilNotBusy();
            vertexBuffer->Fence = 0;
        }

        device->InvalidateGpuCache(reinterpret_cast<void *>(vertexBuffer->Xbox2GetAddress()), vertexBuffer->m_bufferSize, 0);
    }
}

/**
  \brief Release the vertex buffer: unbind it, release the D3D resource when D3D created it, and clear
  the header and the address of the vertices.
*/
// 0x834039A0
void VertexBuffer::Release()
{
    if (Common != 0)
    {
        Destruct(this);

        if ((Common & D3DCOMMON_D3DCREATED) != 0)
        {
            D3DVertexBuffer::Release();
        }

        Common = 0;
        m_type = 0;
        Format.BaseAddress = 0;
    }
    else
    {
        m_type = 0;
    }
}

/**
  \brief Arena unfix callback: clears the GPU state of the header and replaces the address of the
  vertices with their arena object id (in the address bits of the vertex fetch constant).
  \param ptr     The vertex buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834065D0
rw::core::arena::SizeAndAlignment *VertexBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 207
    rwASSERT(ptr != NULL && offset != NULL);

    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(ptr);
    const unsigned int id = offset->iterator->GetArena()->ObjectToId(reinterpret_cast<void *>(vertexBuffer->Xbox2GetAddress()));

#line 214
    rwASSERT(id < (1<<30));

    vertexBuffer->Fence = 0;
    vertexBuffer->ReadFence = 0;
    vertexBuffer->BaseFlush = D3DFLUSH_INITIAL_VALUE;
    vertexBuffer->Format.BaseAddress = id;
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the vertices back in place of their arena object id.
  \param ptr       The vertex buffer.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
// 0x83403A28
void VertexBuffer::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 232
    rwASSERT(ptr != NULL && offset != NULL && iterator != NULL);

    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(ptr);

    vertexBuffer->Format.BaseAddress =
        reinterpret_cast<DWORD>(iterator->GetArena()->IdToObject(vertexBuffer->Format.BaseAddress)) >> GPU_VERTEXBUFFER_ADDRESS_SHIFT;
}

/**
  \brief Arena fixup callback: puts the address of the vertices in place of their arena object id and
  sets the CPU cached flag for the memory they were loaded to.
  \param ptr       The vertex buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x83403AD0
unsigned int VertexBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 254
    rwASSERT(ptr != NULL && iterator != NULL);

    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(ptr);

    vertexBuffer->Format.BaseAddress =
        reinterpret_cast<DWORD>(iterator->GetArena()->IdToObject(vertexBuffer->Format.BaseAddress)) >> GPU_VERTEXBUFFER_ADDRESS_SHIFT;
    vertexBuffer->Xbox2CheckPhysicalMemoryFlags();
    return 1;
}

/**
  \brief Endian-swaps the vertex buffer before it is written out; nothing to do on Xbox 360.
*/
// 0x833FCDA0
void VertexBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the vertex buffer after it is read in; nothing to do on Xbox 360.
*/
// 0x833FCDA8
void VertexBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading vertex buffers: fixup and destruct.
*/
// 0x83403BB0
void VertexBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXBUFFER);

    typeReg->fixupCB = &VertexBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&VertexBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing vertex buffers: unfix and refix.
*/
// 0x834066C0
void VertexBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXBUFFER);

    typeReg->unfixCB = &VertexBuffer::Unfix;
    typeReg->refixCB = &VertexBuffer::Refix;
}

/**
  \brief Add the vertices to an arena as an object of their own (typeless, in physical memory).
  \param arena  The arena.
  \return       The arena object id of the vertices.
*/
// 0x83406700
unsigned int VertexBuffer::Xbox2AddPhysicalMemoryToArena(rw::core::arena::Arena *arena) const
{
#line 354
    rwASSERT(arena != NULL);

    const rw::Resource vertices(reinterpret_cast<void *>(Xbox2GetAddress()));

    return arena->AddObject(vertices, RWOBJECTTYPE_NULL, rw::ResourceDescriptor(m_bufferSize, D3DVERTEXBUFFER_ALIGNMENT));
}

/**
  \brief Unbind the vertex buffer from the device.
*/
// 0x83403BF0
void VertexBuffer::Xbox2UnSet()
{
    Device::UnSetResource(this);
}

/**
  \brief Set the CPU cached flag of the header to match the memory the vertices are in: write-combined
  or uncached memory is not CPU cached.
*/
// 0x833FCDB0
void VertexBuffer::Xbox2CheckPhysicalMemoryFlags()
{
    void *address = reinterpret_cast<void *>(Xbox2GetAddress());

    if (address != NULL)
    {
        if ((XQueryMemoryProtect(address) & (PAGE_WRITECOMBINE | PAGE_NOCACHE)) != 0)
        {
            Common &= ~D3DCOMMON_CPU_CACHED_MEMORY;
        }
        else
        {
            Common |= D3DCOMMON_CPU_CACHED_MEMORY;
        }
    }
}

} // namespace renderengine
