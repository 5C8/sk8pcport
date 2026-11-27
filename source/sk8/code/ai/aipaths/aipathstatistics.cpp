// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Statistics of the loaded AI paths (counts, duration, lengths, memory) for the debug overlay.

#include "aipathstatistics.h"

#include "aipath.h"
#include "aipathbranch.h"
#include "aipathmanager.h"
#include "aipathnode.h"
#include "extendednodedata.h"
#include "debug/debugoverlay.h"
#include "physics/phystypes.h"

namespace Sk8 {
namespace AIPath {

#line 16
static cVarBoolRef kbIsPathStatisticsCollectionEnabled("AI_Path", "kbIsPathStatisticsCollectionEnabled", "Collect path statistics", false, NULL);

/// Bytes the memory figures count as wasted per allocation (a path, a branch, a branch group, extended node data).
enum { kAllocationWastage = 38 };

/// Seconds per hour and per minute, for the duration figure.
enum { kSecondsPerHour = 3600, kSecondsPerMinute = 60 };

/**
    \brief Makes empty statistics (no paths).
*/
// 0x827F5EB8
#line 28
PathStatistics::PathStatistics()
    : mPathCount(0)
    , mNodeCount(0)
    , mExtendedNodeDataCount(0)
    , mDurationInFrames(0)
    , mTrickStartCount(0)
    , mTrickEndCount(0)
    , mBranchCount(0)
    , mBranchGroupCount(0)
    , mAccumulatedPathLength(0.0f)
    , mEndToEndPathLength(0.0f)
#line 29
{
}

/**
    \brief Measures one path.
    \param path  The path.
*/
// 0x82803CA0
#line 43
PathStatistics::PathStatistics(const Path *path)
    : mPathCount(0)
    , mNodeCount(0)
    , mExtendedNodeDataCount(0)
    , mDurationInFrames(0)
    , mTrickStartCount(0)
    , mTrickEndCount(0)
    , mBranchCount(0)
    , mBranchGroupCount(0)
    , mAccumulatedPathLength(0.0f)
    , mEndToEndPathLength(0.0f)
#line 44
{
    mPathCount = 1;
    mNodeCount = path->GetNodeCount();
    mBranchCount = path->GetBranchCount();
    mBranchGroupCount = path->GetBranchGroupCount();

#line 51
    XCORE_ASSERT(mNodeCount > 0);

    rw::math::vpu::Vector3 lastNodePos = path->GetNode(0)->GetPos();

    for (int nodeIndex = 0; nodeIndex < mNodeCount; ++nodeIndex)
    {
        const Node *node = path->GetNode(nodeIndex);

        if (node->GetEventType() == eNodeEventTypeStartTrick)
        {
            ++mTrickStartCount;
        }

        if (node->GetEventType() == eNodeEventTypeEndTrick)
        {
            ++mTrickEndCount;
        }

        if (node->HasExtendedNodeData())
        {
            ++mExtendedNodeDataCount;
        }

        mDurationInFrames += node->GetFrameCountSinceLastNode();

        const rw::math::vpu::Vector3 nodePos = node->GetPos();
        mAccumulatedPathLength += rw::math::vpu::Magnitude(nodePos - lastNodePos);
        lastNodePos = nodePos;
    }

    mEndToEndPathLength = rw::math::vpu::Magnitude(path->GetNode(0)->GetPos() - path->GetNode(mNodeCount - 1)->GetPos());
}

// 0x827F5F10
#line 86
PathStatistics::~PathStatistics()
{
}

/**
    \brief Adds a path's branches and branch groups to the totals (while collection is enabled).
    \param path  The path.
*/
// 0x82804138
#line 91
void PathStatistics::AddBranches(const Path *path)
{
    if (kbIsPathStatisticsCollectionEnabled)
    {
        mBranchCount += path->GetBranchCount();
        mBranchGroupCount += path->GetBranchGroupCount();
    }
}

/**
    \brief Takes a path's branches and branch groups from the totals (while collection is enabled).
    \param path  The path.
*/
// 0x828041C8
#line 101
void PathStatistics::RemoveBranches(const Path *path)
{
    if (kbIsPathStatisticsCollectionEnabled)
    {
        mBranchCount -= path->GetBranchCount();
        mBranchGroupCount -= path->GetBranchGroupCount();
    }
}

/**
    \brief Adds a path's figures to the totals (while collection is enabled).
    \param path  The path.
*/
// 0x82804258
#line 111
void PathStatistics::AddPath(const Path *path)
{
    if (kbIsPathStatisticsCollectionEnabled)
    {
        PathStatistics pathStats(path);
        AddStats(pathStats);
    }
}

/**
    \brief Takes a path's figures from the totals (while collection is enabled); with the last path gone,
           every count must be back to zero and the lengths are reset.
    \param path  The path.
*/
// 0x828042C8
#line 122
void PathStatistics::RemovePath(const Path *path)
{
    if (kbIsPathStatisticsCollectionEnabled)
    {
        PathStatistics pathStats(path);
        SubtractStats(pathStats);

#line 130
        XCORE_ASSERT(mPathCount >= 0);

        if (mPathCount == 0)
        {
            // The float lengths do not cancel exactly, so they are cleared rather than checked.
#line 137
            XCORE_ASSERT(mNodeCount == 0);
            XCORE_ASSERT(mExtendedNodeDataCount == 0);
            XCORE_ASSERT(mDurationInFrames == 0);
            XCORE_ASSERT(mTrickStartCount == 0);
            XCORE_ASSERT(mTrickEndCount == 0);
            XCORE_ASSERT(mBranchCount == 0);
            XCORE_ASSERT(mBranchGroupCount == 0);
            mAccumulatedPathLength = 0.0f;
            mEndToEndPathLength = 0.0f;
        }
    }
}

// 0x827F5F28
#line 152
void PathStatistics::AddStats(const PathStatistics &pathStats)
{
    mPathCount += pathStats.mPathCount;
    mNodeCount += pathStats.mNodeCount;
    mExtendedNodeDataCount += pathStats.mExtendedNodeDataCount;
    mDurationInFrames += pathStats.mDurationInFrames;
    mTrickStartCount += pathStats.mTrickStartCount;
    mTrickEndCount += pathStats.mTrickEndCount;
    mBranchCount += pathStats.mBranchCount;
    mBranchGroupCount += pathStats.mBranchGroupCount;
    mAccumulatedPathLength += pathStats.mAccumulatedPathLength;
    mEndToEndPathLength += pathStats.mEndToEndPathLength;
}

// 0x827F6000
#line 167
void PathStatistics::SubtractStats(const PathStatistics &pathStats)
{
    mPathCount -= pathStats.mPathCount;
    mNodeCount -= pathStats.mNodeCount;
    mExtendedNodeDataCount -= pathStats.mExtendedNodeDataCount;
    mDurationInFrames -= pathStats.mDurationInFrames;
    mTrickStartCount -= pathStats.mTrickStartCount;
    mTrickEndCount -= pathStats.mTrickEndCount;
    mBranchCount -= pathStats.mBranchCount;
    mBranchGroupCount -= pathStats.mBranchGroupCount;
    mAccumulatedPathLength -= pathStats.mAccumulatedPathLength;
    mEndToEndPathLength -= pathStats.mEndToEndPathLength;
}

/**
    \brief Prints the statistics, one figure per line, with the memory the paths use.
    \param debugOverlay  The overlay to print on.
    \param x             The left of the text.
    \param startY        The top of the first line.
*/
// 0x828131F0
#line 183
void PathStatistics::Draw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int startY) const
{
    int y = startY;

    const float durationInSeconds = mDurationInFrames * kUpdateTime;
    int seconds = static_cast<int>(durationInSeconds);
    const int hours = seconds / kSecondsPerHour;
    seconds %= kSecondsPerHour;
    const int minutes = seconds / kSecondsPerMinute;
    seconds %= kSecondsPerMinute;

    // How many of the paths (aliases included) are unique paths.
    const PathManager &pathManager = ThePathManager::Get();
    const int pathCount = pathManager.GetPathCount();
    const int pathCountIncludingAlias = pathManager.GetPathCountIncludingAlias();
    const float efficiency = (pathCountIncludingAlias > 0) ? (static_cast<float>(pathCount) / static_cast<float>(pathCountIncludingAlias)) * 100.0f : 100.0f;

    debugOverlay.PrintTextLine(x, y, "Path Count = %d (%d, %d) (%2.2f%% efficient)", mPathCount, pathCount, pathCountIncludingAlias, efficiency);
    debugOverlay.PrintTextLine(x, y, "Duration = %02d:%02d:%02d (%3.2f seconds)", hours, minutes, seconds, durationInSeconds);
    debugOverlay.PrintTextLine(x, y, "Node Count = %d (%d Extended)", mNodeCount, mExtendedNodeDataCount);
    debugOverlay.PrintTextLine(x, y, "Trick Count = %d", mTrickStartCount);

    if (durationInSeconds > 0.001f)
    {
        debugOverlay.PrintTextLine(x, y, "%2.3f Nodes per Second", static_cast<float>(mNodeCount) / durationInSeconds);
    }

    debugOverlay.PrintTextLine(x, y, "Total Length = %2.2fm", mAccumulatedPathLength);
    debugOverlay.PrintTextLine(x, y, "Branches = %d (%d groups)", mBranchCount, mBranchGroupCount);

    const unsigned int nodeMemory = mNodeCount * sizeof(Node) + mExtendedNodeDataCount * sizeof(ExtendedNodeData);
    const unsigned int branchMemory = mBranchCount * sizeof(Branch) + mBranchGroupCount * sizeof(BranchGroup);
    const unsigned int pathMemory = mPathCount * sizeof(Path);
    const unsigned int pathWastage = mPathCount * kAllocationWastage;
    const unsigned int otherWastage = (mBranchCount + mBranchGroupCount + mExtendedNodeDataCount) * kAllocationWastage;

    debugOverlay.PrintTextLine(x, y, "Memory Usage = %u KB", (nodeMemory + branchMemory + pathMemory + pathWastage) / 1024);
    debugOverlay.PrintTextLine(x, y, "(nodes: %u kB, branches: %u kB, path: %u kB, wastage: %u kB (+%u kB)", nodeMemory / 1024, branchMemory / 1024, pathMemory / 1024, pathWastage / 1024, otherWastage / 1024);
}

} // namespace AIPath
} // namespace Sk8
