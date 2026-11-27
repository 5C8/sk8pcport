// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Recording of an AI path: nodes captured from a skater's physics output into a ring buffer.

#include "aipathrecording.h"

#include "aipathmanager.h"
#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Makes an empty recording with room for a number of nodes.
    \param nodeCount        The ring buffer's capacity in nodes.
    \param recordingDetail  How the recording is drawn (normal or not).
*/
// 0x8281D058
#line 19
PathRecording::PathRecording(int nodeCount, EPathRecordingDetail recordingDetail)
{
    mNodeCapacity = nodeCount;
    mNodes = new (kMemCategory_AI, "AIPath::Node", EA::Allocator::MEM_PERM) Node[nodeCount];
    mRecordingDetail = recordingDetail;
    Reset();
}

// 0x8281D338
#line 30
PathRecording::~PathRecording()
{
    delete[] mNodes;
}

// 0x827F1CE0
#line 36
void PathRecording::Reset()
{
    mNodeCount = 0;
    mNodeStart = 0;
    mNodeCurrent = 0;
    mPotentialEndNodeSet = false;
}

/**
    \brief Finishes the recording: commits the potential end node, then trims an end-trick node that has
           no start-trick node before it (and everything before it) and a trick still open at the end.
*/
// 0x8281D3F8
#line 45
void PathRecording::TrimStrayNodes()
{
    if (mPotentialEndNodeSet)
    {
        NextNode()->Set(&mPotentialEndNode);
        mPotentialEndNodeSet = false;
    }

    if (mNodeCount != 0)
    {
        // Start-trick nodes since the last end-trick node.
        int openTrickCount = 0;
        // An end-trick node with no start-trick node before it.
        int strayEndTrickIndex = -1;
        // The last start-trick node.
        int lastStartTrickIndex = 0;

        for (int nodeIndex = 0; nodeIndex < mNodeCount; ++nodeIndex)
        {
            const ENodeEventType eventType = mNodes[NodeIndexToArrayIndex(nodeIndex)].GetEventType();

            switch (eventType)
            {
            case eNodeEventTypeStartTrick:
                lastStartTrickIndex = nodeIndex;
                ++openTrickCount;
                break;

            case eNodeEventTypeEndTrick:
                if (openTrickCount == 0)
                {
#line 88
                    XCORE_ASSERT_MSG(strayEndTrickIndex < 0, "Multiple End Tricks to trim!?");
                    strayEndTrickIndex = nodeIndex;
                }

                openTrickCount = 0;
                break;
            }
        }

        int newStartIndex = 0;
        int trimCount = 0;

        // Drop everything before the stray end-trick node, which becomes a plain node.
        if (strayEndTrickIndex >= 0)
        {
            newStartIndex = strayEndTrickIndex;
            trimCount = strayEndTrickIndex;
            mNodes[NodeIndexToArrayIndex(strayEndTrickIndex)].SetEventType(eNodeEventTypeNone);
        }

        // Drop everything after the last start-trick node of a trick that never ended. With more than one
        // start-trick node open, that node ends the trick before it.
        if (openTrickCount > 0)
        {
            Node *lastStartTrickNode = &mNodes[NodeIndexToArrayIndex(lastStartTrickIndex)];
            lastStartTrickNode->SetEventType((openTrickCount > 1) ? eNodeEventTypeEndTrick : eNodeEventTypeNone);
            trimCount += mNodeCount - lastStartTrickIndex - 1;
        }

        mNodeStart = NodeIndexToArrayIndex(newStartIndex);
        mNodeCount -= trimCount;
    }
}

/**
    \brief Gets a node counted back from the last one added.
    \param offset  How many nodes back (0 is the last node added).
    \return        The node, or NULL if the recording has fewer nodes.
*/
// 0x827F1D00
#line 142
const Node *PathRecording::GetPreviousNodeByOffset(int offset) const
{
    if (offset < 0)
    {
        XCORE_ASSERT(offset >= 0);
        return NULL;
    }

    if (offset < mNodeCount)
    {
        // Step back around the ring buffer.
        int nodeIndex = mNodeCurrent - offset;
        if (nodeIndex < 0)
        {
            nodeIndex += mNodeCapacity;
        }

#line 156
        XCORE_ASSERT((nodeIndex >= 0) && (nodeIndex < mNodeCapacity));
        return &mNodes[nodeIndex];
    }

    return NULL;
}

// 0x827F1DF0
#line 164
const Node *PathRecording::GetLastNodeAdded() const
{
    if (mNodeCount > 0)
    {
        return &mNodes[mNodeCurrent];
    }

    return NULL;
}

// 0x827F1E30
#line 175
Node *PathRecording::GetLastNodeAdded()
{
    if (mNodeCount > 0)
    {
        return &mNodes[mNodeCurrent];
    }

    return NULL;
}

/**
    \brief Finds the newest node with an event type.
    \param nodeEventType  The event type.
    \return               The node, or NULL if none has it.
*/
// 0x827F1E70
#line 186
Node *PathRecording::FindLastEventNode(ENodeEventType nodeEventType)
{
    for (int nodeIndex = mNodeCount - 1; nodeIndex >= 0; --nodeIndex)
    {
        const int arrayIndex = NodeIndexToArrayIndex(nodeIndex);

        if (mNodes[arrayIndex].GetEventType() == nodeEventType)
        {
            return &mNodes[arrayIndex];
        }
    }

    return NULL;
}

/**
    \brief Takes the next node of the ring buffer; when full, the oldest node is overwritten.
    \return  The node, now the current one.
*/
// 0x827F1F80
#line 202
Node *PathRecording::NextNode()
{
    if (mNodeCount < mNodeCapacity)
    {
        ++mNodeCount;
        mNodeCurrent = NodeIndexToArrayIndex(mNodeCount - 1);
    }
    else
    {
        // Full: overwrite the oldest node.
        mNodeCurrent = mNodeStart;
        ++mNodeStart;

        if (mNodeStart >= mNodeCapacity)
        {
            mNodeStart = 0;
        }
    }

    return &mNodes[mNodeCurrent];
}

/**
    \brief Adds a copy of a node.
    \param node  The node to copy.
    \return      The added node.
*/
// 0x82811308
#line 227
const Node *PathRecording::AddNode(const Node *node)
{
    Node *addedNode = NextNode();
    addedNode->Set(node);
    return addedNode;
}

/**
    \brief Adds a node made from the skater's physics output.
    \param physOut      The physics output.
    \param isCrouching  Whether the skater is crouching.
    \param nodeType     The type of node.
    \return             The added node.
*/
// 0x8282E328
#line 238
const Node *PathRecording::AddNode(const Sk8::Physics::PhysOut *physOut, bool isCrouching, ENodeType nodeType)
{
    const Node *lastNode = GetLastNodeAdded();
    Node *addedNode = NextNode();
    addedNode->Set(physOut, isCrouching, lastNode, nodeType);
    return addedNode;
}

/**
    \brief Sets (or with NULL clears) the node to add as the end node when the recording is finished.
    \param node  The node to copy, or NULL.
*/
// 0x82811368
#line 250
void PathRecording::AddPotentialEndNode(const Node *node)
{
    if (node != NULL)
    {
        mPotentialEndNode.Set(node);
        mPotentialEndNodeSet = true;
    }
    else
    {
        mPotentialEndNodeSet = false;
    }
}

/**
    \brief Overwrites the last node added.
    \param updatedNode  The node to copy.
    \return             The last node, or NULL if the recording is empty.
*/
// 0x828113D0
#line 267
const Node *PathRecording::UpdateLastNode(const Node *updatedNode)
{
    Node *lastNode = GetLastNodeAdded();

    if (lastNode != NULL)
    {
        lastNode->Set(updatedNode);
    }

    return lastNode;
}

/**
    \brief Draws the recording: its nodes (normal detail only) and the lines between them, in one colour
           inside tricks and another outside.
    \param debugOverlay  The overlay to draw on.
*/
// 0x8281D600
#line 281
void PathRecording::Draw(Sk8::Debug::DebugOverlay &debugOverlay) const
{
    xcore::tRGBA lineColInTrick;
    xcore::tRGBA lineCol;

    if (mRecordingDetail == ePathRecordingDetailNormal)
    {
        // The ring buffer in array order; the oldest node is drawn bigger.
        for (int nodeIndex = 0; nodeIndex < mNodeCount; ++nodeIndex)
        {
            mNodes[nodeIndex].Draw(debugOverlay, nodeIndex, (nodeIndex == mNodeStart) ? 0.15f : 0.05f, xcore::tRGBA(0.5f, 0.5f, 0.5f, 1.0f));
        }

        lineColInTrick = xcore::tRGBA(0.5f, 1.0f, 0.5f, 1.0f);
        lineCol = xcore::tRGBA(1.0f, 0.8f, 0.5f, 1.0f);
    }
    else
    {
        lineColInTrick = xcore::tRGBA::kBlue;
        lineCol = xcore::tRGBA::kBlue;
    }

    bool isInTrick = false;
    const bool useCurvedPathDrawing = (mRecordingDetail == ePathRecordingDetailNormal) && ThePathManager::Get().UseCurvedPathDrawing();

    for (int nodeIndex = 0; nodeIndex < (mNodeCount - 1); ++nodeIndex)
    {
        const int arrayIndex = NodeIndexToArrayIndex(nodeIndex);
        const int nextArrayIndex = NodeIndexToArrayIndex(nodeIndex + 1);
        const Node *node = &mNodes[arrayIndex];

        if (node->GetEventType() == eNodeEventTypeStartTrick)
        {
            isInTrick = true;
        }

        if (node->GetEventType() == eNodeEventTypeEndTrick)
        {
            isInTrick = false;
        }

        if (useCurvedPathDrawing)
        {
            Node::DrawCurve(debugOverlay, node, &mNodes[nextArrayIndex], isInTrick ? lineColInTrick : lineCol);
        }
        else
        {
            Node::DrawLine(debugOverlay, node, &mNodes[nextArrayIndex], isInTrick ? lineColInTrick : lineCol);
        }
    }
}

} // namespace AIPath
} // namespace Sk8
