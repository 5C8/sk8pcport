// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::MeshHelper: a resource that groups the index buffers and vertex buffers of a mesh.
///
/// The asserts carry the line numbers they had in the original header (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#ifndef RENDERENGINE_MESHHELPER_H
#define RENDERENGINE_MESHHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/device.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace renderengine {

class IndexBuffer;
class VertexBuffer;

/// The buffers of a mesh: m_numIndexBuffers index buffers and m_numVertexBuffers vertex buffers, whose
/// pointers follow the counts (m_buffers is the start of that variable-length array).
class MeshHelper
{
public:
    /// Creation parameters: one slot per device index buffer and vertex buffer stream, NULL when unused.
    class Parameters
    {
        friend class MeshHelper;

    protected:
        IndexBuffer *indexBuffers[1];
        VertexBuffer *vertexBuffers[16];

    public:
        // 0x82DEF8E8
        Parameters()
        {
            for (unsigned int i = 0; i < Device::MaxNumIndexBuffers; ++i)
            {
                indexBuffers[i] = NULL;
            }
            for (unsigned int i = 0; i < Device::MaxNumVertexBuffers; ++i)
            {
                vertexBuffers[i] = NULL;
            }
        }

        // 0x82EB6640
        void SetIndexBuffer(IndexBuffer *indexBuffer, unsigned int id)
        {
#line 120
            rwASSERT(id < Device::MaxNumIndexBuffers);
            indexBuffers[id] = indexBuffer;
        }

        // 0x82EB66D8
        void SetVertexBuffer(VertexBuffer *vertexBuffer, unsigned int id)
        {
#line 129
            rwASSERT(id < Device::MaxNumVertexBuffers);
            vertexBuffers[id] = vertexBuffer;
        }

        // 0x82DEF918
        const IndexBuffer *GetIndexBuffer(unsigned int id) const
        {
#line 138
            rwASSERT(id < Device::MaxNumIndexBuffers);
            return indexBuffers[id];
        }

        // 0x82DEF9C8
        const VertexBuffer *GetVertexBuffer(unsigned int id) const
        {
#line 146
            rwASSERT(id < Device::MaxNumVertexBuffers);
            return vertexBuffers[id];
        }

    protected:
        unsigned int CountVertexBuffers() const;

        unsigned int CountIndexBuffers() const;
    };

protected:
    unsigned int m_numIndexBuffers;
    unsigned int m_numVertexBuffers;
    void *m_buffers[1];

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const MeshHelper::Parameters &params);

    static MeshHelper *Initialize(const rw::Resource &resource, const MeshHelper::Parameters &params);

    static void Destruct(MeshHelper *mesh);

    void Release();

    void GetParameters(MeshHelper::Parameters &params) const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

protected:
    MeshHelper();

    MeshHelper(const MeshHelper &);

    ~MeshHelper();
};

} // namespace renderengine

#endif // RENDERENGINE_MESHHELPER_H
