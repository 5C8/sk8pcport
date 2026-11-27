// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWorldPainterLayerData: a world painter layer of the pegasus asset.

#ifndef PEGASUS_WPLAYERDATA_H
#define PEGASUS_WPLAYERDATA_H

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

struct tWorldPainterDictionaryData;
struct tWorldPainterQuadTreeData;

/// Pegasus arena object (type 15400975, registered as 0xEB000F): a world painter layer, the quad tree (m_pQuadTree) that
/// partitions the world, the dictionary (m_pDictionary) of the values its nodes refer to and the guid of the layer type.
struct tWorldPainterLayerData
{
    struct Parameters
    {
        unsigned int m_uiDummy;

        Parameters();
    };

    tWorldPainterQuadTreeData *m_pQuadTree;
    tWorldPainterDictionaryData *m_pDictionary;
    __int64 m_iLayerTypeGuid;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tWorldPainterLayerData();

    static tWorldPainterLayerData *Initialize(const rw::Resource &resource, const tWorldPainterLayerData::Parameters &Params);

    static tWorldPainterLayerData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(tWorldPainterLayerData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/wpdictionarydata.h"

#endif // PEGASUS_WPLAYERDATA_H
