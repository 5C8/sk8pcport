// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A recorded AI path: a ring buffer of path nodes captured from a skater's physics output.

#ifndef AI_AIPATHS_AIPATHRECORDING_H
#define AI_AIPATHS_AIPATHRECORDING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathnode.h"
#include "singletons/theaiskatermanager.h"
namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace Physics {

struct PhysOut;

} // namespace Physics

namespace AIPath {

/// Ring buffer of the nodes of an AI path being recorded (oldest at mNodeStart, mNodeCount in use),
/// plus a potential end node.
class PathRecording
{
    Node *mNodes;
    Node mPotentialEndNode;
    int mNodeCount;
    int mNodeStart;
    int mNodeCurrent;
    int mNodeCapacity;
    bool mPotentialEndNodeSet;
    EPathRecordingDetail mRecordingDetail;

public:
    PathRecording(int nodeCount, EPathRecordingDetail recordingDetail);

    ~PathRecording();

    void Reset();

    void TrimStrayNodes();

    const Node *GetPreviousNodeByOffset(int offset) const;

    Node *GetLastNodeAdded();

    const Node *GetLastNodeAdded() const;

    Node *FindLastEventNode(ENodeEventType nodeEventType);

    const Node *AddNode(const Sk8::Physics::PhysOut *physOut, bool isCrouching, ENodeType nodeType);

    const Node *AddNode(const Node *node);

    void AddPotentialEndNode(const Node *node);

    const Node *UpdateLastNode(const Node *updatedNode);

    void Draw(Sk8::Debug::DebugOverlay &debugOverlay) const;

    // 0x827F1BC8
    int GetNodeCount() const
    {
        return mNodeCount;
    }

    // 0x827F1C90
    const Node *GetNode(int index) const
    {
        return &mNodes[NodeIndexToArrayIndex(index)];
    }

private:
    Node *NextNode();

    // 0x827F1BD8
    // (#line: the original header has this body on line 84; its assert reports line 85.)
    int NodeIndexToArrayIndex(int index) const
#line 84
    {
        XCORE_ASSERT((index >= 0) && (index < mNodeCount));
        return (mNodeStart + index) % mNodeCapacity;
    }
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHRECORDING_H
