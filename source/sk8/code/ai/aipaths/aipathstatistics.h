// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::PathStatistics: counters over the AI paths, shown in the debug overlay.

#ifndef AI_AIPATHS_AIPATHSTATISTICS_H
#define AI_AIPATHS_AIPATHSTATISTICS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace AIPath {

class Path;

/// Statistics of the AI paths for the debug overlay: number of paths, nodes (and extended node data), duration in
/// frames, trick starts and ends, branches and branch groups, accumulated length of the paths and end to end length.
/// The private constructor measures one Path; AddPath, RemovePath, AddBranches and RemoveBranches add a path's figures
/// to or take them from the totals (only while the debug variable AI_Path/kbIsPathStatisticsCollectionEnabled is on);
/// Draw prints the figures with the memory the paths use.
class PathStatistics
{
    int mPathCount;
    int mNodeCount;
    int mExtendedNodeDataCount;
    int mDurationInFrames;
    int mTrickStartCount;
    int mTrickEndCount;
    int mBranchCount;
    int mBranchGroupCount;
    float mAccumulatedPathLength;
    float mEndToEndPathLength;

    PathStatistics(const Path *path);

public:
    PathStatistics();

    virtual ~PathStatistics();

    void AddPath(const Path *path);

    void RemovePath(const Path *path);

    void AddBranches(const Path *path);

    void RemoveBranches(const Path *path);

    void Draw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int startY) const;

private:
    void AddStats(const PathStatistics &pathStats);

    void SubtractStats(const PathStatistics &pathStats);
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHSTATISTICS_H
