// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tNavMeshData: construction, sizes and arena callbacks (pointer fixup, quad tree and dictionary ids)
/// of a navigation mesh.

#include "pegasus/navmeshdata.h"
#include "pegasus/pegasus.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {
/**
  \brief Constructs an empty navigation mesh.
*/
// 0x83765840
#line 14
tNavMeshData::tNavMeshData()
{
    // m_Params is constructed with no edges.

    m_iQuadTreeDepth = 0;
    m_fSizeInMeters = 0.0f;
    m_pPointList = NULL;
    m_pEdgeList = NULL;
    m_pCellList = NULL;
    m_pQuadTree = NULL;
    m_pDictionary = NULL;
}

/**
  \brief Empties the mesh (the memory belongs to the resource; m_Params is kept).
*/
// 0x8375F2D8
#line 30
void tNavMeshData::Release()
{
    m_fSizeInMeters = 0.0f;
    m_iQuadTreeDepth = 0;
    m_pPointList = NULL;
    m_pEdgeList = NULL;
    m_pCellList = NULL;
    m_pQuadTree = NULL;
    m_pDictionary = NULL;
}

/**
  \brief Returns the arena object type of tNavMeshData.
*/
// 0x8375F308
#line 43
RwObjectType tNavMeshData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_NAVMESHDATA);
}

/**
  \brief Memory of an empty tNavMeshData: its size rounded up to the alignment.
*/
// 0x83769368
#line 49
rw::ResourceDescriptor tNavMeshData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tNavMeshData.
*/
// 0x8375F318
#line 58
unsigned int tNavMeshData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tNavMeshData structure alone.
*/
// 0x8375F320
#line 66
unsigned int tNavMeshData::GetSize(unsigned int numValues)
{
    return sizeof(tNavMeshData);
}

/**
  \brief Size of a tNavMeshData with its lists: the structure (rounded up to the alignment), the points, the
         edges and the cells of a grid of Params.m_uiSizeInEdges edges per side.
  \param Params  The grid size.
*/
// 0x8375F328
#line 76
unsigned int tNavMeshData::GetSize(const tNavMeshData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment(0))
        + Params.GetNumPoints() * sizeof(rw::math::fpu::Vector3Template<float>)
        + Params.GetNumEdges() * sizeof(NavMesh::tEdge)
        + Params.GetNumCells() * sizeof(NavMesh::tCell);
}

/**
  \brief Not supported without Parameters.
  \return NULL.
*/
// 0x8375F378
#line 87
tNavMeshData *tNavMeshData::Initialize(const rw::Resource &resource)
{
    return NULL;
}

/**
  \brief Constructs a tNavMeshData in a resource with its point, edge and cell lists behind it.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The grid size.
  \return          The tNavMeshData.
*/
// 0x83765870
#line 94
tNavMeshData *tNavMeshData::Initialize(const rw::Resource &resource, const tNavMeshData::Parameters &Params)
{
    tNavMeshData *pNavMeshData = new (resource.GetMemoryResource()) tNavMeshData;

    pNavMeshData->m_Params.m_uiSizeInEdges = Params.m_uiSizeInEdges;
    pNavMeshData->m_pPointList = reinterpret_cast<rw::math::fpu::Vector3Template<float> *>(pNavMeshData + 1);
    pNavMeshData->m_pEdgeList = reinterpret_cast<NavMesh::tEdge *>(pNavMeshData->m_pPointList + Params.GetNumPoints());
    pNavMeshData->m_pCellList = reinterpret_cast<NavMesh::tCell *>(pNavMeshData->m_pEdgeList + Params.GetNumEdges());
    return pNavMeshData;
}

/**
  \brief Prepares a mesh for saving: the point, edge and cell list pointers become offsets from it, the quad
         tree and dictionary arena object ids.
  \param ptr     The tNavMeshData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x837693A0
#line 107
rw::core::arena::SizeAndAlignment *tNavMeshData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tNavMeshData *pNavMeshData = static_cast<tNavMeshData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();
    rwASSERT(pArena);

    Addr2Offset(ptr, pNavMeshData->m_pPointList);
    Addr2Offset(ptr, pNavMeshData->m_pEdgeList);
    Addr2Offset(ptr, pNavMeshData->m_pCellList);
    pArena->ReplaceObjectWithId(pNavMeshData->m_pQuadTree);
    pArena->ReplaceObjectWithId(pNavMeshData->m_pDictionary);

    return offset;
}

/**
  \brief Turns the offsets and ids of an unfixed mesh back into pointers and objects (as Fixup).
*/
// 0x8376A3F8
#line 140
void tNavMeshData::Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded mesh: the point, edge and cell list offsets become pointers, the quad tree and
         dictionary ids objects of the arena.
  \param ptr       The tNavMeshData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83769458
#line 147
unsigned int tNavMeshData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tNavMeshData *pNavMeshData = static_cast<tNavMeshData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 153-163 of the original produced no code.) Each list is first converted in a local copy that is
    // never used; the calls are kept because the binary makes them.
#line 164
    rw::math::fpu::Vector3Template<float> *&pPointList = pNavMeshData->m_pPointList;
    { rw::math::fpu::Vector3Template<float> *pPoints = pPointList; Offset2Addr(ptr, pPoints); }

    NavMesh::tEdge *&pEdgeList = pNavMeshData->m_pEdgeList;
    { NavMesh::tEdge *pEdges = pEdgeList; Offset2Addr(ptr, pEdges); }

    NavMesh::tCell *&pCellList = pNavMeshData->m_pCellList;
    { NavMesh::tCell *pCells = pCellList; Offset2Addr(ptr, pCells); }

    // (Lines 172-180 of the original produced no code; the assert below passes __LINE__ 183.)
#line 181
    rw::core::arena::Arena *pArena = iterator->GetArena();

    rwASSERT(pArena);

    Offset2Addr(ptr, pPointList);
    Offset2Addr(ptr, pEdgeList);
    Offset2Addr(ptr, pCellList);
    pArena->ReplaceIdWithObject(pNavMeshData->m_pQuadTree);
    pArena->ReplaceIdWithObject(pNavMeshData->m_pDictionary);


    return 1;
}

/**
  \brief Registers the callback that fixes up tNavMeshData objects when an arena is read (no destructor).
*/
// 0x837695A0
#line 197
void tNavMeshData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tNavMeshData objects when an arena is written.
*/
// 0x8376A400
#line 206
void tNavMeshData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
