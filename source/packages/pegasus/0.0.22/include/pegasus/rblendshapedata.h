// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRBlendShapeData: the blend shape meshes of the pegasus render model.

#ifndef PEGASUS_RBLENDSHAPEDATA_H
#define PEGASUS_RBLENDSHAPEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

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

class MeshHelper;
class VertexDescriptor;

} // namespace renderengine

namespace pegasus {

struct tRMeshData;

/// Pegasus arena object (type 15400974): the blend shape (morph target) meshes of a render model, a table of tRMeshData
/// (m_ppMeshTable) with the per-vertex blend weights (m_pBlendVertexWeights) and the vertex descriptor and mesh helper they share.
struct tRBlendShapeData
{
    /// The sizes of a tRBlendShapeData to allocate: the number of meshes and of blend vertex weights.
    struct Parameters
    {
        unsigned int m_iNumOfMeshDatas;
        unsigned int m_iNumOfBlendVertexWeights;

        Parameters();
    };

    renderengine::VertexDescriptor *m_pVertexDescriptor;
    renderengine::MeshHelper *m_pMeshHelper;
    unsigned int m_uiNumMeshes;
    tRMeshData **m_ppMeshTable;
    unsigned int m_uiNumBlendVertexWeights;
    float *m_pBlendVertexWeights;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRBlendShapeData();

    static tRBlendShapeData *Initialize(const rw::Resource &resource, const tRBlendShapeData::Parameters &Params);

    static tRBlendShapeData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tRBlendShapeData::Parameters &Params);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    static unsigned __int64 HashName(const char *pszName);
};

} // namespace pegasus

#include "pegasus/raindata.h"

#endif // PEGASUS_RBLENDSHAPEDATA_H
