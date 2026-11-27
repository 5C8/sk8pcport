// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWorldPainterDictionaryData: construction, sizes and arena callbacks (pointer fixup) of the world
/// painter dictionaries.

#include "pegasus/wpdictionarydata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty dictionary of no type.
*/
// 0x8375F150
#line 15
tWorldPainterDictionaryData::tWorldPainterDictionaryData()
{
    m_NumTotalEntries = 0;
    m_NumEntryTableSlots = 0;
    m_eType = eInvalid;
    m_pEntryTable = NULL;
    m_pEntries = NULL;
}

/**
  \brief Empties the dictionary (the memory belongs to the resource).
*/
// 0x8375F170
#line 27
void tWorldPainterDictionaryData::Release()
{
    m_NumTotalEntries = 0;
    m_NumEntryTableSlots = 0;
    m_eType = eInvalid;
    m_pEntryTable = NULL;
    m_pEntries = NULL;
}

/**
  \brief Returns the arena object type of tWorldPainterDictionaryData.
*/
// 0x8375F190
#line 39
RwObjectType tWorldPainterDictionaryData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_WORLDPAINTERDICTIONARYDATA);
}

/**
  \brief Memory of an empty tWorldPainterDictionaryData: its size rounded up to the alignment.
*/
// 0x837690B0
#line 45
rw::ResourceDescriptor tWorldPainterDictionaryData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tWorldPainterDictionaryData.
*/
// 0x8375F1A0
#line 54
unsigned int tWorldPainterDictionaryData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tWorldPainterDictionaryData structure alone.
*/
// 0x8375F1A8
#line 62
unsigned int tWorldPainterDictionaryData::GetSize(unsigned int numValues)
{
    return sizeof(tWorldPainterDictionaryData);
}

/**
  \brief Size of a tWorldPainterDictionaryData with its data: the structure (not rounded up), the entry table
         and the entries.
  \param Params  The number of entries and table slots and the size of one entry.
*/
// 0x8375F1B0
#line 70
unsigned int tWorldPainterDictionaryData::GetSize(tWorldPainterDictionaryData::Parameters &Params)
{
    return Params.m_uiTypeSize * Params.m_uiNumTotalEntries
        + Params.m_uiNumEntryTableSlots * sizeof(tEntryTable)
        + GetSize(0);
}

/**
  \brief Constructs an empty tWorldPainterDictionaryData in a resource.
  \return The tWorldPainterDictionaryData (NULL when the resource has no memory).
*/
// 0x83765310
#line 80
tWorldPainterDictionaryData *tWorldPainterDictionaryData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tWorldPainterDictionaryData;
}

/**
  \brief Constructs a tWorldPainterDictionaryData in a resource with its entry table, then the entries, behind
         it.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of entries and table slots and the entry type.
  \return          The tWorldPainterDictionaryData.
*/
// 0x83765348
#line 88
tWorldPainterDictionaryData *tWorldPainterDictionaryData::Initialize(const rw::Resource &resource, const tWorldPainterDictionaryData::Parameters &Params)
{
    tWorldPainterDictionaryData *pWPDictionaryData = new (resource.GetMemoryResource()) tWorldPainterDictionaryData;

    // (Line 91 of the original produced no code.)
#line 92
    pWPDictionaryData->m_NumTotalEntries = Params.m_uiNumTotalEntries;
    pWPDictionaryData->m_NumEntryTableSlots = Params.m_uiNumEntryTableSlots;
    pWPDictionaryData->m_eType = Params.m_eType;
    pWPDictionaryData->m_pEntryTable = reinterpret_cast<tEntryTable *>(pWPDictionaryData + 1);
    pWPDictionaryData->m_pEntries = pWPDictionaryData->m_pEntryTable + pWPDictionaryData->m_NumEntryTableSlots;
    return pWPDictionaryData;
}

/**
  \brief Prepares the dictionary for saving: each entry pointer of the table, then the table and entry pointers,
         become offsets from the tWorldPainterDictionaryData. Asserts on an unknown entry type.
  \param ptr     The tWorldPainterDictionaryData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x837653B0
#line 102
rw::core::arena::SizeAndAlignment *tWorldPainterDictionaryData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tWorldPainterDictionaryData *pWPDictionaryData = static_cast<tWorldPainterDictionaryData *>(ptr);
    rwASSERT(offset->iterator->GetArena());

    // (Lines 106-107 of the original produced no code.)
#line 108
    unsigned int numEntryTableSlots = pWPDictionaryData->m_NumEntryTableSlots;
    tEntryTable *pEntryTable = pWPDictionaryData->m_pEntryTable;

    // (Lines 110-111 of the original produced no code.)
#line 112
    for (unsigned int i = 0; i < numEntryTableSlots; ++i)
    {
        Addr2Offset(ptr, pEntryTable[i].m_pEntry);
    }

    // The entries of the known types hold no pointers.
    // (Lines 117-118 of the original produced no code.)
#line 119
    switch (pWPDictionaryData->m_eType)
    {
    case eUInt32:
        break;

    default:
        // (Lines 125-128 of the original produced no code.)
#line 129
        rwASSERT(false);
        break;
    }

    // (Lines 133-137 of the original produced no code.)
#line 138
    Addr2Offset(ptr, pWPDictionaryData->m_pEntryTable);
    Addr2Offset(ptr, pWPDictionaryData->m_pEntries);
    return offset;
}

/**
  \brief Turns the offsets of an unfixed dictionary back into pointers (as Fixup).
*/
// 0x837690E8
#line 145
void tWorldPainterDictionaryData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded dictionary: the table and entry offsets become pointers, then each entry offset of
         the table. Asserts on an unknown entry type.
  \param ptr       The tWorldPainterDictionaryData.
  \param iterator  Arena iterator (only asserted).
  \return          1 (success).
*/
// 0x837654A0
#line 152
unsigned int tWorldPainterDictionaryData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tWorldPainterDictionaryData *pWPDictionaryData = static_cast<tWorldPainterDictionaryData *>(ptr);
    rwASSERT(iterator->GetArena());

    // (Lines 156-163 of the original produced no code.)
#line 164
    Offset2Addr(ptr, pWPDictionaryData->m_pEntryTable);
    Offset2Addr(ptr, pWPDictionaryData->m_pEntries);

    // (Lines 166-169 of the original produced no code.)
#line 170
    unsigned int numEntryTableSlots = pWPDictionaryData->m_NumEntryTableSlots;
    tEntryTable *pEntryTable = pWPDictionaryData->m_pEntryTable;


    for (unsigned int i = 0; i < numEntryTableSlots; ++i)
    {
        // (Lines 176-177 of the original produced no code.)
#line 178
        Offset2Addr(ptr, pEntryTable[i].m_pEntry);
    }

    switch (pWPDictionaryData->m_eType)
    {
    case eUInt32:
        break;

    default:
        // (Lines 187-190 of the original produced no code.)
#line 191
        rwASSERT(false);
        break;
    }

    // (Line 194 of the original produced no code.)
#line 195
    return 1;
}

/**
  \brief Registers the callback that fixes up tWorldPainterDictionaryData objects when an arena is read (no
         destructor).
*/
// 0x837655F0
#line 200
void tWorldPainterDictionaryData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tWorldPainterDictionaryData objects when an arena is
         written.
*/
// 0x837690F0
#line 209
void tWorldPainterDictionaryData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
