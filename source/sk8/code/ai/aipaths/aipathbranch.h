// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path branches: where an AI skater can leave one path for another.

#ifndef AI_AIPATHS_AIPATHBRANCH_H
#define AI_AIPATHS_AIPATHBRANCH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathid.h"
#include "simplevector.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace AIPath {

class Path;

/// A branch to another path: the destination path and node, and how far along the source node the
/// branch leaves (24 bytes).
class Branch
{
    AIPathID mDestinationPathID;
    int mDestinationNodeIndex;
    float mSourceNodeRatio;

public:
    Branch(const AIPathID &pathID, int destinationNodeIndex, float sourceNodeRatio);

    // 0x827EE000
    const AIPathID &GetDestinationPathID() const
    {
        return mDestinationPathID;
    }

    // 0x827EE008
    int GetDestinationNodeIndex() const
    {
        return mDestinationNodeIndex;
    }

    // 0x827EE018
    float GetSourceNodeRatio() const
    {
        return mSourceNodeRatio;
    }
};

/// The branches that leave one node of a path (12 bytes).
class BranchGroup
{
    SimpleVector<Branch> mBranches;
    int mSourceNodeIndex;

public:
    BranchGroup(int sourceNodeIndex);

    ~BranchGroup();

    // 0x827EE028
    int GetSourceNodeIndex() const
    {
        return mSourceNodeIndex;
    }

    // 0x827FE9C0
    unsigned int GetBranchCount() const
    {
        return mBranches.size();
    }

    // 0x827FE9D0 (the assert reports line 86 of the original header)
#line 84
    const Branch *GetBranch(unsigned int branchIndex) const
    {
        XCORE_ASSERT(branchIndex < mBranches.size());
        return &mBranches[branchIndex];
    }

    void AddBranch(const Path *destinationPath, int destinationNodeIndex, float ratio);

    void AddBranch(const AIPathID &destinationPathID, int destinationNodeIndex, float ratio);
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHBRANCH_H
