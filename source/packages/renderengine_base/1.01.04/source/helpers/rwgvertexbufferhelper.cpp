// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexBufferHelper: the vertex stride of a list of element formats, and locking and
/// unlocking a range of vertices (offsets and sizes in vertices, scaled by the parameters' stride).
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/memorymanagement.h"
#include "renderengine/vertexbufferhelper.h"

#include <xtl.h>

namespace renderengine {

unsigned int VertexBufferHelper::m_elementComponents[16];
unsigned int VertexBufferHelper::m_elementStrides[16];

/**
  \brief The size of one vertex made of the given elements.
  \param formats      The element formats.
  \param numElements  The number of formats.
  \return             The sum of the formats' strides, in bytes.
*/
// 0x83409890
unsigned int VertexBufferHelper::CalculateStride(const VertexFormat *formats, const unsigned int numElements)
{
    unsigned int stride = 0;

    for (unsigned int elementIndex = 0; elementIndex < numElements; ++elementIndex)
    {
        stride += VertexFormatGetStride(formats[elementIndex]);
    }

    return stride;
}

/**
  \brief Locks numVertices vertices from minVertex on for the CPU.
  \param batchIterator  Receives the locked region.
  \param params         The parameters the buffer was created with (their stride must be calculated).
  \param flags          The VertexBuffer lock flags.
  \param minVertex      The first vertex to lock.
  \param numVertices    The number of vertices to lock.
  \return               What VertexBuffer::Lock returns.
*/
// 0x8340ABC0
bool VertexBufferHelper::Lock(VertexBuffer::BatchIterator &batchIterator, const VertexBufferHelper::Parameters &params, const unsigned int flags, unsigned int minVertex, unsigned int numVertices)
{
#line 76
    rwASSERTM(params.stride != 0, ("Size information has not been calculated for the given params.  Call params.CalculateBufferSize()"));

    const unsigned int regionOffset = params.stride * minVertex;
    const unsigned int regionSize = params.stride * numVertices;

    // A failed lock returns VertexBuffer::Lock's result as it is, a successful one true.
    bool locked = VertexBuffer::Lock(flags, batchIterator, regionOffset, regionSize);
    if (!locked)
    {
        return locked;
    }

    return true;
}

/**
  \brief Unlocks the region locked by Lock.
  \param batchIterator  The locked region.
  \param params         The parameters the buffer was created with (their stride must be calculated).
*/
// 0x8340AC78
void VertexBufferHelper::Unlock(const VertexBuffer::BatchIterator &batchIterator, const VertexBufferHelper::Parameters &params)
{
#line 104
    rwASSERTM(params.stride != 0, ("Size information has not been calculated for the given params.  Call params.CalculateBufferSize()"));
    VertexBuffer::Unlock(batchIterator);
}

/**
  \brief Byte-swaps vertex data: empty on this platform.
*/
// 0x834098D8
void VertexBufferHelper::EndianSwap(const VertexBufferHelper::Parameters & /*params*/, void * /*buffer*/, unsigned int /*numVerts*/)
{
}

} // namespace renderengine
