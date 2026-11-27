// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECBuffers: the double-buffered vertex and index buffers of the Lion particle renderer.

#ifndef LIONREC_LIONRECBUFFERS_H
#define LIONREC_LIONRECBUFFERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/vertexbuffer.h"

namespace EA
{
    namespace Allocator
    {
        class ITaggedAllocator;
    }
}

namespace renderengine
{
    class IndexBuffer;
    class VertexDescriptor;
    class VertexIteratorBaseClass;
}

/// Vertex and index buffers of one LionRECRender build job: kMAX_BUFFERS of each, the renderer's
/// mActiveBuffer picks the one filled and drawn; Lock maps a vertex buffer for writing through the
/// batch iterator.
class LionRECBuffers
{
public:
    static const unsigned int kMAX_BUFFERS = 2;
    unsigned int mBatchSize;
    renderengine::VertexBuffer::BatchIterator mBatchIterator;
    renderengine::VertexBuffer *mpVertexBuffers[2];
    renderengine::IndexBuffer *mpIndexBuffers[2];
    rw::Resource mpResVertices[2];
    rw::Resource mpResIndices[2];
    bool mLocked[2];
    void *mpVertices;
    void *mpIndices;
    EA::Allocator::ITaggedAllocator *mpAllocator;

    LionRECBuffers();

    virtual ~LionRECBuffers();

    void Init(EA::Allocator::ITaggedAllocator *apAllocator, renderengine::VertexDescriptor *pVertexDescriptor, const unsigned int aVertexCount, const unsigned int aIndexCount);

    void DeInit();

    void *Lock(unsigned int bufferIndex, renderengine::VertexIteratorBaseClass &vertexIter);

    void Unlock(unsigned int bufferIndex, renderengine::VertexIteratorBaseClass &vertexIter);

    renderengine::IndexBuffer *IndexBufferCreate(const unsigned int aCount, rw::Resource &aRes);

    renderengine::VertexBuffer *VertexBufferCreate(const unsigned int vNumVertices, rw::Resource &aRes, renderengine::VertexDescriptor *pVertexDescriptor);
};

#endif // LIONREC_LIONRECBUFFERS_H
