// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tLocationDescData: construction, sizes and arena callbacks (pointer fixup) of the location and
/// sub-location descriptions.

#include "pegasus/locationdescdata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs empty location lists.
*/
// 0x8375E920
#line 16
tLocationDescData::tLocationDescData()
    : m_uiNumLocationDescs(0)
    , m_uiNumSubLocationDescs(0)
{
    m_LocationDescs.Offset = 0;
    m_SubLocationDescs.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Empties the lists (the memory belongs to the resource).
*/
// 0x8375E940
#line 29
void tLocationDescData::Release()
{
    m_uiNumLocationDescs = 0;
    m_uiNumSubLocationDescs = 0;
    m_LocationDescs.Offset = 0;
    m_SubLocationDescs.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Returns the arena object type of tLocationDescData.
*/
// 0x8375E960
#line 42
RwObjectType tLocationDescData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_LOCATIONDESCDATA);
}

/**
  \brief Memory of an empty tLocationDescData: its size rounded up to the alignment.
*/
// 0x837678A8
#line 48
rw::ResourceDescriptor tLocationDescData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tLocationDescData.
*/
// 0x8375E970
#line 57
unsigned int tLocationDescData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tLocationDescData structure alone.
*/
// 0x8375E978
#line 65
unsigned int tLocationDescData::GetSize(unsigned int numValues)
{
    return sizeof(tLocationDescData);
}

/**
  \brief Constructs empty location lists in a resource.
  \return The tLocationDescData (NULL when the resource has no memory).
*/
// 0x83762FD0
#line 72
tLocationDescData *tLocationDescData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tLocationDescData;
}

/**
  \brief Size of a tLocationDescData with its data: the structure (rounded up to the alignment), the location
         and sub-location descriptions and the string list.
  \param Params  The numbers of descriptions and the size of the string list.
*/
// 0x8375E980
#line 83
unsigned int tLocationDescData::GetSize(const tLocationDescData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment(0))
        + Params.m_uiNumLocationDescs * sizeof(tLocationDesc) + Params.m_uiNumSubLocationDescs * sizeof(tSubLocationDesc)
        + Params.m_uiStringSize;
}

/**
  \brief Constructs a tLocationDescData in a resource and lays its data out behind it: the location
         descriptions and then the sub-location descriptions (each aligned to 16), then the string list.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The numbers of descriptions.
  \return          The tLocationDescData.
*/
// 0x83763008
#line 92
tLocationDescData *tLocationDescData::Initialize(const rw::Resource &resource, const tLocationDescData::Parameters &Params)
{
    tLocationDescData *pLocationDescData = new (resource.GetMemoryResource()) tLocationDescData;

    pLocationDescData->m_uiNumLocationDescs = Params.m_uiNumLocationDescs;
    pLocationDescData->m_uiNumSubLocationDescs = Params.m_uiNumSubLocationDescs;
    pLocationDescData->m_LocationDescs.Pointer = ALIGNPTR<tLocationDesc>(pLocationDescData + 1, 16);
    pLocationDescData->m_SubLocationDescs.Pointer = ALIGNPTR<tSubLocationDesc>(pLocationDescData->m_LocationDescs.Pointer + Params.m_uiNumLocationDescs, 16);
    pLocationDescData->m_StringList.Pointer = reinterpret_cast<unsigned char *>(pLocationDescData->m_SubLocationDescs.Pointer + Params.m_uiNumSubLocationDescs);
    return pLocationDescData;
}

/**
  \brief Prepares the descriptions for saving: the list pointers, and each description's sub-location, name
         and description pointers (those that are set), become offsets from the tLocationDescData.
  \param ptr     The tLocationDescData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x83763080
#line 106
rw::core::arena::SizeAndAlignment *tLocationDescData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tLocationDescData *pLocationDescData = static_cast<tLocationDescData *>(ptr);

    rwASSERT(offset->iterator->GetArena());

    // The lists are walked through their addresses, read before the list pointers become offsets.
    tLocationDesc *pLocationDescs = pLocationDescData->m_LocationDescs.Pointer;
    unsigned int numLocationDescs = pLocationDescData->m_uiNumLocationDescs;
    unsigned int numSubLocationDescs = pLocationDescData->m_uiNumSubLocationDescs;
    tSubLocationDesc *pSubLocationDescs = pLocationDescData->m_SubLocationDescs.Pointer;

    Addr2Offset(ptr, pLocationDescData->m_LocationDescs.Pointer);
    Addr2Offset(ptr, pLocationDescData->m_SubLocationDescs.Pointer);
    Addr2Offset(ptr, pLocationDescData->m_StringList.Pointer);

    for (unsigned int i = 0; i < numLocationDescs; ++i)
    {
        tLocationDesc &locationDesc = pLocationDescs[i];

        if (locationDesc.m_SubLocations.Pointer != NULL)
            Addr2Offset(ptr, locationDesc.m_SubLocations.Pointer);
        if (locationDesc.m_Name.Pointer != NULL)
            Addr2Offset(ptr, locationDesc.m_Name.Pointer);
        if (locationDesc.m_Description.Pointer != NULL)
            Addr2Offset(ptr, locationDesc.m_Description.Pointer);
    }

    for (unsigned int i = 0; i < numSubLocationDescs; ++i)
    {
        tSubLocationDesc &subLocationDesc = pSubLocationDescs[i];

        if (subLocationDesc.m_Name.Pointer != NULL)
            Addr2Offset(ptr, subLocationDesc.m_Name.Pointer);
        if (subLocationDesc.m_Description.Pointer != NULL)
            Addr2Offset(ptr, subLocationDesc.m_Description.Pointer);
    }

    return offset;
}

/**
  \brief Turns the offsets of unfixed descriptions back into pointers (as Fixup).
*/
// 0x837678E0
#line 188
void tLocationDescData::Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Turns the offsets of loaded descriptions into pointers: the lists, and each description's
         sub-location, name and description offsets (those that are set).
  \param ptr       The tLocationDescData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x837631F0
#line 195
unsigned int tLocationDescData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tLocationDescData *pLocationDescData = static_cast<tLocationDescData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 201-212 of the original produced no code.) Both lists are first converted in a local copy that
    // is never used; the calls are kept because the binary makes them.
#line 213
    { tLocationDesc *pLocationDescs = pLocationDescData->m_LocationDescs.Pointer; Offset2Addr(ptr, pLocationDescs); }


    { tSubLocationDesc *pSubLocationDescs = pLocationDescData->m_SubLocationDescs.Pointer; Offset2Addr(ptr, pSubLocationDescs); }

    // (Lines 217-250 of the original produced no code; the assert below passes __LINE__ 251.)
#line 251
    rwASSERT(iterator->GetArena());

    Offset2Addr(ptr, pLocationDescData->m_LocationDescs.Pointer);
    Offset2Addr(ptr, pLocationDescData->m_SubLocationDescs.Pointer);
    Offset2Addr(ptr, pLocationDescData->m_StringList.Pointer);

    unsigned int numLocationDescs = pLocationDescData->m_uiNumLocationDescs;
    unsigned int numSubLocationDescs = pLocationDescData->m_uiNumSubLocationDescs;
    tLocationDesc *pLocationDescs = pLocationDescData->m_LocationDescs.Pointer;
    tSubLocationDesc *pSubLocationDescs = pLocationDescData->m_SubLocationDescs.Pointer;

    for (unsigned int i = 0; i < numLocationDescs; ++i)
    {
        tLocationDesc &locationDesc = pLocationDescs[i];

        if (locationDesc.m_SubLocations.Pointer != NULL)
            Offset2Addr(ptr, locationDesc.m_SubLocations.Pointer);
        if (locationDesc.m_Name.Pointer != NULL)
            Offset2Addr(ptr, locationDesc.m_Name.Pointer);
        if (locationDesc.m_Description.Pointer != NULL)
            Offset2Addr(ptr, locationDesc.m_Description.Pointer);
    }

    for (unsigned int i = 0; i < numSubLocationDescs; ++i)
    {
        tSubLocationDesc &subLocationDesc = pSubLocationDescs[i];

        if (subLocationDesc.m_Name.Pointer != NULL)
            Offset2Addr(ptr, subLocationDesc.m_Name.Pointer);
        if (subLocationDesc.m_Description.Pointer != NULL)
            Offset2Addr(ptr, subLocationDesc.m_Description.Pointer);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tLocationDescData objects when an arena is read (no destructor).
*/
// 0x837635E8
#line 304
void tLocationDescData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tLocationDescData objects when an arena is written.
*/
// 0x837678E8
#line 313
void tLocationDescData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
