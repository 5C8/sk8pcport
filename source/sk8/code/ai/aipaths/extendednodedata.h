// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Extra data of AI path event nodes: the trick done there and the jump trajectory that starts there.

#ifndef AI_AIPATHS_EXTENDEDNODEDATA_H
#define AI_AIPATHS_EXTENDEDNODEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathfilter.h"
#include "compressedtypes.h"
#include "physics/phystypes_trajectory.h"
#include "score/trickpattern.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace AIPath {

/// The data only start-trick and incidental-air nodes need (56 bytes, allocated on demand): the
/// trajectory of the jump (start position, velocity, gravity and the offset from the node), and the
/// trick type, scorable and metrics recorded there.
class ExtendedNodeData
{
    CompressedPositionVector mTrajectoryStartPos;
    CompressedPositionVector mTrajectoryStartVel;
    CompressedPositionVector mTrajectoryGravity;
    CompressedPositionVector mTrajectoryOffset;
    short mTrickMetricPlayerYaw;
    short mTrickMetricPlayerPitch;
    short mTrickScorable;
    unsigned char mTrickType;
    unsigned char mBitFlags;

    // XmlReader writes the parsed trajectory and trick scorable directly (no setter assert in the binary).
    friend class XmlReader;

public:
    ExtendedNodeData();

    ~ExtendedNodeData();

    void SetTrickType(Sk8::Score::ETrickType trickType);

    Sk8::Score::ETrickType GetTrickType() const;

    void SetTrickScorable(Sk8::Score::EScorableID scorableID);

    Sk8::Score::EScorableID GetTrickScorable() const;

    void SetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType, float metricValue);

    float GetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType) const;

    static bool AreTrajectoriesEqual(const Sk8::Physics::tTrajectory &trajectoryA, const rw::math::vpu::Vector3 &trajectoryOffsetA, const Sk8::Physics::tTrajectory &trajectoryB, const rw::math::vpu::Vector3 &trajectoryOffsetB);

    bool ContainsThisTrajectory(const Sk8::Physics::tTrajectory &trajectory, const rw::math::vpu::Vector3 &trajectoryOffset) const;

    bool UpdateTrajectoryData(const Sk8::Physics::PhysOut *physOut);

    void Save(Sk8::Xml::Writer &xmlWriter) const;

    Sk8::Physics::tTrajectory GetTrajectory() const;

    rw::math::vpu::Vector3 GetTrajectoryOffset() const;

    bool HasValidTrajectory() const;

    void SetHasValidTrajectory(bool newVal);

private:
    bool IsBitFlagSet(EExtendedNodeBitFlags bitFlag) const;

    void SetBitFlag(EExtendedNodeBitFlags bitFlag, bool newVal);
};

// The inline members are defined below the class, in the original header's order and on its lines
// (#line): the asserts report those lines.

/// The recorded trajectory, uncompressed.
// 0x8280B248
#line 94
inline Sk8::Physics::tTrajectory ExtendedNodeData::GetTrajectory() const
{
    // Stored trajectories keep no time: m_T is left unset (-1).
    const Sk8::Physics::tTrajectory trajectory(mTrajectoryStartPos, mTrajectoryStartVel, mTrajectoryGravity, -1.0f);
    XCORE_ASSERT(!IsAnyNaN( trajectory.Get_p0() ));
    XCORE_ASSERT(!IsAnyNaN( trajectory.Get_v0() ));
    XCORE_ASSERT(!IsAnyNaN( trajectory.Get_G() ));
    XCORE_ASSERT(!IsNaN( trajectory.Get_T() ));
    return trajectory;
}

/// The offset of the trajectory from the node position.
// 0x827FE2C0
#line 106
inline rw::math::vpu::Vector3 ExtendedNodeData::GetTrajectoryOffset() const
{
    const rw::math::vpu::Vector3 returnVector = mTrajectoryOffset;

    XCORE_ASSERT(!IsAnyNaN( returnVector ));
    return returnVector;
}

/// Whether the given bit of mBitFlags is set.
// 0x827ECBC8
#line 115
inline bool ExtendedNodeData::IsBitFlagSet(EExtendedNodeBitFlags bitFlag) const
{
    XCORE_ASSERT((bitFlag >= 0) && (bitFlag < 8));
    return (mBitFlags & (1 << bitFlag)) != 0;
}

/// Sets or clears the given bit of mBitFlags.
// 0x827ECC68
#line 123
inline void ExtendedNodeData::SetBitFlag(EExtendedNodeBitFlags bitFlag, bool newVal)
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

// 0x827ECD48
#line 140
inline bool ExtendedNodeData::HasValidTrajectory() const
{
    return IsBitFlagSet(eExtendedNodeBitFlag_HasValidTrajectory);
}

// 0x827ECD58
#line 145
inline void ExtendedNodeData::SetHasValidTrajectory(bool newVal)
{
    SetBitFlag(eExtendedNodeBitFlag_HasValidTrajectory, newVal);
}

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_EXTENDEDNODEDATA_H
