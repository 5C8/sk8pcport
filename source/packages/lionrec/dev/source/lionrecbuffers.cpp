// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECBuffers: creates, locks and frees the double-buffered vertex and index buffers of the Lion
/// particle renderer.

#include "ext-include/coreallocator/itaggedallocator.h"
#include "lionrec/lionrecbuffers.h"
#include "renderengine/indexbuffer.h"
#include "renderengine/vertexbufferhelper.h"
#include "renderengine/vertexdescriptor.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/xallocator.h"

#include <xtl.h>

/// The XAllocator singleton; its particles category resource allocator holds every Lion render buffer.
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;

/**
  \brief Constructor: no buffers yet (Init creates them), nothing locked.
*/
// 0x837AF058
LionRECBuffers::LionRECBuffers()
  : mBatchSize(0),
    mpVertices(NULL),
    mpIndices(NULL),
    mpAllocator(NULL)
{
    for (unsigned int bufferIndex = 0; bufferIndex < kMAX_BUFFERS; ++bufferIndex)
    {
        mLocked[bufferIndex] = false;
    }
}

// 0x837AC530
LionRECBuffers::~LionRECBuffers()
{
}

/**
  \brief Creates the kMAX_BUFFERS vertex buffers and index buffers.
  \param apAllocator        Allocator; unused (the buffers come from the particles category's
                            resource allocator).
  \param pVertexDescriptor  Vertex format of the vertex buffers.
  \param aVertexCount       Number of vertices in each vertex buffer.
  \param aIndexCount        Number of indices in each index buffer.
*/
// 0x837B1990
void LionRECBuffers::Init(EA::Allocator::ITaggedAllocator *apAllocator, renderengine::VertexDescriptor *pVertexDescriptor, const unsigned int aVertexCount, const unsigned int aIndexCount)
{
    for (unsigned int bufferIndex = 0; bufferIndex < kMAX_BUFFERS; ++bufferIndex)
    {
        mpVertexBuffers[bufferIndex] = VertexBufferCreate(aVertexCount, mpResVertices[bufferIndex], pVertexDescriptor);
        mpIndexBuffers[bufferIndex] = IndexBufferCreate(aIndexCount, mpResIndices[bufferIndex]);
        mLocked[bufferIndex] = false;
    }
}

/**
  \brief Releases every vertex and index buffer and frees their resources.
*/
// 0x837AF0E8
void LionRECBuffers::DeInit()
{
    rw::IResourceAllocator &resourceAllocator = XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Particles);

    for (unsigned int bufferIndex = 0; bufferIndex < kMAX_BUFFERS; ++bufferIndex)
    {
        mpIndexBuffers[bufferIndex]->Release();
        resourceAllocator.Free(mpResIndices[bufferIndex]);
        mpVertexBuffers[bufferIndex]->Release();
        resourceAllocator.Free(mpResVertices[bufferIndex]);
    }
}

/**
  \brief Locks a vertex buffer for writing and starts a batch on it (nothing happens when it is
         locked already).
  \param bufferIndex  Index of the vertex buffer (below kMAX_BUFFERS).
  \param vertexIter   Vertex iterator the batch sets up to write the buffer.
  \return             The locked vertices.
*/
// 0x837ADF40
void *LionRECBuffers::Lock(unsigned int bufferIndex, renderengine::VertexIteratorBaseClass &vertexIter)
{
    if (!mLocked[bufferIndex])
    {
        mpVertexBuffers[bufferIndex]->Lock(renderengine::VertexBuffer::LOCK_WRITE, mBatchIterator, 0, 0);
        mBatchIterator.BeginBatch(mBatchSize, vertexIter);
        mpVertices = mBatchIterator.GetLockedBuffer();
        mLocked[bufferIndex] = true;
    }

    return mpVertices;
}

/**
  \brief Ends the batch on a locked vertex buffer and unlocks it (nothing happens when it is not
         locked).
  \param bufferIndex  Index of the vertex buffer (below kMAX_BUFFERS).
  \param vertexIter   Vertex iterator passed to Lock.
*/
// 0x837AE028
void LionRECBuffers::Unlock(unsigned int bufferIndex, renderengine::VertexIteratorBaseClass &vertexIter)
{
    if (mLocked[bufferIndex])
    {
        mpVertices = NULL;
        mBatchIterator.EndBatch(vertexIter);
        mBatchSize = 0;
        mpVertexBuffers[bufferIndex]->Unlock(mBatchIterator);
        mLocked[bufferIndex] = false;
    }
}

/**
  \brief Creates a 16-bit index buffer for particle quads: indices (0, 1, 2, 3, 2, 1) per quad of
         four vertices, the indices after the last whole quad set to 0xFFFF.
  \param aCount  Number of indices.
  \param aRes    Receives the index buffer's resource.
  \return        The index buffer, NULL when it could not be created.
*/
// 0x837AF1A0
renderengine::IndexBuffer *LionRECBuffers::IndexBufferCreate(const unsigned int aCount, rw::Resource &aRes)
{
    rw::IResourceAllocator &resourceAllocator = XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Particles);

    renderengine::IndexBuffer::Parameters lParams;
    rw::ResourceDescriptor lResDes;
    lParams.SetNumIndices(aCount);
    lParams.SetDepth(16);
    lResDes = renderengine::IndexBuffer::GetResourceDescriptor(lParams);
    aRes = resourceAllocator.Allocate(lResDes, "IndexBuffer");

    renderengine::IndexBuffer *indexBuffer = renderengine::IndexBuffer::Initialize(aRes, lParams);
    if (indexBuffer != NULL)
    {
        renderengine::IndexBuffer::Locked lLockBuffer;
        if (indexBuffer->Lock(renderengine::IndexBuffer::LOCK_WRITE, lLockBuffer))
        {
            unsigned short *indices = static_cast<unsigned short *>(lLockBuffer.indices);
            const unsigned short numIndices = static_cast<unsigned short>(aCount);
            unsigned short index = 0;
            unsigned short vertex = 0;

            // Two triangles per quad: (0, 1, 2) and (3, 2, 1).
            for (; index + 6 < numIndices; index += 6)
            {
                indices[index + 0] = vertex;
                indices[index + 1] = vertex + 1;
                indices[index + 2] = vertex + 2;
                indices[index + 3] = vertex + 3;
                indices[index + 4] = vertex + 2;
                indices[index + 5] = vertex + 1;
                vertex += 4;
            }

            for (; index < aCount; ++index)
            {
                indices[index] = 0xFFFF;
            }

            indexBuffer->Unlock(lLockBuffer);
        }
    }

    return indexBuffer;
}

/**
  \brief Creates a vertex buffer with the element formats of a vertex descriptor.
  \param vNumVertices       Number of vertices.
  \param aRes               Unused: the buffer's resource is allocated into a local and never
                            stored (DeInit frees the still empty aRes).
  \param pVertexDescriptor  Vertex format.
  \return                   The vertex buffer.
*/
// 0x837AF3B0
renderengine::VertexBuffer *LionRECBuffers::VertexBufferCreate(const unsigned int vNumVertices, rw::Resource &aRes, renderengine::VertexDescriptor *pVertexDescriptor)
{
    rw::IResourceAllocator &resourceAllocator = XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Particles);

    renderengine::VertexBufferHelper::Parameters params;
    params.SetNumVertices(vNumVertices);

    renderengine::VertexDescriptor::Parameters descriptorParams;
    pVertexDescriptor->GetParameters(descriptorParams);
    for (unsigned int elementIndex = 0; elementIndex < pVertexDescriptor->GetNumElements(); ++elementIndex)
    {
        params.SetElementFormat(elementIndex, descriptorParams.GetElementFormat(elementIndex));
    }

    rw::Resource vertexBufferResource = resourceAllocator.Allocate(renderengine::VertexBufferHelper::GetResourceDescriptor(params));
    return renderengine::VertexBufferHelper::Initialize(vertexBufferResource, params);
}
