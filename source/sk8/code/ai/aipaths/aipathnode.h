// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path nodes: the skater state recorded at each point of an AI path.

#ifndef AI_AIPATHS_AIPATHNODE_H
#define AI_AIPATHS_AIPATHNODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "extendednodedata.h"
#include "main/sk8units.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "score/score2/types/toolkit.h"
namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {
namespace Output {

class TrickData;

} // namespace Output
} // namespace Score

namespace AIPath {

/// One node of a recorded AI path (40 bytes): the position, the direction (the distance moved in one
/// physics frame), the packed board and skater orientations, the frames since the previous node,
/// the half width, the event that happens there (trick start or end, wipeout, incidental air) and
/// flags. Event nodes that start a jump own an ExtendedNodeData (trajectory and trick). Not
/// copyable: nodes are copied with Set.
class Node
{
    CompressedPositionVector mPos;
    CompressedPositionVector mDirection;
    CompressedQuaternion mBoardOrientation;
    CompressedQuaternion mSkaterOrientation;
    ExtendedNodeData *mExtendedNodeData;
    unsigned char mFrameCountSinceLastNode;
    unsigned char mNodeWidth;
    unsigned char mEventType;
    unsigned char mBitFlags;

    // PathPreProcessor::FindSegmentIntersections samples the node curves (GetCurveMatrix); XmlReader
    // writes the parsed fields directly (plain byte stores in the binary, no setter asserts).
    friend class PathPreProcessor;
    friend class XmlReader;

public:
    Node();

    ~Node();

    void Reset();

    void Set(const Node *node);

    void Set(const Node *node, unsigned int frameCountSinceLastNode);

    void Set(const Sk8::Physics::PhysOut *physOut, bool isCrouching, const Node *lastNode, ENodeType nodeType);

    void SetInterpolated(const Node *node1, const Node *node2, float ratio);

    void SetWide(const Node *node, float widthRatio);

    void SetWide(float widthRatio);

    rw::math::vpu::Vector3 GetWidePos(float widthRatio) const;

    bool AddTrajectoryData(const Sk8::Physics::PhysOut *physOut);

    bool UpdateTrajectoryData(const Sk8::Physics::PhysOut *physOut);

    static rw::math::vpu::Vector3 GetInterpolatedPos(const Node *node1, const Node *node2, float ratio);

    static rw::math::vpu::Quaternion CalculateBoardOrientationAsQuaternion(const Node *node1, const Node *node2, float ratio);

    static rw::math::vpu::Matrix44Affine CalculateBoardOrientationAsMatrix(const Node *node1, const Node *node2, float ratio);

    static rw::math::vpu::Quaternion CalculateSkaterOrientationAsQuaternion(const Node *node1, const Node *node2, float ratio);

    static rw::math::vpu::Matrix44Affine CalculateSkaterOrientationAsMatrix(const Node *node1, const Node *node2, float ratio);

    Sk8::Score::ETrickType GetTrickType() const;

    Sk8::Score::EScorableID GetTrickScorable() const;

    float GetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType) const;

    ENodeEventType GetEventType() const;

    void SetEventType(ENodeEventType eventType);

    bool IsEventNode() const;

    rw::math::vpu::Vector3 GetPos() const;

    rw::math::vpu::Vector4 GetPosAsVector4() const;

    rw::math::vpu::Vector3 GetDirection() const;

    rw::math::vpu::Vector4 GetDirectionAsVector4() const;

    rw::math::vpu::Vector3 GetVelocity() const;

    rw::math::vpu::Quaternion GetBoardOrientationAsQuaternion() const;

    rw::math::vpu::Matrix44Affine GetBoardOrientationAsMatrix() const;

    rw::math::vpu::Matrix44Affine GetEffectiveBoardOrientationAsMatrix() const;

    rw::math::vpu::Matrix44Affine GetMatrix() const;

    rw::math::vpu::Quaternion GetSkaterOrientationAsQuaternion() const;

    rw::math::vpu::Matrix44Affine GetSkaterOrientationAsMatrix() const;

    unsigned int GetFrameCountSinceLastNode() const;

    void SetFrameCountSinceLastNode(unsigned int frameCount);

    void SetFrameCountSinceLastNodeFloat(float frameCount);

    bool IsBoardFlipped() const;

    bool IsCrouched() const;

    Sk8::Physics::tTrajectory GetTrajectory() const;

    rw::math::vpu::Vector3 GetTrajectoryOffset() const;

    bool HasValidTrajectory() const;

    bool ContainsThisTrajectory(const Sk8::Physics::tTrajectory &trajectory, const rw::math::vpu::Vector3 &trajectoryOffset) const;

    unsigned char GetHalfWidthInCentimeters() const;

    void SetHalfWidthInCentimeters(unsigned char newNodeHalfWidth);

    float GetHalfWidthInMeters() const;

    bool HasExtendedNodeData() const;

    void UpdateDirection(const Node *newNode);

    void UpdateTrickData(const Sk8::Score::Output::TrickData *trickData);

    void SetTrimmed(const Node *node1, const Node *node2, float ratio, bool startNode);

    void Save(Sk8::Xml::Writer &xmlWriter) const;

    static rw::math::vpu::Vector3 GetDrawDisplacementVector();

    rw::math::vpu::Vector3 GetDrawPos() const;

    static int DrawCurve(Sk8::Debug::DebugOverlay &debugOverlay, const Node *fromNode, const Node *toNode, xcore::tRGBA col);

    static int DrawLine(Sk8::Debug::DebugOverlay &debugOverlay, const Node *fromNode, const Node *toNode, xcore::tRGBA col);

    int Draw(Sk8::Debug::DebugOverlay &debugOverlay, int index, float sphereSize, xcore::tRGBA color) const;

private:
    // Declared, never defined: nodes are not copied by value.
    Node(const Node &node);

    Node &operator=(const Node &node);

    void SafeAllocateExtendedNodeData();

    void SafeFreeExtendedNodeData();

    void SetExtendedNodeData(const ExtendedNodeData *extendedNodeData);

    void SetTrickType(Sk8::Score::ETrickType trickType);

    void SetTrickScorable(Sk8::Score::EScorableID scorableID);

    void SetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType, float metricValue);

    void SetGeneric(const Node *node);

    void SetInterpolatedPosAndDirection(const Node *node1, const Node *node2, float ratio);

    void SetNonInterpolatedElements(const Node *node);

    void SetBoardOrientation(const rw::math::vpu::Quaternion &boardOrientation);

    void SetBoardOrientation(const rw::math::vpu::Matrix44Affine &boardOrientation);

    void SetSkaterOrientation(const rw::math::vpu::Quaternion &skaterOrientation);

    void SetSkaterOrientation(const rw::math::vpu::Matrix44Affine &skaterOrientation);

    void SetIsBoardFlipped(bool newVal);

    void SetIsCrouched(bool newVal);

    bool IsBitFlagSet(ENodeBitFlags bitFlag) const;

    void SetBitFlag(ENodeBitFlags bitFlag, bool newVal);

    static rw::math::vpu::Matrix44 GetCurveMatrix(const Node *node1, const Node *node2);
};

// The inline members are defined below the class, in the original header's order; the ones that
// assert sit on its lines (#line), since the asserts report them.

// Asserts that the quaternion quat is of unit length (within 0.01); the message is
// "<name> must be of unit length (x, y, z, w)".
#define AIPATH_NODE_ASSERT_UNIT_LENGTH(quat, name) \
    XCORE_ASSERT_MSG(rw::math::vpu::Abs(rw::math::vpu::Magnitude(quat) - rw::math::vpu::GetVecFloat_One()) < rw::math::vpu::VecFloat(0.01f), \
                     name " must be of unit length (%0.5f, %0.5f, %0.5f, %0.5f)", \
                     static_cast<float>((quat).GetX()), static_cast<float>((quat).GetY()), \
                     static_cast<float>((quat).GetZ()), static_cast<float>((quat).GetW()))

// 0x827ECDE0
inline ENodeEventType Node::GetEventType() const
{
    return static_cast<ENodeEventType>(mEventType);
}

/// Sets the event of the node. Start-trick and incidental-air nodes keep a trajectory and a trick,
/// so they get extended data; other nodes free theirs.
// 0x8281B658
#line 202
inline void Node::SetEventType(ENodeEventType eventType)
{
    mEventType = static_cast<unsigned char>(eventType);
    XCORE_ASSERT(GetEventType() == eventType);

    if ((GetEventType() == eNodeEventTypeStartTrick) || (GetEventType() == eNodeEventTypeIncidentalAir))
    {
        SafeAllocateExtendedNodeData();
    }
    else
    {
        SafeFreeExtendedNodeData();
    }
}

// 0x82D55D00
inline bool Node::IsEventNode() const
{
    return GetEventType() != eNodeEventTypeNone;
}

// 0x827FE360
#line 222
inline rw::math::vpu::Vector3 Node::GetPos() const
{
    const rw::math::vpu::Vector3 returnVector = mPos;
    XCORE_ASSERT(!IsAnyNaN( returnVector ));
    return returnVector;
}

// 0x827FE3F8
#line 230
inline rw::math::vpu::Vector4 Node::GetPosAsVector4() const
{
    const rw::math::vpu::Vector4 returnVector = mPos;
    XCORE_ASSERT(!IsAnyNaN( returnVector ));
    return returnVector;
}

// 0x827FE488
#line 238
inline rw::math::vpu::Vector3 Node::GetDirection() const
{
    const rw::math::vpu::Vector3 returnVector = mDirection;
    XCORE_ASSERT(!IsAnyNaN( returnVector ));
    return returnVector;
}

// 0x827FE528
#line 246
inline rw::math::vpu::Vector4 Node::GetDirectionAsVector4() const
{
    // w is 0, as for every CompressedPositionVector converted to a Vector4.
    const rw::math::vpu::Vector4 returnVector = mDirection;
    XCORE_ASSERT(!IsAnyNaN( returnVector ));
    return returnVector;
}

/// The velocity: the direction is the distance moved in one physics frame.
// 0x827FE5C0
#line 254
inline rw::math::vpu::Vector3 Node::GetVelocity() const
{
    const rw::math::vpu::Vector3 returnVector = GetDirection() * kfUpdateHz;
    XCORE_ASSERT(!IsAnyNaN( returnVector ));
    return returnVector;
}

// 0x8280B408
#line 262
inline rw::math::vpu::Quaternion Node::GetBoardOrientationAsQuaternion() const
{
    const rw::math::vpu::Quaternion returnQuat = mBoardOrientation;

    // Unpacking each byte loses precision; the quaternion must still be of unit length.
    AIPATH_NODE_ASSERT_UNIT_LENGTH(returnQuat, "GetBoardOrientationAsQuaternion");
    XCORE_ASSERT(!IsAnyNaN( returnQuat ));
    return returnQuat;
}

// 0x8280B5E8
#line 273
inline rw::math::vpu::Matrix44Affine Node::GetBoardOrientationAsMatrix() const
{
    const rw::math::vpu::Matrix44Affine returnMatrix = rw::math::vpu::Matrix44AffineFromQuaternion(GetBoardOrientationAsQuaternion());

    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetX() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetY() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetZ() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetW() ));
    return returnMatrix;
}

/// The board orientation as the board lies: a flipped board is turned half round about its y axis.
// 0x8280B760
#line 285
inline rw::math::vpu::Matrix44Affine Node::GetEffectiveBoardOrientationAsMatrix() const
{
    rw::math::vpu::Matrix44Affine effectiveBoardOrientation = GetBoardOrientationAsMatrix();

    // Turning half round about y negates the x and z axes.
    if (IsBoardFlipped())
    {
        effectiveBoardOrientation.SetX(-effectiveBoardOrientation.GetX());
        effectiveBoardOrientation.SetZ(-effectiveBoardOrientation.GetZ());
    }
    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetX() ));
    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetY() ));
    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetZ() ));
    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetW() ));
    return effectiveBoardOrientation;
}

/// The effective board orientation, translated to the node position.
// 0x8280B910
#line 304
inline rw::math::vpu::Matrix44Affine Node::GetMatrix() const
{
    rw::math::vpu::Matrix44Affine effectiveBoardOrientation = GetEffectiveBoardOrientationAsMatrix();

    // Placed at the node.
    effectiveBoardOrientation.SetW(GetPos());

    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetX() ));
    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetY() ));
    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetZ() ));
    XCORE_ASSERT(!IsAnyNaN( effectiveBoardOrientation.GetW() ));
    return effectiveBoardOrientation;
}

// 0x8280BA98
#line 320
inline rw::math::vpu::Quaternion Node::GetSkaterOrientationAsQuaternion() const
{
    const rw::math::vpu::Quaternion returnQuat = mSkaterOrientation;

    // Unpacking each byte loses precision; the quaternion must still be of unit length.
    AIPATH_NODE_ASSERT_UNIT_LENGTH(returnQuat, "GetSkaterOrientationAsQuaternion");

    XCORE_ASSERT(!IsAnyNaN( returnQuat ));
    return returnQuat;
}

// 0x8280BC78
#line 332
inline rw::math::vpu::Matrix44Affine Node::GetSkaterOrientationAsMatrix() const
{
    const rw::math::vpu::Matrix44Affine returnMatrix = rw::math::vpu::Matrix44AffineFromQuaternion(GetSkaterOrientationAsQuaternion());

    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetX() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetY() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetZ() ));
    XCORE_ASSERT(!IsAnyNaN( returnMatrix.GetW() ));
    return returnMatrix;
}

/// Packs and stores the board orientation; both the given and the stored quaternion must be of unit
/// length.
// 0x8280BDF0
#line 344
inline void Node::SetBoardOrientation(const rw::math::vpu::Quaternion &boardOrientation)
{
    // The binary's message names GetSkaterOrientationAsQuaternion here.
    AIPATH_NODE_ASSERT_UNIT_LENGTH(boardOrientation, "GetSkaterOrientationAsQuaternion");

    mBoardOrientation = boardOrientation;

    // Packing each component into a byte loses precision: the stored quaternion must still be of
    // unit length.
    const rw::math::vpu::Quaternion returnQuat = mBoardOrientation;

    AIPATH_NODE_ASSERT_UNIT_LENGTH(returnQuat, "SetBoardOrientation");
}

// 0x8280C0C0
inline void Node::SetBoardOrientation(const rw::math::vpu::Matrix44Affine &boardOrientation)
{
    SetBoardOrientation(rw::math::vpu::QuaternionFromMatrix44Affine(boardOrientation, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT)));
}

/// Packs and stores the skater orientation, as SetBoardOrientation.
// 0x8280C130
#line 364
inline void Node::SetSkaterOrientation(const rw::math::vpu::Quaternion &skaterOrientation)
{
    // The binary's message names GetSkaterOrientationAsQuaternion here too.
    AIPATH_NODE_ASSERT_UNIT_LENGTH(skaterOrientation, "GetSkaterOrientationAsQuaternion");

    mSkaterOrientation = skaterOrientation;

    // Packing each component into a byte loses precision: the stored quaternion must still be of
    // unit length.
    const rw::math::vpu::Quaternion returnQuat = mSkaterOrientation;

    AIPATH_NODE_ASSERT_UNIT_LENGTH(returnQuat, "SetSkaterOrientation");
}

// 0x8280C400
inline void Node::SetSkaterOrientation(const rw::math::vpu::Matrix44Affine &skaterOrientation)
{
    SetSkaterOrientation(rw::math::vpu::QuaternionFromMatrix44Affine(skaterOrientation, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT)));
}

// 0x827ECDF0
inline unsigned int Node::GetFrameCountSinceLastNode() const
{
    return mFrameCountSinceLastNode;
}

/// Sets the frame count from a fractional one, rounded to the nearest frame.
// 0x827FE698
#line 389
inline void Node::SetFrameCountSinceLastNodeFloat(float frameCount)
{
    XCORE_ASSERT(frameCount > -0.0001f);
    const unsigned int roundedFrameCount = static_cast<unsigned int>(frameCount + 0.5f);
    SetFrameCountSinceLastNode(roundedFrameCount);
}

/// Sets the number of physics frames since the previous node (stored in a byte).
// 0x827ECE00
#line 396
inline void Node::SetFrameCountSinceLastNode(unsigned int frameCount)
{
    XCORE_ASSERT(frameCount < 255);
    mFrameCountSinceLastNode = static_cast<unsigned char>(frameCount);
    XCORE_ASSERT(GetFrameCountSinceLastNode() == frameCount);
}

// 0x827ECE90
inline unsigned char Node::GetHalfWidthInCentimeters() const
{
    return mNodeWidth;
}

// 0x827ECEA0
inline void Node::SetHalfWidthInCentimeters(unsigned char newNodeHalfWidth)
{
    mNodeWidth = newNodeHalfWidth;
}

// 0x827ECEB0
inline float Node::GetHalfWidthInMeters() const
{
    return static_cast<float>(mNodeWidth) * 0.01f;
}

/// The trajectory of the jump that starts at this node (start-trick and incidental-air nodes only).
// 0x8280C470
#line 419
inline Sk8::Physics::tTrajectory Node::GetTrajectory() const
{
    XCORE_ASSERT((GetEventType() == eNodeEventTypeStartTrick) || (GetEventType() == eNodeEventTypeIncidentalAir));
    XCORE_ASSERT(mExtendedNodeData);
    return mExtendedNodeData->GetTrajectory();
}

/// The offset of the trajectory from the node position (start-trick and incidental-air nodes only).
// 0x827FE788
#line 427
inline rw::math::vpu::Vector3 Node::GetTrajectoryOffset() const
{
    XCORE_ASSERT((GetEventType() == eNodeEventTypeStartTrick) || (GetEventType() == eNodeEventTypeIncidentalAir));
    XCORE_ASSERT(mExtendedNodeData);

    // Uncompressed by the extended data.
    const rw::math::vpu::Vector3 returnVector = mExtendedNodeData->GetTrajectoryOffset();
    XCORE_ASSERT(!IsAnyNaN( returnVector ));
    return returnVector;
}

// 0x827ECEE0
inline bool Node::HasValidTrajectory() const
{
    if (mExtendedNodeData != NULL)
    {
        return mExtendedNodeData->HasValidTrajectory();
    }

    return false;
}

// 0x827ECF08
inline bool Node::HasExtendedNodeData() const
{
    return mExtendedNodeData != NULL;
}

/// Whether the given bit of mBitFlags is set.
// 0x827ECF28
#line 464
inline bool Node::IsBitFlagSet(ENodeBitFlags bitFlag) const
{
    XCORE_ASSERT((bitFlag >= 0) && (bitFlag < 8));
    return (mBitFlags & (1 << bitFlag)) != 0;
}

/// Sets or clears the given bit of mBitFlags.
// 0x827ECFC8
#line 472
inline void Node::SetBitFlag(ENodeBitFlags bitFlag, bool newVal)
{
    XCORE_ASSERT((bitFlag >= 0) && (bitFlag < 8));
    const unsigned char bitMask = static_cast<unsigned char>(1 << bitFlag);

    if (newVal)
    {
        mBitFlags |= bitMask;
    }
    else
    {
        mBitFlags &= ~bitMask;
    }

    XCORE_ASSERT(IsBitFlagSet(bitFlag) == newVal);
}

// 0x827ED0A8
inline bool Node::IsBoardFlipped() const
{
    return IsBitFlagSet(eNodeBitFlag_IsBoardFlipped);
}

// 0x827ED0B8
inline void Node::SetIsBoardFlipped(bool newVal)
{
    SetBitFlag(eNodeBitFlag_IsBoardFlipped, newVal);
}

// 0x827ED140
inline bool Node::IsCrouched() const
{
    return IsBitFlagSet(eNodeBitFlag_IsCrouched);
}

// 0x827ED150
inline void Node::SetIsCrouched(bool newVal)
{
    SetBitFlag(eNodeBitFlag_IsCrouched, newVal);
}

#undef AIPATH_NODE_ASSERT_UNIT_LENGTH

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHNODE_H
