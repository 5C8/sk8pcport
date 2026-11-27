// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRollerDescData: construction, sizes and arena callbacks (model ids and pointer fixup) of the roller
/// descriptions.

#include "pegasus/rollerdescdata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty roller list.
*/
// 0x8375ECD0
#line 16
tRollerDescData::tRollerDescData()
{
    m_uiNumRollerDescs = 0;
    m_RollerDescs.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Empties the list (the memory belongs to the resource).
*/
// 0x8375ECE8
#line 27
void tRollerDescData::Release()
{
    m_uiNumRollerDescs = 0;
    m_RollerDescs.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Returns the arena object type of tRollerDescData.
*/
// 0x8375ED00
#line 38
RwObjectType tRollerDescData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_ROLLERDESCDATA);
}

/**
  \brief Memory of an empty tRollerDescData: its size rounded up to the alignment.
*/
// 0x837686D8
#line 44
rw::ResourceDescriptor tRollerDescData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tRollerDescData.
*/
// 0x8375ED10
#line 53
unsigned int tRollerDescData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tRollerDescData structure alone.
*/
// 0x8375ED18
#line 61
unsigned int tRollerDescData::GetSize(unsigned int numValues)
{
    return sizeof(tRollerDescData);
}

/**
  \brief Constructs an empty tRollerDescData in a resource.
  \return The tRollerDescData (NULL when the resource has no memory).
*/
// 0x83763FC0
#line 68
tRollerDescData *tRollerDescData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tRollerDescData;
}

/**
  \brief Size of a tRollerDescData with its data: the structure (rounded up to the alignment), the roller
         descriptions and the string list.
  \param Params  The number of descriptions and the size of the string list.
*/
// 0x8375ED20
#line 77
unsigned int tRollerDescData::GetSize(const tRollerDescData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment(0))
        + Params.m_uiNumRollerDescs * sizeof(tRollerDesc) + Params.m_uiStringSize;
}

/**
  \brief Constructs a tRollerDescData in a resource with its descriptions, then the string list, behind it
         (m_uiNumStrings is left 0).
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of descriptions.
  \return          The tRollerDescData.
*/
// 0x83763FF0
#line 86
tRollerDescData *tRollerDescData::Initialize(const rw::Resource &resource, const tRollerDescData::Parameters &Params)
{
    tRollerDescData *pRollerDescData = new (resource.GetMemoryResource()) tRollerDescData;

    pRollerDescData->m_uiNumRollerDescs = Params.m_uiNumRollerDescs;
    pRollerDescData->m_RollerDescs.Pointer = reinterpret_cast<tRollerDesc *>(pRollerDescData + 1);
    pRollerDescData->m_StringList.Pointer = reinterpret_cast<unsigned char *>(pRollerDescData->m_RollerDescs.Pointer + Params.m_uiNumRollerDescs);
    return pRollerDescData;
}

/**
  \brief Prepares the descriptions for saving: the list pointers become offsets from the tRollerDescData; each
         description's render and collision models (when set) become arena object ids, and its name and
         description (when set) offsets.
  \param ptr     The tRollerDescData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x83768710
#line 97
rw::core::arena::SizeAndAlignment *tRollerDescData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tRollerDescData *pRollerDescData = static_cast<tRollerDescData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();
    rwASSERT(pArena);

    // The descriptions are walked through their address, read before it becomes an offset.
    tRollerDesc *pRollerDescs = pRollerDescData->m_RollerDescs.Pointer;
    unsigned int numRollerDescs = pRollerDescData->m_uiNumRollerDescs;

    pRollerDescData->m_StringList.Offset -= reinterpret_cast<unsigned int>(ptr);
    pRollerDescData->m_RollerDescs.Offset -= reinterpret_cast<unsigned int>(ptr);

    for (unsigned int i = 0; i < numRollerDescs; ++i)
    {
        tRollerDesc &rollerDesc = pRollerDescs[i];

        if (rollerDesc.m_pRModel != NULL)
            pArena->ReplaceObjectWithId(rollerDesc.m_pRModel);
        if (rollerDesc.m_pCModel != NULL)
            pArena->ReplaceObjectWithId(rollerDesc.m_pCModel);

        if (rollerDesc.m_Name.Pointer != NULL)
            rollerDesc.m_Name.Offset -= reinterpret_cast<unsigned int>(ptr);
        if (rollerDesc.m_Description.Pointer != NULL)
            rollerDesc.m_Description.Offset -= reinterpret_cast<unsigned int>(ptr);
    }

    return offset;
}

/**
  \brief Turns the ids and offsets of unfixed descriptions back into objects and pointers (as Fixup).
*/
// 0x8376A328
#line 159
void tRollerDescData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up loaded descriptions: the list offsets become pointers; each description's model ids (when
         set) become objects of the arena, and its name and description offsets (when set) pointers.
  \param ptr       The tRollerDescData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83768818
#line 166
unsigned int tRollerDescData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tRollerDescData *pRollerDescData = static_cast<tRollerDescData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 172-209 of the original produced no code; the assert below passes __LINE__ 211.)
#line 210
    rw::core::arena::Arena *pArena = iterator->GetArena();
    rwASSERT(pArena);

    pRollerDescData->m_RollerDescs.Offset += reinterpret_cast<unsigned int>(ptr);
    pRollerDescData->m_StringList.Offset += reinterpret_cast<unsigned int>(ptr);

    unsigned int numRollerDescs = pRollerDescData->m_uiNumRollerDescs;
    tRollerDesc *pRollerDescs = pRollerDescData->m_RollerDescs.Pointer;
    for (unsigned int i = 0; i < numRollerDescs; ++i)
    {
        tRollerDesc &rollerDesc = pRollerDescs[i];

        if (rollerDesc.m_pRModel != NULL)
            pArena->ReplaceIdWithObject(rollerDesc.m_pRModel);
        if (rollerDesc.m_pCModel != NULL)
            pArena->ReplaceIdWithObject(rollerDesc.m_pCModel);

        if (rollerDesc.m_Name.Pointer != NULL)
            rollerDesc.m_Name.Offset += reinterpret_cast<unsigned int>(ptr);
        if (rollerDesc.m_Description.Pointer != NULL)
            rollerDesc.m_Description.Offset += reinterpret_cast<unsigned int>(ptr);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tRollerDescData objects when an arena is read (no destructor).
*/
// 0x83768968
#line 258
void tRollerDescData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tRollerDescData objects when an arena is written.
*/
// 0x8376A330
#line 267
void tRollerDescData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
