// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path nodes: setting a node from the physics output or from other nodes (interpolated along the
/// Hermite curve between two nodes, widened, trimmed), trick and trajectory data, saving and debug drawing.

#include "aipathnode.h"

#include "aipathdebug.h"
#include "aipathmanager.h"
#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_scoring.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "rw/math/vpu/detail/quaternion_operation_platform_inline.h"
#include "scaffold/core/math/hermite.h"
#include "score/score2/types/publictypes.h"
#include "score/scoredebug.h"
#include "score/trickpattern.h"
#include "util/xml/attributecollection.h"
#include "util/xml/xmlwriter.h"

#include <string.h>

// The largest value an unsigned integral type holds, as an int (spelled by the Set assert; name and form reconstructed; extendednodedata.cpp has the same definition).
#define MAX_UNSIGNED_VALUE(type) ((1 << (8 * sizeof(type))) - 1)

namespace Sk8 {
namespace AIPath {

// The type of Node::mFrameCountSinceLastNode, the physics frames between two nodes (reconstructed).
typedef unsigned char NodeIntervalTime;

// 0x827FFE88
#line 44
Node::Node()
    : mPos(0.0f, 0.0f, 0.0f)
    , mDirection(0.0f, 0.0f, 0.0f)
    , mExtendedNodeData(NULL)
    , mFrameCountSinceLastNode(0)
    , mNodeWidth(0)
    , mEventType(0)
    , mBitFlags(0)
#line 45
{
}

// 0x8281C958
#line 49
Node::~Node()
{
    SafeFreeExtendedNodeData();
}

/**
    \brief Clears the node: zero position, direction and orientations, no extended data, no event or flags.
*/
// 0x8281C9A8
#line 55
void Node::Reset()
{
    mPos = rw::math::vpu::GetVector3_Zero();
    mDirection = rw::math::vpu::GetVector3_Zero();
    mBoardOrientation = rw::math::vpu::GetQuaternion_Zero();
    mSkaterOrientation = rw::math::vpu::GetQuaternion_Zero();
    SafeFreeExtendedNodeData();
    mFrameCountSinceLastNode = 0;
    mNodeWidth = 0;
    mEventType = 0;
    mBitFlags = 0;
}

/**
    \brief The Hermite matrix of the curve from node1 to node2: the two positions, then the two directions
           scaled to tangents over the frames between the nodes.
    \return  The matrix for Math::Hermite::Evaluate.
*/
// 0x827FFF00
#line 69
rw::math::vpu::Matrix44 Node::GetCurveMatrix(const Node *node1, const Node *node2)
{
    // The directions are distances per frame: over node2's interval they become the tangents.
    const float frameCount = static_cast<float>(node2->GetFrameCountSinceLastNode());
    return rw::math::vpu::Matrix44(node1->GetPosAsVector4(), node2->GetPosAsVector4(), node1->GetDirectionAsVector4() * frameCount, node2->GetDirectionAsVector4() * frameCount);
}

/**
    \brief The position on the curve from node1 to node2.
    \param ratio  How far along the curve (0 at node1, 1 at node2).
*/
// 0x828000C8
#line 85
rw::math::vpu::Vector3 Node::GetInterpolatedPos(const Node *node1, const Node *node2, float ratio)
{
    return Math::Hermite::Evaluate(GetCurveMatrix(node1, node2), rw::math::vpu::VecFloat(ratio));
}

/**
    \brief Gives the node extended data, unless it has some.
*/
// 0x82800150
#line 93
void Node::SafeAllocateExtendedNodeData()
{
    if (mExtendedNodeData == NULL)
    {
        mExtendedNodeData = new (kMemCategory_AI, "AIPath::ExtendedNodeData", EA::Allocator::MEM_PERM) ExtendedNodeData;
    }
}

// 0x8280F670
#line 102
void Node::SafeFreeExtendedNodeData()
{
    if (mExtendedNodeData != NULL)
    {
        delete mExtendedNodeData;
        mExtendedNodeData = NULL;
    }
}

/**
    \brief Copies extended data into the node, or frees the node's when extendedNodeData is NULL.
*/
// 0x8280F6C0
#line 112
void Node::SetExtendedNodeData(const ExtendedNodeData *extendedNodeData)
{
    if (extendedNodeData != NULL)
    {
        SafeAllocateExtendedNodeData();
        *mExtendedNodeData = *extendedNodeData;
    }
    else
    {
        SafeFreeExtendedNodeData();
    }
}

/**
    \brief Copies everything but the frame count from another node.
*/
// 0x8280F748
#line 126
void Node::SetGeneric(const Node *node)
{
    mPos = node->mPos;
    mDirection = node->mDirection;
    mBoardOrientation = node->mBoardOrientation;
    mSkaterOrientation = node->mSkaterOrientation;
    SetExtendedNodeData(node->mExtendedNodeData);
    mNodeWidth = node->mNodeWidth;
    mEventType = node->mEventType;
    mBitFlags = node->mBitFlags;
}

/**
    \brief Copies another node.
*/
// 0x8280F880
#line 142
void Node::Set(const Node *node)
{
    SetGeneric(node);
    mFrameCountSinceLastNode = node->mFrameCountSinceLastNode;
}

/**
    \brief Copies another node, with another frame count.
*/
// 0x8280F8D0
#line 151
void Node::Set(const Node *node, unsigned int frameCountSinceLastNode)
{
    SetGeneric(node);


    XCORE_ASSERT(frameCountSinceLastNode <= MAX_UNSIGNED_VALUE(NodeIntervalTime));
    SetFrameCountSinceLastNode(frameCountSinceLastNode);
}

/**
    \brief Adds the trajectory of the current jump to the node: a node without event becomes an
           incidental-air node; end-trick and wipeout nodes cannot take one.
    \return  Whether the extended data took the trajectory.
*/
// 0x82826720
#line 161
bool Node::AddTrajectoryData(const Sk8::Physics::PhysOut *physOut)
{
    switch (GetEventType())
    {
        case eNodeEventTypeNone:
            SetEventType(eNodeEventTypeIncidentalAir);
            // fall through

        case eNodeEventTypeStartTrick:
        case eNodeEventTypeIncidentalAir:
            return UpdateTrajectoryData(physOut);

        case eNodeEventTypeEndTrick:
        case eNodeEventTypeWipeout:
#line 179
            XCORE_ASSERT_MSG(false, "Can't add trajectory data to end trick or wipeout!");
            break;

        default:
#line 184
            XCORE_ASSERT(0);
            break;
    }

    return false;
}

// 0x8281CAE8
#line 192
bool Node::UpdateTrajectoryData(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT((GetEventType() == eNodeEventTypeStartTrick) || (GetEventType() == eNodeEventTypeIncidentalAir));
    XCORE_ASSERT(mExtendedNodeData);
    return mExtendedNodeData->UpdateTrajectoryData(physOut);
}

// 0x8280F990
#line 201
void Node::SetTrickType(Sk8::Score::ETrickType trickType)
{
    XCORE_ASSERT(GetEventType() == eNodeEventTypeStartTrick);

    XCORE_ASSERT(mExtendedNodeData);
    mExtendedNodeData->SetTrickType(trickType);
}

// 0x82800310
#line 210
Sk8::Score::ETrickType Node::GetTrickType() const
{
    XCORE_ASSERT(GetEventType() == eNodeEventTypeStartTrick);
    XCORE_ASSERT(mExtendedNodeData);
    return mExtendedNodeData->GetTrickType();
}

// 0x8280FA20
#line 219
void Node::SetTrickScorable(Sk8::Score::EScorableID scorableID)
{
    XCORE_ASSERT(GetEventType() == eNodeEventTypeStartTrick);
    XCORE_ASSERT(mExtendedNodeData);
    mExtendedNodeData->SetTrickScorable(scorableID);
}

// 0x8280FAD8
#line 228
void Node::SetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType, float metricValue)
{
    XCORE_ASSERT(GetEventType() == eNodeEventTypeStartTrick);
    XCORE_ASSERT(mExtendedNodeData);
    mExtendedNodeData->SetTrickMetric(trickMetricType, metricValue);
}

// 0x828003B0
#line 237
Sk8::Score::EScorableID Node::GetTrickScorable() const
{
    XCORE_ASSERT(GetEventType() == eNodeEventTypeStartTrick);
    XCORE_ASSERT(mExtendedNodeData);
    return mExtendedNodeData->GetTrickScorable();
}

// 0x82800458
#line 246
float Node::GetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType) const
{
    XCORE_ASSERT(GetEventType() == eNodeEventTypeStartTrick);
    XCORE_ASSERT(mExtendedNodeData);
    return mExtendedNodeData->GetTrickMetric(trickMetricType);
}

/**
    \brief Sets the position to the point on the curve from node1 to node2, and the direction to the curve's
           tangent there (per frame of node2's interval). Near the ends, or without frames, the direction is
           that of the nearer node.
    \param ratio  How far along the curve (0 at node1, 1 at node2).
*/
// 0x8280FB78
#line 255
void Node::SetInterpolatedPosAndDirection(const Node *node1, const Node *node2, float ratio)
{
    XCORE_ASSERT_MSG(!((this == node1) || (this == node2)), "Can't alias result node with inputs");

    const rw::math::vpu::Matrix44 curveMatrix = GetCurveMatrix(node1, node2);
    mPos = Math::Hermite::Evaluate(curveMatrix, rw::math::vpu::VecFloat(ratio));

    if ((ratio > 0.01f) && (ratio < 0.99f) && (node2->GetFrameCountSinceLastNode() != 0))
    {
        // The tangent from two points 0.01 either side: their difference over a ratio of 0.02 (* 50),
        // per frame of the interval.
        const rw::math::vpu::Vector3 previousPos = Math::Hermite::Evaluate(curveMatrix, rw::math::vpu::VecFloat(ratio - 0.01f));
        const rw::math::vpu::Vector3 nextPos = Math::Hermite::Evaluate(curveMatrix, rw::math::vpu::VecFloat(ratio + 0.01f));
        const float node2FrameCountSinceLastNode = static_cast<float>(node2->GetFrameCountSinceLastNode());
#line 286
        XCORE_ASSERT(node2FrameCountSinceLastNode > 0.001f);
        mDirection = (nextPos - previousPos) * ((0.5f / node2FrameCountSinceLastNode) * 100.0f);
    }
    else
    {
        mDirection = (ratio > 0.5f) ? node2->mDirection : node1->mDirection;
    }

#line 307
    XCORE_ASSERT(!IsAnyNaN( GetPos() ));
    XCORE_ASSERT(!IsAnyNaN( GetDirection() ));
}

/**
    \brief The position moved sideways (to the right of the direction, in the XZ plane) by a fraction of
           the node's half width.
    \param widthRatio  The fraction: -1 and 1 are the edges of the node.
    \return            The position; the node position itself when the direction is (nearly) zero.
*/
// 0x828004E8
#line 312
rw::math::vpu::Vector3 Node::GetWidePos(float widthRatio) const
{
    const rw::math::vpu::Vector3 directionVector = GetDirection();
    if (rw::math::vpu::MagnitudeSquared(directionVector) > 0.00001f)
    {
        const rw::math::vpu::Vector3 sideVector = rw::math::vpu::Cross(rw::math::vpu::Normalize(directionVector), rw::math::vpu::GetVector3_YAxis());
        const rw::math::vpu::Vector3 widePos = GetPos() + sideVector * GetHalfWidthInMeters() * widthRatio;
#line 321
        XCORE_ASSERT(!IsAnyNaN( widePos ));
        return widePos;
    }

    return GetPos();
}

/**
    \brief Copies another node, moved sideways by widthRatio of its half width (GetWidePos).
*/
// 0x8280FEF8
#line 330
void Node::SetWide(const Node *node, float widthRatio)
{
    Set(node);
    mPos = node->GetWidePos(widthRatio);
}

// 0x8280FFB8
#line 337
void Node::SetWide(float widthRatio)
{
    mPos = GetWidePos(widthRatio);
}

/**
    \brief The board orientation between two nodes (spherical interpolation).
    \param ratio  How far from node1 to node2.
*/
// 0x82810048
#line 343
rw::math::vpu::Quaternion Node::CalculateBoardOrientationAsQuaternion(const Node *node1, const Node *node2, float ratio)
{
    const rw::math::vpu::Quaternion slerpedQuat = rw::math::vpu::SLerp(node1->GetBoardOrientationAsQuaternion(), node2->GetBoardOrientationAsQuaternion(), rw::math::vpu::VecFloat(ratio));

    XCORE_ASSERT(!IsAnyNaN( slerpedQuat ));
    return slerpedQuat;
}

// 0x82810110
#line 353
rw::math::vpu::Matrix44Affine Node::CalculateBoardOrientationAsMatrix(const Node *node1, const Node *node2, float ratio)
{
    const rw::math::vpu::Matrix44Affine returnMatrix = rw::math::vpu::Matrix44AffineFromQuaternion(CalculateBoardOrientationAsQuaternion(node1, node2, ratio));

    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetX() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetY() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetZ() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetW() ));
    return returnMatrix;
}

/**
    \brief The skater orientation between two nodes (spherical interpolation).
    \param ratio  How far from node1 to node2.
*/
// 0x82810278
#line 366
rw::math::vpu::Quaternion Node::CalculateSkaterOrientationAsQuaternion(const Node *node1, const Node *node2, float ratio)
{
    const rw::math::vpu::Quaternion slerpedQuat = rw::math::vpu::SLerp(node1->GetSkaterOrientationAsQuaternion(), node2->GetSkaterOrientationAsQuaternion(), rw::math::vpu::VecFloat(ratio));

    XCORE_ASSERT(!IsAnyNaN( slerpedQuat ));
    return slerpedQuat;
}

// 0x82810340
#line 376
rw::math::vpu::Matrix44Affine Node::CalculateSkaterOrientationAsMatrix(const Node *node1, const Node *node2, float ratio)
{
    const rw::math::vpu::Matrix44Affine returnMatrix = rw::math::vpu::Matrix44AffineFromQuaternion(CalculateSkaterOrientationAsQuaternion(node1, node2, ratio));

    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetX() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetY() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetZ() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetW() ));
    return returnMatrix;
}

/**
    \brief Copies what cannot be interpolated from a node: the event, the extended data and the flags.
*/
// 0x828104A8
#line 389
void Node::SetNonInterpolatedElements(const Node *node)
{
    mEventType = node->mEventType;
    SetExtendedNodeData(node->mExtendedNodeData);
    mBitFlags = node->mBitFlags;
}

/**
    \brief Sets the node between two nodes: position, direction, orientations and width interpolated, the
           rest from the nearer node, no frame count.
    \param ratio  How far from node1 to node2.
*/
// 0x82810540
#line 399
void Node::SetInterpolated(const Node *node1, const Node *node2, float ratio)
{
    SetInterpolatedPosAndDirection(node1, node2, ratio);
    SetBoardOrientation(CalculateBoardOrientationAsQuaternion(node1, node2, ratio));
    SetSkaterOrientation(CalculateSkaterOrientationAsQuaternion(node1, node2, ratio));

    const int nodeWidthDifference = node2->mNodeWidth - node1->mNodeWidth;
    mNodeWidth = static_cast<unsigned char>(node1->mNodeWidth + static_cast<unsigned char>(static_cast<long long>(nodeWidthDifference * ratio)));

    SetNonInterpolatedElements((ratio < 0.5f) ? node1 : node2);
    mFrameCountSinceLastNode = 0;
}

/**
    \brief Updates the direction with the step to a new node: the step itself when the node has no direction
           yet, else the average of the two.
*/
// 0x82810648
#line 425
void Node::UpdateDirection(const Node *newNode)
{
    const rw::math::vpu::Vector3 directionToNewNode = newNode->GetPos() - GetPos();
    if (rw::math::vpu::IsZero(GetDirection()))
    {
        mDirection = directionToNewNode;
    }
    else
    {
        mDirection = (static_cast<rw::math::vpu::Vector3>(mDirection) + directionToNewNode) * 0.5f;
    }
}

/**
    \brief Takes the player yaw and pitch of the completed trick into a trick-start node (the trick must be
           the one the node started).
*/
// 0x828107F0
#line 446
void Node::UpdateTrickData(const Sk8::Score::Output::TrickData *trickData)
{
    XCORE_ASSERT_MSG(GetEventType() == eNodeEventTypeStartTrick, "Only valid for trick-start nodes");
    XCORE_ASSERT_MSG(GetTrickType() == trickData->GetType(), "Start and End Trick Types don't match!");
    XCORE_ASSERT_MSG(GetTrickScorable() == trickData->GetTrickScorable(), "Start and End Trick Indexes don't match!");

    float metricValue;
    if (trickData->GetFloatMetric(Sk8::Score::eTrickMetricTypePlayerYaw, metricValue))
    {
        SetTrickMetric(Sk8::Score::eTrickMetricTypePlayerYaw, metricValue);
    }
    if (trickData->GetFloatMetric(Sk8::Score::eTrickMetricTypePlayerPitch, metricValue))
    {
        SetTrickMetric(Sk8::Score::eTrickMetricTypePlayerPitch, metricValue);
    }
}

/**
    \brief Sets the node from the physics output of a frame: deck position, the step from the last node as
           direction, board and skater orientations, flags, and the trick started or completed there.
    \param isCrouching  Whether the skater crouches.
    \param lastNode     The previous node of the recording (NULL for the first: zero direction).
    \param nodeType     Unused.
*/
// 0x8282DC10
#line 473
void Node::Set(const Sk8::Physics::PhysOut *physOut, bool isCrouching, const Node *lastNode, ENodeType nodeType)
{
    const Sk8::Physics::PhysOut_Scoring *scoring = physOut->GetScoring();

    mPos = physOut->GetSkateboardReckoning()->GetDeckPosition();
    if (lastNode != NULL)
    {
        mDirection = static_cast<rw::math::vpu::Vector3>(mPos) - lastNode->GetPos();
    }
    else
    {
        mDirection = rw::math::vpu::GetVector3_Zero();
    }

    SetBoardOrientation(physOut->GetSkateboardReckoning()->GetTransform());
    SetSkaterOrientation(physOut->GetSkeleton()->GetSkeletonRootMatrix());
    SetIsBoardFlipped(physOut->GetSkateboardReckoning()->GetIsTransformFlipped());
    SetIsCrouched(isCrouching);

    const Sk8::Score::Output::TrickData *startedTrickData = scoring->GetStartedTrickData();
    const Sk8::Score::Output::TrickData *completedTrickData = scoring->GetCompletedTrickData();
    if (startedTrickData != NULL)
    {
        if (startedTrickData->GetType() == Sk8::Score::eTrickTypeNone)
        {
            char rawTrickName[37];
            startedTrickData->GetName().ToUpperString(rawTrickName);
#line 511
            AIPATH_WARNING(0, "Trick '%s' started as eTrickTypeNone!\n", rawTrickName);
        }

        SetEventType(eNodeEventTypeStartTrick);
        SetTrickType(startedTrickData->GetType());
        SetTrickScorable(startedTrickData->GetTrickScorable());
    }
    else if (completedTrickData != NULL)
    {
        SetEventType(eNodeEventTypeEndTrick);
    }
    else
    {
        SetEventType(eNodeEventTypeNone);
    }

    mFrameCountSinceLastNode = 1;
}

/**
    \brief Sets a node where a path is cut: interpolated between node1 and node2, with the event and extended
           data of the node kept (node1 for a new start node, node2 for a new end node, which also keeps the
           part of node2's frames up to the cut).
    \param ratio      Where the cut lies from node1 to node2.
    \param startNode  Whether the node starts the trimmed path.
*/
// 0x82810940
#line 532
void Node::SetTrimmed(const Node *node1, const Node *node2, float ratio, bool startNode)
{
    SetInterpolated(node1, node2, ratio);
    if (startNode)
    {
        mEventType = node1->mEventType;
        SetExtendedNodeData(node1->mExtendedNodeData);
        mFrameCountSinceLastNode = 0;
    }
    else
    {
        mEventType = node2->mEventType;
        SetExtendedNodeData(node2->mExtendedNodeData);
        SetFrameCountSinceLastNodeFloat(static_cast<float>(node2->GetFrameCountSinceLastNode()) * ratio);
    }
}

/**
    \brief Writes the node as a "Node" XML element: the byte members as attributes, then the vectors,
           orientations, flags and extended data as child elements.
*/
// 0x8281CB80
#line 561
void Node::Save(Sk8::Xml::Writer &xmlWriter) const
{
    Sk8::Xml::AttributeCollection<4> attributeCollection;
    attributeCollection.AddAttribute("mEventType", mEventType);
    attributeCollection.AddAttribute("mFrameCountSinceLastNode", mFrameCountSinceLastNode);
    attributeCollection.AddAttribute("mNodeWidth", mNodeWidth);

    // The PDB names this local scopedXmlElement570: the original declared it through a macro that
    // appends __LINE__.
#line 570
    Sk8::Xml::ScopedElement scopedXmlElement570(xmlWriter, "Node", attributeCollection.GetAttributes(), attributeCollection.GetAttributeCount());
    xmlWriter.WriteElement("mPos", static_cast<rw::math::vpu::Vector3>(mPos));
    xmlWriter.WriteElement("mDirection", static_cast<rw::math::vpu::Vector3>(mDirection));
    xmlWriter.WriteElement("mBoardOrientation", static_cast<rw::math::vpu::Quaternion>(mBoardOrientation));
    xmlWriter.WriteElement("mSkaterOrientation", static_cast<rw::math::vpu::Quaternion>(mSkaterOrientation));
    xmlWriter.WriteSimpleElement("mIsBoardFlipped", IsBoardFlipped());
    xmlWriter.WriteSimpleElement("mIsCrouched", IsCrouched());
    if (mExtendedNodeData != NULL)
    {
        mExtendedNodeData->Save(xmlWriter);
    }
}

/**
    \brief The offset from a node position to where it is drawn: 0.1 up, off the ground.
*/
// 0x827F1B70
#line 588
rw::math::vpu::Vector3 Node::GetDrawDisplacementVector()
{
    return rw::math::vpu::GetVector3_YAxis() * 0.1f;
}

// 0x82800750
#line 599
rw::math::vpu::Vector3 Node::GetDrawPos() const
{
    return static_cast<rw::math::vpu::Vector3>(mPos) + GetDrawDisplacementVector();
}

/**
    \brief Draws the curve from one node to the next as 4 lines (DrawLine between interpolated nodes).
    \return  The number of lines drawn (4).
*/
// 0x8281CE48
#line 609
int Node::DrawCurve(Sk8::Debug::DebugOverlay &debugOverlay, const Node *fromNode, const Node *toNode, xcore::tRGBA col)
{
    enum { kNumCurveLines = 4 };

    Node lastNode;
    lastNode.Set(fromNode);

    float ratio = 1.0f / kNumCurveLines;
    for (int lineIndex = 1; lineIndex < kNumCurveLines; ++lineIndex)
    {
        Node interpolatedNode;
        interpolatedNode.SetInterpolated(fromNode, toNode, ratio);
        DrawLine(debugOverlay, &lastNode, &interpolatedNode, col);
        lastNode.Set(&interpolatedNode);
        ratio += 1.0f / kNumCurveLines;
    }

    DrawLine(debugOverlay, &lastNode, toNode, col);
    return kNumCurveLines;
}

/**
    \brief Draws the stretch from one node to the next: a line between the draw positions, or, when either
           node has a width, its two edges, with the end of each wide node filled in (two triangles).
    \return  The number of shapes drawn.
*/
// 0x82810A00
#line 642
int Node::DrawLine(Sk8::Debug::DebugOverlay &debugOverlay, const Node *fromNode, const Node *toNode, xcore::tRGBA col)
{
    if ((fromNode->GetHalfWidthInCentimeters() == 0) && (toNode->GetHalfWidthInCentimeters() == 0))
    {
        debugOverlay.DrawLine3D(fromNode->GetDrawPos(), toNode->GetDrawPos(), 1, col, 1);
        return 1;
    }

    // Half widths to either side of the directions, in the XZ plane.
    const rw::math::vpu::Vector3 fromNodeDirection = rw::math::vpu::Normalize(fromNode->GetDirection());
    const rw::math::vpu::Vector3 toNodeDirection = rw::math::vpu::Normalize(toNode->GetDirection());
    const rw::math::vpu::Vector3 fromNodeSide = rw::math::vpu::Cross(fromNodeDirection, rw::math::vpu::GetVector3_YAxis()) * fromNode->GetHalfWidthInMeters();
    const rw::math::vpu::Vector3 toNodeSide = rw::math::vpu::Cross(toNodeDirection, rw::math::vpu::GetVector3_YAxis()) * toNode->GetHalfWidthInMeters();

    const rw::math::vpu::Vector3 fromNodeDrawPos = fromNode->GetDrawPos();
    const rw::math::vpu::Vector3 toNodeDrawPos = toNode->GetDrawPos();
    const rw::math::vpu::Vector3 vec1 = fromNodeDrawPos - fromNodeSide;
    const rw::math::vpu::Vector3 vec2 = fromNodeDrawPos + fromNodeSide;
    const rw::math::vpu::Vector3 vec3 = toNodeDrawPos - toNodeSide;
    const rw::math::vpu::Vector3 vec4 = toNodeDrawPos + toNodeSide;
    debugOverlay.DrawLine3D(vec1, vec3, 1, col, 1);
    debugOverlay.DrawLine3D(vec2, vec4, 1, col, 1);
    int drawCount = 2;

    // The fill: nearly transparent wire, faint faces.
    xcore::tRGBA wireColour = col;
    wireColour.Alpha() = 0.01f;
    xcore::tRGBA flatColour = col;
    flatColour.Alpha() = 0.1f;
    if (fromNode->GetHalfWidthInCentimeters() != 0)
    {
        debugOverlay.DrawTriangle(vec1, vec3, vec2, 0.0f, wireColour, flatColour, 1);
        ++drawCount;
    }
    if (toNode->GetHalfWidthInCentimeters() != 0)
    {
        debugOverlay.DrawTriangle(vec2, vec3, vec4, 0.0f, wireColour, flatColour, 1);
        ++drawCount;
    }

    return drawCount;
}

/**
    \brief Draws the node: a sphere (event nodes green for a trick start, red for a trick end), an arrow along
           the direction, with full debug info the orientation axes, and a label (the trick of a trick-start
           node, else with full debug info the frame count). Without full debug info only event nodes, the
           first node (sphere) and every other node (arrow) are drawn.
    \param index       The index of the node in its path.
    \param sphereSize  The radius of the sphere.
    \param color       The colour of a node without trick event.
    \return            The number of shapes drawn.
*/
// 0x82810EC0
#line 703
int Node::Draw(Sk8::Debug::DebugOverlay &debugOverlay, int index, float sphereSize, xcore::tRGBA color) const
{
    int drawCount = 0;
    const bool isFullDebugInfoEnabled = ThePathManager::Get().IsFullDebugInfoEnabled();

    const xcore::tRGBA wireColour = xcore::tRGBA::kBlack;
    xcore::tRGBA flatColour = color;
    if (GetEventType() == eNodeEventTypeStartTrick)
    {
        flatColour = xcore::tRGBA::kGreen;
    }
    else if (GetEventType() == eNodeEventTypeEndTrick)
    {
        flatColour = xcore::tRGBA::kRed;
    }

    const rw::math::vpu::Vector3 drawPos = GetDrawPos();
    if (isFullDebugInfoEnabled || IsEventNode() || (index == 0))
    {
        debugOverlay.DrawSphere(drawPos, sphereSize, wireColour, flatColour, 1);
        drawCount = 1;
    }

    if (isFullDebugInfoEnabled || IsEventNode() || ((index % 2) == 0))
    {
        const rw::math::vpu::Vector3 arrowVector = GetDirection() * 5.0f;
        debugOverlay.DrawArrow(drawPos - arrowVector, drawPos + arrowVector, wireColour, flatColour, 1);
        ++drawCount;
    }

    if (isFullDebugInfoEnabled)
    {
        // The skater axes 1 above the board axes.
        debugOverlay.DrawAxes(GetBoardOrientationAsQuaternion(), drawPos, 0.3f, 1);
        debugOverlay.DrawAxes(GetSkaterOrientationAsQuaternion(), drawPos + rw::math::vpu::GetVector3_YAxis() * 1.0f, 0.3f, 1);
        drawCount += 2;
    }

    if (GetEventType() == eNodeEventTypeStartTrick)
    {
        const Sk8::Score::EScorableID trickScorable = GetTrickScorable();
        const char *trickScorableString = Sk8::Score::GetScorableIDString(trickScorable);
        debugOverlay.DrawText3D(drawPos, 10.0f, flatColour, "(%d) %s (%d=%s) %u", index, Sk8::Score::TrickTypeToString(GetTrickType()), trickScorable, trickScorableString, GetFrameCountSinceLastNode());
        ++drawCount;
    }
    else if (isFullDebugInfoEnabled)
    {
        debugOverlay.DrawText3D(drawPos, 10.0f, xcore::tRGBA::kWhite, "(%d) %u", index, GetFrameCountSinceLastNode());
        ++drawCount;
    }

    return drawCount;
}

} // namespace AIPath
} // namespace Sk8
