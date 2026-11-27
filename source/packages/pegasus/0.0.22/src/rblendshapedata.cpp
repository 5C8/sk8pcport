// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRBlendShapeData: construction, sizes, name hashing and arena callbacks (object ids and pointer
/// fixup) of the render blend shapes.

#include "pegasus/rblendshapedata.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/hash/hash.h"

namespace pegasus {

/**
  \brief Constructs an empty blend shape.
*/
// 0x8375EA90
#line 21
tRBlendShapeData::tRBlendShapeData()
    : m_pVertexDescriptor(NULL)
    , m_pMeshHelper(NULL)
    , m_uiNumMeshes(0)
    , m_ppMeshTable(NULL)
    , m_uiNumBlendVertexWeights(0)
    , m_pBlendVertexWeights(NULL)
{
}

/**
  \brief Empties the blend shape (the memory belongs to the resource).
*/
// 0x8375EAB0
#line 34
void tRBlendShapeData::Release()
{
    m_pVertexDescriptor = NULL;
    m_pMeshHelper = NULL;
    m_uiNumMeshes = 0;
    m_ppMeshTable = NULL;
    m_uiNumBlendVertexWeights = 0;
    m_pBlendVertexWeights = NULL;
}

/**
  \brief Returns the arena object type of tRBlendShapeData.
*/
// 0x8375EAD0
#line 47
RwObjectType tRBlendShapeData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_RENDERBLENDSHAPEDATA);
}

/**
  \brief Memory of an empty tRBlendShapeData: its size rounded up to the alignment.
*/
// 0x83767AA8
#line 53
rw::ResourceDescriptor tRBlendShapeData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(sizeof(tRBlendShapeData), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tRBlendShapeData.
*/
// 0x8375EAE0
#line 62
unsigned int tRBlendShapeData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of a tRBlendShapeData with its mesh table (no room for blend vertex weights).
  \param Params  The number of meshes.
*/
// 0x8375EAE8
#line 73
unsigned int tRBlendShapeData::GetSize(const tRBlendShapeData::Parameters &Params)
{
    return sizeof(tRBlendShapeData) + Params.m_iNumOfMeshDatas * sizeof(tRMeshData *);
}

/**
  \brief Constructs a tRBlendShapeData in a resource with its mesh table right behind it; there are no blend
         vertex weights.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of meshes.
  \return          The tRBlendShapeData.
*/
// 0x83763820
#line 80
tRBlendShapeData *tRBlendShapeData::Initialize(const rw::Resource &resource, const tRBlendShapeData::Parameters &Params)
{
    tRBlendShapeData *pRBlendShapeData = new (resource.GetMemoryResource()) tRBlendShapeData;

    pRBlendShapeData->m_uiNumMeshes = Params.m_iNumOfMeshDatas;
    pRBlendShapeData->m_ppMeshTable = reinterpret_cast<tRMeshData **>(pRBlendShapeData + 1);
    pRBlendShapeData->m_uiNumBlendVertexWeights = 0;
    pRBlendShapeData->m_pBlendVertexWeights = NULL;
    return pRBlendShapeData;
}

/**
  \brief Prepares a blend shape for saving: the vertex descriptor, mesh helper and meshes become arena object
         ids, the mesh table and blend vertex weight pointers offsets from it.
  \param ptr     The tRBlendShapeData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x83767AE0
#line 109
rw::core::arena::SizeAndAlignment *tRBlendShapeData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tRBlendShapeData *pRBlendShapeData = static_cast<tRBlendShapeData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();

    rwASSERT(pArena);

    pArena->ReplaceObjectWithId(pRBlendShapeData->m_pVertexDescriptor);
    pArena->ReplaceObjectWithId(pRBlendShapeData->m_pMeshHelper);

    for (unsigned int iMesh = 0; iMesh < pRBlendShapeData->m_uiNumMeshes; ++iMesh)
    {
        pArena->ReplaceObjectWithId(pRBlendShapeData->m_ppMeshTable[iMesh]);
    }

    Addr2Offset(ptr, pRBlendShapeData->m_ppMeshTable);
    Addr2Offset(ptr, pRBlendShapeData->m_pBlendVertexWeights);
    return offset;
}

/**
  \brief Turns the ids and offsets of an unfixed blend shape back into objects and pointers (as Fixup).
*/
// 0x8376A250
#line 150
void tRBlendShapeData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded blend shape: the vertex descriptor, mesh helper and mesh ids become objects of the
         arena, the mesh table and blend vertex weight offsets pointers.
  \param ptr       The tRBlendShapeData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83767BC8
#line 157
unsigned int tRBlendShapeData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tRBlendShapeData *pRBlendShapeData = static_cast<tRBlendShapeData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 163-176 of the original produced no code; the assert below passes __LINE__ 178.)
#line 177
    rw::core::arena::Arena *pArena = iterator->GetArena();
    rwASSERT(pArena);

    pArena->ReplaceIdWithObject(pRBlendShapeData->m_pVertexDescriptor);
    pArena->ReplaceIdWithObject(pRBlendShapeData->m_pMeshHelper);

    Offset2Addr(ptr, pRBlendShapeData->m_ppMeshTable);

    for (unsigned int uiMesh = 0; uiMesh < pRBlendShapeData->m_uiNumMeshes; ++uiMesh)
    {
        pArena->ReplaceIdWithObject(pRBlendShapeData->m_ppMeshTable[uiMesh]);
    }

    Offset2Addr(ptr, pRBlendShapeData->m_pBlendVertexWeights);

    return 1;
}

/**
  \brief Registers the callback that fixes up tRBlendShapeData objects when an arena is read (no destructor).
*/
// 0x83767D50
#line 204
void tRBlendShapeData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tRBlendShapeData objects when an arena is written.
*/
// 0x8376A258
#line 213
void tRBlendShapeData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

/**
  \brief Hashes a blend shape name (64-bit RenderWare string hash).
*/
// 0x8375EAF8
#line 224
unsigned __int64 tRBlendShapeData::HashName(const char *pszName) { return rw::RwHash64String(pszName, rw::RWHASH64_INIT); }

} // namespace pegasus
