// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Backslash: the backslash grind (front truck on the rail, board tilted about the rail by the
/// backslash angle): orientation, centring on the grind point, friction and wheel spin.
#include "grind_backslash.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/privatephysdata.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace Physics {

static cVarFloatRef kBackslashFriction_ThinRail("Physics_States_Backslash", "kBackslashFriction_ThinRail", "Friction Thin Rail", 70.0, 0.0, 200.0, NULL);
static cVarFloatRef kBackslashFriction_FatRail("Physics_States_Backslash", "kBackslashFriction_FatRail", "Friction Fat Rail", 80.0, 0.0, 400.0, NULL);
static cVarFloatRef kBackslashFriction_Ledge("Physics_States_Backslash", "kBackslashFriction_Ledge", "Friction Ledge", 80.0, 0.0, 400.0, NULL);
static cVarFloatRef kBackslashDeckToGrindPoint("Physics_States_Backslash", "kBackslashDeckToGrindPoint", "Deck Center To Grind Point", 0.39f, 0.0, 0.5, NULL);
static cVarFloatRef kBackslashGrindPointDown("Physics_States_Backslash", "kBackslashGrindPointDown", "Grind Point Down", 0.025f, 0.0, 0.2f, NULL);
static cVarFloatRef kBackslashCenterForce("Physics_States_Backslash", "kBackslashCenterForce", "Center Force", 3000.0, 0.0, 10000.0, NULL);
static cVarFloatRef kBackslashExitNudgeForce("Physics_States_Backslash", "kBackslashExitNudgeForce", "Exit Nudge Force", 100.0, 0.0, 500.0, NULL);
static cVarFloatRef kBackslashExitNudgeSpeed("Physics_States_Backslash", "kBackslashExitNudgeSpeed", "Exit Nudge Speed", 0.75, 0.0, 4.0, NULL);
static cVarFloatRef kBackslashSideJumpScalar("Physics_States_Backslash", "kBackslashSideJumpScalar", "Side Jump Scalar", 0.9f, 0.0, 3.0, NULL);
static cVarFloatRef kBackslashTiltAngleDeg("Physics_States_Backslash", "kBackslashTiltAngleDeg", "Backslash Tilt (deg)", 42.0, 0.0, 200.0, NULL);
static cVarFloatRef kBackslashMatBlend("Physics_States_Backslash", "kBackslashMatBlend", "Backslash Mat Blend", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kBackslashNoise("Physics_States_Backslash", "kBackslashNoise", "Noise", 0.09f, 0.0, 1.0, NULL);

/**
  \brief One frame on the rail: orientation first, then the centring force on the grind point, friction,
         coping and pin assistance, exit lean and the wheel spin.
*/
// 0x82DCEA90
void PhysState_Grind_Backslash::Update_Contact()
{
    OrientBoard();
    ApplyAlignmentForce(kBackslashCenterForce, kBackslashDeckToGrindPoint, kBackslashGrindPointDown);
    ApplyFriction(kBackslashFriction_ThinRail, kBackslashFriction_FatRail, kBackslashFriction_Ledge);
    ApplyCopingAssistance();
    ApplyPinForce();
    AssistExitLean();
    ManageWheelSpin();
}

/**
  \brief Leaving the rail without the player asking: nudge the board off (on a fat rail supporting its weight
         and towards the deck's side), and stop the wheels spinning.
*/
// 0x82DC27F8
void PhysState_Grind_Backslash::Update_InvoluntaryExit()
{
    const bool isFatRail = GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_FAT_RAIL;
    ApplyExitNudge(kBackslashExitNudgeForce, kBackslashExitNudgeSpeed, isFatRail, isFatRail);
    ClearWheelSpin();
}

/**
  \brief How much of a side jump off the rail the backslash allows.
  \return The side jump scalar.
*/
// 0x82DC2880
float PhysState_Grind_Backslash::GetGeometrySideJumpScalar() const
{
    return kBackslashSideJumpScalar;
}

/**
  \brief The backslash's tilt of the board about the rail.
  \return The tilt angle in radians.
*/
// 0x82DC28A0
float PhysState_Grind_Backslash::GetBackslashTiltRad()
{
    return kBackslashTiltAngleDeg * rw::math::fpu::DEGREES_TO_RADIANS;
}

/**
  \brief Turns the board towards the backslash orientation: the rail normal tilted about the rail by the
         backslash angle (away from the side the deck is on) is the deck's up, the rail direction the deck's
         side axis already faces is its X axis.
*/
// 0x82DCDCD8
void PhysState_Grind_Backslash::OrientBoard()
{
    // Tilt about the rail direction, signed by which side of the rail the deck is on.
    const rw::math::vpu::Vector3 rotationAxis = (rw::math::vpu::Dot(rw::math::vpu::Cross(mGrindDir, mGrindNormal), GetProcessedPhysIn()->mDeckTransform.wAxis - GetProcessedPhysIn()->mGrindInvestigation.mPrimitiveLocation) > 0.0f) ? -mGrindDir : mGrindDir;
    const float angleRad = GetBackslashTiltRad();
    const rw::math::vpu::Vector3 up = rw::math::vpu::TransformVector(mGrindNormal, rw::math::vpu::QuaternionFromAxisRotationAngle(rotationAxis, rw::math::vpu::VecFloat(angleRad)));
    const rw::math::vpu::Vector3 xAxis = (rw::math::vpu::Dot(mGrindDir, GetProcessedPhysIn()->mDeckTransform.xAxis) > 0.0f) ? mGrindDir : -mGrindDir;

    const rw::math::vpu::Matrix44Affine target(xAxis, up, rw::math::vpu::Cross(xAxis, up), GetProcessedPhysIn()->mDeckTransform.wAxis);
    ReorientSkateboard(target, kBackslashMatBlend, kBackslashNoise);
}

/**
  \brief Names a substate of the grind.
  \param substate  The grind substate.
  \return          The name (NULL, after an assert, for a substate the grind does not have).
*/
// 0x82DBE8A0
#line 132
const char *PhysState_Grind_Backslash::GetTypeString(eGrindSubstate substate) const
{
    switch (substate)
    {
    case GRIND_SUBSTATE_CONTACT: return "Grind Backslash Contact";
    case GRIND_SUBSTATE_INVOLUNTARY_EXIT: return "Grind Backslash Inv. Exit";
    }
    XCORE_ASSERT(0);
    return NULL;
}

/**
  \brief Fills the common grind output, the grind type and which truck grinds.
  \param physOut_outArg  The output to fill.
*/
// 0x82DCAA40
void PhysState_Grind_Backslash::FillPhysOut(PhysOut *physOut_outArg) const
{
    PhysState_Grind_Common::FillPhysOut(physOut_outArg);
    physOut_outArg->GetGrinds()->SetGrindType(GRIND_TYPE_BACKSLASH);
    physOut_outArg->GetGrinds()->SetIsGrindOnFront(GetProcessedPhysIn()->mGrindInvestigation.mGrindOnFront);
}

} // namespace Physics
} // namespace Sk8
