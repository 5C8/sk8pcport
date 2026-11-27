// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_PathRecording: the path recording conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_PATHRECORDINGCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_PATHRECORDINGCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace AIPath {

class Node;
class PathRecording;

} // namespace AIPath

namespace Physics {

struct PhysOut;
struct tTrajectory;

/// Conditioner that records a skater's run as an AI path (AIPath::PathRecording, the "high detail" path). The external
/// input starts, stops and resets the recording (StartNewPath, EndPath, InternalReset). While recording, each Update adds a
/// node for the frame, updates the direction of the previous node toward it (re-outputting that node as a correction when
/// it was output at most one frame ago: OutputNodeCorrection), follows the skater's trajectory (UpdateTrajectory) and then
/// either outputs the new node (ShouldOutputNode, OutputNode) or keeps it as a potential end node (OutputPotentialEndNode).
class PhysOutConditioner_PathRecording : public IPhysOutConditioner
{
    Sk8::AIPath::PathRecording *mHighDetailPath;
    Sk8::AIPath::Node *mLastNodeOutput;
    tTrajectory *mLastFramesTrajectory;
    rw::math::vpu::Vector3 mLastFramesTrajectoryOffset;
    unsigned int mFrameCountSinceLastNodeOutput;
    bool mIsRecording;
    bool mHasANodeBeenOutput;
    bool mValidTrajectoryLastFrame;
    bool mExternalResetReceivedDuringRecording;

public:
    PhysOutConditioner_PathRecording(PhysOut *physOut);

    virtual ~PhysOutConditioner_PathRecording();

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();

private:
    void SafeAllocateStructures();

    void InternalReset();

    void UpdateTrajectory();

    void OutputNodeCorrection(const Sk8::AIPath::Node *oldNode);

    void OutputNode(const Sk8::AIPath::Node *newNode);

    void OutputPotentialEndNode(const Sk8::AIPath::Node *newNode);

    void UpdateLastNode(Sk8::AIPath::Node *lastNode, const Sk8::AIPath::Node *newNode);

    void StartNewPath();

    void EndPath();

    bool ShouldOutputNode(Sk8::AIPath::Node *lastNode, const Sk8::AIPath::Node *newNode);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_PATHRECORDINGCONDITIONER_H
