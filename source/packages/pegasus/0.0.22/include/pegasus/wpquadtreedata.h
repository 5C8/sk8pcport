// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWorldPainterQuadTreeData: the quad tree of a world painter layer of the pegasus asset.

#ifndef PEGASUS_WPQUADTREEDATA_H
#define PEGASUS_WPQUADTREEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector2.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

/// Pegasus arena object (type 15400976, registered as 0xEB0010): the quad tree of a world painter layer, a table of nodes
/// (m_pRootNode, tNode: four child node ids and a dictionary lookup) and the root node's test subtractor and half width.
struct tWorldPainterQuadTreeData
{
    struct tNode
    {
        typedef short ID_t;
        typedef unsigned short DATAID_t;
        static const int eNumNodes;
        static const short eID_MAX;
        static const short eID_INVALID;
        short m_Children[4];
        unsigned short m_DictionaryLookup;

        tNode();
    };

    struct Parameters
    {
        unsigned int m_uiNumNodes;

        Parameters();
    };

    rw::math::vpu::Vector2 m_RootNodeTestSubtractor;
    rw::math::vpu::Vector2 m_RootNodeHalfWidth;
    unsigned int m_uiNumNodes;
    tWorldPainterQuadTreeData::tNode *m_pRootNode;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tWorldPainterQuadTreeData();

    static tWorldPainterQuadTreeData *Initialize(const rw::Resource &resource, const tWorldPainterQuadTreeData::Parameters &Params);

    static tWorldPainterQuadTreeData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(tWorldPainterQuadTreeData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#endif // PEGASUS_WPQUADTREEDATA_H
