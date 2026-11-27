// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexDescriptor, PC target: the vertex declaration with its creation Parameters. The
/// object is EA's PC layout (rw4w32_abi.h Rw4VertexDescriptor, Burnout Paradise PC): a 16-byte header and
/// 16-byte elements with the PC D3DDECLTYPE and the stream's stride. The API keeps the Xbox shape:
/// Parameters / GetParameters speak Xbox VertexFormat codes (translated with g_rw4DeclTypes), which is
/// also the decode key the PC vertex shaders receive (docs/design_render_pc.md 2.3 / 5.5).
///
/// The asserts carry the line numbers they had in the original header (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#ifndef RENDERENGINE_VERTEXDESCRIPTOR_H
#define RENDERENGINE_VERTEXDESCRIPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "device.h"
#include "rw4w32_abi.h"
#include "rw/core/debug/debug.h"

#include <d3d9types.h>

namespace renderengine {

/// A vertex declaration: m_numElements elements (followed in memory by the stride of each stream), the
/// D3D vertex declaration made from them, a bit per element type present (m_typesFlags) and a bit per
/// stream read per instance (m_instanceStreams).
class VertexDescriptor
{
public:
    /// What a vertex element holds; ELEMENTTYPEFLAG_<type> is 1 << ELEMENTTYPE_<type>.
    enum ElementType
    {
        ELEMENTTYPE_NA = 0,
        ELEMENTTYPE_XYZ = 1,
        ELEMENTTYPE_XYZRHW = 2,
        ELEMENTTYPE_NORMAL = 3,
        ELEMENTTYPE_VERTEXCOLOR = 4,
        ELEMENTTYPE_PRELIT = 5,
        ELEMENTTYPE_TEX0 = 6,
        ELEMENTTYPE_TEX1 = 7,
        ELEMENTTYPE_TEX2 = 8,
        ELEMENTTYPE_TEX3 = 9,
        ELEMENTTYPE_TEX4 = 10,
        ELEMENTTYPE_TEX5 = 11,
        ELEMENTTYPE_TEX6 = 12,
        ELEMENTTYPE_TEX7 = 13,
        ELEMENTTYPE_INDICES = 14,
        ELEMENTTYPE_WEIGHTS = 15,
        ELEMENTTYPE_XYZ2 = 16,
        ELEMENTTYPE_NORMAL2 = 17,
        ELEMENTTYPE_XZ = 18,
        ELEMENTTYPE_Y = 19,
        ELEMENTTYPE_Y2 = 20,
        ELEMENTTYPE_TANGENT = 21,
        ELEMENTTYPE_BINORMAL = 22,
        ELEMENTTYPE_SPECULAR = 23,
        ELEMENTTYPE_FOG = 24,
        ELEMENTTYPE_PSIZE = 25,
        ELEMENTTYPE_INDICES2 = 26,
        ELEMENTTYPE_WEIGHTS2 = 27,
        ELEMENTTYPE_MAX = 28,
        ELEMENTTYPE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Whether an element advances per vertex or per instance.
    enum ElementClass
    {
        ELEMENTCLASS_NA = 0,
        ELEMENTCLASS_PERVERTEX = 1,
        ELEMENTCLASS_PERINSTANCE = 2,
        ELEMENTCLASS_FORCEENUMSIZEINT = 2147483647,
    };

    /// One element of the declaration (stream, byte offset, format, D3D method/usage/usage index, type
    /// and class).
    struct Element
    {
        unsigned short stream;
        unsigned short offset;
        VertexFormat format;
        unsigned char method;
        unsigned char usage;
        unsigned char usageIndex;
        unsigned char type;
        unsigned int elementClass;
    };

    /// Creation parameters: up to MaxNumElements elements and the stride of each stream.
    struct Parameters
    {
        VertexDescriptor::Element elements[16];
        unsigned char strides[16];

        // 0x82DF0C88
        Parameters()
        {
            for (unsigned int i = 0; i < D3DMAXSTREAMS; ++i)
            {
                // Unused element: no offset, format, usage or usage index yet.
                elements[i].stream = 0;
                elements[i].offset = 0xFFFF;
                elements[i].format = VERTEXFORMAT_UNUSED;
                elements[i].method = D3DDECLMETHOD_DEFAULT;
                elements[i].usage = 0xFF;
                elements[i].usageIndex = 0xFF;
                elements[i].type = ELEMENTTYPE_NA;
                elements[i].elementClass = ELEMENTCLASS_PERVERTEX;
                strides[i] = 0;
            }
        }

        // 0x82EE3400
        void SetElementStream(unsigned int elementIndex, unsigned int stream)
        {
#line 216
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            elements[elementIndex].stream = (unsigned short)stream;
        }

        // 0x82EE3498
        unsigned int GetElementStream(unsigned int elementIndex) const
        {
#line 224
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            return elements[elementIndex].stream;
        }

        void SetElementStride(unsigned int, unsigned int);

        unsigned int GetElementStride(unsigned int) const;

        // 0x82EE3548
        void SetElementOffset(unsigned int elementIndex, unsigned int offset)
        {
#line 247
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            elements[elementIndex].offset = (unsigned short)offset;
        }

        // 0x82DF0D00
        unsigned int GetElementOffset(unsigned int elementIndex) const
        {
#line 255
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            return elements[elementIndex].offset;
        }

        // 0x82EE35E0
        void SetElementFormat(unsigned int elementIndex, VertexFormat format)
        {
#line 262
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            elements[elementIndex].format = format;
        }

        // 0x82DF0DB0
        VertexFormat GetElementFormat(unsigned int elementIndex) const
        {
#line 270
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            return elements[elementIndex].format;
        }

        void SetElementTessellatingMethod(unsigned int, _D3DDECLMETHOD);

        _D3DDECLMETHOD GetElementTessellatingMethod(unsigned int) const;

        // 0x837AC498
        void SetElementUsage(unsigned int elementIndex, _D3DDECLUSAGE usage)
        {
#line 292
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            elements[elementIndex].usage = (unsigned char)usage;
        }

        _D3DDECLUSAGE GetElementUsage(unsigned int) const;

        void SetElementUsageIndex(unsigned int, unsigned int);

        unsigned int GetElementUsageIndex(unsigned int) const;

        // 0x82EE3678
        void SetElementType(unsigned int elementIndex, VertexDescriptor::ElementType type)
        {
#line 322
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            elements[elementIndex].type = (unsigned char)type;
        }

        // 0x82DF0E60
        VertexDescriptor::ElementType GetElementType(unsigned int elementIndex) const
        {
#line 330
            rwASSERT(elementIndex < D3DMAXSTREAMS);
            return (VertexDescriptor::ElementType)elements[elementIndex].type;
        }

        void SetElementClass(unsigned int, VertexDescriptor::ElementClass);

        VertexDescriptor::ElementClass GetElementClass(unsigned int) const;
    };

    static const unsigned int MaxNumElements = 16;
    static const unsigned int ELEMENTTYPEFLAG_XYZ = 1 << ELEMENTTYPE_XYZ;
    static const unsigned int ELEMENTTYPEFLAG_XYZRHW = 1 << ELEMENTTYPE_XYZRHW;
    static const unsigned int ELEMENTTYPEFLAG_NORMAL = 1 << ELEMENTTYPE_NORMAL;
    static const unsigned int ELEMENTTYPEFLAG_VERTEXCOLOR = 1 << ELEMENTTYPE_VERTEXCOLOR;
    static const unsigned int ELEMENTTYPEFLAG_PRELIT = 1 << ELEMENTTYPE_PRELIT;
    static const unsigned int ELEMENTTYPEFLAG_TEX0 = 1 << ELEMENTTYPE_TEX0;
    static const unsigned int ELEMENTTYPEFLAG_TEX1 = 1 << ELEMENTTYPE_TEX1;
    static const unsigned int ELEMENTTYPEFLAG_TEX2 = 1 << ELEMENTTYPE_TEX2;
    static const unsigned int ELEMENTTYPEFLAG_TEX3 = 1 << ELEMENTTYPE_TEX3;
    static const unsigned int ELEMENTTYPEFLAG_TEX4 = 1 << ELEMENTTYPE_TEX4;
    static const unsigned int ELEMENTTYPEFLAG_TEX5 = 1 << ELEMENTTYPE_TEX5;
    static const unsigned int ELEMENTTYPEFLAG_TEX6 = 1 << ELEMENTTYPE_TEX6;
    static const unsigned int ELEMENTTYPEFLAG_TEX7 = 1 << ELEMENTTYPE_TEX7;
    static const unsigned int ELEMENTTYPEFLAG_INDICES = 1 << ELEMENTTYPE_INDICES;
    static const unsigned int ELEMENTTYPEFLAG_WEIGHTS = 1 << ELEMENTTYPE_WEIGHTS;
    static const unsigned int ELEMENTTYPEFLAG_XYZ2 = 1 << ELEMENTTYPE_XYZ2;
    static const unsigned int ELEMENTTYPEFLAG_NORMAL2 = 1 << ELEMENTTYPE_NORMAL2;
    static const unsigned int ELEMENTTYPEFLAG_XZ = 1 << ELEMENTTYPE_XZ;
    static const unsigned int ELEMENTTYPEFLAG_Y = 1 << ELEMENTTYPE_Y;
    static const unsigned int ELEMENTTYPEFLAG_Y2 = 1 << ELEMENTTYPE_Y2;
    static const unsigned int ELEMENTTYPEFLAG_TANGENT = 1 << ELEMENTTYPE_TANGENT;
    static const unsigned int ELEMENTTYPEFLAG_BINORMAL = 1 << ELEMENTTYPE_BINORMAL;
    static const unsigned int ELEMENTTYPEFLAG_SPECULAR = 1 << ELEMENTTYPE_SPECULAR;
    static const unsigned int ELEMENTTYPEFLAG_FOG = 1 << ELEMENTTYPE_FOG;
    static const unsigned int ELEMENTTYPEFLAG_PSIZE = 1 << ELEMENTTYPE_PSIZE;
    static const unsigned int ELEMENTTYPEFLAG_INDICES2 = 1 << ELEMENTTYPE_INDICES2;
    static const unsigned int ELEMENTTYPEFLAG_WEIGHTS2 = 1 << ELEMENTTYPE_WEIGHTS2;
    static const unsigned int ELEMENTTYPEFLAG_TEX_MASK = ELEMENTTYPEFLAG_TEX0 | ELEMENTTYPEFLAG_TEX1 | ELEMENTTYPEFLAG_TEX2 |
                                                         ELEMENTTYPEFLAG_TEX3 | ELEMENTTYPEFLAG_TEX4 | ELEMENTTYPEFLAG_TEX5 |
                                                         ELEMENTTYPEFLAG_TEX6 | ELEMENTTYPEFLAG_TEX7;
    static const unsigned int ELEMENTTYPEFLAG_MASK = (1 << ELEMENTTYPE_MAX) - 1;
    /// One stored element: the PC layout (Rw4VertexElement).
    typedef Rw4VertexElement StoredElement;

protected:
    // Rw4VertexDescriptor, field for field (static_asserted in rwgvertexdescriptor.cpp).
    unsigned int m_unknown0;      // file: 1
    void *m_pcLayout;             // file: 0. run: input-layout record (Burnout: IDirect3DVertexDeclaration9*)
    unsigned int m_typesFlags;
    unsigned char m_numElements;
    unsigned char m_numStreams;
    unsigned short m_addressHash; // run: the reference count (the Xbox m_refCount)
    StoredElement m_elements[1];

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const VertexDescriptor::Parameters &params);

    static VertexDescriptor *Initialize(const rw::Resource &resource, const VertexDescriptor::Parameters &params);

    void Release();

    static void Destruct(VertexDescriptor *ptr);

    void GetParameters(VertexDescriptor::Parameters &params) const;

    // 0x82DF0F10
    unsigned int GetNumElements() const
    {
        return m_numElements;
    }

    // 0x833F9BC8
    /// PC: the stored elements (Rw4VertexElement: PC D3DDECLTYPE); GetParameters gives the Xbox form.
    const StoredElement *GetElements() const
    {
        return m_elements;
    }

    /**
    \brief The vertex stride of a single-stream descriptor: the stride of stream 0 (the elements are
    ordered by stream, so the last one being in stream 0 means there is only one stream).
    */
    // 0x82DF7B70
    unsigned int GetStride() const
    {
#line 438
        rwASSERTM(m_elements[m_numElements - 1].stream == 0, ("VertexDescriptor stride does not make sense for VertexDescriptors with more than one stream"));
        return m_elements[0].vertexSize;
    }

    static unsigned int AreEqual(const VertexDescriptor *vdesc0, const VertexDescriptor *vdesc1);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    // 0x833F9BD0
    /// PC: the input-layout record the device made for the descriptor (0 until first use; the Xbox
    /// GetD3DVertexDeclaration has no caller outside renderengine).
    void *PCGetLayout() const
    {
        return m_pcLayout;
    }

    int Xbox2GetElementNumber(VertexDescriptor::ElementType type) const;

    unsigned int Xbox2HasElementType(VertexDescriptor::ElementType) const;

    unsigned int Xbox2GetTypesFlags() const;

    unsigned int Xbox2GetInstanceSize() const;

    VertexDescriptor::ElementType Xbox2GetElementType(unsigned int) const;

    /// PC: the stride of a stream (the vertex size its elements carry); 0 for a stream no element uses.
    unsigned int PCGetStreamStride(unsigned int stream) const
    {
        for (unsigned int i = 0; i < m_numElements; ++i)
        {
            if (m_elements[i].stream == stream)
            {
                return m_elements[i].vertexSize;
            }
        }
        return 0;
    }

    bool Xbox2IsInstanceStream(unsigned short streamIndex) const
    {
        for (unsigned int i = 0; i < m_numElements; ++i)
        {
            if (m_elements[i].stream == streamIndex && m_elements[i].elementClass == ELEMENTCLASS_PERINSTANCE)
            {
                return true;
            }
        }
        return false;
    }

protected:
    VertexDescriptor();

    VertexDescriptor(const VertexDescriptor &);

    ~VertexDescriptor();

    void CreatePCObject();
};

} // namespace renderengine

#endif // RENDERENGINE_VERTEXDESCRIPTOR_H
