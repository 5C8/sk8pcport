// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::NodeDescription and Sk8::AIPath::InterpolatedNode: a position along an AI path and
/// the path node interpolated there.

#ifndef AI_AIPATHS_INTERPOLATEDNODE_H
#define AI_AIPATHS_INTERPOLATEDNODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathnode.h"
#include "ai/skater/aigesturetype.h"
#include "be/missions/be_skatemission.h"
namespace Sk8 {
namespace AIPath {

class ExtendedNodeData;

/// A position along a path: the index of a node plus the ratio (0 to 1) of the way to the next
/// node; as one float, index + ratio.
class NodeDescription
{
    int mNodeIndex;
    float mNodeRatio;

public:
    NodeDescription();

    ~NodeDescription();

    // 0x827ED270
    void Set(int nodeIndex, float nodeRatio)
    {
        mNodeRatio = nodeRatio;
        mNodeIndex = nodeIndex;
    }

    // 0x827ED1D8
    int GetNodeIndex() const
    {
        return mNodeIndex;
    }

    // 0x827ED1E8
    float GetNodeRatio() const
    {
        return mNodeRatio;
    }

    // 0x827ED1F8
    float GetNodeFloat() const
    {
        return mNodeRatio + static_cast<float>(mNodeIndex);
    }

    // 0x827ED228
    bool OccursAfter(int nodeIndex, float nodeRatio) const
    {
        return mNodeIndex > nodeIndex || (mNodeIndex == nodeIndex && mNodeRatio > nodeRatio);
    }
};

/// A path node interpolated at a NodeDescription (between two recorded nodes, or widened across
/// the path): the node data and where along the path it lies. Its accessors forward to the Node.
class InterpolatedNode
{
    Node mNode;
    NodeDescription mNodeDescription;

public:
    InterpolatedNode();

    ~InterpolatedNode();

    void Set(const InterpolatedNode &node);

    void Set(const Path *path, int nodeIndex, float nodeRatio);

    void SetWide(float widthRatio);

    void SetWide(const InterpolatedNode &node, float widthRatio);

    void Reset();

    // 0x827FE870
    rw::math::vpu::Vector3 GetPos() const
    {
        return mNode.GetPos();
    }

    // 0x827FE8B0
    rw::math::vpu::Vector3 GetDirection() const
    {
        return mNode.GetDirection();
    }

    // 0x827FE8F0
    rw::math::vpu::Vector3 GetVelocity() const
    {
        return mNode.GetVelocity();
    }

    // 0x827ED280
    float GetHalfWidthInMeters() const
    {
        return mNode.GetHalfWidthInMeters();
    }

    // 0x8280C518
    rw::math::vpu::Matrix44Affine GetSkaterOrientationAsMatrix() const
    {
        return mNode.GetSkaterOrientationAsMatrix();
    }

    rw::math::vpu::Matrix44Affine GetEffectiveBoardOrientationAsMatrix() const;

    rw::math::vpu::Matrix44Affine GetBoardOrientationAsMatrix() const;

    // 0x8280C558
    rw::math::vpu::Matrix44Affine GetMatrix() const
    {
        return mNode.GetMatrix();
    }

    // 0x827ED2B0
    bool IsCrouched() const
    {
        return mNode.IsCrouched();
    }

    // 0x8280C598
    Sk8::Physics::tTrajectory GetTrajectory() const
    {
        return mNode.GetTrajectory();
    }

    // 0x827FE930
    rw::math::vpu::Vector3 GetTrajectoryOffset() const
    {
        return mNode.GetTrajectoryOffset();
    }

    // 0x827ED2C0
    bool HasValidTrajectory() const
    {
        return mNode.HasValidTrajectory();
    }

    // 0x827ED2E8
    const Node *GetNode() const
    {
        return &mNode;
    }

    NodeDescription GetNodeDescription() const;

    // 0x827ED2F0
    int GetNodeIndex() const
    {
        return mNodeDescription.GetNodeIndex();
    }

    // 0x827ED300
    float GetNodeRatio() const
    {
        return mNodeDescription.GetNodeRatio();
    }

    // 0x827ED310
    float GetNodeFloat() const
    {
        return mNodeDescription.GetNodeFloat();
    }

    // 0x827ED388
    bool OccursAfter(const InterpolatedNode &node2) const
    {
        return mNodeDescription.OccursAfter(node2.GetNodeIndex(), node2.GetNodeRatio());
    }

    // 0x827ED340
    bool OccursAfter(int nodeIndex, float nodeRatio) const
    {
        return mNodeDescription.OccursAfter(nodeIndex, nodeRatio);
    }
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_INTERPOLATEDNODE_H
