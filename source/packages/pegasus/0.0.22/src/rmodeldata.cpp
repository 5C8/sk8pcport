// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRModelData: construction, sizes and arena callbacks (mesh and material ids, pointer fixup) of a
/// render model.

#include "pegasus/rmodeldata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty model.
*/
// 0x8375EC30
#line 15
tRModelData::tRModelData()
{
    m_iNumMeshes = 0;
    m_iNumBones = 0;
    m_iNumTotalBones = 0;
    m_pMeshTable = NULL;
    m_pBoneNameList = NULL;
    m_pBoneNameTable = NULL;
    m_pIBPMatrices = NULL;
}

/**
  \brief Empties the model (the memory belongs to the resource).
*/
// 0x8375EC58
#line 29
void tRModelData::Release()
{
    m_iNumMeshes = 0;
    m_iNumBones = 0;
    m_iNumTotalBones = 0;
    m_pMeshTable = NULL;
    m_pBoneNameList = NULL;
    m_pBoneNameTable = NULL;
    m_pIBPMatrices = NULL;
}

/**
  \brief Returns the arena object type of tRModelData.
*/
// 0x8375EC80
#line 43
RwObjectType tRModelData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_RENDERMODELDATA);
}

/**
  \brief Memory of an empty tRModelData: its size rounded up to the alignment.
*/
// 0x837681B0
#line 49
rw::ResourceDescriptor tRModelData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tRModelData.
*/
// 0x8375EC90
#line 58
unsigned int tRModelData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tRModelData structure alone.
*/
// 0x8375EC98
#line 66
unsigned int tRModelData::GetSize(unsigned int numValues)
{
    return sizeof(tRModelData);
}

/**
  \brief Size of a tRModelData with its data: the structure (rounded up to the alignment), the inverse bind pose
         matrices, the mesh table, the bone name table and the bone names.
  \param Params  The numbers of meshes and bones and the size of the bone names.
*/
// 0x8375ECA0
#line 78
unsigned int tRModelData::GetSize(const tRModelData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment(0)) + Params.GetNumBones() * sizeof(rw::math::vpu::Matrix44) + Params.GetNumMeshes() * sizeof(tMeshData) + Params.GetNumBones() * sizeof(unsigned char *) + Params.GetBoneNameSize();
}

/**
  \brief Not supported without Parameters.
  \return NULL.
*/
// 0x8375ECC8
#line 86
tRModelData *tRModelData::Initialize(const rw::Resource &resource)
{
    return NULL;
}

/**
  \brief Constructs a tRModelData in a resource and lays its data out behind it: the inverse bind pose matrices
         (aligned to 16), the mesh table, the bone name table and the bone names. Tables with no entries are
         NULL.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The numbers of meshes and bones.
  \return          The tRModelData.
*/
// 0x83763F10
#line 95
tRModelData *tRModelData::Initialize(const rw::Resource &resource, const tRModelData::Parameters &Params)
{
    tRModelData *pRModelData = new (resource.GetMemoryResource()) tRModelData;

    pRModelData->m_iNumMeshes = static_cast<unsigned short>(Params.GetNumMeshes());
    pRModelData->m_iNumBones = static_cast<unsigned short>(Params.GetNumBones());
    pRModelData->m_iNumTotalBones = 0;
    pRModelData->m_pIBPMatrices = ALIGNPTR<rw::math::vpu::Matrix44>(pRModelData + 1, 16);
    pRModelData->m_pMeshTable = reinterpret_cast<tMeshData *>(pRModelData->m_pIBPMatrices + Params.GetNumBones());
    pRModelData->m_pBoneNameTable = reinterpret_cast<unsigned char **>(pRModelData->m_pMeshTable + Params.GetNumMeshes());
    pRModelData->m_pBoneNameList = reinterpret_cast<unsigned char *>(pRModelData->m_pBoneNameTable + Params.GetNumBones());

    if (pRModelData->m_iNumMeshes == 0)
        pRModelData->m_pMeshTable = NULL;
    if (pRModelData->m_iNumBones == 0)
    {
        pRModelData->m_pBoneNameTable = NULL;
        pRModelData->m_pBoneNameList = NULL;
    }

    return pRModelData;
}

/**
  \brief Prepares a model for saving: each mesh and material becomes an arena object id; the bone name pointers
         and the matrix, mesh table, bone name table and bone name list pointers (those that are set) become
         offsets from the model.
  \param ptr     The tRModelData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x837681E8
#line 119
rw::core::arena::SizeAndAlignment *tRModelData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tRModelData *pRModelData = static_cast<tRModelData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();
    rwASSERT(pArena);

    unsigned int numMeshes = pRModelData->m_iNumMeshes;
    unsigned int numBones = pRModelData->m_iNumBones;

    for (unsigned int i = 0; i < numMeshes; ++i)
    {
        pArena->ReplaceObjectWithId(pRModelData->m_pMeshTable[i].m_pMesh);
        pArena->ReplaceObjectWithId(pRModelData->m_pMeshTable[i].m_pMaterial);
    }

    for (unsigned int i = 0; i < numBones; ++i)
    {
        Addr2Offset(ptr, pRModelData->m_pBoneNameTable[i]);
    }

    if (pRModelData->m_pIBPMatrices != NULL)
        Addr2Offset(ptr, pRModelData->m_pIBPMatrices);
    if (pRModelData->m_pMeshTable != NULL)
        Addr2Offset(ptr, pRModelData->m_pMeshTable);
    if (pRModelData->m_pBoneNameTable != NULL)
        Addr2Offset(ptr, pRModelData->m_pBoneNameTable);
    if (pRModelData->m_pBoneNameList != NULL)
        Addr2Offset(ptr, pRModelData->m_pBoneNameList);

    return offset;
}

/**
  \brief Turns the ids and offsets of an unfixed model back into objects and pointers (as Fixup).
*/
// 0x8376A2E0
#line 172
void tRModelData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded model: the matrix, mesh table, bone name table and bone name list offsets (those that
         are set) and each bone name offset become pointers; each mesh and material id becomes an object of
         the arena.
  \param ptr       The tRModelData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83768340
#line 179
unsigned int tRModelData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tRModelData *pRModelData = static_cast<tRModelData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 185-194 of the original produced no code.) The three tables are first converted in local copies
    // that are never used; the calls are kept because the binary makes them.
#line 195
    {
        rw::math::vpu::Matrix44 *pIBPMatrices = pRModelData->m_pIBPMatrices;
        Offset2Addr(ptr, pIBPMatrices);
    }
    {
        tMeshData *pMeshTable = pRModelData->m_pMeshTable;
        Offset2Addr(ptr, pMeshTable);
    }
    {
        unsigned char **pBoneNameTable = pRModelData->m_pBoneNameTable;
        Offset2Addr(ptr, pBoneNameTable);
    }

    // (Lines 207-229 of the original produced no code; the assert below passes __LINE__ 231.)
#line 230
    rw::core::arena::Arena *pArena = iterator->GetArena();
    rwASSERT(pArena);

    if (pRModelData->m_pIBPMatrices != NULL)
        Offset2Addr(ptr, pRModelData->m_pIBPMatrices);
    if (pRModelData->m_pMeshTable != NULL)
        Offset2Addr(ptr, pRModelData->m_pMeshTable);
    if (pRModelData->m_pBoneNameTable != NULL)
        Offset2Addr(ptr, pRModelData->m_pBoneNameTable);
    if (pRModelData->m_pBoneNameList != NULL)
        Offset2Addr(ptr, pRModelData->m_pBoneNameList);

    unsigned int numMeshes = pRModelData->m_iNumMeshes;
    unsigned int numBones = pRModelData->m_iNumBones;

    for (unsigned int i = 0; i < numMeshes; ++i)
    {
        pArena->ReplaceIdWithObject(pRModelData->m_pMeshTable[i].m_pMesh);
        pArena->ReplaceIdWithObject(pRModelData->m_pMeshTable[i].m_pMaterial);
    }

    for (unsigned int i = 0; i < numBones; ++i)
    {
        Offset2Addr(ptr, pRModelData->m_pBoneNameTable[i]);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tRModelData objects when an arena is read (no destructor).
*/
// 0x83768698
#line 282
void tRModelData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tRModelData objects when an arena is written.
*/
// 0x8376A2E8
#line 291
void tRModelData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
