// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tLionData: the Lion particle effects placeholder object of the pegasus asset.

#ifndef PEGASUS_LIONDATA_H
#define PEGASUS_LIONDATA_H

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

/// Pegasus arena object (type 15400984, registered as 0xEB0018): an empty placeholder for the Lion particle data (only a
/// dummy word); its Unfix, Refix and Fixup do nothing.
struct tLionData
{
    /// The sizes of a tLionData to allocate: size and alignment.
    struct Parameters
    {
        unsigned int m_uiSize;
        unsigned int m_uiAlignment;

        Parameters();
    };

    unsigned int m_iDummy;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tLionData();

    static tLionData *Initialize(const rw::Resource &, const tLionData::Parameters &);

    static tLionData *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(const tLionData::Parameters &);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/instancetypes.h"

#endif // PEGASUS_LIONDATA_H
