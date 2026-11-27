// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Extended node data: the jump trajectory and trick of start-trick and incidental-air AI path nodes.

#include "extendednodedata.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "scaffold/core/math/mathstd.h" // Math::Abs (the asserts spell it so)
#include "score/score2/types/publictypes.h"
#include "util/xml/attributecollection.h"
#include "util/xml/xmlwriter.h"

// The largest value an unsigned integral type holds, as an int (the SetTrickType assert compares it
// signed); the same definition as aipathnode.cpp's (name and form reconstructed).
#define MAX_UNSIGNED_VALUE(type) ((1 << (8 * sizeof(type))) - 1)











namespace Sk8 {
namespace AIPath {

// The type of mTrickType, a Score::ETrickType in one byte (reconstructed).
typedef unsigned char CompressedTrickType;

/**
    \brief Makes empty data: zero trajectory and metrics, no trick (scorable -1), no valid trajectory.
*/
// 0x827F6F88
#line 27
ExtendedNodeData::ExtendedNodeData()
    : mTrajectoryStartPos(0.0f, 0.0f, 0.0f)
    , mTrajectoryStartVel(0.0f, 0.0f, 0.0f)
    , mTrajectoryGravity(0.0f, 0.0f, 0.0f)
    , mTrajectoryOffset(0.0f, 0.0f, 0.0f)
    , mTrickMetricPlayerYaw(0)
    , mTrickMetricPlayerPitch(0)
    , mTrickScorable(-1)
    , mTrickType(0)
    , mBitFlags(0)
#line 28
{
}

// 0x827F6FF8
#line 32
ExtendedNodeData::~ExtendedNodeData()
{
}

/**
    \brief Sets the trick type (asserts it is a trick and fits in a byte).
    \param trickType  The trick type.
*/
// 0x82804780
#line 37
void ExtendedNodeData::SetTrickType(Sk8::Score::ETrickType trickType)
{
    XCORE_ASSERT(trickType != Score::eTrickTypeNone);

    const int trickTypeInt32 = trickType;
#line 42
    XCORE_ASSERT(trickTypeInt32 <= MAX_UNSIGNED_VALUE(CompressedTrickType));

    mTrickType = static_cast<CompressedTrickType>(trickType);
#line 45
    XCORE_ASSERT(GetTrickType() == trickType);
}

// 0x827F7000
#line 49
Sk8::Score::ETrickType ExtendedNodeData::GetTrickType() const
{
    return static_cast<Sk8::Score::ETrickType>(mTrickType);
}

/**
    \brief Sets the trick scorable (asserts it fits in a short).
    \param scorableID  The scorable.
*/
// 0x82804820
#line 57
void ExtendedNodeData::SetTrickScorable(Sk8::Score::EScorableID scorableID)
{
    mTrickScorable = static_cast<short>(scorableID);
#line 61
    XCORE_ASSERT(GetTrickScorable() == scorableID);
}

// 0x827F7010
#line 65
Sk8::Score::EScorableID ExtendedNodeData::GetTrickScorable() const
{
    return static_cast<Sk8::Score::EScorableID>(mTrickScorable);
}

/**
    \brief Sets the player yaw or pitch metric of the trick, rounded to a whole number.
    \param trickMetricType  eTrickMetricTypePlayerYaw or eTrickMetricTypePlayerPitch.
    \param metricValue      The value.
*/
// 0x82804880
#line 72
void ExtendedNodeData::SetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType, float metricValue)
{
    // Round half away from zero.
    const float roundedValue = (metricValue > 0.0f) ? (metricValue + 0.5f) : (metricValue - 0.5f);

    switch (trickMetricType)
    {
    case Sk8::Score::eTrickMetricTypePlayerYaw:
        mTrickMetricPlayerYaw = static_cast<short>(roundedValue);
#line 81
        XCORE_ASSERT(Math::Abs(GetTrickMetric(trickMetricType) - metricValue) < 1.5f);
        break;

    case Sk8::Score::eTrickMetricTypePlayerPitch:
        mTrickMetricPlayerPitch = static_cast<short>(roundedValue);
#line 87
        XCORE_ASSERT(Math::Abs(GetTrickMetric(trickMetricType) - metricValue) < 1.5f);
        break;

    default:
#line 91
        XCORE_ASSERT(0);
        break;
    }
}

/**
    \brief Gets the player yaw or pitch metric of the trick.
    \param trickMetricType  eTrickMetricTypePlayerYaw or eTrickMetricTypePlayerPitch.
    \return                 The value (0 for another metric, which asserts).
*/
// 0x827F7020
#line 96
float ExtendedNodeData::GetTrickMetric(Sk8::Score::ETrickMetricType trickMetricType) const
{
    switch (trickMetricType)
    {
    case Sk8::Score::eTrickMetricTypePlayerYaw:
        return static_cast<float>(mTrickMetricPlayerYaw);

    case Sk8::Score::eTrickMetricTypePlayerPitch:
        return static_cast<float>(mTrickMetricPlayerPitch);

    default:
#line 112
        XCORE_ASSERT(0);
        return 0.0f;
    }
}

/**
    \brief Tests whether two trajectories (with their offsets) are the same: the offsets, start positions,
           start velocities and gravities each within 0.1.
    \return  True if they are.
*/
// 0x828049C8
#line 119
bool ExtendedNodeData::AreTrajectoriesEqual(const Sk8::Physics::tTrajectory &trajectoryA, const rw::math::vpu::Vector3 &trajectoryOffsetA, const Sk8::Physics::tTrajectory &trajectoryB, const rw::math::vpu::Vector3 &trajectoryOffsetB)
{
    const float offsetDistanceSquared = rw::math::vpu::MagnitudeSquared(trajectoryOffsetA - trajectoryOffsetB);
    const float startPosDistanceSquared = rw::math::vpu::MagnitudeSquared(trajectoryA.Get_p0() - trajectoryB.Get_p0());
    const float startVelDistanceSquared = rw::math::vpu::MagnitudeSquared(trajectoryA.Get_v0() - trajectoryB.Get_v0());
    const float gravityDistanceSquared = rw::math::vpu::MagnitudeSquared(trajectoryA.Get_G() - trajectoryB.Get_G());

    if ((offsetDistanceSquared < 0.01f) && (startPosDistanceSquared < 0.01f) && (startVelDistanceSquared < 0.01f) && (gravityDistanceSquared < 0.01f))
    {
        return true;
    }

    return false;
}

/**
    \brief Tests whether the stored trajectory is valid and equal to a trajectory.
    \param trajectory        The trajectory.
    \param trajectoryOffset  Its offset.
    \return                  True if it is.
*/
// 0x82813DF0
#line 138
bool ExtendedNodeData::ContainsThisTrajectory(const Sk8::Physics::tTrajectory &trajectory, const rw::math::vpu::Vector3 &trajectoryOffset) const
{
    if (HasValidTrajectory() && AreTrajectoriesEqual(GetTrajectory(), mTrajectoryOffset, trajectory, trajectoryOffset))
    {
        return true;
    }

    return false;
}

/**
    \brief Takes the skater's air trajectory: the first one is stored, later ones must be the same.
    \param physOut  The physics output.
    \return         False if a valid trajectory is stored and the skater's differs.
*/
// 0x82813E80
#line 152
bool ExtendedNodeData::UpdateTrajectoryData(const Sk8::Physics::PhysOut *physOut)
{
    const Sk8::Physics::tTrajectory &trajectory = physOut->GetAir()->GetTrajectoryStruct();
    const rw::math::vpu::Vector3 &trajectoryOffset = physOut->GetAir()->GetTrajectoryOffset();

    if (HasValidTrajectory())
    {
        if (!ContainsThisTrajectory(trajectory, trajectoryOffset))
        {
            return false;
        }
    }
    else
    {
        SetHasValidTrajectory(true);
        mTrajectoryStartPos = trajectory.Get_p0();
        mTrajectoryStartVel = trajectory.Get_v0();
        mTrajectoryGravity = trajectory.Get_G();
        mTrajectoryOffset = trajectoryOffset;
    }

    return true;
}

/**
    \brief Writes the data as an ExtendedNodeData XML element.
    \param xmlWriter  The writer.
*/
// 0x82814018
#line 181
void ExtendedNodeData::Save(Sk8::Xml::Writer &xmlWriter) const
{
    Sk8::Xml::AttributeCollection<3> attributeCollection;
    attributeCollection.AddAttribute("mTrickType", mTrickType);
    attributeCollection.AddAttribute("mTrickIndex", mTrickScorable);
    attributeCollection.AddAttribute("mHasValidTrajectory", HasValidTrajectory());

    // The PDB names this local scopedXmlElement190: the original declared it through a macro that
    // appends __LINE__.
#line 190
    Sk8::Xml::ScopedElement scopedXmlElement190(xmlWriter, "ExtendedNodeData", attributeCollection.GetAttributes(), attributeCollection.GetAttributeCount());
    xmlWriter.WriteSimpleElement("TrickName", Sk8::Score::GetScorableIDString(GetTrickScorable()));
    xmlWriter.WriteElement("TrajectoryOffset", static_cast<rw::math::vpu::Vector3>(mTrajectoryOffset));
    xmlWriter.WriteElement("TrajectoryStartPos", static_cast<rw::math::vpu::Vector3>(mTrajectoryStartPos));
    xmlWriter.WriteElement("TrajectoryStartVel", static_cast<rw::math::vpu::Vector3>(mTrajectoryStartVel));
    xmlWriter.WriteElement("TrajectoryGravity", static_cast<rw::math::vpu::Vector3>(mTrajectoryGravity));
    xmlWriter.WriteSimpleElement("mTrickMetricPlayerYaw", GetTrickMetric(Sk8::Score::eTrickMetricTypePlayerYaw));
    xmlWriter.WriteSimpleElement("mTrickMetricPlayerPitch", GetTrickMetric(Sk8::Score::eTrickMetricTypePlayerPitch));
}

} // namespace AIPath
} // namespace Sk8
