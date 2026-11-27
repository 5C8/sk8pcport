// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tStatsData: construction, sizes, arena callbacks (pointer fixup) and lookup of the exporter's
/// statistics.

#include "pegasus/pegasus.h"
#include "pegasus/statsdata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty statistics table.
*/
// 0x8375EE28
#line 15
tStatsData::tStatsData()
{
    m_iNumStats = 0;
    m_pStats = NULL;
}

/**
  \brief Empties the table (the memory belongs to the resource).
*/
// 0x8375EE38
#line 24
void tStatsData::Release()
{
    m_iNumStats = 0;
    m_pStats = NULL;
}

/**
  \brief Returns the arena object type of tStatsData.
*/
// 0x8375EE48
#line 33
RwObjectType tStatsData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_STATSDATA);
}

/**
  \brief Memory of an empty tStatsData: its size rounded up to the alignment.
*/
// 0x83768AA8
#line 39
rw::ResourceDescriptor tStatsData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tStatsData.
*/
// 0x8375EE58
#line 48
unsigned int tStatsData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tStatsData structure alone.
*/
// 0x8375EE60
#line 57
unsigned int tStatsData::GetSize(unsigned int noneed)
{
    return sizeof(tStatsData);
}

/**
  \brief Size of a tStatsData with its table: the structure (not rounded up) and m_iNumStats integers.
  \param Params  The number of statistics.
*/
// 0x8375EE68
#line 66
unsigned int tStatsData::GetSize(const tStatsData::Parameters &Params)
{
    return GetSize(0) + Params.m_iNumStats * sizeof(int);
}

/**
  \brief Constructs a tStatsData in a resource with its table behind it, all statistics 0 except the format
         version.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of statistics.
  \return          The tStatsData.
*/
// 0x837647F0
#line 73
tStatsData *tStatsData::Initialize(const rw::Resource &resource, const tStatsData::Parameters &Params)
{
    tStatsData *pStatsData = new (resource.GetMemoryResource()) tStatsData;
    pStatsData->m_iNumStats = Params.m_iNumStats;
    pStatsData->m_pStats = reinterpret_cast<int *>(pStatsData + 1);

    for (int i = 0; i < pStatsData->m_iNumStats; ++i)
    {
        pStatsData->m_pStats[i] = 0;
    }
    pStatsData->m_pStats[eType] = 0;
    pStatsData->m_pStats[eVersion] = eStatsVersion;

    return pStatsData;
}

/**
  \brief Prepares the table for saving: its pointer becomes an offset from the tStatsData.
  \param ptr     The tStatsData.
  \param offset  Passed through.
  \return        offset.
*/
// 0x83764868
#line 91
rw::core::arena::SizeAndAlignment *tStatsData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tStatsData *pStatsData = static_cast<tStatsData *>(ptr);

    // (Lines 94-100 of the original produced no code.)
#line 101
    Addr2Offset(ptr, pStatsData->m_pStats);
    return offset;
}

/**
  \brief Turns the offset of an unfixed table back into a pointer (as Fixup).
*/
// 0x83768AE0
#line 106
void tStatsData::Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded table: its offset becomes a pointer.
  \param ptr       The tStatsData.
  \param iterator  Arena iterator (only asserted).
  \return          1 (success).
*/
// 0x83764880
#line 113
unsigned int tStatsData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tStatsData *pStatsData = static_cast<tStatsData *>(ptr);

    // (Lines 116-117 of the original produced no code.)
#line 118
    rwASSERT(iterator->GetArena());

    // (Lines 119-124 of the original produced no code.) The table is first converted in a local copy that is
    // never used; the call is kept because the binary makes it.
#line 125
    { int *pStats = pStatsData->m_pStats; Offset2Addr(ptr, pStats); }

    // (Lines 126-133 of the original produced no code.)
#line 134
    Offset2Addr(ptr, pStatsData->m_pStats);
    rwASSERT(iterator->GetArena());


    return 1;
}

/**
  \brief Registers the callback that fixes up tStatsData objects when an arena is read (no destructor).
*/
// 0x837649A0
#line 143
void tStatsData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tStatsData objects when an arena is written.
*/
// 0x83768AE8
#line 152
void tStatsData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

/**
  \brief Finds the statistics among the objects an arena exports.
  \param pArena  The loaded arena.
  \return        The first exported tStatsData, or NULL when the arena has none.
*/
// 0x83768B28
#line 164
const tStatsData *tStatsData::GetFromArena(rw::core::arena::Arena *pArena)
{
    for (unsigned int i = 0; i < pArena->GetNumExportedObjects(); ++i)
    {
        rw::core::arena::ArenaExportedObject object;

        pArena->GetExportedObjectByIndex(i, &object);

        if (object.typeId == GetRwType())
        {
            return static_cast<const tStatsData *>(object.ptr);
        }
    }
    return NULL;
}

} // namespace pegasus
