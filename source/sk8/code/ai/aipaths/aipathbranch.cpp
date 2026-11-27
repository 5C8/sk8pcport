// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path branches: the branches from one path node to another path.

#include "aipathbranch.h"

#include "aipath.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Makes a branch to a node of another path.
    \param pathID                The ID of the destination path.
    \param destinationNodeIndex  The node of the destination path the branch leads to.
    \param sourceNodeRatio       How far along the source node the branch leaves.
*/
// 0x827FFE00
Branch::Branch(const AIPathID &pathID, int destinationNodeIndex, float sourceNodeRatio)
{
    mDestinationPathID = pathID;
    mDestinationNodeIndex = destinationNodeIndex;
    mSourceNodeRatio = sourceNodeRatio;
}

/**
    \brief Makes an empty branch group for one node.
    \param sourceNodeIndex  The node the group's branches leave from.
*/
// 0x82826608
BranchGroup::BranchGroup(int sourceNodeIndex)
{
    mSourceNodeIndex = sourceNodeIndex;
}

// 0x82826678
BranchGroup::~BranchGroup()
{
}

/**
    \brief Adds a branch to a node of another path.
    \param destinationPath       The destination path.
    \param destinationNodeIndex  The node of the destination path the branch leads to.
    \param ratio                 How far along the source node the branch leaves.
*/
// 0x82826688
void BranchGroup::AddBranch(const Path *destinationPath, int destinationNodeIndex, float ratio)
{
    mBranches.push_back(Branch(destinationPath->GetID(), destinationNodeIndex, ratio));
}

/**
    \brief Adds a branch to a node of another path.
    \param destinationPathID     The ID of the destination path.
    \param destinationNodeIndex  The node of the destination path the branch leads to.
    \param ratio                 How far along the source node the branch leaves.
*/
// 0x8281C8C0
void BranchGroup::AddBranch(const AIPathID &destinationPathID, int destinationNodeIndex, float ratio)
{
    mBranches.push_back(Branch(destinationPathID, destinationNodeIndex, ratio));
}

} // namespace AIPath
} // namespace Sk8
