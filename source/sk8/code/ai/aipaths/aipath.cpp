// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI paths: node queries (nearest, future and past nodes, frame counts), branches, trimming,
/// consistency checks, saving and debug drawing.

#include "aipath.h"

#include "aipathalias.h"
#include "aipathdebug.h"
#include "aipathmanager.h"
#include "aipathrecording.h"
#include "aipathstatistics.h"
#include "ai/pathcontroller.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/skaterprofile.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "fesl/date.h"
#include "generated/attribsys/classes/ai_skater.h"
#include "rw/core/filesys/directory.h"
#include "scaffold/util/fixfilepath.h"
#include "score/score2/nursary/aircollector.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"
#include "util/xml/xmlfiledevice.h"
#include "util/xml/xmlwriter.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace AIPath {

int Path::mVersionNumber = 7;
int Path::mMinVersionSupported = 7;
int Path::mMaxVersionSupported = 7;
#line 34
static cVarFloatRef kfMaxBranchDrawDist("AI_Path", "kfMaxBranchDrawDist", "Maximum draw distance for branches", 20.0, 0.0, 1000.0, NULL);
static cVarFloatRef kfMaxStartNodeDrawDist("AI_Path", "kfMaxStartNodeDrawDist", "Maximum draw distance for start node", 20.0, 0.0, 1000.0, NULL);
static cVarFloatRef kfMaxEndNodeDrawDist("AI_Path", "kfMaxEndNodeDrawDist", "Maximum draw distance for end node", 20.0, 0.0, 1000.0, NULL);
static cVarFloatRef kfMaxNodeDrawDist("AI_Path", "kfMaxNodeDrawDist", "Maximum draw distance for nodes", 10.0, 0.0, 1000.0, NULL);
static cVarFloatRef kfMaxPathCurveDrawDist("AI_Path", "kfMaxPathCurveDrawDist", "Maximum draw distance for path curve", 50.0, 0.0, 1000.0, NULL);

// 0x82832D50
#line 41
Path::Path(const AIPathID &id, int nodeCount, EPathType pathType)
{
    SetID(id);
    SetNodeCount(0);
    SetPathType(pathType);
    m_pNodes = NULL;
    AllocateNodes(nodeCount);
}

/**
    \brief Makes a path from a recording: the recorded nodes are copied.
    \param id             The ID of the new path.
    \param pathRecording  The recording to copy.
*/
// 0x82832DF0
#line 54
Path::Path(const AIPathID &id, const PathRecording *pathRecording)
{
    SetID(id);
    SetPathType(ePathTypeInvalid);
    SetNodeCount(0);
    m_pNodes = NULL;
    AllocateNodes(pathRecording->GetNodeCount());

    // Copy the recorded nodes.
    for (int nodeIndex = 0; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        GetNode(nodeIndex)->Set(pathRecording->GetNode(nodeIndex));
    }

    // The first node starts the path: no frames since a previous node.
    GetNode(0)->SetFrameCountSinceLastNode(0);

    // A recorded path must be valid.
    XCORE_ASSERT(Path::CheckConsistancy());
    AddPathStatistics();
}

// 0x82833030
#line 78
Path::~Path()
{
    RemovePathStatistics();
    delete[] m_pNodes;
    m_pNodes = NULL;
}

// 0x828007F0
#line 85
void Path::AllocateNodes(int nodeCount)
{
    XCORE_ASSERT(nodeCount > 0);
    m_uiNumNodes = nodeCount;
    m_pNodes = new (kMemCategory_AI, "AIPath::Node", EA::Allocator::MEM_PERM) Node[nodeCount];
}

/**
    \brief The node nearest to a position, searched over the whole path (from the second node).
    \param pos  The position.
    \return     The index of the nearest node.
*/
// 0x82800970
#line 94
int Path::GetNearestNodeIndex(const rw::math::vpu::Vector3 &pos) const
{
    XCORE_ASSERT(GetNodeCount() > 0);
    const int nodeCount = GetNodeCount();
    int minIndex = -1;
    float minDistanceSquared = rw::math::fpu::MAX_FLOAT;

    // The search starts at the second node.
    for (int nodeIndex = 1; nodeIndex < nodeCount; ++nodeIndex)
    {
        const float distanceSquared = rw::math::vpu::MagnitudeSquared(GetNode(nodeIndex)->GetPos() - pos);
        if (distanceSquared < minDistanceSquared)
        {
            minIndex = nodeIndex;
            minDistanceSquared = distanceSquared;
        }
    }

    // A path of a single node has no answer.
    XCORE_ASSERT(minIndex >= 0);
    return minIndex;
}

/**
    \brief Whether a node direction is gentle enough to stand on: its rise is smaller than its run
           (less than 45 degrees), or it has (almost) no horizontal part.
    \param nodeDirection  The direction of the node.
    \return               True when the gradient is safe.
*/
// 0x82811468
#line 118
bool IsSafeGradient(const rw::math::vpu::Vector3 &nodeDirection)
{
    const float directionX = nodeDirection.GetX();
    const float directionY = nodeDirection.GetY();
    const float directionZ = nodeDirection.GetZ();
    const float horizontalLengthSquared = (directionX * directionX) + (directionZ * directionZ);

    return (horizontalLengthSquared <= 0.001f) || (((directionY * directionY) / horizontalLengthSquared) < 1.0f);
}

enum
{
    /// How many frames after a jump starts a grind may follow it.
    kMaxFramesFromTrajectoryToGrind = 600
};

/**
    \brief Whether the next jump from a node leads into a grind.
    \param currentNodeIndex  The node to look from.
    \return                  True when a grind starts after the next jump, before another jump,
                             the end of a trick, a manual or slide, or kMaxFramesFromTrajectoryToGrind.
*/
// 0x82800B38
#line 134
bool Path::DoesNextTrajectoryLeadToGrind(int currentNodeIndex) const
{
    const int nodeCount = GetNodeCount();

    // Find the next jump from the node, then follow the path after it.

    XCORE_ASSERT((nodeCount > 0) && (nodeCount > currentNodeIndex));
    bool foundTrajectory = false;
    int framesSinceTrajectory = 0;

    for (int nodeIndex = currentNodeIndex; nodeIndex < nodeCount; ++nodeIndex)
    {
        const Node *node = GetNode(nodeIndex);

        if (foundTrajectory)
        {
            // Another jump first: the next one does not lead into a grind.
            if (node->HasValidTrajectory())
            {
                return false;
            }

            framesSinceTrajectory += node->GetFrameCountSinceLastNode();

            switch (node->GetEventType())
            {
                case eNodeEventTypeStartTrick:
                {
                    const Score::ETrickType trickType = node->GetTrickType();
                    if (trickType == Score::eTrickTypeGrind)
                    {
                        return true;
                    }

                    // Landed in a manual or slide.
                    if ((trickType > Score::eTrickTypeLip) && (trickType <= Score::eTrickTypeSlide))
                    {
                        return false;
                    }
                    break;
                }

                case eNodeEventTypeEndTrick:
                case eNodeEventTypeIncidentalAir:
                    return false;

                default:
                    break;
            }

            if (framesSinceTrajectory > kMaxFramesFromTrajectoryToGrind)
            {
                return false;
            }
        }
        else if (node->HasValidTrajectory())
        {
            // The next jump.
            foundTrajectory = true;
        }
    }

    return false;
}

/**
    \brief Whether the trick that starts at a node is done on the ground (grind, manual, slide and
           the ground grabs).
    \param node  A start-trick node.
    \return      True for a ground trick.
*/
// 0x82800D18
#line 210
bool IsTrickNodeDefinitelyOnGround(const Node *node)
{
    switch (node->GetTrickType())
    {
        case Score::eTrickTypeGrind:
        case Score::eTrickTypeManual:
        case Score::eTrickTypeSlide:
            return true;

        case Score::eTrickTypeGrab:
        {
            // Only the grabs done on the ground.
            const Score::EScorableID trickScorable = node->GetTrickScorable();
            if ((trickScorable == Score::eScorableID_gnd_bsgrab)
                || (trickScorable == Score::eScorableID_gnd_dblgrab)
                || (trickScorable == Score::eScorableID_gnd_fsgrab)
                || (trickScorable == Score::eScorableID_coffin))
            {
                return true;
            }
            break;
        }

        default:
            break;
    }

    return false;
}

enum
{
    /// framesOnGround of FindSafeNodeIndex while the skater is in a ground trick.
    kDefinitelyOnGround = 0x7FFFFFFF,

    /// How long the skater must have been on the ground for a node to be safe.
    kMinFramesOnGroundForSafeNode = 90,

    /// A safe node is the first of more than this many safe nodes in a row.
    kMinSafeNodesInARow = 2
};

/**
    \brief The first node from currentNodeIndex where an AI skater can safely join the path: on the
           ground for a while, on a gentle slope and not in a grind, for three nodes in a row.
    \param currentNodeIndex  The node to search from.
    \return                  The safe node, or the last node of the path when there is none.
*/
// 0x828114F8
#line 246
int Path::FindSafeNodeIndex(int currentNodeIndex) const
{
    const int nodeCount = GetNodeCount();

    // Replay the path from its start, so that at currentNodeIndex framesOnGround (frames since the
    // last jump, kDefinitelyOnGround in a ground trick) and currentTrickType are known. The first
    // node with that state is the current one.

    XCORE_ASSERT((nodeCount > 0) && (nodeCount > currentNodeIndex));
    Score::ETrickType currentTrickType = Score::eTrickTypeNone;
    int framesOnGround = kDefinitelyOnGround;
    int nodeIndex = 0;
    for (; nodeIndex < currentNodeIndex; ++nodeIndex)
    {
        const Node *node = GetNode(nodeIndex);
        const ENodeEventType eventType = node->GetEventType();

        if (node->HasValidTrajectory())
        {
            // A jump: the skater leaves the ground.
            framesOnGround = 0;
        }
        else if ((eventType == eNodeEventTypeStartTrick) && IsTrickNodeDefinitelyOnGround(node))
        {
            framesOnGround = kDefinitelyOnGround;
        }
        else if (framesOnGround < kDefinitelyOnGround)
        {
            framesOnGround += node->GetFrameCountSinceLastNode();
        }

        if (eventType == eNodeEventTypeStartTrick)
        {
            currentTrickType = node->GetTrickType();
        }
        else if (eventType == eNodeEventTypeEndTrick)
        {
            currentTrickType = Score::eTrickTypeNone;
        }
    }

    // The same from the current node on, until enough safe nodes in a row are found. A node
    // is safe when the skater has been on the ground a while, the slope is gentle and the
    // skater is not grinding.

    XCORE_ASSERT(nodeIndex == currentNodeIndex);

    bool foundSafeNode = false;
    int safeNodesInARow = 0;
    int firstSafeNodeIndex = -1;

    while (!foundSafeNode && (nodeIndex < nodeCount))
    {
        const Node *node = GetNode(nodeIndex);
        const ENodeEventType eventType = node->GetEventType();

        if (node->HasValidTrajectory())
        {
            framesOnGround = 0;
        }
        else if ((eventType == eNodeEventTypeStartTrick) && IsTrickNodeDefinitelyOnGround(node))
        {
            framesOnGround = kDefinitelyOnGround;
        }
        else if (framesOnGround < kDefinitelyOnGround)
        {
            framesOnGround += node->GetFrameCountSinceLastNode();
        }

        if (eventType == eNodeEventTypeStartTrick)
        {
            currentTrickType = node->GetTrickType();
        }
        else if (eventType == eNodeEventTypeEndTrick)
        {
            currentTrickType = Score::eTrickTypeNone;
        }

        const bool isOnGroundLongEnough = framesOnGround > kMinFramesOnGroundForSafeNode;
        if (isOnGroundLongEnough && IsSafeGradient(node->GetDirection()) && (currentTrickType != Score::eTrickTypeGrind))
        {
            if (safeNodesInARow == 0)
            {
                firstSafeNodeIndex = nodeIndex;
            }

            ++safeNodesInARow;
            if (safeNodesInARow > kMinSafeNodesInARow)
            {
                // The answer is the first node of the run.
                foundSafeNode = true;
                nodeIndex = firstSafeNodeIndex;
                continue;
            }
        }
        else
        {
            safeNodesInARow = 0;
        }

        ++nodeIndex;
    }

    if (nodeIndex >= nodeCount)
    {
        return nodeCount - 1;
    }

    return nodeIndex;
}

/**
    \brief The node nearest to a position among the nodes from currentNodeIndex on.
    \param pos                       The position.
    \param currentNodeIndex          The first node to search.
    \param maxNodesToSearchForwards  How many nodes after it to search.
    \return                          The index of the nearest node.
*/
// 0x82800DF0
#line 370
int Path::GetNearestNodeIndex(const rw::math::vpu::Vector3 &pos, int currentNodeIndex, int maxNodesToSearchForwards) const
{
    XCORE_ASSERT((GetNodeCount() > 0) && (GetNodeCount() > currentNodeIndex));
    XCORE_ASSERT(maxNodesToSearchForwards > 0);

    int lastNodeIndex = currentNodeIndex + maxNodesToSearchForwards;
    if (lastNodeIndex >= GetNodeCount())
    {
        lastNodeIndex = GetNodeCount() - 1;
    }

    int nearestNodeIndex = -1;
    float minDistanceSquared = 0.0f;

    for (int nodeIndex = currentNodeIndex; nodeIndex <= lastNodeIndex; ++nodeIndex)
    {
        const float distanceSquared = rw::math::vpu::MagnitudeSquared(GetNode(nodeIndex)->GetPos() - pos);
        if ((nearestNodeIndex < 0) || (distanceSquared < minDistanceSquared))
        {
            nearestNodeIndex = nodeIndex;
            minDistanceSquared = distanceSquared;
        }
    }

    return nearestNodeIndex;
}

/**
    \brief The node nearest to a position among the nodes reached within a number of frames from
           currentNodeIndex.
    \param pos                        The position.
    \param currentNodeIndex           The first node to search.
    \param maxFramesToSearchForwards  How many frames after it to search.
    \return                           The index of the nearest node.
*/
// 0x82800FE0
#line 402
int Path::GetNearestNodeIndexWithinNumFrames(const rw::math::vpu::Vector3 &pos, int currentNodeIndex, unsigned int maxFramesToSearchForwards) const
{
    XCORE_ASSERT((GetNodeCount() > 0) && (GetNodeCount() > currentNodeIndex));
    XCORE_ASSERT(maxFramesToSearchForwards > 0);

    int nearestNodeIndex = currentNodeIndex;
    float minDistanceSquared = rw::math::vpu::MagnitudeSquared(GetNode(currentNodeIndex)->GetPos() - pos);
    const int nodeCount = GetNodeCount();
    unsigned int frameCount = 0;

    for (int nodeIndex = currentNodeIndex + 1; nodeIndex < nodeCount; ++nodeIndex)
    {
        const Node *node = GetNode(nodeIndex);

        frameCount += node->GetFrameCountSinceLastNode();
        if (frameCount > maxFramesToSearchForwards)
        {
            break;
        }

        const float distanceSquared = rw::math::vpu::MagnitudeSquared(node->GetPos() - pos);
        if (distanceSquared < minDistanceSquared)
        {
            nearestNodeIndex = nodeIndex;
            minDistanceSquared = distanceSquared;
        }
    }

    return nearestNodeIndex;
}

/**
    \brief The neighbour of a node (the previous or the next node) nearer to a position.
    \param pos        The position.
    \param nodeIndex  The node.
    \return           The index of the nearer neighbour.
*/
// 0x82801208
#line 442
int Path::GetNearestNeighbourIndex(const rw::math::vpu::Vector3 &pos, int nodeIndex) const
{
    // The first and last nodes have one neighbour; the others the nearer of their two.


    XCORE_ASSERT((nodeIndex >= 0) && (nodeIndex < GetNodeCount()));
    const int prevNodeIndex = nodeIndex - 1;
    const int nextNodeIndex = nodeIndex + 1;
    int nearestNeighbourIndex;
    if (prevNodeIndex < 0)
    {
        // The first node has only a next neighbour.
        nearestNeighbourIndex = nextNodeIndex;
    }
    else if (nextNodeIndex >= GetNodeCount())
    {
        // The last node has only a previous neighbour.
        nearestNeighbourIndex = prevNodeIndex;
    }
    else
    {
        const float prevDistanceSquared = rw::math::vpu::MagnitudeSquared(GetNode(prevNodeIndex)->GetPos() - pos);
        const float nextDistanceSquared = rw::math::vpu::MagnitudeSquared(GetNode(nextNodeIndex)->GetPos() - pos);
        nearestNeighbourIndex = (prevDistanceSquared < nextDistanceSquared) ? prevNodeIndex : nextNodeIndex;
    }

#line 478
    XCORE_ASSERT((nearestNeighbourIndex >= 0) && (nearestNeighbourIndex < GetNodeCount()));
    return nearestNeighbourIndex;
}

/**
    \brief How far along the segment from a node to the next one the point of the segment's line
           nearest to a point lies (0 at the node, 1 at the next node; not clamped).
    \param point      The point.
    \param nodeIndex  The node starting the segment.
    \return           The ratio, or 1 (with a warning) when the two nodes have the same position.
*/
// 0x82801360
#line 484
float Path::RatioForClosestPointToLine(const rw::math::vpu::Vector3 &point, int nodeIndex) const
{
    const rw::math::vpu::Vector3 segmentStart = GetNode(nodeIndex)->GetPos();
    const rw::math::vpu::Vector3 segmentEnd = GetNode(nodeIndex + 1)->GetPos();
    const rw::math::vpu::Vector3 segment = segmentEnd - segmentStart;
    const float segmentLengthSquared = rw::math::vpu::Dot(segment, segment);
    const float projection = rw::math::vpu::Dot(point - segmentStart, segment);

    if (segmentLengthSquared > 0.000001f)
    {
        return projection / segmentLengthSquared;
    }

    char idString[40];
    m_ID.GetFriendlyString(idString, sizeof(idString), false);
#line 509
    AIPATH_WARNING(0, "Neighbouring points %d and %d have identical position on path '%s'\n", nodeIndex, nodeIndex + 1, idString);
    return 1.0f;
}

/**
    \brief Finds the segment of the path a position lies along, near currentNodeIndex: the segment
           before the node (from the previous node) or the one after it (to the next node).
    \param pos               The position.
    \param currentNodeIndex  The node near the position.
    \param outRatio          Receives how far along the segment the position lies (0 to 1).
    \return                  The node starting the segment.
*/
// 0x828014C8
#line 517
int Path::GetApproximatedNodeIndex(const rw::math::vpu::Vector3 &pos, int currentNodeIndex, float &outRatio) const
{
    // A node starts the segment after it: the position lies along the segment from the
    // previous node or along the one to the next node, whichever fits; the ratio returned is
    // along that segment.

    XCORE_ASSERT((currentNodeIndex >= 0) && (currentNodeIndex < GetNodeCount()));

    const int prevNodeIndex = currentNodeIndex - 1;
    const int nextNodeIndex = currentNodeIndex + 1;

    if (prevNodeIndex < 0)
    {
        // The first node: only the segment after it.
#line 539
        XCORE_ASSERT((nextNodeIndex >= 0) && (nextNodeIndex < GetNodeCount()));
        outRatio = rw::math::fpu::Clamp(RatioForClosestPointToLine(pos, currentNodeIndex), 0.0f, 1.0f);
        return currentNodeIndex;
    }

    if (nextNodeIndex >= GetNodeCount())
    {
        // The last node: only the segment before it.
#line 549
        XCORE_ASSERT((prevNodeIndex >= 0) && (prevNodeIndex < GetNodeCount()));
        outRatio = rw::math::fpu::Clamp(RatioForClosestPointToLine(pos, prevNodeIndex), 0.0f, 1.0f);
        return prevNodeIndex;
    }

    const float prevRatio = RatioForClosestPointToLine(pos, prevNodeIndex);
    const float currentRatio = RatioForClosestPointToLine(pos, currentNodeIndex);
    const bool isAlongPrevSegment = (prevRatio >= 0.0f) && (prevRatio <= 1.0f);
    const bool isAlongCurrentSegment = (currentRatio >= 0.0f) && (currentRatio <= 1.0f);

    if (isAlongPrevSegment && isAlongCurrentSegment)
    {
        // Along both: the segment of the nearer neighbour.
        if (GetNearestNeighbourIndex(pos, currentNodeIndex) == prevNodeIndex)
        {
            outRatio = prevRatio;
            return prevNodeIndex;
        }

        outRatio = currentRatio;
        return currentNodeIndex;
    }

    if (isAlongPrevSegment)
    {
        outRatio = prevRatio;
        return prevNodeIndex;
    }

    if (isAlongCurrentSegment)
    {
        outRatio = currentRatio;
        return currentNodeIndex;
    }

    // Along neither segment.
    if (prevRatio < 0.0f)
    {
        // Before the previous node.
        outRatio = 0.0f;
        return prevNodeIndex;
    }

    if (currentRatio <= 1.0f)
    {
        // Past the previous segment and before the current one: at the current node.
        outRatio = 0.0f;
        return currentNodeIndex;
    }

    // Past the next node.
    outRatio = 1.0f;
    return currentNodeIndex;
}

/**
    \brief The next node, after a position on the path, whose event is one of a list, within a
           number of frames.
    \param currentNodeIndex      The node starting the segment of the position.
    \param ratio                 How far along that segment the position lies.
    \param maxFramesToAdvance    How many frames to search.
    \param outNumFramesAdvanced  Receives the frames from the position to the node returned (or to
                                 where the search stopped).
    \param eventTypes            The events looked for.
    \param eventTypeCount        The number of eventTypes.
    \return                      The node, or -1 when there is none.
*/
// 0x827F21C0
#line 635
int Path::GetNextEventNodeIndex(int currentNodeIndex, float ratio, int maxFramesToAdvance, int &outNumFramesAdvanced, ENodeEventType *eventTypes, unsigned int eventTypeCount) const
{
    // The search starts at the node after the position: the frames counted start with the rest
    // of the current segment.



    XCORE_ASSERT((currentNodeIndex >= 0) && (currentNodeIndex < GetNodeCount()));
    XCORE_ASSERT((maxFramesToAdvance > 0));
    XCORE_ASSERT((ratio > -0.0001f) && (ratio < 1.0001f));

    int nodeIndex = currentNodeIndex + 1;
    if (nodeIndex < GetNodeCount())
    {
        outNumFramesAdvanced = static_cast<int>(GetNode(nodeIndex)->GetFrameCountSinceLastNode() * (1.0f - ratio));

        while ((nodeIndex < GetNodeCount()) && (outNumFramesAdvanced < maxFramesToAdvance))
        {
            for (unsigned int eventTypeIndex = 0; eventTypeIndex < eventTypeCount; ++eventTypeIndex)
            {
                if (GetNode(nodeIndex)->GetEventType() == eventTypes[eventTypeIndex])
                {
                    return nodeIndex;
                }
            }

            ++nodeIndex;
            if (nodeIndex < GetNodeCount())
            {
                outNumFramesAdvanced += GetNode(nodeIndex)->GetFrameCountSinceLastNode();
            }
        }
    }

    return -1;
}

/**
    \brief The position a number of frames after a position on the path.
    \param currentNodeIndex    The node starting the segment of the position.
    \param outRatio            On entry how far along that segment the position lies; receives the
                               same for the position returned.
    \param numFramesToAdvance  The number of frames to advance.
    \return                    The node starting the segment of the position returned (the last
                               node when the path ends first).
*/
// 0x827F2440
#line 684
int Path::GetFutureNodeIndex(int currentNodeIndex, float &outRatio, float numFramesToAdvance) const
{
    // Each segment takes the frame count of its end node.


    XCORE_ASSERT((currentNodeIndex >= 0) && (currentNodeIndex < GetNodeCount()));
    XCORE_ASSERT((numFramesToAdvance > 0.0f));

    while (numFramesToAdvance > 0.0f)
    {
        const int nextNodeIndex = currentNodeIndex + 1;
        if (nextNodeIndex >= GetNodeCount())
        {
            // Past the end of the path.
            outRatio = 0.0f;
            return GetNodeCount() - 1;
        }

        const float segmentFrameCount = static_cast<float>(GetNode(nextNodeIndex)->GetFrameCountSinceLastNode());
        const float ratioToAdvance = numFramesToAdvance / segmentFrameCount;
        if ((outRatio + ratioToAdvance) <= 1.0f)
        {
            outRatio += ratioToAdvance;
            return currentNodeIndex;
        }

        // On to the next segment, less the frames left in this one.
        numFramesToAdvance -= (1.0f - outRatio) * segmentFrameCount;
        outRatio = 0.0f;
        ++currentNodeIndex;
    }

    return currentNodeIndex;
}

/**
    \brief The position a number of frames before a position on the path.
    \param currentNodeIndex   The node starting the segment of the position.
    \param outRatio           On entry how far along that segment the position lies; receives the
                              same for the position returned.
    \param numFramesToRewind  The number of frames to go back.
    \return                   The node starting the segment of the position returned (the first
                              node when the path starts first).
*/
// 0x827F2610
#line 732
int Path::GetPastNodeIndex(int currentNodeIndex, float &outRatio, float numFramesToRewind) const
{
    // Each segment takes the frame count of its end node.


    XCORE_ASSERT((currentNodeIndex >= 0) && (currentNodeIndex < GetNodeCount()));
    XCORE_ASSERT((numFramesToRewind > 0.0f));

    if (currentNodeIndex == (GetNodeCount() - 1))
    {
        // The last node starts no segment: start from the end of the segment before it.
        if (currentNodeIndex > 0)
        {
            --currentNodeIndex;
            outRatio = 1.0f;
        }




        XCORE_ASSERT(currentNodeIndex >= 0);
    }

    while (numFramesToRewind > 0.0f)
    {
        const int nextNodeIndex = currentNodeIndex + 1;
        XCORE_ASSERT(nextNodeIndex < GetNodeCount());

        const float segmentFrameCount = static_cast<float>(GetNode(nextNodeIndex)->GetFrameCountSinceLastNode());
        const float ratioToRewind = numFramesToRewind / segmentFrameCount;
        if ((outRatio - ratioToRewind) >= 0.0f)
        {
            outRatio -= ratioToRewind;
            return currentNodeIndex;
        }

        // Back to the previous segment, less the frames of this one before the position.
        numFramesToRewind -= outRatio * segmentFrameCount;
        --currentNodeIndex;
        outRatio = 1.0f;

        if (currentNodeIndex < 0)
        {
            // Before the start of the path.
            outRatio = 0.0f;
            return 0;
        }
    }

    return currentNodeIndex;
}

/**
    \brief The number of frames from one position on the path to a later one.
    \param nodeIndex1  The node starting the segment of the first position.
    \param ratio1      How far along that segment the first position lies.
    \param nodeIndex2  The node starting the segment of the second position.
    \param ratio2      How far along that segment the second position lies.
    \return            The frames between the positions.
*/
// 0x827F2850
#line 794
float Path::GetNodeFrameDifference(int nodeIndex1, float ratio1, int nodeIndex2, float ratio2) const
{
    // Each segment takes the frame count of its end node.


    XCORE_ASSERT((nodeIndex1 >= 0) && (nodeIndex1 < GetNodeCount()));
    XCORE_ASSERT((nodeIndex2 >= 0) && (nodeIndex2 < GetNodeCount()));
    XCORE_ASSERT((nodeIndex1 < nodeIndex2) || ((nodeIndex1 == nodeIndex2) && (ratio1 < ratio2)));

    // The whole segments from node 1 to node 2 ...
    int frameCount = 0;
    for (int nodeIndex = nodeIndex1 + 1; nodeIndex <= nodeIndex2; ++nodeIndex)
    {
        frameCount += GetNode(nodeIndex)->GetFrameCountSinceLastNode();
    }

    float nodeFrameDifference = static_cast<float>(frameCount);

    // ... less the part of the first segment before the first position ...
    if ((nodeIndex1 + 1) < GetNodeCount())
    {
        nodeFrameDifference -= GetNode(nodeIndex1 + 1)->GetFrameCountSinceLastNode() * ratio1;
    }

    // ... plus the part of the second segment before the second position.
    if ((nodeIndex2 + 1) < GetNodeCount())
    {
        nodeFrameDifference += GetNode(nodeIndex2 + 1)->GetFrameCountSinceLastNode() * ratio2;
    }

#line 829
    XCORE_ASSERT(nodeFrameDifference >= 0);
    return nodeFrameDifference;
}

/**
    \brief GetNodeFrameDifference for two positions in either order: negative when the second one
           comes first.
*/
// 0x827F2AF8
#line 835
float Path::GetNodeFrameDifferenceUnordered(int nodeIndex1, float ratio1, int nodeIndex2, float ratio2) const
{
    if ((nodeIndex1 < nodeIndex2) || ((nodeIndex1 == nodeIndex2) && (ratio1 < ratio2)))
    {
        return GetNodeFrameDifference(nodeIndex1, ratio1, nodeIndex2, ratio2);
    }

    if ((nodeIndex1 == nodeIndex2) && (ratio1 == ratio2))
    {
        return 0.0f;
    }

    return -GetNodeFrameDifference(nodeIndex2, ratio2, nodeIndex1, ratio1);
}

/**
    \brief The frame of the path at a position (frames from the start of the path).
    \param nodeIndex  The node starting the segment of the position.
    \param ratio      How far along that segment the position lies.
    \return           The frame.
*/
// 0x827F2BA8
#line 852
int Path::GetNodeFrame(int nodeIndex, float ratio) const
{


    XCORE_ASSERT((nodeIndex >= 0) && (nodeIndex < GetNodeCount()));

    int frame = 0;
    for (int frameNodeIndex = 0; frameNodeIndex <= nodeIndex; ++frameNodeIndex)
    {
        frame += GetNode(frameNodeIndex)->GetFrameCountSinceLastNode();
    }

    if ((nodeIndex + 1) < GetNodeCount())
    {
        frame += static_cast<int>(GetNode(nodeIndex + 1)->GetFrameCountSinceLastNode() * ratio);
    }

    return frame;
}

/**
    \brief Sets a node to the one at a position on the path, interpolated between the nodes of its
           segment (the last node when the position is on the last node).
    \param outInterpolatedNode  The node to set.
    \param nodeIndex            The node starting the segment of the position.
    \param nodeRatio            How far along that segment the position lies.
*/
// 0x82811A08
#line 876
void Path::SetInterpolatedNode(Node *outInterpolatedNode, int nodeIndex, float nodeRatio) const
{
    if ((nodeIndex + 1) < GetNodeCount())
    {
        outInterpolatedNode->SetInterpolated(GetNode(nodeIndex), GetNode(nodeIndex + 1), nodeRatio);
    }
    else
    {
        outInterpolatedNode->Set(GetNode(GetNodeCount() - 1));
    }
}

/**
    \brief Sets a node to the one at a frame of the path, interpolated between the nodes around it.
    \param outInterpolatedNode  The node to set.
    \param frameNum             The frame (from the start of the path).
    \return                     True when the frame is at or past the end of the path.
*/
// 0x82811AC0
#line 891
bool Path::GetInterpolatedNode(Node *outInterpolatedNode, int frameNum) const
{
    XCORE_ASSERT(GetNodeCount() > 1);
    XCORE_ASSERT(frameNum >= 0);

    // Find the segment of the frame: prevNodeIndex at prevFrame to nextNodeIndex at nextFrame.
    int prevNodeIndex = 0;
    int nextNodeIndex = 1;
    int prevFrame = 0;
    int nextFrame = GetNode(1)->GetFrameCountSinceLastNode();

    while (nextFrame < frameNum)
    {
        prevNodeIndex = nextNodeIndex;
        ++nextNodeIndex;

        if (nextNodeIndex >= GetNodeCount())
        {
            // Past the end of the path: the last node.
            outInterpolatedNode->Set(GetNode(prevNodeIndex));
            return true;
        }

        prevFrame = nextFrame;
        nextFrame += GetNode(nextNodeIndex)->GetFrameCountSinceLastNode();
    }

    if (frameNum == prevFrame)
    {
        outInterpolatedNode->Set(GetNode(prevNodeIndex));
        return false;
    }

    if (frameNum == nextFrame)
    {
        outInterpolatedNode->Set(GetNode(nextNodeIndex));
        return nextNodeIndex == (GetNodeCount() - 1);
    }

    const float ratio = static_cast<float>(frameNum - prevFrame) / static_cast<float>(nextFrame - prevFrame);
    outInterpolatedNode->SetInterpolated(GetNode(prevNodeIndex), GetNode(nextNodeIndex), ratio);
    return false;
}

/**
    \brief Removes the branches (made when the paths were preprocessed), taking them off the path
           statistics.
*/
// 0x828330E8
#line 957
void Path::ClearPreProcessedData()
{
    ThePathManager::Get().GetPathStatistics()->RemoveBranches(this);
    m_pBranchGroupVector.clear();
}

/**
    \brief The branches that leave a node.
    \param nodeIndex  The node.
    \return           Its branch group, or NULL when no branch leaves it.
*/
// 0x828017C8
#line 965
const BranchGroup *Path::GetBranchGroup(int nodeIndex) const
{
    for (unsigned int groupIndex = 0; groupIndex < m_pBranchGroupVector.size(); ++groupIndex)
    {
        if (m_pBranchGroupVector[groupIndex].GetSourceNodeIndex() == nodeIndex)
        {
            return &m_pBranchGroupVector[groupIndex];
        }
    }

    return NULL;
}

/**
    \brief The number of skaters (other than one) following a path near a node.
    \param pathId         The path.
    \param nodeIndex      The node.
    \param nodeRange      How many nodes from nodeIndex count as near.
    \param ignoreActorID  The player ID of the skater not to count.
    \return               The number of skaters.
*/
// 0x82811D50
#line 980
unsigned int Path::CalculateCurrentUsage(const AIPathID &pathId, int nodeIndex, unsigned int nodeRange, int ignoreActorID)
{
    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    unsigned int usage = 0;

    for (unsigned int skaterIndex = 0; skaterIndex < skaterManager.GetCount(); ++skaterIndex)
    {
        const Actor *actor = skaterManager.GetActor(skaterIndex);
        if (actor->GetPlayerID() == ignoreActorID)
        {
            continue;
        }

        const AI::AIController *aiController = actor->GetAIController();
        const AI::PathController *pathController = (aiController != NULL) ? aiController->GetPathController() : NULL;
        if ((pathController != NULL) && (pathController->GetPathID() == pathId))
        {
            const unsigned int nodeDistance = rw::math::fpu::Abs(pathController->GetCurrentNodeIndex() - nodeIndex);
            if (nodeDistance <= nodeRange)
            {
                ++usage;
            }
        }
    }

    return usage;
}

/**
    \brief The squared distance from a position to the path's bounding box (0 inside it).
    \param pos  The position.
    \return     The squared distance.
*/
// 0x828018C0
#line 1021
float Path::DistanceFromBoundingBoxSquared(const rw::math::vpu::Vector3 &pos) const
{
    float distanceSquared = 0.0f;

    for (int axis = 0; axis < 3; ++axis)
    {
        const float position = pos[axis];
        const float boxMin = GetBoundingBox().m_min[axis];
        const float boxMax = GetBoundingBox().m_max[axis];

        if (position < boxMin)
        {
            distanceSquared += (boxMin - position) * (boxMin - position);
        }

        if (position > boxMax)
        {
            distanceSquared += (position - boxMax) * (position - boxMax);
        }
    }

    return distanceSquared;
}

/**
    \brief Adds a branch from a node to a node of another path.
    \param sourceNodeIndex       The node the branch leaves.
    \param destinationPathID     The destination path.
    \param destinationNodeIndex  The node of the destination path the branch leads to.
    \param ratio                 How far along the source node's segment the branch leaves.
*/
// 0x82831898
#line 1050
void Path::AddBranch(int sourceNodeIndex, const Path *destinationPath, int destinationNodeIndex, float ratio)
{
    AddBranch(sourceNodeIndex, destinationPath->GetID(), destinationNodeIndex, ratio);
}

// 0x8282E3B0
#line 1055
void Path::AddBranch(int sourceNodeIndex, const AIPathID &destinationPathID, int destinationNodeIndex, float ratio)
{
    XCORE_ASSERT((sourceNodeIndex >= 0) && (sourceNodeIndex < GetNodeCount()));

    // Into the node's branch group ...
    for (unsigned int groupIndex = 0; groupIndex < m_pBranchGroupVector.size(); ++groupIndex)
    {
        if (m_pBranchGroupVector[groupIndex].GetSourceNodeIndex() == sourceNodeIndex)
        {
            m_pBranchGroupVector[groupIndex].AddBranch(destinationPathID, destinationNodeIndex, ratio);
            return;
        }
    }

    // ... or a new one when the node has none yet.
    BranchGroup newBranchGroup(sourceNodeIndex);
    newBranchGroup.AddBranch(destinationPathID, destinationNodeIndex, ratio);
    m_pBranchGroupVector.push_back(newBranchGroup);
}

// 0x827F2D58
#line 1081
void Path::SetID(const AIPathID &id)
{
    m_ID = id;
}

/**
    \brief Makes the full name of a path file: the folder of a disk location, the file name and
           its extension.
    \param outFullFilename        Receives the full name.
    \param fullFilenameMaxLength  The size of outFullFilename.
    \param filename               The file name, or NULL for the folder alone.
    \param fileExtension          The extension (with its dot), or NULL for none.
    \param diskLocation           Where the file is.
*/
// 0x827F2D68
#line 1103
void Path::GetFullFilename(char *outFullFilename, int fullFilenameMaxLength, const char *filename, const char *fileExtension, EPathDiskLocation diskLocation)
{
    const char *directory = NULL;

    switch (diskLocation)
    {
        case ePathDiskLocationOutput:
            directory = "data\\aipaths\\out\\";
            break;

        case ePathDiskLocationRead:
            directory = "data\\aipaths\\";
            break;

        case ePathDiskLocationOutputToRead:
            directory = "data\\aipaths\\";
            break;

        default:
            XCORE_ASSERT(0);
            break;
    }

    if (filename != NULL)
    {
        rw::core::stdc::Snprintf(outFullFilename, fullFilenameMaxLength, "%s%s%s", directory, filename, (fileExtension != NULL) ? fileExtension : "");
    }
    else
    {
        rw::core::stdc::Snprintf(outFullFilename, fullFilenameMaxLength, "%s", directory);
    }
}

/// Adds the path to the path statistics.
// 0x82811F18
#line 1139
void Path::AddPathStatistics() const
{
    ThePathManager::Get().GetPathStatistics()->AddPath(this);
}

/// Takes the path off the path statistics.
// 0x82811FD8
#line 1147
void Path::RemovePathStatistics() const
{
    ThePathManager::Get().GetPathStatistics()->RemovePath(this);
}

// 0x828019E8
#line 1155
unsigned int Path::GetBranchGroupCount() const
{
    return m_pBranchGroupVector.size();
}

/// The number of branches of all the branch groups.
// 0x828019F8
#line 1161
unsigned int Path::GetBranchCount() const
{
    unsigned int branchCount = 0;
    for (unsigned int groupIndex = 0; groupIndex < m_pBranchGroupVector.size(); ++groupIndex)
    {
        branchCount += m_pBranchGroupVector[groupIndex].GetBranchCount();
    }

    return branchCount;
}

/**
    \brief Makes the full name of a path's file (data\aipaths\[out\]<friendly ID>.xml).
    \param id                     The path ID.
    \param outFullFilename        Receives the full name.
    \param fullFilenameMaxLength  The size of outFullFilename.
    \param diskLocation           Where the file is.
*/
// 0x82801AA0
#line 1174
void Path::CreateFullFilename(const AIPathID &id, char *outFullFilename, unsigned int fullFilenameMaxLength, EPathDiskLocation diskLocation)
{
    char idString[40];
    id.GetFriendlyString(idString, sizeof(idString), false);
    GetFullFilename(outFullFilename, fullFilenameMaxLength, idString, ".xml", diskLocation);
}

/**
    \brief Marks a path's files deleted (in the output folder and in the read folder).
    \param id  The path ID.
*/
// 0x82801B00
#line 1185
void Path::MarkDeleted(const AIPathID &id)
{
    char fullFilename[128];

    CreateFullFilename(id, fullFilename, sizeof(fullFilename), ePathDiskLocationOutput);
    rw::core::filesys::CreateDirectory("data\\aipaths\\out\\");
    MarkDeleted(fullFilename);

    CreateFullFilename(id, fullFilename, sizeof(fullFilename), ePathDiskLocationOutputToRead);
    MarkDeleted(fullFilename);
}

/**
    \brief Marks a path file deleted: its contents become the text "Deleted Path".
    \param filename  The file.
*/
// 0x827F2E58
#line 1203
void Path::MarkDeleted(const char *filename)
{
    char fullPath[256];
    FixFopenPath(filename, fullPath);

    FILE *file = fopen(fullPath, "wb");
    if (file != NULL)
    {
        const char *deletedText = "Deleted Path";
        fwrite(deletedText, strlen(deletedText), 1, file);
        fclose(file);
    }
    else
    {
        // Read-only or missing folder.
        XCORE_PRINT("AiPath", "[WARNING] Failed to open file '%s' for marked deletion\n", filename);
    }
}

/// Saves the path to its files (in the output folder and in the read folder).
// 0x82826818
#line 1223
void Path::Save() const
{
    char fullFilename[128];

    CreateFullFilename(m_ID, fullFilename, sizeof(fullFilename), ePathDiskLocationOutput);
    rw::core::filesys::CreateDirectory("data\\aipaths\\out\\");
    Save(fullFilename);

    CreateFullFilename(m_ID, fullFilename, sizeof(fullFilename), ePathDiskLocationOutputToRead);
    Save(fullFilename);
}

/**
    \brief Saves the path to an XML file: an AiPath element (version, node count, path type and ID)
           holding one element per node.
    \param filename  The file.
*/
// 0x8281DA38
#line 1243
void Path::Save(const char *filename) const
{
    Sk8::Xml::WriterOutputFile writerOutputFile(filename);
    Sk8::Xml::Writer xmlWriter(&writerOutputFile, 4);

    Sk8::Xml::AttributeCollection<4> attributeCollection;
    attributeCollection.AddAttribute("VersionNumber", mVersionNumber);
    attributeCollection.AddAttribute("mNodeCount", m_uiNumNodes);
    attributeCollection.AddAttribute("mPathType", m_PathType);
    attributeCollection.AddAttribute("mID", m_ID.GetData(), m_ID.GetDataLength());

    // The PDB names this local scopedXmlElement1259: the original declared it through a macro that
    // appends __LINE__.
#line 1259
    Sk8::Xml::ScopedElement scopedXmlElement1259(xmlWriter, "AiPath", attributeCollection.GetAttributes(), attributeCollection.GetAttributeCount());
    for (int nodeIndex = 0; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        GetNode(nodeIndex)->Save(xmlWriter);
    }
}

/**
    \brief Cuts the start of the path off at a position: the position becomes the first node.
    \param nodeIndex  The node starting the segment of the position.
    \param nodeRatio  How far along that segment the position lies.
*/
// 0x8281DD08
#line 1269
void Path::TrimStart(int nodeIndex, float nodeRatio)
{
    XCORE_ASSERT((nodeIndex >= 0) && (nodeIndex < (GetNodeCount()-1)));
    XCORE_ASSERT((nodeRatio > -0.0001f) && (nodeRatio < 1.0001f));

    if ((nodeIndex > 0) || (nodeRatio > 0.0f))
    {
        Node newEndNode;
        newEndNode.SetTrimmed(GetNode(nodeIndex), GetNode(nodeIndex + 1), nodeRatio, true);
        GetNode(0)->Set(&newEndNode);

        if (nodeIndex > 0)
        {
            // Move the nodes after the position down behind the new first node.



            const int newNodeCount = GetNodeCount() - nodeIndex;
            XCORE_ASSERT(newNodeCount > 0);

            for (int newNodeIndex = 1; newNodeIndex < newNodeCount; ++newNodeIndex)
            {
                GetNode(newNodeIndex)->Set(GetNode(newNodeIndex + nodeIndex));
            }

            SetNodeCount(newNodeCount);
        }
    }

    // The trimmed path must still be valid.



    XCORE_ASSERT(Path::CheckConsistancy());
}

/**
    \brief Cuts the end of the path off at a position: the position becomes the last node.
    \param nodeIndex  The node starting the segment of the position.
    \param nodeRatio  How far along that segment the position lies.
*/
// 0x8281E038
#line 1306
void Path::TrimEnd(int nodeIndex, float nodeRatio)
{
    XCORE_ASSERT((nodeIndex >= 0) && (nodeIndex < (GetNodeCount() - 1)));
    XCORE_ASSERT((nodeRatio > -0.0001f) && (nodeRatio < 1.0001f));

    if ((nodeIndex < (GetNodeCount() - 2)) || (nodeRatio < 1.0f))
    {
        Node newEndNode;
        newEndNode.SetTrimmed(GetNode(nodeIndex), GetNode(nodeIndex + 1), nodeRatio, false);
        GetNode(nodeIndex + 1)->Set(&newEndNode);

        // The position is the new last node.



        const int newNodeCount = nodeIndex + 2;
        XCORE_ASSERT(newNodeCount > 0);
        SetNodeCount(newNodeCount);
    }

    // The trimmed path must still be valid.



    XCORE_ASSERT(Path::CheckConsistancy());
}

/**
    \brief Checks the path: the first node has no frame count, every other node has one, and the
           trick start and end events pair up. Warns about each problem and prints the path's size.
    \return  True when the path is valid.
*/
// 0x82801BD8
#line 1334
bool Path::CheckConsistancy() const
{
    bool isValid = true;
    bool isInTrick = false;

    // The first node starts the path.



    if (GetNode(0)->GetFrameCountSinceLastNode() != 0)
    {
        AIPATH_WARNING(0, "First node's GetFrameCountSinceLastNode() non-zero!?\n");
        isValid = false;
    }

    int frameCount = 0;
    int extendedNodeDataCount = 0;

    for (int nodeIndex = 0; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        if (GetNode(nodeIndex)->GetEventType() == eNodeEventTypeStartTrick)
        {
            isInTrick = true;
        }

        // A trick ends only after it started.

        if (GetNode(nodeIndex)->GetEventType() == eNodeEventTypeEndTrick)
        {
            if (!isInTrick)
            {
                AIPATH_WARNING(0, "End Trick without Start Trick!?\n");
                isValid = false;
            }

            isInTrick = false;
        }
        if ((nodeIndex > 0) && (GetNode(nodeIndex)->GetFrameCountSinceLastNode() == 0))
        {
            AIPATH_WARNING(0, "Node[%d] GetFrameCountSinceLastNode() == 0!?\n", nodeIndex);
            isValid = false;
        }

        if (GetNode(nodeIndex)->HasExtendedNodeData())
        {
            ++extendedNodeDataCount;
        }

        frameCount += GetNode(nodeIndex)->GetFrameCountSinceLastNode();
    }

    if (isInTrick)
    {
        AIPATH_WARNING(0, "Path ends before completing final trick!?\n");
        isValid = false;
    }

    XCORE_PRINT("AiPath", "[AiPath] path info: %d nodes (approx %d bytes), %d frames -> %f nodes per frame, %f frames per node\n", GetNodeCount(), GetNodeCount() * sizeof(Node), frameCount, static_cast<float>(GetNodeCount()) / static_cast<float>(frameCount), static_cast<float>(frameCount) / static_cast<float>(GetNodeCount()));

    // The memory of the path: the Path, its nodes and their extended data.





    const int memorySize = sizeof(Path) + (GetNodeCount() * sizeof(Node)) + (extendedNodeDataCount * sizeof(ExtendedNodeData));
    XCORE_PRINT("AiPath", "[AiPath] Path info: %d nodes (%d extended) (approx %d bytes), %d frames -> %f nodes per frame, %f frames per node\n", GetNodeCount(), extendedNodeDataCount, memorySize, frameCount, static_cast<float>(GetNodeCount()) / static_cast<float>(frameCount), static_cast<float>(frameCount) / static_cast<float>(GetNodeCount()));

    if (!isValid)
    {
        char idString[40];
        m_ID.GetFriendlyString(idString, sizeof(idString), false);

        XCORE_SPAM("[AiPath] Path '%s' is invalid!\n", idString);
    }

    return isValid;
}

/**
    \brief Draws a bounding box.
    \param debugOverlay  The overlay to draw on.
    \param boundingBox   The box.
    \param lineCol       The colour of its edges.
    \param fillCol       The colour of its faces.
    \return              The number of shapes drawn (1).
*/
// 0x82802148
#line 1415
int DrawBoundingBox(Sk8::Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, xcore::tRGBA lineCol, xcore::tRGBA fillCol)
{
    const rw::math::vpu::Vector3 size = (boundingBox.m_max - boundingBox.m_min) * 0.5f;
    rw::math::vpu::Matrix44Affine matrix = rw::math::vpu::GetMatrix44Affine_Identity();
    matrix.SetW(boundingBox.m_min + size);
    debugOverlay.DrawBox(matrix, size, lineCol, fillCol, 1);
    return 1;
}

/**
    \brief Draws the branches of the path near the camera: a sphere where each branch leaves and,
           with full debug info, the destination path's name and a line to its node.
    \param debugOverlay    The overlay to draw on.
    \param cameraPos       The camera position.
    \param isSelectedPath  Whether the path is the selected one (drawn whatever the distance).
    \return                The number of shapes drawn.
*/
// 0x82826900
#line 1431
int Path::DrawBranches(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const
{
    int drawCount = 0;
    const xcore::tRGBA branchWireColour(0.0f, 0.0f, 1.0f, 0.2f);
    const xcore::tRGBA branchFlatColour(0.0f, 0.0f, 1.0f, 0.1f);
    const bool isFullDebugInfoEnabled = ThePathManager::Get().IsFullDebugInfoEnabled();
    const float maxDrawDistanceSquared = kfMaxBranchDrawDist * kfMaxBranchDrawDist;

    for (unsigned int groupIndex = 0; groupIndex < m_pBranchGroupVector.size(); ++groupIndex)
    {
        const BranchGroup &branchGroup = m_pBranchGroupVector[groupIndex];
        const unsigned int branchCount = branchGroup.GetBranchCount();
        const int sourceNodeIndex = branchGroup.GetSourceNodeIndex();

        const float distanceSquared = rw::math::vpu::MagnitudeSquared(GetNode(sourceNodeIndex)->GetDrawPos() - cameraPos);
        if (!isSelectedPath && (distanceSquared >= maxDrawDistanceSquared))
        {
            continue;
        }

        for (unsigned int branchIndex = 0; branchIndex < branchCount; ++branchIndex)
        {
            if ((sourceNodeIndex + 1) >= GetNodeCount())
            {
                continue;
            }

            const Branch *branch = branchGroup.GetBranch(branchIndex);

            // The point of the source segment the branch leaves from.
            Node interpolatedNode;
            interpolatedNode.SetInterpolated(GetNode(sourceNodeIndex), GetNode(sourceNodeIndex + 1), branch->GetSourceNodeRatio());
            debugOverlay.DrawSphere(interpolatedNode.GetDrawPos(), 0.15f, branchWireColour, branchFlatColour, 1);
            ++drawCount;

            if (isFullDebugInfoEnabled)
            {
                const Path *destinationPath = ThePathManager::Get().GetAIPath(branch->GetDestinationPathID());
                if (destinationPath != NULL)
                {
                    char idString[40];
                    branch->GetDestinationPathID().GetFriendlyString(idString, sizeof(idString), false);
                    debugOverlay.DrawText3D(interpolatedNode.GetDrawPos() + rw::math::vpu::GetVector3_YAxis() * 0.2f, 10.0f, xcore::tRGBA::kWhite, "Branch to %s %d", idString, branch->GetDestinationNodeIndex());
                    debugOverlay.DrawLine3D(interpolatedNode.GetDrawPos(), destinationPath->GetNode(branch->GetDestinationNodeIndex())->GetDrawPos(), 1, xcore::tRGBA::kRed, 1);
                    drawCount += 2;
                }
            }
        }
    }

    return drawCount;
}

/**
    \brief Draws the start of the path near the camera: a sphere and the path's name (with, for an
           ambient path, its creation date and whether this devkit recorded it).
    \param debugOverlay    The overlay to draw on.
    \param cameraPos       The camera position.
    \param isSelectedPath  Whether the path is the selected one (drawn whatever the distance).
    \return                The number of shapes drawn.
*/
// 0x82812068
#line 1495
int Path::DrawStartOfPath(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const
{
    const rw::math::vpu::Vector3 startPos = GetNode(0)->GetDrawPos();
    const float distanceSquared = rw::math::vpu::MagnitudeSquared(startPos - cameraPos);
    if (!isSelectedPath && (distanceSquared >= (kfMaxStartNodeDrawDist * kfMaxStartNodeDrawDist)))
    {
        return 0;
    }

    debugOverlay.DrawSphere(startPos, 0.15f, xcore::tRGBA::kWhite, xcore::tRGBA::kWhite, 1);

    char idString[40];
    m_ID.GetFriendlyString(idString, sizeof(idString), false);

    xcore::tRGBA textColour = xcore::tRGBA::kWhite;
    char ambientDescription[128];
    ambientDescription[0] = '\0';

    if (m_ID.GetProgressionPath() == Sk8::Challenge::PP_AMBIENT)
    {
        // Paths recorded on this devkit are drawn in green.
        const __int64 creationTime = m_ID.GetAmbientCreationTime();
        const bool isFromThisDevkit = ThePathManager::Get().DoesMacAddressMatchLocalOne(m_ID.GetAmbientMACAddress());
        if (isFromThisDevkit)
        {
            textColour = xcore::tRGBA::kGreen;
        }

        Fesl::FeslDateTime pathCreationDate;
        pathCreationDate.SetDate(creationTime);
        char dateString[64];
        pathCreationDate.ToString(dateString, sizeof(dateString));
        rw::core::stdc::Snprintf(ambientDescription, sizeof(ambientDescription), " (%s)%s", dateString, isFromThisDevkit ? "(this devkit)" : "");
    }

    debugOverlay.DrawText3D(startPos + rw::math::vpu::GetVector3_YAxis() * 0.2f, 10.0f, textColour, "Path: %s%s", idString, ambientDescription);
    return 2;
}

/**
    \brief Draws the end of the path near the camera: a sphere and lines to the starts of the paths
           an AI skater can go on to (and, for the selected path, the search radius).
    \param debugOverlay    The overlay to draw on.
    \param cameraPos       The camera position.
    \param isSelectedPath  Whether the path is the selected one (drawn whatever the distance).
    \return                The number of shapes drawn.
*/
// 0x8282E5C8
#line 1549
int Path::DrawEndOfPath(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const
{
    const rw::math::vpu::Vector3 endNodeDrawPos = GetNode(GetNodeCount() - 1)->GetDrawPos();
    const float distanceSquared = rw::math::vpu::MagnitudeSquared(endNodeDrawPos - cameraPos);
    if (!isSelectedPath && (distanceSquared >= (kfMaxEndNodeDrawDist * kfMaxEndNodeDrawDist)))
    {
        return 0;
    }

    debugOverlay.DrawSphere(endNodeDrawPos, 0.15f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 1);
    int drawCount = 1;

    // The paths starting near the end of this one.
    const float searchRadius = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->RadiusForPathSearch();
    PathQueryResult queryResults[16];
    const unsigned int queryResultCount = ThePathManager::Get().GetPathsInRadius(GetNode(GetNodeCount() - 1)->GetPos(), searchRadius, queryResults, 16, ePathQueryTypeStart, NULL, NULL);

    for (unsigned int resultIndex = 0; resultIndex < queryResultCount; ++resultIndex)
    {
        debugOverlay.DrawLine3D(endNodeDrawPos, queryResults[resultIndex].path->GetNode(0)->GetDrawPos(), 1, xcore::tRGBA::kRed, 1);
        ++drawCount;
    }

    if (isSelectedPath)
    {
        debugOverlay.DrawSphere(endNodeDrawPos, searchRadius, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
        ++drawCount;
    }

    return drawCount;
}

/**
    \brief Draws the nodes of the path near the camera and the lines (or curves) between them, in
           one colour inside tricks and another outside.
    \param debugOverlay    The overlay to draw on.
    \param cameraPos       The camera position.
    \param isSelectedPath  Whether the path is the selected one (drawn whatever the distance).
    \return                The number of shapes drawn.
*/
// 0x8281E270
#line 1592
int Path::DrawPathNodes(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const
{
    int drawCount = 0;
    const float maxNodeDrawDistanceSquared = kfMaxNodeDrawDist * kfMaxNodeDrawDist;
    const float maxCurveDrawDistanceSquared = kfMaxPathCurveDrawDist * kfMaxPathCurveDrawDist;

    xcore::tRGBA trickColour = xcore::tRGBA::kGreen;
    xcore::tRGBA groundColour = xcore::tRGBA::kOrange;
    if (isSelectedPath)
    {
        trickColour = xcore::tRGBA(0.0f, 0.5f, 1.0f, 1.0f);
        groundColour = xcore::tRGBA(0.5f, 0.0f, 1.0f, 1.0f);
    }

    bool isInTrick = false;
    const bool useCurvedPathDrawing = ThePathManager::Get().UseCurvedPathDrawing();

    for (int nodeIndex = 0; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        const float distanceSquared = rw::math::vpu::MagnitudeSquared(GetNode(nodeIndex)->GetDrawPos() - cameraPos);

        if (GetNode(nodeIndex)->GetEventType() == eNodeEventTypeStartTrick)
        {
            isInTrick = true;
        }

        if (GetNode(nodeIndex)->GetEventType() == eNodeEventTypeEndTrick)
        {
            isInTrick = false;
        }

        if (isSelectedPath || (distanceSquared < maxNodeDrawDistanceSquared))
        {
            drawCount += GetNode(nodeIndex)->Draw(debugOverlay, nodeIndex, 0.05f, xcore::tRGBA(0.5f, 0.5f, 0.5f, 1.0f));
        }

        if (((nodeIndex + 1) < GetNodeCount()) && (isSelectedPath || (distanceSquared < maxCurveDrawDistanceSquared)))
        {
            if (useCurvedPathDrawing)
            {
                drawCount += Node::DrawCurve(debugOverlay, GetNode(nodeIndex), GetNode(nodeIndex + 1), isInTrick ? trickColour : groundColour);
            }
            else
            {
                drawCount += Node::DrawLine(debugOverlay, GetNode(nodeIndex), GetNode(nodeIndex + 1), isInTrick ? trickColour : groundColour);
            }
        }
    }

    return drawCount;
}

/**
    \brief Draws the path near the camera: its start, end, branches and nodes, and for the selected
           path its bounding box.
    \param debugOverlay    The overlay to draw on.
    \param cameraPos       The camera position.
    \param isSelectedPath  Whether the path is the selected one (drawn whatever the distance).
    \return                The number of shapes drawn.
*/
// 0x8282E960
#line 1650
int Path::Draw(Sk8::Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &cameraPos, bool isSelectedPath) const
{
    int drawCount = 0;

    if (GetNodeCount() > 0)
    {
        drawCount += DrawStartOfPath(debugOverlay, cameraPos, isSelectedPath);
        drawCount += DrawEndOfPath(debugOverlay, cameraPos, isSelectedPath);
        drawCount += DrawBranches(debugOverlay, cameraPos, isSelectedPath);
        drawCount += DrawPathNodes(debugOverlay, cameraPos, isSelectedPath);

        if (isSelectedPath)
        {
            // An empty bounding box is not drawn.
            const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox = GetBoundingBox();
            if (bbox.m_min != bbox.m_max)
            {
                drawCount += DrawBoundingBox(debugOverlay, bbox, xcore::tRGBA(0.5f, 0.0f, 1.0f, 1.0f), xcore::tRGBA::kTransparent);
            }
        }
    }

    return drawCount;
}

// 0x827F2F30
#line 1676
void Path::SetNodeCount(int nodeCount)
{
    m_uiNumNodes = nodeCount;
}

// 0x827F2F40
#line 1681
void Path::SetPathType(EPathType pathType)
{
    m_PathType = pathType;
}

// 0x827F2F50
#line 1686
EPathType Path::GetPathType() const
{
    return m_PathType;
}

/**
    \brief Whether the tricks of the path match a trick pattern (printing each trick).
    \param pattern                 The pattern.
    \param allowTrickSubstitution  Whether the pattern matcher may substitute similar tricks.
    \return                        True when the pattern is matched.
*/
// 0x82802270
#line 1691
bool Path::MatchesPattern(const Sk8::Score::TrickPattern &pattern, bool allowTrickSubstitution) const
{
    Sk8::Score::TrickPatternMatcher matcher(pattern);





    char idString[128];
    m_ID.GetFriendlyString(idString, sizeof(idString), false);
    XCORE_PRINT("AiPath", "Matching against path %s\n", idString);

    for (int nodeIndex = 0; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        const Node *node = GetNode(nodeIndex);
        if (node->GetEventType() != eNodeEventTypeStartTrick)
        {
            continue;
        }

        const char *trickName = Sk8::Score::GetScorableIDString(node->GetTrickScorable());
        const Sk8::Score::TrickScoringSettings trickSettings(trickName);



        XCORE_PRINT("AiPath", "  Trick: %s\n", trickName);
        const unsigned int trickIndex = trickSettings.IsValid() ? trickSettings.GetTrickIndex() : 0xFFFFFFFF;
        if (matcher.AddTrick(node->GetTrickType(), trickIndex, allowTrickSubstitution))
        {
            return true;
        }
    }

    XCORE_PRINT("AiPath", "End matching path %s\n\n", idString);
    return false;
}

/**
    \brief Whether the first trick of the path spins as many half turns as given (either way).
    \param spinCount  The number of half turns.
    \param threshold  The fraction of a half turn that counts as one.
    \return           True when the spin counts match.
*/
// 0x82802500
#line 1729
bool Path::MatchesSpinCount(const int spinCount, const float threshold) const
{
    XCORE_ASSERT(GetNodeCount() > 0);

    for (int nodeIndex = 0; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        const Node *node = GetNode(nodeIndex);
        if (node->GetEventType() == eNodeEventTypeStartTrick)
        {
            const int pathSpinCount = Sk8::Score::AirCollector::GetSpin180CountFromAngle(node->GetTrickMetric(Sk8::Score::eTrickMetricTypePlayerYaw), threshold);
            return rw::math::fpu::Abs(pathSpinCount) == rw::math::fpu::Abs(spinCount);
        }
    }

    return false;
}

/**
    \brief Whether a skater profile can do every trick of the path from a node on.
    \param profile    The skater profile.
    \param startNode  The first node to check.
    \return           True when the profile can do all the tricks.
*/
// 0x828026B8
#line 1752
bool Path::GetMatchesSkaterProfile(const Sk8::AI::SkaterProfile &profile, int startNode) const
{
    for (int nodeIndex = startNode; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        const Node *node = GetNode(nodeIndex);
        if ((node->GetEventType() == eNodeEventTypeStartTrick) && !profile.CanExecuteTrick(node->GetTrickScorable()))
        {
            return false;
        }
    }

    return true;
}

/**
    \brief How much score the path earns per frame from a node on: the base score of its tricks over
           their frames (printing each trick and the totals).
    \param startNode  The first node.
    \return           The score per frame, 0 when the path has no trick frames.
*/
// 0x828027E0
#line 1774
float Path::GetScoringHeuristicValue(int startNode) const
{
    unsigned int totalScore = 0;
    unsigned int totalFrames = 0;

    char idString[128];
    m_ID.GetFriendlyString(idString, sizeof(idString), false);

    XCORE_PRINT("AiPath", "GetScoringHeuristicValue for %s\n", idString);

    for (int nodeIndex = startNode; nodeIndex < GetNodeCount(); ++nodeIndex)
    {
        const Node *node = GetNode(nodeIndex);
        if (node->GetEventType() != eNodeEventTypeStartTrick)
        {
            continue;
        }

        const Sk8::Score::EScorableID trickScorable = node->GetTrickScorable();
        if (Sk8::Score::IsValidScorableID(trickScorable))
        {
            const char *trickName = Sk8::Score::GetScorableIDString(trickScorable);
            const Sk8::Score::TrickScoringSettings trickInfo(trickName);
            if (trickInfo.IsValid())
            {
                totalScore += trickInfo.GetBaseScore();






                XCORE_PRINT("AiPath", "  %s: %d\n", trickName, trickInfo.GetBaseScore());
            }
        }

        totalFrames += node->GetFrameCountSinceLastNode();
    }

    // The score per frame of the tricks.

    const float scoringHeuristicValue = (totalFrames != 0) ? (static_cast<float>(totalScore) / static_cast<float>(totalFrames)) : 0.0f;
    XCORE_PRINT("AiPath", "\n  Total = %d\n", totalScore);
    XCORE_PRINT("AiPath", "\n  Time = %d frames\n", totalFrames);
    XCORE_PRINT("AiPath", "\n  Value = %f\n", scoringHeuristicValue);
    XCORE_PRINT("AiPath", "End GetScoringHeuristicValue\n\n");
    return scoringHeuristicValue;
}

} // namespace AIPath
} // namespace Sk8
