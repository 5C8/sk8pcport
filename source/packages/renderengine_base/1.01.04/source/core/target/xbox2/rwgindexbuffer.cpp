// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::IndexBuffer on Xbox 360: setting up the D3D index buffer header over the indices in
/// physical memory, locking and releasing it, and its arena callbacks (while unfixed, the header holds
/// the arena object id of its index data instead of the physical address).
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/device.h"
#include "renderengine/indexbuffer.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/objecttypes.h"

#include <d3d9.h>
#include <string.h>
#include <xtl.h>

namespace renderengine {

/**
  \brief Set up an index buffer in its resource: the IndexBuffer header in main memory, the indices in
  physical memory.
  \param resource  The memory of the index buffer (see GetResourceDescriptor).
  \param params    The creation parameters: index depth 16 or 32, at least one index.
  \return          The index buffer (in the resource's main memory).
*/
// 0x834009D8
IndexBuffer *IndexBuffer::Initialize(const rw::Resource &resource, const IndexBuffer::Parameters &params)
{
#line 56
    rwASSERT(resource.GetMemoryResource() != NULL);
    rwASSERT(resource.Xbox2GetPhysicalResource() != NULL);
    rwASSERT(params.depth == 16 || params.depth == 32);
    rwASSERT(params.numIndices > 0);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(resource.GetMemoryResource());
    memset(indexBuffer, 0, sizeof(IndexBuffer));

    // The D3D header: one reference, the resource type, the initial flush range, and the indices'
    // physical address and size (rounded up to 16 bytes).
    indexBuffer->ReferenceCount = 1;
    indexBuffer->Common = D3DCOMMON_TYPE_INDEXBUFFER;
    indexBuffer->BaseFlush = D3DFLUSH_INITIAL_VALUE;
    indexBuffer->Address = reinterpret_cast<DWORD>(resource.Xbox2GetPhysicalResource());
    indexBuffer->Size = Xbox2GetPhysicalMemorySize(params);
    indexBuffer->m_numIndices = params.numIndices;

    // The index size, and the byte swap the GPU reads the big-endian indices with.
    if (params.depth == 32)
    {
        indexBuffer->Common |= D3DINDEXBUFFER_INDEX32 | (GPUENDIAN_8IN32 << D3DINDEXBUFFER_ENDIAN_SHIFT);
    }
    else
    {
        indexBuffer->Common |= GPUENDIAN_8IN16 << D3DINDEXBUFFER_ENDIAN_SHIFT;
    }

    indexBuffer->Xbox2CheckPhysicalMemoryFlags();
    return indexBuffer;
}

/**
  \brief The creation parameters of the index buffer.
  \param params  Receives the type (always TYPE_STATIC: the type is not kept), the index depth and the
                 number of indices.
*/
// 0x833FA3B8
void IndexBuffer::GetParameters(IndexBuffer::Parameters &params) const
{
    params.type = TYPE_STATIC;
    params.depth = GetDepth();
    params.numIndices = m_numIndices;
}

/**
  \brief Release the index buffer: unbind it from the device, wait until the GPU is done with it and
  clear the D3D header.
*/
// 0x83400BE8
void IndexBuffer::Release()
{
    if (Address != 0)
    {
        Destruct(this);

        if (Fence != 0)
        {
            BlockUntilNotBusy();
            Fence = 0;
            ReadFence = 0;
        }

        memset(static_cast<D3DIndexBuffer *>(this), 0, sizeof(D3DIndexBuffer));
    }

    m_numIndices = 0;
}

/**
  \brief Lock the indices for the CPU.
  \param lockFlags          LOCK_READ, LOCK_WRITE (or LOCK_READWRITE), optionally LOCK_NOOVERWRITE.
  \param lockedIndexBuffer  Receives the address and the format of the indices.
  \return                   true if the indices are locked; false if there are none or D3D failed.
*/
// 0x833FA3E8
bool IndexBuffer::Lock(unsigned int lockFlags, IndexBuffer::Locked &lockedIndexBuffer)
{
    if (Address != 0)
    {
        DWORD d3dLockFlags = 0;

        if ((lockFlags & LOCK_READ) != 0)
        {
            if ((lockFlags & LOCK_WRITE) == 0)
            {
                // A read-only lock only where the indices lie in 4 KB pages.
                if (XMemGetPageSize(reinterpret_cast<const void *>(Xbox2GetAddress())) <= 4096)
                {
                    d3dLockFlags = D3DLOCK_READONLY;
                }
            }
            else if ((lockFlags & LOCK_NOOVERWRITE) != 0)
            {
                d3dLockFlags = D3DLOCK_NOOVERWRITE;
            }
        }
        else if ((lockFlags & LOCK_WRITE) != 0 && (lockFlags & LOCK_NOOVERWRITE) != 0)
        {
            d3dLockFlags = D3DLOCK_NOOVERWRITE;
        }

        lockedIndexBuffer.indices = D3DIndexBuffer_Lock(this, 0, 0, d3dLockFlags);
        if (lockedIndexBuffer.indices != NULL)
        {
            lockedIndexBuffer.format = (Common & D3DINDEXBUFFER_INDEX32) != 0 ? D3DFMT_INDEX32 : D3DFMT_INDEX16;
            return true;
        }
    }

    return false;
}

/**
  \brief The size of an index.
  \return  32 for 32-bit indices, else 16.
*/
// 0x833FA4A8
unsigned int IndexBuffer::GetDepth() const
{
    return (Common & D3DINDEXBUFFER_INDEX32) != 0 ? 32 : 16;
}

/**
  \brief Unlock the indices.
*/
// 0x833FA4C8
void IndexBuffer::Unlock(const IndexBuffer::Locked & /*pIndexBuffer*/)
{
    D3DIndexBuffer_Unlock(this);
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the index buffer from the device.
  \param indexBuffer  The index buffer.
*/
// 0x83400C98
void IndexBuffer::Destruct(IndexBuffer *indexBuffer)
{
    Device::UnSetResource(indexBuffer);
}

/**
  \brief Arena unfix callback: clears the GPU state of the header and replaces the address of the
  indices with their arena object id.
  \param ptr     The index buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83405118
rw::core::arena::SizeAndAlignment *IndexBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 259
    rwASSERT(ptr != NULL && offset != NULL);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(ptr);

    indexBuffer->Fence = 0;
    indexBuffer->ReadFence = 0;
    indexBuffer->BaseFlush = D3DFLUSH_INITIAL_VALUE;
    offset->iterator->GetArena()->ReplaceObjectWithId(reinterpret_cast<void *&>(indexBuffer->Address));
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the indices back in place of their arena object id.
  \param ptr       The index buffer.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
// 0x83400CE0
void IndexBuffer::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 281
    rwASSERT(ptr != NULL && offset != NULL && iterator != NULL);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(ptr);

    indexBuffer->Address = reinterpret_cast<DWORD>(iterator->GetArena()->IdToObject(indexBuffer->Address));
}

/**
  \brief Arena fixup callback: puts the address of the indices in place of their arena object id and
  sets the CPU cached flag for the memory they were loaded to.
  \param ptr       The index buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x83400D78
unsigned int IndexBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 301
    rwASSERT(ptr != NULL && iterator != NULL);

    IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(ptr);

    indexBuffer->Address = reinterpret_cast<DWORD>(iterator->GetArena()->IdToObject(indexBuffer->Address));
    indexBuffer->Xbox2CheckPhysicalMemoryFlags();
    return 1;
}

/**
  \brief Endian-swaps the index buffer before it is written out; nothing to do on Xbox 360.
*/
// 0x833FA4D0
void IndexBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the index buffer after it is read in; nothing to do on Xbox 360.
*/
// 0x833FA4D8
void IndexBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading index buffers: fixup and destruct.
*/
// 0x83400E48
void IndexBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_INDEXBUFFER);

    typeReg->fixupCB = &IndexBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&IndexBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing index buffers: unfix and refix.
*/
// 0x834051B0
void IndexBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_INDEXBUFFER);

    typeReg->unfixCB = &IndexBuffer::Unfix;
    typeReg->refixCB = &IndexBuffer::Refix;
}

/**
  \brief Add the indices to an arena as an object of their own (typeless, in physical memory).
  \param arena  The arena.
  \return       The arena object id of the indices.
*/
// 0x834051F0
unsigned int IndexBuffer::Xbox2AddPhysicalMemoryToArena(rw::core::arena::Arena *arena) const
{
#line 398
    rwASSERT(arena != NULL);

    const rw::Resource indices(reinterpret_cast<void *>(Address));

    return arena->AddObject(indices, RWOBJECTTYPE_NULL, rw::ResourceDescriptor(Size, D3DINDEXBUFFER_ALIGNMENT));
}

/**
  \brief Set the CPU cached flag of the header to match the memory the indices are in: write-combined
  or uncached memory is not CPU cached.
*/
// 0x833FA4E0
void IndexBuffer::Xbox2CheckPhysicalMemoryFlags()
{
    void *address = reinterpret_cast<void *>(Address);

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
