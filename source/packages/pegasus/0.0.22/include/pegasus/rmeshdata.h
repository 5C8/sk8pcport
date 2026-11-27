// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRMeshData: a render mesh of the pegasus asset.

#ifndef PEGASUS_RMESHDATA_H
#define PEGASUS_RMESHDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/raindata.h"
#include "rw/core/objecttypes.h"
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
class MeshHelper;
class VertexBuffer;
class VertexDescriptor;
struct DrawIndexedParameters;
struct DrawParameters;

} // namespace renderengine

namespace pegasus {

struct tRBlendShapeData;

/// Pegasus arena object (type 15400960): a render mesh, its bounding box, vertex descriptor, index and vertex buffers,
/// draw parameters (indexed or not) and the blend shapes (m_pBlendShapeTable) that morph it.
struct tRMeshData
{
    /// The sizes of a tRMeshData to allocate: the number of draw parameters, whether it is indexed and the blend shape count and names.
    struct Parameters
    {
        unsigned int m_iNumParams;
        unsigned int m_bIndexed;
        unsigned int m_iNumOfBlendShapes;
        unsigned int m_iBlendNamesLength;

        Parameters();
    };

    /// An entry of the blend shape table: the blend shape mesh, its name and the 64-bit hash of the name.
    struct tBlendShapeInfo
    {
        tRBlendShapeData *m_pBlendShapeItem;
        tStringPtr m_szBlendShapeName;
        unsigned __int64 m_ui64HashName;
    };

    tAABB m_BBox;
    renderengine::VertexDescriptor *m_pVertexDescriptor;
    renderengine::MeshHelper *m_pMeshHelper;
    renderengine::IndexBuffer *m_pIndexBuffer;
    renderengine::VertexBuffer *m_pVertexBuffer;
    unsigned int m_uiNumVerts;
    union
    {
        renderengine::DrawParameters *m_pDrawParameters;
        renderengine::DrawIndexedParameters *m_pDrawIndexedParameters;
    } m_DrawParams;
    renderengine::IndexBuffer *m_pRemapTable;
    unsigned int m_bIsIndexed;
    unsigned int m_uiNumBoneMats;
    unsigned int m_uiNumBlendShapes;
    tRMeshData::tBlendShapeInfo *m_pBlendShapeTable;
    tStringPtr m_szBlendShapeNames;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRMeshData();

    static tRMeshData *Initialize(const rw::Resource &resource, const tRMeshData::Parameters &Params);

    static tRMeshData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tRMeshData::Parameters &parameters);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

namespace pegasus {

// 0x82EDE1A0
inline tRMeshData::Parameters::Parameters()
    : m_iNumParams(1)
    , m_bIndexed(0)
    , m_iNumOfBlendShapes(0)
    , m_iBlendNamesLength(0)
{
}

} // namespace pegasus

#endif // PEGASUS_RMESHDATA_H
