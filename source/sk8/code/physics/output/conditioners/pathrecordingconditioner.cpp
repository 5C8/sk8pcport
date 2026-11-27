// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_PathRecording: records a skater's run as an AI path and outputs its nodes in the physics output.

#include "pathrecordingconditioner.h"

#include "ai/aipaths/aipathdebug.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/aipaths/aipathrecording.h"
#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_pathrecording.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/math/mathstd.h"
#include "physics/output/conditioners/externaldata.h"

/// Largest squared distance (m^2, i.e. 2 cm) between a recorded frame and the straight interpolation between two
/// output nodes before the frame's node must be output.
#define PATHRECORDING_MAX_POS_ERROR_SQUARED 0.0004f

/// Largest angle (radians, 5 degrees) between a recorded frame's board or skater orientation and the interpolated
/// one before the frame's node must be output.
#define PATHRECORDING_MAX_ORIENTATION_ERROR 0.08726646f

namespace Sk8 {
namespace Physics {

/// Frames after which a node is output even when the path between could be interpolated.
enum { kMaxFramesBetweenOutputNodes = 128 };

/**
  \brief Constructs the conditioner; the recording structures are allocated when a recording starts.
  \param physOut  The physics output the conditioner writes.
*/
// 0x82D5E5B8
#line 36
PhysOutConditioner_PathRecording::PhysOutConditioner_PathRecording(PhysOut *physOut)
    : IPhysOutConditioner(physOut), mHighDetailPath(NULL), mLastNodeOutput(NULL), mLastFramesTrajectory(NULL), mLastFramesTrajectoryOffset(rw::math::vpu::GetVector3_Zero()), mFrameCountSinceLastNodeOutput(0), mIsRecording(false), mHasANodeBeenOutput(false), mValidTrajectoryLastFrame(false), mExternalResetReceivedDuringRecording(false)
{
    Reset();
}

/**
  \brief Deletes the recorded path, the last output node and the last frame's trajectory.
*/
// 0x82D5A9E8
#line 43
PhysOutConditioner_PathRecording::~PhysOutConditioner_PathRecording()
{
    delete mHighDetailPath; mHighDetailPath = NULL;
    delete mLastNodeOutput; mLastNodeOutput = NULL;
    delete mLastFramesTrajectory; mLastFramesTrajectory = NULL;
}

/**
  \brief Allocates the recorded path, the last output node and the last frame's trajectory where not done yet.
*/
// 0x82D5AA88
#line 53
void PhysOutConditioner_PathRecording::SafeAllocateStructures()
{
    if (mHighDetailPath == NULL)
    {
        mHighDetailPath = new (kMemCategory_AI, "AIPath::PathRecording", EA::Allocator::MEM_PERM) Sk8::AIPath::PathRecording(128, Sk8::AIPath::ePathRecordingDetailHigh);
    }

    if (mLastNodeOutput == NULL)
    {
        mLastNodeOutput = new (kMemCategory_AI, "AIPath::Node", EA::Allocator::MEM_PERM) Sk8::AIPath::Node;
    }

    if (mLastFramesTrajectory == NULL)
    {
        mLastFramesTrajectory = new (kMemCategory_AI, "Physics::tTrajectory", EA::Allocator::MEM_PERM) tTrajectory;
    }
}

/**
  \brief External reset of the conditioner: only noted (and warned about) while a path is being recorded; the
         recording itself is reset through the external input (InternalReset).
*/
// 0x82D5ABE8
#line 74
void PhysOutConditioner_PathRecording::Reset()
{
    // A reset in the middle of a recording would cut the path; the recording carries on and the reset is
    // remembered for this frame.

    if (mIsRecording)
    {
        mExternalResetReceivedDuringRecording = true;
        AIPATH_WARNING(0, "PhysOutConditioner_PathRecording::Reset() in recorded path!\n");
    }
}

/**
  \brief Outputs an updated version of the last output node (its direction changed with the next node).
  \param oldNode  The node as it is now in the recorded path.
*/
// 0x82D55EA8
#line 88
void PhysOutConditioner_PathRecording::OutputNodeCorrection(const Sk8::AIPath::Node *oldNode)
{
    XCORE_ASSERT(mLastNodeOutput != 0);

    mLastNodeOutput->Set(oldNode, mLastNodeOutput->GetFrameCountSinceLastNode());
    GetPhysOut()->GetPathRecording()->mUpdateNodeEvent.Set(mLastNodeOutput);
}

/**
  \brief Outputs a new node of the path and restarts the frame count to the next one.
  \param newNode  The node to output.
*/
// 0x82D55F50
#line 97
void PhysOutConditioner_PathRecording::OutputNode(const Sk8::AIPath::Node *newNode)
{
    XCORE_ASSERT(mLastNodeOutput != 0);

    mLastNodeOutput->Set(newNode, mFrameCountSinceLastNodeOutput);
    GetPhysOut()->GetPathRecording()->mNewNodeEvent.Set(mLastNodeOutput);

    mHasANodeBeenOutput = true;
    mFrameCountSinceLastNodeOutput = 0;
}

/**
  \brief Outputs the frame's node as the end node the path would have if the recording stopped now.
  \param newNode  The frame's node.
*/
// 0x82D56000
#line 109
void PhysOutConditioner_PathRecording::OutputPotentialEndNode(const Sk8::AIPath::Node *newNode)
{
    Sk8::AIPath::Node potentialEndNode;
    potentialEndNode.Set(newNode, mFrameCountSinceLastNodeOutput);
    GetPhysOut()->GetPathRecording()->mPotentialEndNodeEvent.Set(&potentialEndNode);
}

/**
  \brief Points the previous node of the recorded path at the new one.
  \param lastNode  The previous node (NULL for the first node of a path).
  \param newNode   The node just added.
*/
// 0x82D56090
#line 117
void PhysOutConditioner_PathRecording::UpdateLastNode(Sk8::AIPath::Node *lastNode, const Sk8::AIPath::Node *newNode)
{
    if (lastNode != NULL)
    {
        lastNode->UpdateDirection(newNode);

        // The previous node was output at most a frame ago (it is the last output node): output it again with its
        // new direction.
        if (mFrameCountSinceLastNodeOutput <= 1)
        {
            OutputNodeCorrection(lastNode);
        }
    }
}

/**
  \brief Empties the recorded path and forgets the output nodes and the last trajectory.
*/
// 0x82D56108
#line 135
void PhysOutConditioner_PathRecording::InternalReset()
{
    if (mHighDetailPath != NULL)
    {
        mHighDetailPath->Reset();
    }

    mFrameCountSinceLastNodeOutput = 0;
    mHasANodeBeenOutput = false;
    mValidTrajectoryLastFrame = false;
}

/**
  \brief Starts recording a new path.
*/
// 0x82D56168
#line 148
void PhysOutConditioner_PathRecording::StartNewPath()
{
    InternalReset();
    mIsRecording = true;
}

/**
  \brief Stops recording.
*/
// 0x82D561D0
#line 155
void PhysOutConditioner_PathRecording::EndPath()
{
    mIsRecording = false;
}

/**
  \brief Follows the skater's air trajectory: flags a new trajectory in the physics output when it differs from the
         last frame's, and keeps it for the next frame.
*/
// 0x82D5ACA0
#line 161
void PhysOutConditioner_PathRecording::UpdateTrajectory()
{
    GetPhysOut()->GetPathRecording()->mHasNewTrajectory = false;

    if (GetPhysOut()->GetAir()->GetIsTrajValid())
    {
        const tTrajectory &trajectory = GetPhysOut()->GetAir()->GetTrajectoryStruct();
        const rw::math::vpu::Vector3 &trajectoryOffset = GetPhysOut()->GetAir()->GetTrajectoryOffset();

        if (mValidTrajectoryLastFrame)
        {
            if (!Sk8::AIPath::ExtendedNodeData::AreTrajectoriesEqual(*mLastFramesTrajectory, mLastFramesTrajectoryOffset, trajectory, trajectoryOffset))
            {
                GetPhysOut()->GetPathRecording()->mHasNewTrajectory = true;
            }
        }
        else
        {
            GetPhysOut()->GetPathRecording()->mHasNewTrajectory = true;
        }

        mValidTrajectoryLastFrame = true;
        *mLastFramesTrajectory = trajectory;
        mLastFramesTrajectoryOffset = trajectoryOffset;
    }
    else
    {
        mValidTrajectoryLastFrame = false;
    }
}

/**
  \brief Whether the frame's node must be output, or the path since the last output node is still a straight
         interpolation between that node and this one.
  \param lastNode  The previous node of the recorded path.
  \param newNode   The node just added.
  \return          True to output the node: the first node, an event node, a change of board flip or crouch, a new
                   trajectory, too many frames since the last output node, or a recorded frame since then that the
                   interpolation misses (position or board/skater orientation).
*/
// 0x82D5E6B0
#line 196
bool PhysOutConditioner_PathRecording::ShouldOutputNode(Sk8::AIPath::Node *lastNode, const Sk8::AIPath::Node *newNode)
{
    // A node that changes something the path keeps per node is always output: the first node of the path, an
    // event node (trick start/end, ...), or a change of board flip or crouch.







    if (!mHasANodeBeenOutput || newNode->IsEventNode() || (lastNode->IsBoardFlipped() != newNode->IsBoardFlipped()) || (lastNode->IsCrouched() != newNode->IsCrouched()))
    {
        return true;
    }

    if (GetPhysOut()->GetPathRecording()->HasNewTrajectory())
    {
        return true;
    }

    // A node holds the frames since the previous one in an unsigned char; output one at least every
    // kMaxFramesBetweenOutputNodes frames.





    if (mFrameCountSinceLastNodeOutput >= kMaxFramesBetweenOutputNodes)
    {

        return true;
    }

    // Check every frame recorded since the last output node against the interpolation between that node and
    // the frame's node.
    Sk8::AIPath::Node newOutputNode;
    newOutputNode.Set(newNode, mFrameCountSinceLastNodeOutput);




    const float ratioStep = 1.0f / mFrameCountSinceLastNodeOutput;
    float ratio = ratioStep;

    for (unsigned int frame = 1; frame < mFrameCountSinceLastNodeOutput; ++frame)
    {
        // The recorded frame that many frames after the last output node.

        const Sk8::AIPath::Node *detailNode = mHighDetailPath->GetPreviousNodeByOffset(mFrameCountSinceLastNodeOutput - frame);
        XCORE_ASSERT(detailNode);

        // Position: the recorded one against the interpolated one.

        XCORE_ASSERT((ratio > 0.0f) && (ratio < 1.0f));
        const rw::math::vpu::Vector3 interpolatedNodePos = Sk8::AIPath::Node::GetInterpolatedPos(mLastNodeOutput, &newOutputNode, ratio);



        const rw::math::vpu::Vector3 posError = interpolatedNodePos - detailNode->GetPos();
        const float posErrorSquared = rw::math::vpu::MagnitudeSquared(posError);

        if (posErrorSquared > PATHRECORDING_MAX_POS_ERROR_SQUARED)
        {
            return true;
        }

        // Board orientation: the angle between the recorded and the interpolated board forward axes.

        const rw::math::vpu::Matrix44Affine interpolatedBoardMatrix = Sk8::AIPath::Node::CalculateBoardOrientationAsMatrix(mLastNodeOutput, &newOutputNode, ratio);
        const rw::math::vpu::Matrix44Affine detailedBoardMatrix = detailNode->GetBoardOrientationAsMatrix();

        const float boardAngle = Math::AngleBetweenVectors(interpolatedBoardMatrix.zAxis, detailedBoardMatrix.zAxis);
        XCORE_ASSERT((boardAngle >= 0.0f) && (boardAngle <= Math::PI));

        if (boardAngle > PATHRECORDING_MAX_ORIENTATION_ERROR)
        {
            return true;
        }

        // Skater orientation, likewise.

        const rw::math::vpu::Matrix44Affine interpolatedSkaterMatrix = Sk8::AIPath::Node::CalculateSkaterOrientationAsMatrix(mLastNodeOutput, &newOutputNode, ratio);
        const rw::math::vpu::Matrix44Affine detailedSkaterMatrix = detailNode->GetSkaterOrientationAsMatrix();

        const float skaterAngle = Math::AngleBetweenVectors(interpolatedSkaterMatrix.zAxis, detailedSkaterMatrix.zAxis);
        XCORE_ASSERT((skaterAngle >= 0.0f) && (skaterAngle <= Math::PI));

        if (skaterAngle > PATHRECORDING_MAX_ORIENTATION_ERROR)
        {
            return true;
        }

        ratio += ratioStep;
    }

    return false;
}

/**
  \brief Starts, stops or resets the recording from the external input, then records the frame's node and outputs it
         (or keeps it as the potential end node) while recording.
  \param externalInput  The frame's external input (path recording and crouch flags).
*/
// 0x82D5EA10
#line 297
void PhysOutConditioner_PathRecording::Update(const PhysOutConditionerExternalInput &externalInput)
{
    mExternalResetReceivedDuringRecording = false;

    if (!mIsRecording && externalInput.mIsRecordingAIPath)
    {
        StartNewPath();
    }
    else if (mIsRecording && !externalInput.mIsRecordingAIPath)
    {
        EndPath();
    }
    else if (externalInput.mResetPathRecording)
    {
        InternalReset();
    }

    if (mIsRecording)
    {
        SafeAllocateStructures();

        Sk8::AIPath::Node *lastNode = mHighDetailPath->GetLastNodeAdded();
        const Sk8::AIPath::Node *newNode = mHighDetailPath->AddNode(GetPhysOut(), externalInput.mIsCrouching, Sk8::AIPath::eNodeTypeNormal);

        UpdateLastNode(lastNode, newNode);
        UpdateTrajectory();

        if (ShouldOutputNode(lastNode, newNode))
        {
            OutputNode(newNode);
        }
        else
        {
            OutputPotentialEndNode(newNode);
        }

        ++mFrameCountSinceLastNodeOutput;

        if (Sk8::AIPath::ThePathManager::Get().IsPathDrawingEnabled())
        {
            mHighDetailPath->Draw(SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get());
        }
    }
}

} // namespace Physics
} // namespace Sk8
