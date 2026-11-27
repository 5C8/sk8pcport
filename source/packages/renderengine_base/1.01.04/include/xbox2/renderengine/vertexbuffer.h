// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexBuffer: an Xbox 360 vertex buffer (a D3DVertexBuffer whose data lives in
/// physical memory), with its creation parameters and the BatchIterator that a lock returns.
///
/// The asserts carry the line numbers they had in the original header (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#ifndef RENDERENGINE_VERTEXBUFFER_H
#define RENDERENGINE_VERTEXBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

#include <d3d9.h>
#include <xobjbase.h>
#include <xtl.h>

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

// Defined in device.h, which includes this header: declared here (an MSVC extension) instead of
// including device.h, which would make the two headers include each other.
enum VertexFormat;

/// A vertex buffer: the D3DVertexBuffer header with its GPU vertex fetch constant; the vertex data is
/// a separate physical memory resource.
class VertexBuffer : public D3DVertexBuffer
{
public:
    /// Creation parameters of a vertex buffer.
    struct Parameters
    {
        unsigned int type;
        unsigned int bufferSize;

        // 0x82DF0BC8
        Parameters()
        : type(TYPE_STATIC),
          bufferSize(0)
        {
        }

        // 0x82EE33E0
        void SetType(unsigned int bufferType)
        {
            type = bufferType;
        }

        // 0x82EE33F0
        void SetBufferSize(unsigned int size)
        {
            bufferSize = size;
        }

        unsigned int GetType() const;

        // 0x82DF0BE0
        unsigned int GetBufferSize() const
        {
            return bufferSize;
        }
    };

    /// A locked region of a vertex buffer (filled in by Lock). Between BeginBatch and EndBatch a vertex
    /// iterator writes into the locked memory.
    class BatchIterator
    {
    protected:
        unsigned char *m_lockedBuffer;
        VertexBuffer *m_vb;
        unsigned int m_flags;
        unsigned int m_bufferSize;
        bool m_inBatch;

    public:
        // 0x82DF0C00
        BatchIterator(const VertexBuffer::BatchIterator &iterator)
        {
            *this = iterator;
        }

        // 0x82DF0BF0
        BatchIterator()
        : m_inBatch(false)
        {
        }

        /**
          \brief Starts writing vertices: points the vertex iterator at the locked memory.
          \param bufferSize      Receives the size of the whole vertex buffer.
          \param vertexIterator  The vertex iterator to write with.
          \return                Always true.
        */
        // 0x82EEEB50: BeginBatch<VertexIterator2<VertexTypeFloat3, VertexTypeFloat2> >
        // 0x837ADC88: BeginBatch<VertexIteratorBaseClass>
        template <typename T>
        bool BeginBatch(unsigned int &bufferSize, T &vertexIterator)
        {
#line 146
            rwASSERT(m_inBatch == false);
            m_inBatch = true;
            bufferSize = m_vb->GetBufferSize();
            vertexIterator.SetBuffer(m_lockedBuffer);
            return true;
        }

        /**
          \brief Ends writing vertices started by BeginBatch.
        */
        // 0x82EEECA0: EndBatch<VertexIterator2<VertexTypeFloat3, VertexTypeFloat2> >
        // 0x837ADD20: EndBatch<VertexIteratorBaseClass>
        template <typename T>
        void EndBatch(T & /*vertexIterator*/)
        {
#line 161
            rwASSERT(m_inBatch == true);
            m_inBatch = false;
        }

        // 0x82DF0C30
        void *GetLockedBuffer() const
        {
            return m_lockedBuffer;
        }

        // 0x834092B0
        unsigned int GetLockedBufferSize() const
        {
            return m_bufferSize;
        }

        unsigned int GetFlags() const;

    protected:
        // 0x82DF0C40
        void Initialize(void *lockedBuffer, unsigned int bufferSize, VertexBuffer *vb, unsigned int flags)
        {
            m_lockedBuffer = (unsigned char *)lockedBuffer;
            m_bufferSize = bufferSize;
            m_flags = flags;
            m_vb = vb;
        }

        friend class VertexBuffer;
    };

    static const unsigned int TYPE_STATIC = 0;
    static const unsigned int TYPE_READ = 2;
    static const unsigned int TYPE_MASK = 2;
    static const unsigned int TYPE_MAX = 4;
    static const unsigned int LOCK_READ = 1;
    static const unsigned int LOCK_WRITE = 2;
    static const unsigned int LOCK_NOOVERWRITE = 4;
    static const unsigned int LOCK_READWRITE = 3;
protected:
    unsigned int m_bufferSize;
    unsigned int m_type;

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const VertexBuffer::Parameters &params);

    static VertexBuffer *Initialize(const rw::Resource &resource, const VertexBuffer::Parameters &params);

    static void Destruct(VertexBuffer *vertexBuffer);

    void Release();

    /**
      \brief Locks a region of the vertex buffer for the CPU.
      \param flags          LOCK_READ, LOCK_WRITE (or LOCK_READWRITE), optionally LOCK_NOOVERWRITE.
      \param batchIterator  Receives the locked region.
      \param regionOffset   Byte offset of the region in the buffer.
      \param regionSize     Byte size of the region; 0 for the whole buffer.
      \return               Always true.
    */
    // 0x82DF7A20
    bool Lock(const unsigned int flags, VertexBuffer::BatchIterator &batchIterator, unsigned int regionOffset, unsigned int regionSize)
    {
#line 271
        rwASSERT(Common != 0);

        if (regionSize == 0)
        {
            regionSize = m_bufferSize;
        }

        Xbox2UnSet();

        DWORD lockFlags = 0;

        if ((flags & LOCK_READ) != 0 && (flags & LOCK_WRITE) == 0)
        {
            // A read-only lock only where the data lies in 4 KB pages.
            if (XMemGetPageSize((const void *)Xbox2GetAddress()) <= 4096)
            {
                lockFlags = D3DLOCK_READONLY;
            }
        }
        else if ((flags & LOCK_WRITE) != 0 && (flags & LOCK_NOOVERWRITE) != 0)
        {
            lockFlags = D3DLOCK_NOOVERWRITE;
        }

        unsigned char *lockedBuffer = (unsigned char *)D3DVertexBuffer_Lock(this, 0, 0, lockFlags);
        batchIterator.Initialize(lockedBuffer + regionOffset, regionSize, this, flags);
        return true;
    }

    // 0x82DF0C60
    void Unlock(const VertexBuffer::BatchIterator & /*batchIterator*/)
    {
        D3DVertexBuffer_Unlock(this);
    }

    void GetParameters(VertexBuffer::Parameters &params) const;

    static unsigned int GetVertexFormatSize(VertexFormat vertexFormat);

    unsigned int GetType() const;

    // 0x82DF0C68
    unsigned int GetBufferSize() const
    {
        return m_bufferSize;
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    static unsigned int Xbox2GetPhysicalMemorySize(const VertexBuffer::Parameters &params);

    unsigned int Xbox2AddPhysicalMemoryToArena(rw::core::arena::Arena *arena) const;

    // 0x82DF0C78
    unsigned int Xbox2GetAddress() const
    {
        return Format.BaseAddress << GPU_VERTEXBUFFER_ADDRESS_SHIFT;
    }

    void Xbox2SetAddress(unsigned int);

protected:
    VertexBuffer();

    VertexBuffer(const VertexBuffer &);

    ~VertexBuffer();

    void Xbox2UnSet();

    void Xbox2CheckPhysicalMemoryFlags();
};

} // namespace renderengine

#endif // RENDERENGINE_VERTEXBUFFER_H
