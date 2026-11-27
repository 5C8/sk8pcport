// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The world painter quad tree built by the tools: a pool of nodes, the leaf lookup of a point and
/// the serialization of the nodes into the runtime data.

#include "quadtree.h"

#include "scaffold/core/confman/consolevarman.h"
#include "xcore/impl/assert.h"

#include <string.h>

namespace WorldPainter {

/**
  \brief An empty tree with no node pool.
*/
// 0x830B2B18
QuadTree::QuadTree()
    : mpRootNode(NULL)
{
}

/**
  \brief Frees the node pool.
*/
// 0x830B2B58
QuadTree::~QuadTree()
{
}

/**
  \brief Allocates a zero-filled pool of nodes; the first node is the root.
  \param uNodeCount  Number of nodes the tree can hold.
*/
// 0x830B2BC8
void QuadTree::PreAlloc(unsigned int uNodeCount)
{
    mNodeList.AllocBuffer(uNodeCount, kMemCategory_LivingWorld, "QuadTree::NodeList");
    mpRootNode = &mNodeList[0];
}

/**
  \brief Frees the node pool.
*/
// 0x830BB3A8
void QuadTree::Clear()
{
    mpRootNode = NULL;
    mNodeList.DeAllocBuffer();
}

/**
  \brief Takes the next node of the pool and makes it an empty leaf.
  \param ppNode  Receives the node, or NULL when the pool is full.
  \return        The node's ID.
*/
// 0x830B2C60
unsigned int QuadTree::AllocNode(Node **ppNode)
{
    const unsigned int id = mNodeList.GetNextIndex();
    *ppNode = mNodeList.Alloc();
    *ppNode = new (*ppNode) Node;
    return id;
}

/**
  \brief Finds the leaf of the tree that holds a point.
  \param point  The point (x, z).
  \return       The leaf's dictionary ID, or eID_INVALID when the point is outside the tree.
*/
// 0x830B2D10
unsigned int QuadTree::GetDataID(const rw::math::vpu::Vector2 &point)
{
    unsigned int dataId = Node::eID_INVALID;
    unsigned int id = 0;
    while (dataId == static_cast<unsigned int>(Node::eID_INVALID))
    {
        if (id >= mNodeList.GetNextIndex())
            break;
        Node &node = mNodeList[id];
        const bool bHasChildren = node.mChildren[0] != static_cast<unsigned int>(Node::eID_INVALID);
        if (!node.InBounds(point))
            break;
        if (!bHasChildren)
        {
            dataId = node.mDictionaryLookup;
            break;
        }

        // Descends into the child square that holds the point.
        Node &child0 = mNodeList[node.mChildren[0]];
        Node &child1 = mNodeList[node.mChildren[1]];
        Node &child2 = mNodeList[node.mChildren[2]];
        Node &child3 = mNodeList[node.mChildren[3]];
        const bool bInChild0 = child0.InBounds(point);
        const bool bInChild1 = child1.InBounds(point);
        const bool bInChild2 = child2.InBounds(point);
        const bool bInChild3 = child3.InBounds(point);
        if (!bInChild0 && !bInChild1 && !bInChild2 && !bInChild3)
            break;

        if (bInChild0)
        {
            id = node.mChildren[0];
        }
        else if (bInChild1)
        {
            id = node.mChildren[1];
        }
        else if (bInChild2)
        {
            id = node.mChildren[2];
        }
        else if (bInChild3)
        {
            id = node.mChildren[3];
        }
        else
        {
#line 103
            XCORE_ASSERT(0);
        }
    }
    return dataId;
}

/**
  \brief Whether a point is inside the node's square (the edges included).
  \param pos  The point (x, z).
*/
// 0x830A2C48
bool Node::InBounds(const rw::math::vpu::Vector2 &pos)
{
    return XMVector4InBounds(rw::math::vpu::Vector4((pos - mTestSubtractor).GetX(), (pos - mTestSubtractor).GetY(), 0.0f, 0.0f).mV, mHalfWidth.mV) != FALSE;
}

/**
  \brief The size of the serialized nodes.
*/
// 0x830B30A8
unsigned int QuadTree::GetSerializedBufSize()
{
    return mNodeList.GetNumAllocated() * sizeof(Node);
}

/**
  \brief Copies every allocated node to a buffer (GetSerializedBufSize bytes).
  \param pTargetBuf  The buffer.
*/
// 0x830B30B8
void QuadTree::Serialize(char *pTargetBuf)
{
    const unsigned int numNodes = mNodeList.GetNumAllocated();
    for (unsigned int id = 0; id < numNodes; ++id)
    {
        unsigned int size;
        SerializeNode(&mNodeList[id], pTargetBuf, size);
        pTargetBuf += size;
    }
}

/**
  \brief Copies one node to a buffer.
  \param pNode       The node.
  \param pTargetBuf  The buffer.
  \param size        Receives the number of bytes written.
*/
// 0x830A2CC0
void QuadTree::SerializeNode(Node *pNode, char *pTargetBuf, unsigned int &size)
{
    size = sizeof(Node);
    memcpy(pTargetBuf, pNode, sizeof(Node));
}

} // namespace WorldPainter
