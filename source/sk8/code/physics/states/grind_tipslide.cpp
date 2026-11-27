// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Tipslide: the tipslide (nose or tail on the rail, board tilted about it): orientation, the
/// stability and grab nudges back onto the rail, friction and wheel spin.
#include "grind_tipslide.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
SK8_MOD_offboard(namespace Mods { namespace OffBoard { bool TipslideDropIn(Sk8::Physics::ProcessedPhysIn &ppi, Sk8::Physics::Skateboard &skateboard, const rw::math::vpu::Vector3 &grindSkew); } })  // MOD(offboard) H46

namespace Sk8 {
namespace Physics {

static cVarFloatRef kTipslideFriction_ThinRail("Physics_States_Tipslide", "kTipslideFriction_ThinRail", "Friction Thin Rail", 60.0, 0.0, 200.0, NULL);
static cVarFloatRef kTipslideFriction_FatRail("Physics_States_Tipslide", "kTipslideFriction_FatRail", "Friction Fat Rail", 60.0, 0.0, 400.0, NULL);
static cVarFloatRef kTipslideFriction_Ledge("Physics_States_Tipslide", "kTipslideFriction_Ledge", "Friction Ledge", 60.0, 0.0, 400.0, NULL);
static cVarFloatRef kTipslideExitNudgeForce("Physics_States_Tipslide", "kTipslideExitNudgeForce", "Exit Nudge Force", 100.0, 0.0, 500.0, NULL);
static cVarFloatRef kTipslideExitNudgeSpeed("Physics_States_Tipslide", "kTipslideExitNudgeSpeed", "Exit Nudge Speed", 0.75, 0.0, 4.0, NULL);
static cVarFloatRef kTipslideStabilityNudgeForce("Physics_States_Tipslide", "kTipslideStabilityNudgeForce", "Stability Nudge Force", 37.0, 0.0, 300.0, NULL);
static cVarFloatRef kTipslideGrabNudgeForce("Physics_States_Tipslide", "kTipslideGrabNudgeForce", "Grab Nudge Force", 39.0, 0.0, 1000.0, NULL);
static cVarFloatRef kTipslideSideJumpScalar("Physics_States_Tipslide", "kTipslideSideJumpScalar", "Side Jump Scalar", 0.5, 0.0, 3.0, NULL);
static cVarFloatRef kTipslideTiltAngleDeg("Physics_States_Tipslide", "kTipslideTiltAngleDeg", "Tipslide Tilt (deg)", 20.0, 0.0, 200.0, NULL);
static cVarFloatRef kTipslideMatBlend("Physics_States_Tipslide", "kTipslideMatBlend", "Tipslide Mat Blend", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kTipslideNoise("Physics_States_Tipslide", "kTipslideNoise", "Noise", 0.09f, 0.0, 1.0, NULL);
static cVarFloatRef kTipslideJumpVert("Physics_Grinds_Jumping", "kTipslideJumpVert", "tipslide Jump Vertical", 2.61f, 0.0, 6.0, NULL);

/**
  \brief One frame on the rail: orientation first, then the stability nudge, friction, coping and pin
         assistance, exit lean and the wheel spin.
*/
// 0x82DCE8F8
void PhysState_Grind_Tipslide::Update_Contact()
{
    OrientBoard();
    ApplyStabilityNudge();
    ApplyFriction(kTipslideFriction_ThinRail, kTipslideFriction_FatRail, kTipslideFriction_Ledge);
    ApplyCopingAssistance();
    ApplyPinForce();
    AssistExitLean();
    ManageWheelSpin();
}

/**
  \brief Leaving the rail without the player asking: nudge the board off towards the deck's side (without
         supporting its weight), and stop the wheels spinning.
*/
// 0x82DC2428
void PhysState_Grind_Tipslide::Update_InvoluntaryExit()
{
    SK8_MOD_offboard(if (!::Mods::OffBoard::TipslideDropIn(*GetProcessedPhysIn(), *GetSkateboard(), mGrindSkew)))  // MOD(offboard) H46: retail drop-in push after an off-board drop-in (0x82D420A0)
    ApplyExitNudge(kTipslideExitNudgeForce, kTipslideExitNudgeSpeed, false, true);
    ClearWheelSpin();
}

/**
  \brief Pushes the board back across the rail towards it: a fixed push while the skater grabs the tipslide,
         otherwise as the right stick steers (signed by the side of the rail the deck is on).
*/
// 0x82DC24A0
void PhysState_Grind_Tipslide::ApplyStabilityNudge()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const rw::math::vpu::Vector3 railToDeck = processedPhysIn->mDeckTransform.wAxis - processedPhysIn->mGrindInvestigation.mPrimitiveLocation;
    const rw::math::vpu::Vector3 nudgeDir = (rw::math::vpu::Dot(mGrindSkew, railToDeck) > 0.0f) ? -mGrindSkew : mGrindSkew;

    rw::math::vpu::Vector3 force;
    if (GetProcessedPhysIn()->mGrindInvestigation.mGrabTipslide)
    {
        force = nudgeDir * kTipslideGrabNudgeForce;
    }
    else
    {
        const bool deckAboveRail = rw::math::vpu::Dot(mGrindNormal, rw::math::vpu::Cross(mGrindDir, railToDeck)) > 0.0f;
        const float stick = deckAboveRail ? GetProcessedPhysIn()->mRightAnalogLR : -GetProcessedPhysIn()->mRightAnalogLR;
        force = nudgeDir * (kTipslideStabilityNudgeForce * stick);
    }

    GetSkateboard()->ApplyWorldSpaceForceToDeck(force, GetProcessedPhysIn()->mDeckTransform.wAxis);
}

/**
  \brief How much of a side jump off the rail the tipslide allows.
  \return The side jump scalar.
*/
// 0x82DC26A8
float PhysState_Grind_Tipslide::GetGeometrySideJumpScalar() const
{
    return kTipslideSideJumpScalar;
}

/**
  \brief The tipslide's tilt of the board about the rail.
  \return The tilt angle in radians.
*/
// 0x82DC26C8
float PhysState_Grind_Tipslide::GetTipslideTiltRad()
{
    return kTipslideTiltAngleDeg * rw::math::fpu::DEGREES_TO_RADIANS;
}

/**
  \brief Turns the board towards the tipslide orientation: the rail normal tilted about the rail by the
         tipslide angle (away from the side the deck is on) is the deck's up, the rail direction the deck's
         side axis already faces is its X axis.
*/
// 0x82DCD948
void PhysState_Grind_Tipslide::OrientBoard()
{
    // Tilt about the rail direction, signed by which side of the rail the deck is on.
    const rw::math::vpu::Vector3 rotationAxis = (rw::math::vpu::Dot(rw::math::vpu::Cross(mGrindDir, mGrindNormal), GetProcessedPhysIn()->mDeckTransform.wAxis - GetProcessedPhysIn()->mGrindInvestigation.mPrimitiveLocation) > 0.0f) ? -mGrindDir : mGrindDir;
    const float angleRad = GetTipslideTiltRad();
    const rw::math::vpu::Vector3 up = rw::math::vpu::TransformVector(mGrindNormal, rw::math::vpu::QuaternionFromAxisRotationAngle(rotationAxis, rw::math::vpu::VecFloat(angleRad)));
    const rw::math::vpu::Vector3 xAxis = (rw::math::vpu::Dot(mGrindDir, GetProcessedPhysIn()->mDeckTransform.xAxis) > 0.0f) ? mGrindDir : -mGrindDir;

    const rw::math::vpu::Matrix44Affine target(xAxis, up, rw::math::vpu::Cross(xAxis, up), GetProcessedPhysIn()->mDeckTransform.wAxis);
    ReorientSkateboard(target, kTipslideMatBlend, kTipslideNoise);
}

/**
  \brief The vertical speed of a jump out of the tipslide.
  \return The jump speed.
*/
// 0x82DC26F0
float PhysState_Grind_Tipslide::GetVerticalJump() const
{
    return kTipslideJumpVert;
}

/**
  \brief Names a substate of the grind.
  \param substate  The grind substate.
  \return          The name (NULL, after an assert, for a substate the grind does not have).
*/
// 0x82DBE770
#line 172
const char *PhysState_Grind_Tipslide::GetTypeString(eGrindSubstate substate) const
{
    switch (substate)
    {
    case GRIND_SUBSTATE_CONTACT: return "Grind Tipslide Contact";
    case GRIND_SUBSTATE_INVOLUNTARY_EXIT: return "Grind Tipslide Inv. Exit";
    }
    XCORE_ASSERT(0);
    return NULL;
}

/**
  \brief Fills the common grind output, the grind type and which truck grinds.
  \param physOut_outArg  The output to fill.
*/
// 0x82DCA960
void PhysState_Grind_Tipslide::FillPhysOut(PhysOut *physOut_outArg) const
{
    PhysState_Grind_Common::FillPhysOut(physOut_outArg);
    physOut_outArg->GetGrinds()->SetGrindType(GRIND_TYPE_TIPSLIDE);
    physOut_outArg->GetGrinds()->SetIsGrindOnFront(GetProcessedPhysIn()->mGrindInvestigation.mGrindOnFront);
}

} // namespace Physics
} // namespace Sk8
