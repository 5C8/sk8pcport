// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tCMaterialData: construction, sizes and arena callbacks (pointer fixup and unfixup) of the
/// collision material tables.

#include "pegasus/cmaterialdata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs empty material tables.
*/
// 0x8375E6C0
#line 15
tCMaterialData::tCMaterialData()
    : m_uiNumAudioMaterials(0)
    , m_uiNumPhysicsMaterials(0)
    , m_uiNumCMaterials(0)
    , m_pAudioMaterials(NULL)
    , m_pPhysicsMaterials(NULL)
    , m_pCMaterials(NULL)
    , m_pStringList(NULL)
{
}

/**
  \brief Empties the tables (the memory belongs to the resource).
*/
// 0x8375E6E8
#line 29
void tCMaterialData::Release()
{
    m_uiNumAudioMaterials = 0;
    m_uiNumPhysicsMaterials = 0;
    m_uiNumCMaterials = 0;
    m_pAudioMaterials = NULL;
    m_pPhysicsMaterials = NULL;
    m_pCMaterials = NULL;
    m_pStringList = NULL;
}

/**
  \brief Returns the arena object type of tCMaterialData.
*/
// 0x8375E710
#line 43
RwObjectType tCMaterialData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_COLLISIONMATERIALDATA);
}

/**
  \brief Memory of an empty tCMaterialData: its size rounded up to the alignment.
*/
// 0x83766CF0
#line 49
rw::ResourceDescriptor tCMaterialData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tCMaterialData.
*/
// 0x8375E720
#line 58
unsigned int tCMaterialData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tCMaterialData structure alone.
*/
// 0x8375E728
#line 66
unsigned int tCMaterialData::GetSize(unsigned int numValues)
{
    return sizeof(tCMaterialData);
}

/**
  \brief Size of a tCMaterialData with its tables: the structure (rounded up to the alignment), the audio,
         physics and collision materials and the string list.
  \param Params  The table sizes.
*/
// 0x8375E730
#line 78
unsigned int tCMaterialData::GetSize(const tCMaterialData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment(0)) + Params.m_uiNumAudioMaterials * sizeof(tAudioMaterial) + Params.m_uiNumPhysicsMaterials * sizeof(tPhysicsMaterial) + Params.m_uiNumCMaterials * sizeof(tCMaterial) + Params.m_uiStringSize;
}

/**
  \brief Not supported without Parameters.
  \return NULL.
*/
// 0x8375E768
#line 85
tCMaterialData *tCMaterialData::Initialize(const rw::Resource &resource)
{
    return NULL;
}

/**
  \brief Constructs a tCMaterialData in a resource and lays its tables out behind it: audio materials,
         physics materials, collision materials, then the string list.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The table sizes.
  \return          The tCMaterialData.
*/
// 0x83762618
#line 94
tCMaterialData *tCMaterialData::Initialize(const rw::Resource &resource, const tCMaterialData::Parameters &Params)
{
    tCMaterialData *pCMaterialData = new (resource.GetMemoryResource()) tCMaterialData;

    pCMaterialData->m_uiNumAudioMaterials = Params.m_uiNumAudioMaterials;
    pCMaterialData->m_uiNumPhysicsMaterials = Params.m_uiNumPhysicsMaterials;
    pCMaterialData->m_uiNumCMaterials = Params.m_uiNumCMaterials;

    // The tables follow the structure itself (at its unrounded size).
    pCMaterialData->m_pAudioMaterials = reinterpret_cast<tAudioMaterial *>(pCMaterialData + 1);
    pCMaterialData->m_pPhysicsMaterials = reinterpret_cast<tPhysicsMaterial *>(pCMaterialData->m_pAudioMaterials + Params.m_uiNumAudioMaterials);
    pCMaterialData->m_pCMaterials = reinterpret_cast<tCMaterial *>(pCMaterialData->m_pPhysicsMaterials + Params.m_uiNumPhysicsMaterials);
    pCMaterialData->m_pStringList = reinterpret_cast<unsigned char *>(pCMaterialData->m_pCMaterials + Params.m_uiNumCMaterials);
    return pCMaterialData;
}

/**
  \brief Turns the pointers of the material data into offsets from it, for saving: the table pointers, the
         names of the audio and physics materials, and each collision material's material and name pointers
         (those that are set).
  \param ptr     The tCMaterialData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x837626A8
#line 110
rw::core::arena::SizeAndAlignment *tCMaterialData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tCMaterialData *pCMaterialData = static_cast<tCMaterialData *>(ptr);
    rwASSERT(offset->iterator->GetArena());

    // The tables are walked through their addresses, read before the table pointers become offsets.
    tAudioMaterial *pAudioMaterials = pCMaterialData->m_pAudioMaterials;
    unsigned int numAudioMaterials = pCMaterialData->m_uiNumAudioMaterials;
    unsigned int numPhysicsMaterials = pCMaterialData->m_uiNumPhysicsMaterials;
    unsigned int numCMaterials = pCMaterialData->m_uiNumCMaterials;
    tPhysicsMaterial *pPhysicsMaterials = pCMaterialData->m_pPhysicsMaterials;
    tCMaterial *pCMaterials = pCMaterialData->m_pCMaterials;

    Addr2Offset(ptr, pCMaterialData->m_pAudioMaterials);
    Addr2Offset(ptr, pCMaterialData->m_pPhysicsMaterials);
    Addr2Offset(ptr, pCMaterialData->m_pCMaterials);
    Addr2Offset(ptr, pCMaterialData->m_pStringList);

    for (unsigned int i = 0; i < numAudioMaterials; ++i)
    {
        Addr2Offset(ptr, pAudioMaterials[i].m_Name.Pointer);
    }

    for (unsigned int i = 0; i < numPhysicsMaterials; ++i)
    {
        Addr2Offset(ptr, pPhysicsMaterials[i].m_Name.Pointer);
    }

    for (unsigned int i = 0; i < numCMaterials; ++i)
    {
        if (pCMaterials[i].m_pAudioMaterial != NULL)
            Addr2Offset(ptr, pCMaterials[i].m_pAudioMaterial);
        if (pCMaterials[i].m_pPhysicsMaterial != NULL)
            Addr2Offset(ptr, pCMaterials[i].m_pPhysicsMaterial);
        if (pCMaterials[i].m_Name.Pointer != NULL)
            Addr2Offset(ptr, pCMaterials[i].m_Name.Pointer);
    }

    return offset;
}

/**
  \brief Turns the offsets of unfixed material data back into pointers (as Fixup).
*/
// 0x83766D28
#line 171
void tCMaterialData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Turns the offsets of loaded material data into pointers: the table pointers, the names of the audio
         and physics materials, and each collision material's material and name offsets (those that are set).
  \param ptr       The tCMaterialData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83762830
#line 178
unsigned int tCMaterialData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tCMaterialData *pCMaterialData = static_cast<tCMaterialData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 184-235 of the original produced no code; the assert below passes __LINE__ 236.)
#line 236
    rwASSERT(iterator->GetArena());

    Offset2Addr(ptr, pCMaterialData->m_pAudioMaterials);
    Offset2Addr(ptr, pCMaterialData->m_pPhysicsMaterials);
    Offset2Addr(ptr, pCMaterialData->m_pCMaterials);
    Offset2Addr(ptr, pCMaterialData->m_pStringList);

    unsigned int numAudioMaterials = pCMaterialData->m_uiNumAudioMaterials;
    unsigned int numPhysicsMaterials = pCMaterialData->m_uiNumPhysicsMaterials;
    unsigned int numCMaterials = pCMaterialData->m_uiNumCMaterials;
    tAudioMaterial *pAudioMaterials = pCMaterialData->m_pAudioMaterials;
    tPhysicsMaterial *pPhysicsMaterials = pCMaterialData->m_pPhysicsMaterials;
    tCMaterial *pCMaterials = pCMaterialData->m_pCMaterials;

    for (unsigned int i = 0; i < numAudioMaterials; ++i)
    {
        Offset2Addr(ptr, pAudioMaterials[i].m_Name.Pointer);
    }

    for (unsigned int i = 0; i < numPhysicsMaterials; ++i)
    {
        Offset2Addr(ptr, pPhysicsMaterials[i].m_Name.Pointer);
    }

    for (unsigned int i = 0; i < numCMaterials; ++i)
    {
        if (pCMaterials[i].m_pAudioMaterial != NULL)
            Offset2Addr(ptr, pCMaterials[i].m_pAudioMaterial);
        if (pCMaterials[i].m_pPhysicsMaterial != NULL)
            Offset2Addr(ptr, pCMaterials[i].m_pPhysicsMaterial);
        if (pCMaterials[i].m_Name.Pointer != NULL)
            Offset2Addr(ptr, pCMaterials[i].m_Name.Pointer);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tCMaterialData objects when an arena is read (no destructor).
*/
// 0x83762C60
#line 277
void tCMaterialData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tCMaterialData objects when an arena is written.
*/
// 0x83766D30
#line 286
void tCMaterialData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
