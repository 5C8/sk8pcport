// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexBuffer, PC target: the RW4w32 vertex buffer header (rw4w32_abi.h Rw4VertexBuffer,
/// the Xbox object's 40 bytes) whose vertex data (Xbox element encodings, byte-swapped per element) lives in
/// the GPU-data base resource, with its creation parameters and the BatchIterator that a lock returns.
/// Lock returns the CPU copy; Unlock marks it dirty and the PC device re-uploads it before the next draw
/// that uses it (docs/design_render_pc.md 6.4).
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

#include "rw4w32_abi.h"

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

/// A vertex buffer: the Rw4VertexBuffer header; the vertex data is a separate GPU-data resource.
class VertexBuffer : public Rw4VertexBuffer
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
        rwASSERT(data.raw != 0);

        if (regionSize == 0)
        {
            regionSize = bufferSize;
        }

        // PC: the CPU copy is the locked memory (no GPU-side lock, no wait: a buffer the GPU still
        // reads keeps its uploaded copy until the next upload).
        unsigned char *lockedBuffer = PCLock(flags);
        batchIterator.Initialize(lockedBuffer + regionOffset, regionSize, this, flags);
        return true;
    }

    // 0x82DF0C60
    void Unlock(const VertexBuffer::BatchIterator &batchIterator)
    {
        PCUnlock(batchIterator.m_flags);
    }

    /// PC: the CPU copy of the vertex data (allocates one for a buffer that has none).
    unsigned char *PCLock(unsigned int flags);

    /// PC: a write lock ended: mark the CPU copy dirty (RW4_RES_CPU_DIRTY) for the device to re-upload.
    void PCUnlock(unsigned int flags);

    void GetParameters(VertexBuffer::Parameters &params) const;

    static unsigned int GetVertexFormatSize(VertexFormat vertexFormat);

    unsigned int GetType() const;

    // 0x82DF0C68
    unsigned int GetBufferSize() const
    {
        return bufferSize;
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
    /// PC: the address of the CPU copy of the vertex data (RW4w32 pointers are 32 bits).
    unsigned int Xbox2GetAddress() const
    {
        return static_cast<unsigned int>(data.raw);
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
