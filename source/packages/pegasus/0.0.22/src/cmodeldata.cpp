// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tCModelData: construction, sizes and arena callbacks (object ids and pointer fixup) of a
/// collision model.

#include "pegasus/cmodeldata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty model.
*/
// 0x8375E770
#line 15
tCModelData::tCModelData()
{
    m_BoundingVolume.m_pVolume = NULL;
    m_iNumMeshes = 0;
    m_pMeshTable = NULL;
}

/**
  \brief Empties the model (the memory belongs to the resource).
*/
// 0x8375E788
#line 25
void tCModelData::Release()
{
    m_BoundingVolume.m_pVolume = NULL;
    m_iNumMeshes = 0;
    m_pMeshTable = NULL;
}

/**
  \brief Returns the arena object type of tCModelData.
*/
// 0x8375E7A0
#line 35
RwObjectType tCModelData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_COLLISIONMODELDATA);
}

/**
  \brief Memory of an empty tCModelData: its size rounded up to the alignment.
*/
// 0x83766D70
#line 41
rw::ResourceDescriptor tCModelData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tCModelData.
*/
// 0x8375E7B0
#line 50
unsigned int tCModelData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tCModelData structure alone.
*/
// 0x8375E7B8
#line 58
unsigned int tCModelData::GetSize(unsigned int numValues)
{
    return sizeof(tCModelData);
}

/**
  \brief Size of a tCModelData with its mesh table: one tMeshData more than the meshes.
         Note: that is 4 bytes less than the structure (12 bytes) plus the table that Initialize lays out;
         binary behaviour, kept.
  \param Params  The number of meshes.
*/
// 0x8375E7C0
#line 67
unsigned int tCModelData::GetSize(const tCModelData::Parameters &Params)
{
    return (Params.GetNumMeshes() + 1) * sizeof(tMeshData);
}

/**
  \brief Not supported without Parameters.
  \return NULL.
*/
// 0x8375E7D0
#line 75
tCModelData *tCModelData::Initialize(const rw::Resource &resource)
{
    return NULL;
}

/**
  \brief Constructs a tCModelData in a resource with its mesh table right behind it.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of meshes.
  \return          The tCModelData.
*/
// 0x83762CA0
#line 84
tCModelData *tCModelData::Initialize(const rw::Resource &resource, const tCModelData::Parameters &Params)
{
    tCModelData *pCModelData = new (resource.GetMemoryResource()) tCModelData;

    pCModelData->m_iNumMeshes = Params.GetNumMeshes();
    pCModelData->m_pMeshTable = reinterpret_cast<tMeshData *>(pCModelData + 1);
    return pCModelData;
}

/**
  \brief Prepares a model for saving: the bounding volume and the meshes become arena object ids, the mesh
         table pointer an offset from the model.
  \param ptr     The tCModelData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x83766DA8
#line 95
rw::core::arena::SizeAndAlignment *tCModelData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tCModelData *pCModelData = static_cast<tCModelData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();
    rwASSERT(pArena);

    unsigned int iNumMeshes = pCModelData->m_iNumMeshes;

    if (pCModelData->m_BoundingVolume.m_pVolume != NULL)
        pArena->ReplaceObjectWithId(pCModelData->m_BoundingVolume.m_pVolume);

    for (unsigned int i = 0; i < iNumMeshes; ++i)
    {
        pArena->ReplaceObjectWithId(pCModelData->m_pMeshTable[i].m_Mesh.m_pVolume);
    }

    Addr2Offset(ptr, pCModelData->m_pMeshTable);
    return offset;
}

/**
  \brief Turns the offsets of an unfixed model back into pointers (as Fixup).
*/
// 0x8376A0C8
#line 125
void tCModelData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded model: the bounding volume and mesh ids become objects of the arena, the mesh table
         offset a pointer.
  \param ptr       The tCModelData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83766E70
#line 132
unsigned int tCModelData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tCModelData *pCModelData = static_cast<tCModelData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 138-160 of the original produced no code; the assert below passes __LINE__ 162.)
#line 161
    rw::core::arena::Arena *pArena = iterator->GetArena();
    rwASSERT(pArena);

    if (pCModelData->m_BoundingVolume.m_pVolume != NULL)
        pArena->ReplaceIdWithObject(pCModelData->m_BoundingVolume.m_pVolume);

    Offset2Addr(ptr, pCModelData->m_pMeshTable);

    unsigned int iNumMeshes = pCModelData->m_iNumMeshes;

    for (unsigned int i = 0; i < iNumMeshes; ++i)
    {
        pArena->ReplaceIdWithObject(pCModelData->m_pMeshTable[i].m_Mesh.m_pVolume);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tCModelData objects when an arena is read (no destructor).
*/
// 0x83766FD0
#line 183
void tCModelData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tCModelData objects when an arena is written.
*/
// 0x8376A0D0
#line 192
void tCModelData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
