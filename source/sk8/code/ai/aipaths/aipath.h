// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI paths: the recorded lines AI skaters follow.

#ifndef AI_AIPATHS_AIPATH_H
#define AI_AIPATHS_AIPATH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathbranch.h"
#include "aipathfilter.h"
#include "aipathnode.h"
#include "pegasus/pegasus.h"
#include "rw/collision/aabbox.h"
#include "xcore/impl/assert.h"
#include "main/simpres/presthreadmsgs.h"
namespace Sk8 {
namespace AI {

class SkaterProfile;

} // namespace AI

namespace AIPath {

class ExtendedNodeData;
class Node;
class PathRecording;

} // namespace AIPath

namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace Score {

class TrickPattern;

} // namespace Score

namespace AIPath {

/// An AI path: a recorded line of Nodes (one per frame) an AI skater follows, with its ID, type and
/// bounding box, extra per-node data and the branch groups that link it to other paths; loaded from
/// and saved to path files, drawn by the debug overlay.
class Path
{
    AIPathID m_ID;
    Node *m_pNodes;
    int m_uiNumNodes;
    EPathType m_PathType;
    pegasus::tAABB m_BBox;
    ExtendedNodeData *m_pExtraNodeData;
    SimpleVector<BranchGroup> m_pBranchGroupVector;
    static int mVersionNumber;
    static int mMinVersionSupported;
    static int mMaxVersionSupported;

    // PathManager::ChangeAIPathID renames a path (SetID); XmlReader::CheckVersionNumber reads the
    // supported version range.
    friend class PathManager;
    friend class XmlReader;

public:
    Path(const AIPathID &id, const PathRecording *pathRecording);

    Path(const AIPathID &id, int nodeCount, EPathType pathType);

    ~Path();

    // 0x827EE038
    const AIPathID &GetID() const { return m_ID; }

    // 0x827EE040 (change tracking is not kept: always false)
    bool GetHasChanged() const { return false; }
    // 0x827EE050 (empty)
    void SetHasChanged(bool newVal) const { }

    int GetNearestNodeIndex(const rw::math::vpu::Vector3 &pos, int currentNodeIndex, int maxNodesToSearchForwards) const;

    int GetNearestNodeIndex(const rw::math::vpu::Vector3 &pos) const;

    int GetNearestNodeIndexWithinNumFrames(const rw::math::vpu::Vector3 &pos, int currentNodeIndex, unsigned int maxFramesToSearchForwards) const;

    bool DoesNextTrajectoryLeadToGrind(int currentNodeIndex) const;

    int FindSafeNodeIndex(int currentNodeIndex) const;

    int GetNearestNeighbourIndex(const rw::math::vpu::Vector3 &pos, int nodeIndex) const;

    int GetApproximatedNodeIndex(const rw::math::vpu::Vector3 &pos, int currentNodeIndex, float &outRatio) const;

    float RatioForClosestPointToLine(const rw::math::vpu::Vector3 &point, int nodeIndex) const;

    int GetNextEventNodeIndex(int currentNodeIndex, float ratio, int maxFramesToAdvance, int &outNumFramesAdvanced, ENodeEventType *eventTypes, unsigned int eventTypeCount) const;

    int GetFutureNodeIndex(int currentNodeIndex, float &outRatio, float numFramesToAdvance) const;

    int GetPastNodeIndex(int currentNodeIndex, float &outRatio, float numFramesToRewind) const;

    float GetNodeFrameDifference(int nodeIndex1, float ratio1, int nodeIndex2, float ratio2) const;

    float GetNodeFrameDifferenceUnordered(int nodeIndex1, float ratio1, int nodeIndex2, float ratio2) const;

    int GetNodeFrame(int nodeIndex, float ratio) const;

    void SetInterpolatedNode(Node *outInterpolatedNode, int nodeIndex, float nodeRatio) const;

    bool GetInterpolatedNode(Node *outInterpolatedNode, int frameNum) const;

    void ClearPreProcessedData();

    const BranchGroup *GetBranchGroup(int nodeIndex) const;

    static unsigned int CalculateCurrentUsage(const AIPathID &pathId, int nodeIndex, unsigned int nodeRange, int ignoreActorID);

    float DistanceFromBoundingBoxSquared(const rw::math::vpu::Vector3 &pos) const;

    void AddBranch(int sourceNodeIndex, const AIPathID &destinationPathID, int destinationNodeIndex, float ratio);

    void AddBranch(int sourceNodeIndex, const Path *destinationPath, int destinationNodeIndex, float ratio);

    void AddPathStatistics() const;

    unsigned int GetBranchGroupCount() const;

    unsigned int GetBranchCount() const;

    static void GetFullFilename(char *outFullFilename, int fullFilenameMaxLength, const char *filename, const char *fileExtension, EPathDiskLocation diskLocation);

    static void CreateFullFilename(const AIPathID &id, char *outFullFilename, unsigned int fullFilenameMaxLength, EPathDiskLocation diskLocation);

private:
    static void MarkDeleted(const char *filename);

public:
    static void MarkDeleted(const AIPathID &id);

private:
    void Save(const char *filename) const;

public:
    void Save() const;

    void TrimStart(int nodeIndex, float nodeRatio);

    void TrimEnd(int nodeIndex, float nodeRatio);

    bool CheckConsistancy() const;

    int Draw(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const;

    // 0x827EE058
    int GetNodeCount() const
    {
        return m_uiNumNodes;
    }

    // The asserts in GetNode report lines 186 and 192 of the original header (#line).
    // 0x827EE068
#line 184
    const Node *GetNode(int nodeIndex) const
    {
        XCORE_ASSERT((nodeIndex >= 0) && (nodeIndex < GetNodeCount()));
        return &m_pNodes[nodeIndex];
    }

    // 0x827EE100
#line 190
    Node *GetNode(int nodeIndex)
    {
        XCORE_ASSERT((nodeIndex >= 0) && (nodeIndex < GetNodeCount()));
        return &m_pNodes[nodeIndex];
    }

    // 0x827FEA90 (copies m_BBox's two quadwords through one base pointer, as written here)
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> GetBoundingBox() const
    {
        const pegasus::tAABB &bbox = m_BBox;
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> boundingBox;
        boundingBox.m_min = bbox.m_Min;
        boundingBox.m_max = bbox.m_Max;
        return boundingBox;
    }

    // 0x827FEAB8 (whole quadwords: w comes from the Vector3s)
    void SetBoundingBox(const rw::math::vpu::Vector3 &min, const rw::math::vpu::Vector3 &max)
    {
        m_BBox.m_Min = min.GetVector();
        m_BBox.m_Max = max.GetVector();
    }

    bool MatchesPattern(const Sk8::Score::TrickPattern &pattern, bool allowTrickSubstitution) const;

    bool MatchesSpinCount(const int spinCount, const float threshold) const;

    bool GetMatchesSkaterProfile(const Sk8::AI::SkaterProfile &profile, int startNode) const;

    float GetScoringHeuristicValue(int startNode) const;

private:
    // Not copyable: declared only (PDB: user-declared, private; no code in the binary).
    Path(const Path &);
    Path &operator=(const Path &);

    void AllocateNodes(int nodeCount);

    void SetID(const AIPathID &id);

    void SetNodeCount(int nodeCount);

    void SetPathType(EPathType pathType);

    EPathType GetPathType() const;

    void RemovePathStatistics() const;

    int DrawBranches(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const;

    int DrawStartOfPath(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const;

    int DrawEndOfPath(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const;

    int DrawPathNodes(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const;
};

bool IsSafeGradient(const rw::math::vpu::Vector3 &nodeDirection);

bool IsTrickNodeDefinitelyOnGround(const Node *node);

int DrawBoundingBox(Sk8::Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, xcore::tRGBA lineCol, xcore::tRGBA fillCol);

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATH_H
