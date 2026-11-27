// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Interpolated AI path nodes: a node computed at a position along a path (node index plus ratio).

#include "interpolatednode.h"

#include "aipath.h"

namespace Sk8 {
namespace AIPath {

// 0x827F70D0
#line 18
NodeDescription::NodeDescription()
    : mNodeIndex(0)
    , mNodeRatio(0.0f)
#line 20
{
}

// 0x827F70F0
#line 23
NodeDescription::~NodeDescription()
{
}

// 0x8281F8D0
#line 31
InterpolatedNode::InterpolatedNode()
{
}

// 0x8281F958
#line 35
InterpolatedNode::~InterpolatedNode()
{
}

/**
    \brief Interpolates the node of a path at a node index plus ratio.
    \param path       The path.
    \param nodeIndex  The node before the position.
    \param nodeRatio  The ratio (0 to 1) of the way to the next node.
*/
// 0x82814310
#line 39
void InterpolatedNode::Set(const Path *path, int nodeIndex, float nodeRatio)
{
    mNodeDescription.Set(nodeIndex, nodeRatio);
    path->SetInterpolatedNode(&mNode, nodeIndex, nodeRatio);
}

/**
    \brief Copies another interpolated node.
    \param node  The node to copy.
*/
// 0x82814330
#line 45
void InterpolatedNode::Set(const InterpolatedNode &node)
{
    mNodeDescription = node.mNodeDescription;
    mNode.Set(&node.mNode);
}

/**
    \brief Copies another interpolated node, moved sideways across the path.
    \param node        The node to copy.
    \param widthRatio  Where across the path's width (-1 to 1).
*/
// 0x828143A0
#line 51
void InterpolatedNode::SetWide(const InterpolatedNode &node, float widthRatio)
{
    mNodeDescription = node.mNodeDescription;
    mNode.SetWide(&node.mNode, widthRatio);
}

/**
    \brief Moves the node sideways across the path.
    \param widthRatio  Where across the path's width (-1 to 1).
*/
// 0x828143C8
#line 57
void InterpolatedNode::SetWide(float widthRatio)
{
    mNode.SetWide(widthRatio);
}

/**
    \brief Clears the node and its position along the path.
*/
// 0x8281F9A8
#line 62
void InterpolatedNode::Reset()
{
    mNodeDescription.Set(0, 0.0f);
    mNode.Reset();
}

} // namespace AIPath
} // namespace Sk8
