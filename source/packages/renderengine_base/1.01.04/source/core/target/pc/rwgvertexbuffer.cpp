// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexBuffer, PC target (twin of target/xbox2/rwgvertexbuffer.cpp): the 16-byte PC
/// Rw4VertexBuffer (data, RHI buffer, size, run-time word; Burnout Paradise PC layout) over the vertex data in the GPU-data base resource (Xbox element encodings, each element
/// byte-swapped to little-endian by the converter, design 2.3), CPU locks on that copy, and the arena
/// callbacks. The PC device uploads static buffers once into an RHI buffer; a buffer whose contents
/// change after its first upload is copied into the frame vertex ring whenever it is dirty (design 6.4).

#include "renderengine/device.h"
#include "renderengine/vertexbuffer.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/objecttypes.h"

#include "re_pc_texture.h"
#include "rwgpcinternal.h"

#include <string.h>
#include <xtl.h>

namespace renderengine {

unsigned int VertexFormatGetStride(VertexFormat vertexFormat);

/**
  \brief The size of a vertex element of a format.
  \param format  The vertex format.
  \return        Its size in bytes.
*/
unsigned int VertexBuffer::GetVertexFormatSize(VertexFormat format)
{
    return VertexFormatGetStride(format);
}

/**
  \brief The size of the vertex data: the buffer size.
  \param params  The creation parameters.
  \return        The size in bytes.
*/
unsigned int VertexBuffer::Xbox2GetPhysicalMemorySize(const VertexBuffer::Parameters &params)
{
#line 62
    rwASSERT(params.bufferSize <= ((1<<24) * 4));
    return params.bufferSize;
}

/**
  \brief Describe the memory a vertex buffer needs: the VertexBuffer header in main memory, the vertices in
  the GPU-data resource.
  \param params  The creation parameters: a buffer type below TYPE_MAX and a non-zero size.
  \return        The resource descriptor to allocate the vertex buffer's resource with.
*/
rw::ResourceDescriptor VertexBuffer::GetResourceDescriptor(const VertexBuffer::Parameters &params)
{
#line 71
    rwASSERT(params.bufferSize > 0);
    rwASSERTM(params.type < TYPE_MAX, ("Invalid type specification"));

    rw::ResourceDescriptor resourceDescriptor(sizeof(VertexBuffer), 4);
    resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() =
        rw::Xbox2PhysicalResourceDescriptor(Xbox2GetPhysicalMemorySize(params), 16);
    return resourceDescriptor;
}

/**
  \brief Set up a vertex buffer in its resource: the header with one reference over the vertices.
  \param resource  The memory of the vertex buffer (see GetResourceDescriptor).
  \param params    The creation parameters: a buffer type below TYPE_MAX and a non-zero size.
  \return          The vertex buffer (in the resource's main memory).
*/
VertexBuffer *VertexBuffer::Initialize(const rw::Resource &resource, const VertexBuffer::Parameters &params)
{
#line 92
    rwASSERT(resource.GetMemoryResource() != NULL);
    rwASSERT(resource.Xbox2GetPhysicalResource() != NULL);
    rwASSERT(params.bufferSize > 0);
    rwASSERTM(params.type < TYPE_MAX, ("Invalid type specification"));

    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(resource.GetMemoryResource());
    memset(vertexBuffer, 0, sizeof(VertexBuffer));

    vertexBuffer->bufferSize = params.bufferSize;
    // The type is kept as a byte value (in the run-time word).
    vertexBuffer->reserved = RE_PC_BUF_PENDING | (static_cast<uint32_t>(params.type & 0xFF) << RE_PC_BUF_TYPE_SHIFT);
    vertexBuffer->data.Set(static_cast<uint8_t *>(resource.Xbox2GetPhysicalResource()));
    return vertexBuffer;
}

/**
  \brief The creation parameters of the vertex buffer.
  \param params  Receives the buffer type and size.
*/
void VertexBuffer::GetParameters(VertexBuffer::Parameters &params) const
{
    params.type = GetType();
    params.bufferSize = bufferSize;
}

/**
  \brief The buffer type.
  \return  TYPE_STATIC or TYPE_READ.
*/
unsigned int VertexBuffer::GetType() const
{
    return reserved >> RE_PC_BUF_TYPE_SHIFT;
}

/**
  \brief The lock flags of the locked region.
  \return  LOCK_* flags.
*/
unsigned int VertexBuffer::BatchIterator::GetFlags() const
{
    return m_flags;
}

/**
  \brief PC: the CPU copy of the vertex data is the locked memory.
  \param flags  LOCK_* flags.
  \return       The vertex data.
*/
unsigned char *VertexBuffer::PCLock(unsigned int flags)
{
    if ((flags & LOCK_WRITE) != 0)
    {
        Xbox2UnSet();
    }
    return data.Get();
}

/**
  \brief PC: a lock ended; after a write the device re-uploads the data before the next draw.
  \param flags  The LOCK_* flags of the lock.
*/
void VertexBuffer::PCUnlock(unsigned int flags)
{
    if ((flags & LOCK_WRITE) != 0)
    {
        pc::SetFlags(reserved, RE_PC_BUF_DIRTY);
    }
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the vertex buffer from the device and
  retires its GPU copy.
  \param vertexBuffer  The vertex buffer.
*/
void VertexBuffer::Destruct(VertexBuffer *vertexBuffer)
{
    Device::UnSetResource(vertexBuffer);
    re_pc::VertexBufferDestroyed(vertexBuffer);
}

/**
  \brief Release the vertex buffer: unbind it, retire its GPU copy and clear the header.
*/
void VertexBuffer::Release()
{
    if (data.raw != 0)
    {
        Destruct(this);
        data.raw = 0;
        buffer.raw = 0;
    }
    reserved = 0;
}

/**
  \brief Arena unfix callback: clears the run-time state of the header and replaces the address of the
  vertices with their arena object id.
  \param ptr     The vertex buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
rw::core::arena::SizeAndAlignment *VertexBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 207
    rwASSERT(ptr != NULL && offset != NULL);

    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(ptr);
    const unsigned int id = offset->iterator->GetArena()->ObjectToId(static_cast<void *>(vertexBuffer->data.Get()));
#line 214
    rwASSERT(id < (1<<30));

    vertexBuffer->data.raw = id;
    vertexBuffer->buffer.raw = 0;
    vertexBuffer->reserved = 0;
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the vertices back in place of their arena object id.
  \param ptr       The vertex buffer.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
void VertexBuffer::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(ptr);
    vertexBuffer->data.Set(static_cast<uint8_t *>(iterator->GetArena()->IdToObject(vertexBuffer->data.raw)));
}

/**
  \brief Arena fixup callback: puts the address of the vertices in place of their arena object id; the
  device uploads them on first use.
  \param ptr       The vertex buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
unsigned int VertexBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 248
    rwASSERT(ptr != NULL && iterator != NULL);

    VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(ptr);
    vertexBuffer->data.Set(static_cast<uint8_t *>(iterator->GetArena()->IdToObject(vertexBuffer->data.raw)));
    vertexBuffer->buffer.raw = 0;
    vertexBuffer->reserved = RE_PC_BUF_PENDING;
    return 1;
}

/**
  \brief Endian-swaps the vertex buffer before it is written out; nothing to do (RW4w32 is little-endian).
*/
void VertexBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the vertex buffer after it is read in; nothing to do (RW4w32 is little-endian).
*/
void VertexBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading vertex buffers: fixup and destruct.
*/
void VertexBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXBUFFER);

    typeReg->fixupCB = &VertexBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&VertexBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing vertex buffers: unfix and refix.
*/
void VertexBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXBUFFER);

    typeReg->unfixCB = &VertexBuffer::Unfix;
    typeReg->refixCB = &VertexBuffer::Refix;
}

/**
  \brief Add the vertices to an arena as an object of their own (typeless).
  \param arena  The arena.
  \return       The arena object id of the vertices.
*/
unsigned int VertexBuffer::Xbox2AddPhysicalMemoryToArena(rw::core::arena::Arena *arena) const
{
    const rw::Resource vertices(static_cast<void *>(data.Get()));
    return arena->AddObject(vertices, RWOBJECTTYPE_NULL, rw::ResourceDescriptor(bufferSize, 16));
}

/**
  \brief PC: point the header at other vertex data (uploaded again on next use).
  \param address  Address of the vertices.
*/
void VertexBuffer::Xbox2SetAddress(unsigned int address)
{
    data.raw = address;
    pc::SetFlags(reserved, RE_PC_BUF_PENDING | RE_PC_BUF_DIRTY);
}

/**
  \brief Nothing to unset before a write lock on PC: the device keeps the uploaded copy the GPU reads
  until the next upload, so a bound buffer may be rewritten.
*/
void VertexBuffer::Xbox2UnSet()
{
}

/**
  \brief Nothing to check on PC.
*/
void VertexBuffer::Xbox2CheckPhysicalMemoryFlags()
{
}

} // namespace renderengine
