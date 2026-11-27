// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWorldPainterDictionaryData: the value dictionary of a world painter layer of the pegasus asset.

#ifndef PEGASUS_WPDICTIONARYDATA_H
#define PEGASUS_WPDICTIONARYDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

/// Pegasus arena object (type 15400977, registered as 0xEB0011): the dictionary of a world painter layer, a table of entries
/// (m_pEntryTable, each a pointer and a size into m_pEntries) of one value type (m_eType); the quad tree nodes look their data up in it.
struct tWorldPainterDictionaryData
{
    enum eType
    {
        eInvalid = -1,
        eUInt32 = 0,
    };

    struct Parameters
    {
        unsigned int m_uiNumTotalEntries;
        unsigned int m_uiNumEntryTableSlots;
        unsigned int m_uiTypeSize;
        int m_eType;

        Parameters();
    };

    struct tEntryTable
    {
        void *m_pEntry;
        unsigned int m_iSize;
    };

    unsigned int m_NumTotalEntries;
    unsigned int m_NumEntryTableSlots;
    int m_eType;
    tWorldPainterDictionaryData::tEntryTable *m_pEntryTable;
    void *m_pEntries;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tWorldPainterDictionaryData();

    static tWorldPainterDictionaryData *Initialize(const rw::Resource &resource, const tWorldPainterDictionaryData::Parameters &Params);

    static tWorldPainterDictionaryData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(tWorldPainterDictionaryData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/waypointdata.h"

#endif // PEGASUS_WPDICTIONARYDATA_H
