// (c) Electronic Arts. All Rights Reserved.

/// \file
/// World painter quad tree: the build-time quad tree of a painted layer (nodes in a tMemStore, serialized to
/// the pegasus tWorldPainterQuadTreeData format), and the layer handle and key cache types of the layer manager.

#ifndef UTIL_WORLDPAINTER_QUADTREE_H
#define UTIL_WORLDPAINTER_QUADTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/wpquadtreedata.h"
#include "rw/math/vpu/vector2.h"
#include "sk8extern/util/worldpainter/worldpaintertypes.h"
#include "util/tmemstore.h"

namespace WorldPainter {

namespace Palette {

struct TOC;

} // namespace Palette

/// A layer of the layer manager: its region table of contents, its GUID and whether changes fire events.
struct LayerHandle
{
    bool bShouldFireEvents;
    const Palette::TOC *pTOC;
    const __int64 layerGuid;
};

/// A quad tree node: the test subtractor and half width of its square, its four children and the
/// dictionary entry of its data (eID_INVALID where there is none).
struct Node
{
    typedef unsigned int ID_t;
    typedef unsigned int DATAID_t;
    enum
    {
        eNumNodes = 4,
        eID_INVALID = -1,
    };

    rw::math::vpu::Vector2 mTestSubtractor;
    rw::math::vpu::Vector2 mHalfWidth;
    unsigned int mChildren[4];
    unsigned int mDictionaryLookup;

    /**
      \brief A leaf with no data: no children, no dictionary entry (the square is left unset).
    */
    // 0x830A2B90
    Node()
    {
        mChildren[0] = eID_INVALID;
        mChildren[1] = eID_INVALID;
        mChildren[2] = eID_INVALID;
        mChildren[3] = eID_INVALID;
        mDictionaryLookup = eID_INVALID;
    }

    bool InBounds(const rw::math::vpu::Vector2 &pos);
};

/// Quad tree of a painted layer: builds the nodes and serializes them into a quad tree data buffer.
class QuadTree
{
    Sk8::util::tMemStore<Node> mNodeList;
    Node *mpRootNode;

public:
    QuadTree();

    virtual ~QuadTree();

    void PreAlloc(unsigned int uNodeCount);

    unsigned int AllocNode(Node **ppNode);

    unsigned int GetDataID(const rw::math::vpu::Vector2 &point);

    void Serialize(char *pTargetBuf);

    unsigned int GetSerializedBufSize();

    static void SerializeNode(Node *pNode, char *pTargetBuf, unsigned int &size);

    void Clear();
};

/// The layer manager's per-layer cache of the last looked-up key and the quad tree node it was found in.
struct tKeyCache
{
    unsigned __int64 mCachedKey;
    pegasus::tWorldPainterQuadTreeData::tNode *mpHintNode;
};

} // namespace WorldPainter

#endif // UTIL_WORLDPAINTER_QUADTREE_H
