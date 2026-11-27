// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRMaterialData: construction, sizes and arena callbacks (pointer fixup) of the render materials
/// and their channels.

#include "pegasus/rmaterialdata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs empty material tables.
*/
// 0x8375EB08
#line 15
tRMaterialData::tRMaterialData()
    : m_uiNumMaterials(0)
    , m_uiNumChannels(0)
    , m_pMaterials(NULL)
    , m_pChannels(NULL)
{
    m_StringList.Offset = 0;
}

/**
  \brief Empties the tables (the memory belongs to the resource).
*/
// 0x8375EB28
#line 27
void tRMaterialData::Release()
{
    m_uiNumMaterials = 0;
    m_uiNumChannels = 0;
    m_pMaterials = NULL;
    m_pChannels = NULL;
    m_StringList.Offset = 0;
}

/**
  \brief Returns the arena object type of tRMaterialData.
*/
// 0x8375EB48
#line 39
RwObjectType tRMaterialData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_RENDERMATERIALDATA);
}

/**
  \brief Memory of an empty tRMaterialData: its size rounded up to the alignment.
*/
// 0x83767D90
#line 45
rw::ResourceDescriptor tRMaterialData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tRMaterialData.
*/
// 0x8375EB58
#line 54
unsigned int tRMaterialData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tRMaterialData structure alone.
*/
// 0x8375EB60
#line 62
unsigned int tRMaterialData::GetSize(unsigned int numValues)
{
    return sizeof(tRMaterialData);
}

/**
  \brief Size of a tRMaterialData with its tables: the structure (rounded up to the alignment) and the materials,
         rounded up to 8, then the channels and the string list.
  \param Params  The numbers of materials and channels and the size of the string list.
*/
// 0x8375EB68
#line 70
unsigned int tRMaterialData::GetSize(const tRMaterialData::Parameters &Params)
{
    unsigned int materialsEnd = ALIGNSIZE32(GetSize(0), GetAlignment(0)) + Params.m_uiNumMaterials * sizeof(tRMaterial);

    return ALIGNSIZE32(materialsEnd, 8) + Params.m_uiNumChannels * sizeof(tRMaterial::tChannel) + Params.m_uiStringSize;
}

/**
  \brief Not supported without Parameters.
  \return NULL.
*/
// 0x8375EBA0
#line 82
tRMaterialData *tRMaterialData::Initialize(const rw::Resource &resource)
{
    return NULL;
}

/**
  \brief Constructs a tRMaterialData in a resource and lays its tables out behind it: the materials, the
         channels (aligned to 8), then the string list.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The numbers of materials and channels.
  \return          The tRMaterialData.
*/
// 0x83763870
#line 91
tRMaterialData *tRMaterialData::Initialize(const rw::Resource &resource, const tRMaterialData::Parameters &Params)
{
    tRMaterialData *pRMaterialData = new (resource.GetMemoryResource()) tRMaterialData;

    pRMaterialData->m_uiNumMaterials = Params.m_uiNumMaterials;
    pRMaterialData->m_uiNumChannels = Params.m_uiNumChannels;
    pRMaterialData->m_pMaterials = reinterpret_cast<tRMaterial *>(pRMaterialData + 1);
    pRMaterialData->m_pChannels = ALIGNPTR<tRMaterial::tChannel>(pRMaterialData->m_pMaterials + Params.m_uiNumMaterials, 8);
    pRMaterialData->m_StringList.Pointer = reinterpret_cast<unsigned char *>(pRMaterialData->m_pChannels + Params.m_uiNumChannels);
    return pRMaterialData;
}

/**
  \brief Prepares the materials for saving: the table pointers, each material's channel pointer and each channel's
         shader input and stream name become offsets from the tRMaterialData. The channels' streams must not be
         set (asserted).
  \param ptr     The tRMaterialData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x837638F0
#line 105
rw::core::arena::SizeAndAlignment *tRMaterialData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tRMaterialData *pRMaterialData = static_cast<tRMaterialData *>(ptr);
    rwASSERT(offset->iterator->GetArena());

    // The tables are walked through their addresses, read before the table pointers become offsets.
    tRMaterial *pMaterials = pRMaterialData->m_pMaterials;
    unsigned int numMaterials = pRMaterialData->m_uiNumMaterials;
    unsigned int numChannels = pRMaterialData->m_uiNumChannels;
    tRMaterial::tChannel *pChannels = pRMaterialData->m_pChannels;

    Addr2Offset(ptr, pRMaterialData->m_pMaterials);
    Addr2Offset(ptr, pRMaterialData->m_pChannels);
    Addr2Offset(ptr, pRMaterialData->m_StringList.Pointer);

    for (unsigned int i = 0; i < numMaterials; ++i)
    {
        Addr2Offset(ptr, pMaterials[i].m_pChannels);
    }

    for (unsigned int i = 0; i < numChannels; ++i)
    {
        Addr2Offset(ptr, pChannels[i].m_ShaderInput.Pointer);
        Addr2Offset(ptr, pChannels[i].m_StreamName.Pointer);

        // (The assert passes __LINE__ 139.)
#line 139
        rwASSERT(pChannels[ i ].m_pStream == NULL);
    }

    return offset;
}

/**
  \brief Turns the offsets of unfixed materials back into pointers (as Fixup).
*/
// 0x83767DC8
#line 153
void tRMaterialData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up loaded materials: the table offsets, each material's channel offset and each channel's shader
         input and stream name offsets become pointers. The channels' streams must not be set (asserted, twice).
  \param ptr       The tRMaterialData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83763A38
#line 160
unsigned int tRMaterialData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tRMaterialData *pRMaterialData = static_cast<tRMaterialData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 166-177 of the original produced no code.) A first pass checks the streams through converted local
    // copies of the table pointers (the material copy is never used).
#line 177
    unsigned int numChannels = pRMaterialData->m_uiNumChannels;
    { tRMaterial *pMaterials = pRMaterialData->m_pMaterials; Offset2Addr(ptr, pMaterials); }

    {
        tRMaterial::tChannel *pChannels = pRMaterialData->m_pChannels; Offset2Addr(ptr, pChannels);

        // (Lines 182-189 of the original produced no code.)
#line 190
        for (unsigned int i = 0; i < numChannels; ++i)
        {
            // (The assert passes __LINE__ 197.)
#line 197
            rwASSERT(pChannels[ i ].m_pStream == NULL);
        }
    }

    // (Lines 200-203 of the original produced no code.)
#line 204
    rwASSERT(iterator->GetArena());

    // The tables are walked through their addresses, read after the table offsets became pointers.
    unsigned int numMaterials = pRMaterialData->m_uiNumMaterials;
    numChannels = pRMaterialData->m_uiNumChannels;

    Offset2Addr(ptr, pRMaterialData->m_pMaterials);
    Offset2Addr(ptr, pRMaterialData->m_pChannels);
    Offset2Addr(ptr, pRMaterialData->m_StringList.Pointer);

    tRMaterial *pMaterials = pRMaterialData->m_pMaterials;
    tRMaterial::tChannel *pChannels = pRMaterialData->m_pChannels;

    for (unsigned int i = 0; i < numMaterials; ++i)
    {
        Offset2Addr(ptr, pMaterials[i].m_pChannels);
    }

    for (unsigned int i = 0; i < numChannels; ++i)
    {
        Offset2Addr(ptr, pChannels[i].m_ShaderInput.Pointer);
        Offset2Addr(ptr, pChannels[i].m_StreamName.Pointer);
        rwASSERT(pChannels[ i ].m_pStream == NULL);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tRMaterialData objects when an arena is read (no destructor).
*/
// 0x83763E00
#line 235
void tRMaterialData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tRMaterialData objects when an arena is written.
*/
// 0x83767DD0
#line 244
void tRMaterialData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
