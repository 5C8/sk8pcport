// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexBufferHelper: a vertex buffer created from a list of vertex element formats (the
/// helper works out the stride and the buffer size from them).
///
/// The assert carries the line number it had in the original header (the binary's __LINE__ value); a
/// #line directive in front of it sets it.

#ifndef RENDERENGINE_VERTEXBUFFERHELPER_H
#define RENDERENGINE_VERTEXBUFFERHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/device.h"
#include "renderengine/vertexbuffer.h"
#include "renderengine/vertexdescriptor.h"

namespace renderengine {

/// A vertex buffer described by its element formats: the stride is the sum of the elements' sizes.
class VertexBufferHelper : public VertexBuffer
{
public:
    /// Creation parameters: the number of vertices and the format of each element (up to
    /// VertexDescriptor::MaxNumElements, the first VERTEXFORMAT_UNUSED ends the list).
    class Parameters : public VertexBuffer::Parameters
    {
        friend class VertexBufferHelper;

    protected:
        unsigned int numVertices;
        VertexFormat elementFormats[16];
        unsigned int numElements;
        unsigned int stride;

    public:
        /**
          \brief No vertices and no elements (every element format VERTEXFORMAT_UNUSED).
        */
        // 0x82EF2308
        Parameters()
        : numVertices(0),
          stride(0)
        {
            for (unsigned int elementIndex = 0; elementIndex < VertexDescriptor::MaxNumElements; ++elementIndex)
            {
                elementFormats[elementIndex] = VERTEXFORMAT_UNUSED;
            }
        }

        // 0x82EDDB38
        void SetNumVertices(unsigned int verts)
        {
            numVertices = verts;
        }

        /**
          \brief Sets the format of one vertex element.
          \param elementIndex  The element (below VertexDescriptor::MaxNumElements).
          \param format        Its format.
        */
        // 0x82EDDB48
        void SetElementFormat(unsigned int elementIndex, VertexFormat format)
        {
#line 138
            rwASSERT(elementIndex < VertexDescriptor::MaxNumElements);
            elementFormats[elementIndex] = format;
        }

        unsigned int GetNumVertices() const;

        VertexFormat GetElementFormat(unsigned int) const;

        /**
          \brief Counts the elements (up to the first VERTEXFORMAT_UNUSED) and works out the
                 stride and the buffer size from them.
        */
        // 0x82EF2350
        void CalculateBufferSize()
        {
            numElements = 0;
            while (elementFormats[numElements] != VERTEXFORMAT_UNUSED)
            {
                ++numElements;
            }

            stride = VertexBufferHelper::CalculateStride(elementFormats, numElements);
            bufferSize = numVertices * stride;
        }
    };

protected:
    static unsigned int m_elementStrides[16];
    static unsigned int m_elementComponents[16];

public:
    /**
      \brief The resources a vertex buffer with these parameters needs.
      \param params  The parameters: their stride and buffer size are calculated first.
      \return       The vertex buffer's resource descriptor.
    */
    // 0x82F05278
    static rw::ResourceDescriptor GetResourceDescriptor(VertexBufferHelper::Parameters &params)
    {
        params.CalculateBufferSize();
        return VertexBuffer::GetResourceDescriptor(params);
    }

    /**
      \brief Creates a vertex buffer in a resource.
      \param resource  The resource (as GetResourceDescriptor described it).
      \param params    The parameters: their stride and buffer size are calculated first.
      \return         The vertex buffer.
    */
    // 0x82EF23F0
    static VertexBufferHelper *Initialize(const rw::Resource &resource, VertexBufferHelper::Parameters &params)
    {
        params.CalculateBufferSize();
        return static_cast<VertexBufferHelper *>(VertexBuffer::Initialize(resource, params));
    }

    static unsigned int CalculateStride(const VertexFormat *formats, const unsigned int numElements);

    bool Lock(VertexBuffer::BatchIterator &batchIterator, const VertexBufferHelper::Parameters &params, const unsigned int flags, unsigned int minVertex, unsigned int numVertices);

    void Unlock(const VertexBuffer::BatchIterator &batchIterator, const VertexBufferHelper::Parameters &params);

protected:
    void EndianSwap(const VertexBufferHelper::Parameters &params, void *buffer, unsigned int numVerts);

public:
    VertexBufferHelper();

    ~VertexBufferHelper();
};

} // namespace renderengine

#endif // RENDERENGINE_VERTEXBUFFERHELPER_H
