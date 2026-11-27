// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexDescriptor on Xbox 360: creation from its Parameters (element layout, per-stream
/// offsets and strides, the D3D vertex declaration), the parameters to copy a descriptor with,
/// comparison and the arena callbacks.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/memorymanagement.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/arena/typereg.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <string.h>
#include <xtl.h>

/// The D3D usage and usage index each element type gets when its parameters leave them unspecified
/// (0xFF), indexed by VertexDescriptor::ElementType. ELEMENTTYPE_NA has no usage.
static const renderengine::ElementTypeParams elementTypeParamsTable[renderengine::VertexDescriptor::ELEMENTTYPE_MAX] = {
    { 0xFF, 0 },                        // ELEMENTTYPE_NA
    { D3DDECLUSAGE_POSITION, 0 },       // ELEMENTTYPE_XYZ
    { D3DDECLUSAGE_POSITION, 0 },       // ELEMENTTYPE_XYZRHW
    { D3DDECLUSAGE_NORMAL, 0 },         // ELEMENTTYPE_NORMAL
    { D3DDECLUSAGE_COLOR, 0 },          // ELEMENTTYPE_VERTEXCOLOR
    { D3DDECLUSAGE_COLOR, 1 },          // ELEMENTTYPE_PRELIT
    { D3DDECLUSAGE_TEXCOORD, 0 },       // ELEMENTTYPE_TEX0
    { D3DDECLUSAGE_TEXCOORD, 1 },       // ELEMENTTYPE_TEX1
    { D3DDECLUSAGE_TEXCOORD, 2 },       // ELEMENTTYPE_TEX2
    { D3DDECLUSAGE_TEXCOORD, 3 },       // ELEMENTTYPE_TEX3
    { D3DDECLUSAGE_TEXCOORD, 4 },       // ELEMENTTYPE_TEX4
    { D3DDECLUSAGE_TEXCOORD, 5 },       // ELEMENTTYPE_TEX5
    { D3DDECLUSAGE_TEXCOORD, 6 },       // ELEMENTTYPE_TEX6
    { D3DDECLUSAGE_TEXCOORD, 7 },       // ELEMENTTYPE_TEX7
    { D3DDECLUSAGE_BLENDINDICES, 0 },   // ELEMENTTYPE_INDICES
    { D3DDECLUSAGE_BLENDWEIGHT, 0 },    // ELEMENTTYPE_WEIGHTS
    { D3DDECLUSAGE_POSITION, 1 },       // ELEMENTTYPE_XYZ2
    { D3DDECLUSAGE_NORMAL, 0 },         // ELEMENTTYPE_NORMAL2 (usage index 0, as shipped)
    { D3DDECLUSAGE_POSITION, 0 },       // ELEMENTTYPE_XZ
    { D3DDECLUSAGE_POSITION, 0 },       // ELEMENTTYPE_Y
    { D3DDECLUSAGE_POSITION, 0 },       // ELEMENTTYPE_Y2
    { D3DDECLUSAGE_TANGENT, 0 },        // ELEMENTTYPE_TANGENT
    { D3DDECLUSAGE_BINORMAL, 0 },       // ELEMENTTYPE_BINORMAL
    { D3DDECLUSAGE_COLOR, 0 },          // ELEMENTTYPE_SPECULAR
    { D3DDECLUSAGE_FOG, 0 },            // ELEMENTTYPE_FOG
    { D3DDECLUSAGE_PSIZE, 0 },          // ELEMENTTYPE_PSIZE
    { D3DDECLUSAGE_BLENDINDICES, 1 },   // ELEMENTTYPE_INDICES2
    { D3DDECLUSAGE_BLENDWEIGHT, 1 }     // ELEMENTTYPE_WEIGHTS2
};

namespace renderengine {

enum
{
    /// Usage or usage index of a parameter element left unspecified: the element type's default from
    /// elementTypeParamsTable is used.
    kUnspecifiedUsage = 0xFF
};

/**
  \brief Describe the memory a vertex descriptor needs: the header, the used elements and one stride
  byte per element after them.
  \param params  The creation parameters; elements with format VERTEXFORMAT_UNUSED are not stored.
  \return        The resource descriptor to allocate the descriptor's resource with.
*/
// 0x834067B0
rw::ResourceDescriptor VertexDescriptor::GetResourceDescriptor(const VertexDescriptor::Parameters &params)
{
    unsigned int numElements = 0;

    for (unsigned int i = 0; i < MaxNumElements; ++i)
    {
        if (params.elements[i].format != VERTEXFORMAT_UNUSED)
        {
            ++numElements;
        }
    }

#line 117
    rwASSERT(numElements > 0);

    // m_elements already holds the first element.
    const unsigned int size = sizeof(VertexDescriptor) + (numElements - 1) * sizeof(Element) +
                              numElements * sizeof(unsigned char);

    return rw::ResourceDescriptor(size, 4);
}

/**
  \brief Make a vertex descriptor in its resource: copy the used elements, fill in automatic offsets
  (packed after the stream's previous elements) and default usages, compute the type flags, instance
  streams and the stride of each element's stream, then create the D3D vertex declaration.
  \param resource  The memory of the descriptor (see GetResourceDescriptor).
  \param params    The creation parameters. An element offset of 256 or more asks for an automatic
                   offset; a stride of 0 for the stream's computed stride.
  \return          The vertex descriptor (at the start of the resource's main memory).
*/
// 0x83403BF8
VertexDescriptor *VertexDescriptor::Initialize(const rw::Resource &resource, const VertexDescriptor::Parameters &params)
{
    VertexDescriptor *vbdesc = static_cast<VertexDescriptor *>(resource.GetMemoryResource());

#line 132
    rwASSERT(vbdesc);

    memset(vbdesc, 0, sizeof(VertexDescriptor));
    vbdesc->m_pad0 = 0;
    vbdesc->m_instanceStreams = 0;

    // Bytes used so far in each stream: the next automatic offset, and in the end the stride.
    unsigned int streamsStride[D3DMAXSTREAMS];
    unsigned int numElements = 0;

    for (unsigned int stream = 0; stream < D3DMAXSTREAMS; ++stream)
    {
        streamsStride[stream] = 0;
    }

    for (unsigned int i = 0; i < MaxNumElements; ++i)
    {
        const VertexDescriptor::Element &buildElement = params.elements[i];

        if (buildElement.format != VERTEXFORMAT_UNUSED)
        {
            VertexDescriptor::Element &element = vbdesc->m_elements[numElements];

            element = buildElement;
#line 160
            rwASSERT(buildElement.stream < D3DMAXSTREAMS);
#line 163
            rwASSERT(buildElement.type < VertexDescriptor::ELEMENTTYPE_MAX);

            vbdesc->m_typesFlags |= 1 << buildElement.type;

            const unsigned int stride = VertexFormatGetStride(buildElement.format);

            if (element.offset >= 256)
            {
                // Automatic offset: right after what the stream holds so far.
                element.offset = static_cast<unsigned char>(streamsStride[buildElement.stream]);
                streamsStride[buildElement.stream] += stride;
            }
            else
            {
                // Explicit offset: the stream is at least as wide as the end of this element.
                const unsigned int elementEnd = element.offset + stride;

                if (streamsStride[buildElement.stream] < elementEnd)
                {
                    streamsStride[buildElement.stream] = elementEnd;
                }
            }

            element.usage = (buildElement.usage != kUnspecifiedUsage) ? buildElement.usage
                                                                      : elementTypeParamsTable[buildElement.type].usage;
            element.usageIndex = (buildElement.usageIndex != kUnspecifiedUsage)
                                     ? buildElement.usageIndex
                                     : elementTypeParamsTable[buildElement.type].usageIndex;
#line 204
            rwASSERT(streamsStride[buildElement.stream] < 256);

            if (buildElement.elementClass == ELEMENTCLASS_PERINSTANCE)
            {
                vbdesc->m_instanceStreams |= 1 << buildElement.stream;
            }

            ++numElements;
        }
    }

#line 215
    rwASSERT(numElements > 0);
    vbdesc->m_numElements = static_cast<unsigned char>(numElements);

    // One stride per element, after the elements: the parameter's, or the computed stride of the
    // element's stream.
    unsigned char *strides = vbdesc->Xbox2GetStrides();

    for (unsigned int i = 0; i < numElements; ++i)
    {
        const unsigned int stream = vbdesc->m_elements[i].stream;
#line 223
        rwASSERT(streamsStride[stream] < 256);

        if (params.strides[i] == 0)
        {
            strides[i] = static_cast<unsigned char>(streamsStride[stream]);
        }
        else
        {
            strides[i] = params.strides[i];
        }
    }

    vbdesc->m_refCount = 1;
    vbdesc->CreateD3DObject();
    return vbdesc;
}

/**
  \brief Create the D3D vertex declaration from the elements.
*/
// 0x833FCE10
void VertexDescriptor::CreateD3DObject()
{
    D3DVERTEXELEMENT9 vertexElements[MaxNumElements + 1];
    const Element *elements = m_elements;
    unsigned int i = 0;

    // A vertex descriptor always has at least one element (Initialize asserts it).
    do
    {
        vertexElements[i].Stream = elements[i].stream;
        vertexElements[i].Offset = elements[i].offset;
        vertexElements[i].Type = elements[i].format;
        vertexElements[i].Method = elements[i].method;
        vertexElements[i].Usage = elements[i].usage;
        vertexElements[i].UsageIndex = elements[i].usageIndex;
        ++i;
    }
    while (i < m_numElements);

    // The end marker, D3DDECL_END().
    vertexElements[i].Stream = 0xFF;
    vertexElements[i].Offset = 0;
    vertexElements[i].Type = D3DDECLTYPE_UNUSED;
    vertexElements[i].Method = 0;
    vertexElements[i].Usage = 0;
    vertexElements[i].UsageIndex = 0;

    m_d3dVertexDeclaration = D3DDevice_CreateVertexDeclaration(vertexElements);
}

/**
  \brief Release the D3D vertex declaration, unbinding it first if the device uses it.
*/
// 0x83403FB0
void VertexDescriptor::Release()
{
    if (m_d3dVertexDeclaration != NULL)
    {
        Device::UnSetResource(this);
        m_d3dVertexDeclaration->Release();
        m_d3dVertexDeclaration = NULL;
    }
}

/**
  \brief Arena destruct callback: unbinds and releases the D3D vertex declaration.
  \param ptr  The vertex descriptor.
*/
// 0x83404020
void VertexDescriptor::Destruct(VertexDescriptor *ptr)
{
#line 303
    rwASSERT(ptr);

    if (ptr->m_d3dVertexDeclaration != NULL)
    {
        Device::UnSetResource(ptr);
        ptr->m_d3dVertexDeclaration->Release();
    }
}

/**
  \brief Read back the parameters the vertex descriptor could be created with: its elements, the
  remaining ones marked unused (the strides are left as they are).
  \param params  Receives the parameters.
*/
// 0x833FCED8
void VertexDescriptor::GetParameters(VertexDescriptor::Parameters &params) const
{
    unsigned int i;

    for (i = 0; i < m_numElements; ++i)
    {
        params.elements[i] = m_elements[i];
    }

    for (; i < MaxNumElements; ++i)
    {
        params.elements[i].stream = 0;
        params.elements[i].offset = 0xFFFF;
        params.elements[i].format = VERTEXFORMAT_UNUSED;
        params.elements[i].method = D3DDECLMETHOD_DEFAULT;
        params.elements[i].usage = kUnspecifiedUsage;
        params.elements[i].usageIndex = kUnspecifiedUsage;
        params.elements[i].type = ELEMENTTYPE_NA;
        params.elements[i].elementClass = ELEMENTCLASS_NA;
    }
}

/**
  \brief Find the first element of a type.
  \param type  The element type.
  \return      Its element index, or -1 if the descriptor has no element of that type.
*/
// 0x833FCF90
int VertexDescriptor::Xbox2GetElementNumber(VertexDescriptor::ElementType type) const
{
#line 363
    rwASSERT(type > 0);

    for (unsigned int i = 0; i < m_numElements; ++i)
    {
        if (m_elements[i].type == type)
        {
            return i;
        }
    }

    return -1;
}

/**
  \brief Compare two vertex descriptors: same element types, number of elements and elements.
  \param vdesc0  The first vertex descriptor.
  \param vdesc1  The second vertex descriptor.
  \return        TRUE when they describe the same vertex layout (the strides are not compared).
*/
// 0x833FD040
unsigned int VertexDescriptor::AreEqual(const VertexDescriptor *vdesc0, const VertexDescriptor *vdesc1)
{
#line 392
    rwASSERT(vdesc0 != NULL);
    rwASSERT(vdesc0->m_numElements > 0);
    rwASSERT(vdesc1 != NULL);
    rwASSERT(vdesc1->m_numElements > 0);

    if (vdesc0->m_typesFlags != vdesc1->m_typesFlags || vdesc0->m_numElements != vdesc1->m_numElements)
    {
        return FALSE;
    }

    // Compare the elements word by word; there is at least one (asserted above).
    const unsigned int *words0 = reinterpret_cast<const unsigned int *>(vdesc0->m_elements);
    const unsigned int *words1 = reinterpret_cast<const unsigned int *>(vdesc1->m_elements);
    unsigned int numWords = vdesc0->m_numElements * (sizeof(Element) / sizeof(unsigned int));

    do
    {
        if (*words0 != *words1)
        {
            return FALSE;
        }

        ++words0;
        ++words1;
    }
    while (--numWords != 0);

    return TRUE;
}

/**
  \brief Arena unfix callback; a vertex descriptor holds no pointers (RegisterArenaWriteCallbacks
  registers the pass-through callbacks instead).
  \param ptr     The vertex descriptor.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834040D0
rw::core::arena::SizeAndAlignment *VertexDescriptor::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    using rw::core::arena::SizeAndAlignment;

#line 428
    rwASSERT((void *)0 != ptr);
    rwASSERT((SizeAndAlignment *)0 != offset);
    return offset;
}

/**
  \brief Arena refix callback; nothing to do, a vertex descriptor holds no pointers.
  \param ptr       The vertex descriptor.
  \param offset    The arena refix context.
  \param iterator  The arena iterator.
*/
// 0x83404190
void VertexDescriptor::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
    using rw::core::arena::ArenaIterator;

#line 444
    rwASSERT((void *)0 != ptr);
    rwASSERT((void *)0 != offset);
    rwASSERT((ArenaIterator *)0 != iterator);
}

/**
  \brief Arena fixup callback: a loaded vertex descriptor gets one reference and a new D3D vertex
  declaration.
  \param ptr       The vertex descriptor.
  \param iterator  The arena iterator.
  \return          TRUE.
*/
// 0x83404278
unsigned int VertexDescriptor::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    using rw::core::arena::ArenaIterator;

#line 463
    rwASSERT((void *)0 != ptr);
    rwASSERT((ArenaIterator *)0 != iterator);

    VertexDescriptor *vbdesc = static_cast<VertexDescriptor *>(ptr);

    vbdesc->m_refCount = 1;
    vbdesc->CreateD3DObject();
    return TRUE;
}

/**
  \brief Endian-swaps the descriptor before it is written out; nothing to do on Xbox 360.
*/
// 0x833FD1D0
void VertexDescriptor::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the descriptor after it is read in; nothing to do on Xbox 360.
*/
// 0x833FD1D8
void VertexDescriptor::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading vertex descriptors: fixup and destruct.
*/
// 0x83404330
void VertexDescriptor::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXDESCRIPTOR);

    typeReg->fixupCB = &VertexDescriptor::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&VertexDescriptor::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing vertex descriptors: the pass-through unfix
  and refix (a vertex descriptor holds no pointers).
*/
// 0x833FD1E0
void VertexDescriptor::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXDESCRIPTOR);

    typeReg->unfixCB = &rw::core::arena::rw_PassthroughUnfixCB;
    typeReg->refixCB = &rw::core::arena::rw_PassthroughRefixCB;
}

} // namespace renderengine
