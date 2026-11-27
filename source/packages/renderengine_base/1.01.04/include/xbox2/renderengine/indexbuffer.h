// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::IndexBuffer: the Xbox 360 RenderEngine index buffer (a D3D index buffer header
/// whose 16 or 32 bit indices live in physical memory), with its creation parameters and lock data.

#ifndef RENDERENGINE_INDEXBUFFER_H
#define RENDERENGINE_INDEXBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <xobjbase.h>

namespace rw {
namespace core {
namespace arena {

class Arena;
class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace renderengine {

/// An Xbox 360 index buffer: the D3DIndexBuffer header plus the number of indices; the index data
/// is a separate physical memory resource (see GetResourceDescriptor).
class IndexBuffer : public D3DIndexBuffer
{
public:
    /// Creation parameters of an index buffer: TYPE_* flags, index depth (16 or 32 bits) and count.
    struct Parameters
    {
        unsigned int type;
        unsigned int depth;
        unsigned int numIndices;

        // 0x82E47BD0
        Parameters()
          : type(0),
            depth(0),
            numIndices(0)
        {
        }

        void SetType(unsigned int t)
        {
            type = t;
        }

        void SetDepth(unsigned int de)
        {
            depth = de;
        }

        void SetNumIndices(unsigned int num)
        {
            numIndices = num;
        }

        unsigned int GetType() const;

        unsigned int GetDepth() const
        {
            return depth;
        }

        unsigned int GetNumIndices() const
        {
            return numIndices;
        }
    };

    /// A locked index buffer: where its indices are and their format (D3DFMT_INDEX16 or INDEX32).
    struct Locked
    {
        void *indices;
        _D3DFORMAT format;
    };

    static const unsigned int TYPE_STATIC = 0;
    static const unsigned int TYPE_READ = 2;
    static const unsigned int TYPE_MASK = 2;
    static const unsigned int LOCK_READ = 1;
    static const unsigned int LOCK_WRITE = 2;
    static const unsigned int LOCK_READWRITE = 3;
    static const unsigned int LOCK_NOOVERWRITE = 8;
protected:
    unsigned int m_numIndices;

public:
    /**
    \brief Describe the memory an index buffer needs: the IndexBuffer object in main memory and its
    indices in physical memory.
    \param params  The creation parameters of the index buffer.
    \return        The resource descriptor to allocate the index buffer's resource with.
    */
    // 0x82EBD0F0
    static rw::ResourceDescriptor GetResourceDescriptor(const IndexBuffer::Parameters &params)
    {
        rw::ResourceDescriptor resourceDescriptor(sizeof(IndexBuffer), 4);
        resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() =
            rw::Xbox2PhysicalResourceDescriptor(Xbox2GetPhysicalMemorySize(params), 4);
        return resourceDescriptor;
    }

    static IndexBuffer *Initialize(const rw::Resource &resource, const IndexBuffer::Parameters &params);

    static void Destruct(IndexBuffer *indexBuffer);

    void Release();

    bool Lock(unsigned int lockFlags, IndexBuffer::Locked &lockedIndexBuffer);

    void Unlock(const IndexBuffer::Locked &pIndexBuffer);

    void GetParameters(IndexBuffer::Parameters &params) const;

    unsigned int GetNumIndices() const
    {
        return m_numIndices;
    }

    unsigned int GetDepth() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    /**
    \brief Size of the index data of an index buffer.
    \param params  The creation parameters of the index buffer.
    \return        The size in bytes of its indices (2 bytes each at depth 16, else 4), rounded up
                   to a multiple of 16.
    */
    // 0x82EB6CD8
    static unsigned int Xbox2GetPhysicalMemorySize(const IndexBuffer::Parameters &params)
    {
        const unsigned int indexSize = (params.depth == 16) ? 2 : 4;
        return (params.numIndices * indexSize + 15) & ~15u;
    }

    unsigned int Xbox2AddPhysicalMemoryToArena(rw::core::arena::Arena *arena) const;

    unsigned int Xbox2GetAddress() const
    {
        return Address;
    }

    void Xbox2SetAddress(unsigned int);

protected:
    IndexBuffer(const IndexBuffer &);

    IndexBuffer();

    ~IndexBuffer();

    void Xbox2CheckPhysicalMemoryFlags();
};

} // namespace renderengine

#endif // RENDERENGINE_INDEXBUFFER_H
