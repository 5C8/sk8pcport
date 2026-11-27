// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexDescriptor, PC target (twin of target/xbox2/rwgvertexdescriptor.cpp; the same code
/// except that no D3D vertex declaration is made): creation from its Parameters (element layout, per-stream
/// offsets and strides, the D3D vertex declaration), the parameters to copy a descriptor with,
/// comparison and the arena callbacks.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/memorymanagement.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/arena/typereg.h"
#include "rw4w32_abi.h"
#include "sk8pc/stub.h"

#include "renderengine/device.h"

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

// The object is Rw4VertexDescriptor field for field.
static_assert(sizeof(Rw4VertexElement) == 16, "PC vertex element");
static_assert(sizeof(VertexDescriptor) == sizeof(Rw4VertexDescriptor), "VertexDescriptor = Rw4VertexDescriptor");

namespace {

/// Xbox VertexFormat -> PC D3DDECLTYPE (g_rw4DeclTypes); RW4_DECLTYPE_UNUSED when the PC has no such type.
unsigned char PcDeclType(VertexFormat format)
{
    const Rw4DeclTypeMap *map = Rw4FindDeclTypeByXbox(static_cast<uint32_t>(format));
    return static_cast<unsigned char>(map != NULL ? map->pc : RW4_DECLTYPE_UNUSED);
}

/// PC D3DDECLTYPE -> the Xbox VertexFormat the game and the shaders' fetch decode know (first table row:
/// DEC3N for re-encoded HEND3N data).
VertexFormat XboxFormat(unsigned char declType)
{
    for (unsigned int i = 0; i < RW4_NUM_DECL_TYPES; ++i)
    {
        if (g_rw4DeclTypes[i].pc == declType)
        {
            return static_cast<VertexFormat>(g_rw4DeclTypes[i].xbox);
        }
    }
    return VERTEXFORMAT_UNUSED;
}

} // namespace

/**
  \brief Describe the memory a vertex descriptor needs: the 16-byte header and the used elements (the PC
  layout has no stride bytes after them: every element carries its stream's stride).
  \param params  The creation parameters; elements with format VERTEXFORMAT_UNUSED are not stored.
  \return        The resource descriptor to allocate the descriptor's resource with.
*/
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

    return rw::ResourceDescriptor(RW4_VERTEXDESCRIPTOR_SIZE(numElements), 4);
}

/**
  \brief Make a vertex descriptor in its resource: copy the used elements (format as PC D3DDECLTYPE), fill in
  automatic offsets (packed after the stream's previous elements) and default usages, compute the type
  flags and the stride of each element's stream (as on Xbox), stored in each element.
  \param resource  The memory of the descriptor (see GetResourceDescriptor).
  \param params    The creation parameters. An element offset of 256 or more asks for an automatic
                   offset; a stride of 0 for the stream's computed stride.
  \return          The vertex descriptor (at the start of the resource's main memory).
*/
VertexDescriptor *VertexDescriptor::Initialize(const rw::Resource &resource, const VertexDescriptor::Parameters &params)
{
    VertexDescriptor *vbdesc = static_cast<VertexDescriptor *>(resource.GetMemoryResource());
#line 132
    rwASSERT(vbdesc);

    memset(vbdesc, 0, sizeof(VertexDescriptor));
    vbdesc->m_unknown0 = 1;

    // Bytes used so far in each stream: the next automatic offset, and in the end the stride.
    unsigned int streamsStride[D3DMAXSTREAMS];
    unsigned int strideParam[D3DMAXSTREAMS];
    unsigned int numElements = 0;
    unsigned int numStreams = 0;

    for (unsigned int stream = 0; stream < D3DMAXSTREAMS; ++stream)
    {
        streamsStride[stream] = 0;
        strideParam[stream] = 0;
    }

    for (unsigned int i = 0; i < MaxNumElements; ++i)
    {
        const VertexDescriptor::Element &buildElement = params.elements[i];
        if (buildElement.format != VERTEXFORMAT_UNUSED)
        {
            StoredElement &element = vbdesc->m_elements[numElements];
            memset(&element, 0, sizeof(element));

#line 160
            rwASSERT(buildElement.stream < D3DMAXSTREAMS);
#line 163
            rwASSERT(buildElement.type < VertexDescriptor::ELEMENTTYPE_MAX);

            vbdesc->m_typesFlags |= 1 << buildElement.type;
            const unsigned int stride = VertexFormatGetStride(buildElement.format);
            unsigned int offset = buildElement.offset;

            if (offset >= 256)
            {
                // Automatic offset: right after what the stream holds so far.
                offset = streamsStride[buildElement.stream];
                streamsStride[buildElement.stream] += stride;
            }
            else if (streamsStride[buildElement.stream] < offset + stride)
            {
                // Explicit offset: the stream is at least as wide as the end of this element.
                streamsStride[buildElement.stream] = offset + stride;
            }

            element.stream = static_cast<unsigned char>(buildElement.stream);
            element.offset = static_cast<unsigned short>(offset);
            element.type = PcDeclType(buildElement.format);
            element.method = buildElement.method;
            element.usage = (buildElement.usage != kUnspecifiedUsage) ? buildElement.usage
                                                                      : elementTypeParamsTable[buildElement.type].usage;
            element.usageIndex = (buildElement.usageIndex != kUnspecifiedUsage)
                                     ? buildElement.usageIndex
                                     : elementTypeParamsTable[buildElement.type].usageIndex;
            element.indexedUsage = buildElement.type;
            element.elementClass = buildElement.elementClass;
            if (element.type == RW4_DECLTYPE_UNUSED)
            {
                SK8_STUB_MSG("VertexDescriptor::Initialize: VertexFormat without a PC D3DDECLTYPE");
            }

#line 204
            rwASSERT(streamsStride[buildElement.stream] < 256);
            if (params.strides[i] != 0)
            {
                strideParam[buildElement.stream] = params.strides[i];
            }
            if (buildElement.stream + 1u > numStreams)
            {
                numStreams = buildElement.stream + 1u;
            }
            ++numElements;
        }
    }

#line 215
    rwASSERT(numElements > 0);
    vbdesc->m_numElements = static_cast<unsigned char>(numElements);
    vbdesc->m_numStreams = static_cast<unsigned char>(numStreams);

    // Each element carries its stream's stride: the parameter's, or the computed one.
    for (unsigned int i = 0; i < numElements; ++i)
    {
        const unsigned int stream = vbdesc->m_elements[i].stream;
        vbdesc->m_elements[i].vertexSize =
            static_cast<unsigned char>(strideParam[stream] != 0 ? strideParam[stream] : streamsStride[stream]);
    }

    vbdesc->m_addressHash = 1;  // the reference count
    vbdesc->CreatePCObject();
    return vbdesc;
}

/**
  \brief PC: nothing to create here. The input layout (D3D12 input elements / Vulkan vertex attributes) is
  made per vertex program binding (VertexProgramState, design 5.5); m_pcLayout stays 0.
*/
void VertexDescriptor::CreatePCObject()
{
    m_pcLayout = NULL;
}

/**
  \brief Unbind the descriptor from the device.
*/
void VertexDescriptor::Release()
{
    Device::UnSetResource(this);
    m_pcLayout = NULL;
}

/**
  \brief Arena destruct callback: unbinds the descriptor.
  \param ptr  The vertex descriptor.
*/
void VertexDescriptor::Destruct(VertexDescriptor *ptr)
{
#line 303
    rwASSERT(ptr);
    Device::UnSetResource(ptr);
}

/**
  \brief Read back the parameters the vertex descriptor could be created with, in the Xbox form (VertexFormat
  codes, one stride per element); the remaining elements marked unused.
  \param params  Receives the parameters.
*/
void VertexDescriptor::GetParameters(VertexDescriptor::Parameters &params) const
{
    unsigned int i;
    for (i = 0; i < m_numElements; ++i)
    {
        const StoredElement &stored = m_elements[i];
        params.elements[i].stream = stored.stream;
        params.elements[i].offset = stored.offset;
        params.elements[i].format = XboxFormat(stored.type);
        params.elements[i].method = stored.method;
        params.elements[i].usage = stored.usage;
        params.elements[i].usageIndex = stored.usageIndex;
        params.elements[i].type = stored.indexedUsage;
        params.elements[i].elementClass = stored.elementClass;
        params.strides[i] = stored.vertexSize;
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
int VertexDescriptor::Xbox2GetElementNumber(VertexDescriptor::ElementType type) const
{
#line 363
    rwASSERT(type > 0);

    for (unsigned int i = 0; i < m_numElements; ++i)
    {
        if (m_elements[i].indexedUsage == type)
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
  \return        TRUE when they describe the same vertex layout.
*/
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
    return memcmp(vdesc0->m_elements, vdesc1->m_elements, vdesc0->m_numElements * sizeof(StoredElement)) == 0 ? TRUE : FALSE;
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

    vbdesc->m_addressHash = 1;  // the reference count
    vbdesc->CreatePCObject();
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
