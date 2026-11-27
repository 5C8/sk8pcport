// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tVersionData: the version stamp of the pegasus asset.

#ifndef PEGASUS_VERSIONDATA_H
#define PEGASUS_VERSIONDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class Arena;
class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

/// Pegasus arena object (type 15400968, registered as 0xEB0008): the version and revision of the pegasus data (VERSION 22,
/// REVISION 0); AddToArena adds one to an arena, CheckArenaVersion compares the arena's version with VERSION.
struct tVersionData
{
    enum Version
    {
        VERSION = 22,
        REVISION = 0,
    };

    unsigned int m_uiVersion;
    unsigned int m_uiRevision;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tVersionData();

    static tVersionData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(unsigned int noneed);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    static void AddToArena(rw::core::arena::Arena *pArena);

    static const tVersionData *GetFromArena(rw::core::arena::Arena *pArena);

    static bool CheckArenaVersion(rw::core::arena::Arena *pArena);
};

} // namespace pegasus

#include "pegasus/triggerinstancedata.h"

#endif // PEGASUS_VERSIONDATA_H
