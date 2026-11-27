// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::IndexBuffer, PC target (twin of target/xbox2/rwgindexbuffer.cpp): the 16-byte PC Rw4IndexBuffer
/// (index count, data, RHI buffer, flags; Burnout Paradise PC layout)
/// over little-endian 16 or 32 bit indices in the GPU-data base resource, CPU locks on that copy, and the
/// arena callbacks (while unfixed, the header holds the arena object id of its index data). The PC device
/// creates the RHI buffer and uploads the indices when the buffer is first bound, and again after an
/// Unlock (docs/design_render_pc.md 3.4 / 6.4).

#include "renderengine/device.h"
#include "renderengine/indexbuffer.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/objecttypes.h"

#include "re_pc_texture.h"
#include "rwgpcinternal.h"

#include <string.h>
#include <xtl.h>

namespace renderengine {

/**
  \brief Set up an index buffer in its resource: the IndexBuffer header in main memory, the indices in the
  GPU-data resource (BASERESOURCE_PHYSICAL is that class on PC).
  \param resource  The memory of the index buffer (see GetResourceDescriptor).
  \param params    The creation parameters: index depth 16 or 32, at least one index.
  \return          The index buffer (in the resource's main memory).
*/
IndexBuffer *IndexBuffer::Initialize(const rw::Resource &resource, const IndexBuffer::Parameters &params)
{
#line 56
    rwASSERT(resource.GetMemoryResource() != NULL);
    rwASSERT(resource.Xbox2GetPhysicalResource() != NULL);
    rwASSERT(params.depth == 16 || params.depth == 32);
    rwASSERT(params.numIndices > 0);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(resource.GetMemoryResource());
    memset(indexBuffer, 0, sizeof(IndexBuffer));

    indexBuffer->flags = RE_PC_BUF_PENDING;
    if (params.depth == 32)
    {
        indexBuffer->flags |= RW4_INDEXBUFFER_FLAG_INDEX32;
    }
    indexBuffer->data.Set(static_cast<uint8_t *>(resource.Xbox2GetPhysicalResource()));
    indexBuffer->numIndices = params.numIndices;
    return indexBuffer;
}

/**
  \brief The creation parameters of the index buffer.
  \param params  Receives the type (always TYPE_STATIC: the type is not kept), the index depth and the
                 number of indices.
*/
void IndexBuffer::GetParameters(IndexBuffer::Parameters &params) const
{
    params.type = TYPE_STATIC;
    params.depth = GetDepth();
    params.numIndices = numIndices;
}

/**
  \brief Release the index buffer: unbind it from the device, retire its GPU copy and clear the header.
*/
void IndexBuffer::Release()
{
    if (data.raw != 0)
    {
        Destruct(this);
        memset(static_cast<Rw4IndexBuffer *>(this), 0, sizeof(Rw4IndexBuffer));
    }

    numIndices = 0;
}

/**
  \brief Lock the indices for the CPU: on PC the CPU copy is the locked memory.
  \param lockFlags          LOCK_READ, LOCK_WRITE (or LOCK_READWRITE), optionally LOCK_NOOVERWRITE.
  \param lockedIndexBuffer  Receives the address and the format of the indices.
  \return                   true if the indices are locked; false if there are none.
*/
bool IndexBuffer::Lock(unsigned int lockFlags, IndexBuffer::Locked &lockedIndexBuffer)
{
    if (data.raw != 0)
    {
        lockedIndexBuffer.indices = data.Get();
        lockedIndexBuffer.format = (flags & RW4_INDEXBUFFER_FLAG_INDEX32) != 0 ? D3DFMT_INDEX32 : D3DFMT_INDEX16;
        if ((lockFlags & LOCK_WRITE) != 0)
        {
            // Unlock does not see the lock flags: remember that the copy may change.
            pc::SetFlags(flags, RE_PC_BUF_DYNAMIC);
        }
        return true;
    }

    return false;
}

/**
  \brief The size of one index.
  \return  32 or 16 (bits).
*/
unsigned int IndexBuffer::GetDepth() const
{
    return (flags & RW4_INDEXBUFFER_FLAG_INDEX32) != 0 ? 32 : 16;
}

/**
  \brief Unlock the indices: the device re-uploads them before the next draw that reads them.
*/
void IndexBuffer::Unlock(const IndexBuffer::Locked & /*pIndexBuffer*/)
{
    if ((flags & RE_PC_BUF_DYNAMIC) != 0)
    {
        pc::SetFlags(flags, RE_PC_BUF_DIRTY);
    }
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the index buffer from the device and
  retires its GPU copy.
  \param indexBuffer  The index buffer.
*/
void IndexBuffer::Destruct(IndexBuffer *indexBuffer)
{
    Device::UnSetResource(indexBuffer);
    re_pc::IndexBufferDestroyed(indexBuffer);
}

/**
  \brief Arena unfix callback: clears the run-time state of the header and replaces the address of the
  indices with their arena object id.
  \param ptr     The index buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
rw::core::arena::SizeAndAlignment *IndexBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 259
    rwASSERT(ptr != NULL && offset != NULL);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(ptr);
    indexBuffer->buffer.raw = 0;
    indexBuffer->flags &= RW4_INDEXBUFFER_FLAG_INDEX32;
    offset->iterator->GetArena()->ReplaceObjectWithId(reinterpret_cast<void *&>(indexBuffer->data));
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the indices back in place of their arena object id.
  \param ptr       The index buffer.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
void IndexBuffer::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 281
    rwASSERT(ptr != NULL && offset != NULL && iterator != NULL);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(ptr);
    indexBuffer->data.Set(static_cast<uint8_t *>(iterator->GetArena()->IdToObject(indexBuffer->data.raw)));
}

/**
  \brief Arena fixup callback: puts the address of the indices in place of their arena object id; the
  device uploads them on first use.
  \param ptr       The index buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
unsigned int IndexBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 301
    rwASSERT(ptr != NULL && iterator != NULL);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(ptr);
    indexBuffer->data.Set(static_cast<uint8_t *>(iterator->GetArena()->IdToObject(indexBuffer->data.raw)));
    indexBuffer->buffer.raw = 0;
    indexBuffer->flags = (indexBuffer->flags & RW4_INDEXBUFFER_FLAG_INDEX32) | RE_PC_BUF_PENDING;
    return 1;
}

/**
  \brief Endian-swaps the index buffer before it is written out; nothing to do (the converter writes
  little-endian RW4w32 arenas).
*/
void IndexBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the index buffer after it is read in; nothing to do (RW4w32 is little-endian).
*/
void IndexBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading index buffers: fixup and destruct.
*/
void IndexBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_INDEXBUFFER);

    typeReg->fixupCB = &IndexBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&IndexBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing index buffers: unfix and refix.
*/
void IndexBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_INDEXBUFFER);

    typeReg->unfixCB = &IndexBuffer::Unfix;
    typeReg->refixCB = &IndexBuffer::Refix;
}

/**
  \brief Add the indices to an arena as an object of their own (typeless).
  \param arena  The arena.
  \return       The arena object id of the indices.
*/
unsigned int IndexBuffer::Xbox2AddPhysicalMemoryToArena(rw::core::arena::Arena *arena) const
{
#line 398
    rwASSERT(arena != NULL);

    const rw::Resource indices(static_cast<void *>(data.Get()));
    return arena->AddObject(indices, RWOBJECTTYPE_NULL, rw::ResourceDescriptor((numIndices * (GetDepth() / 8) + 15) & ~15u, 16));
}

/**
  \brief PC: point the header at other index data (the GPU copy is made again on next use).
  \param address  Address of the indices.
*/
void IndexBuffer::Xbox2SetAddress(unsigned int address)
{
    data.raw = address;
    pc::SetFlags(flags, RE_PC_BUF_PENDING | RE_PC_BUF_DIRTY);
}

/**
  \brief Nothing to check on PC (no write-combined or uncached GPU memory behind the CPU copy).
*/
void IndexBuffer::Xbox2CheckPhysicalMemoryFlags()
{
}

} // namespace renderengine
