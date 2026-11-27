// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_5050: the 50-50 grind (both trucks on the rail): friction, centring and pin forces, and
/// the board's orientation along the rail.
#include "grind_5050.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/privatephysdata.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace Physics {

static cVarFloatRef k5050Friction_ThinRail("Physics_States_5050", "k5050Friction_ThinRail", "Friction Thin Rail", 50.0, 0.0, 200.0, NULL);
static cVarFloatRef k5050Friction_FatRail("Physics_States_5050", "k5050Friction_FatRail", "Friction Fat Rail", 40.0, 0.0, 400.0, NULL);
static cVarFloatRef k5050Friction_Ledge("Physics_States_5050", "k5050Friction_Ledge", "Friction Ledge", 40.0, 0.0, 400.0, NULL);
static cVarFloatRef k5050CenterToTruck("Physics_States_5050", "k5050CenterToTruck", "Center To Truck", 0.234f, 0.0, 0.5, NULL);
static cVarFloatRef k5050TruckDown("Physics_States_5050", "k5050TruckDown", "Truck Down", 0.07f, 0.0, 0.2f, NULL);
static cVarFloatRef k5050CenterForce("Physics_States_5050", "k5050CenterForce", "Center Force", 800.0, 0.0, 10000.0, NULL);
static cVarFloatRef k5050ExitNudgeForce("Physics_States_5050", "k5050ExitNudgeForce", "Exit Nudge Force", 100.0, 0.0, 500.0, NULL);
static cVarFloatRef k5050ExitNudgeSpeed("Physics_States_5050", "k5050ExitNudgeSpeed", "Exit Nudge Speed", 1.0, 0.0, 4.0, NULL);
static cVarFloatRef k5050Noise("Physics_States_5050", "k5050Noise", "Noise", 0.07f, 0.0, 1.0, NULL);
static cVarFloatRef k5050ControlMatBlend("Physics_States_5050", "k5050ControlMatBlend", "5050 Control Mat Blend", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef k5050ControlStrength("Physics_States_5050", "k5050ControlStrength", "5050 Control Strength", 0.68f, 0.0, 1.0, NULL);
static cVarFloatRef k5050ControlEpsilon("Physics_States_5050", "k5050ControlEpsilon", "5050 Control Epsilon", 0.12f, 0.0, 1.0, NULL);
static cVarFloatRef k5050SideJumpScalar("Physics_States_5050", "k5050SideJumpScalar", "Side Jump Scalar", 0.5, 0.0, 1.0, NULL);

/**
  \brief One frame on the rail: friction, centring force (the trucks' depth below the rail, no offset along
         the deck), coping and pin assistance, exit lean, then the board's orientation.
*/
// 0x82DCE820
void PhysState_Grind_5050::Update_Contact()
{
    ApplyFriction(k5050Friction_ThinRail, k5050Friction_FatRail, k5050Friction_Ledge);
    ApplyAlignmentForce(k5050CenterForce, 0.0f, k5050TruckDown);
    ApplyCopingAssistance();
    ApplyPinForce();
    AssistExitLean();
    OrientBoard();
}

/**
  \brief Leaving the rail without the player asking: nudge the board off, supporting its weight.
*/
// 0x82DC23D0
void PhysState_Grind_5050::Update_InvoluntaryExit()
{
    ApplyExitNudge(k5050ExitNudgeForce, k5050ExitNudgeSpeed, true, false);
}

/**
  \brief Turns the board towards its grind orientation: with no up/down truck control input the board lines
         up with the rail (the grind direction the deck already faces, the rail normal as up); otherwise the
         player's truck control steers it from the current deck orientation.
*/
// 0x82DCD730
void PhysState_Grind_5050::OrientBoard()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    rw::math::vpu::Matrix44Affine target;

    if (fabsf(processedPhysIn->mGrindInvestigation.mTruckGrindControlUD) > k5050ControlEpsilon)
    {
        target = CalcOrientationControlResult(processedPhysIn->mDeckTransform,
                                              processedPhysIn->mGrindInvestigation.mTruckGrindControlLR, k5050ControlStrength,
                                              processedPhysIn->mGrindInvestigation.mTruckGrindControlUD, k5050ControlStrength);
    }
    else
    {
        // The rail direction the deck points along.
        const rw::math::vpu::Vector3 grindDir = (rw::math::vpu::Dot(mGrindDir, processedPhysIn->mDeckTransform.zAxis) > 0.0f) ? mGrindDir : -mGrindDir;
        target = rw::math::vpu::Matrix44Affine(rw::math::vpu::Cross(mGrindNormal, grindDir), mGrindNormal, grindDir, GetProcessedPhysIn()->mDeckTransform.wAxis);
    }

    ReorientSkateboard(target, k5050ControlMatBlend, 0.0f);
    ApplyTruckControlCompensationForce();
}

/**
  \brief How much of a side jump off the rail the 50-50 allows.
  \return The side jump scalar.
*/
// 0x82DC2408
float PhysState_Grind_5050::GetGeometrySideJumpScalar() const
{
    return k5050SideJumpScalar;
}

/**
  \brief Names a substate of the grind.
  \param substate  The grind substate.
  \return          The name (NULL, after an assert, for a substate the grind does not have).
*/
// 0x82DBE6D8
#line 104
const char *PhysState_Grind_5050::GetTypeString(eGrindSubstate substate) const
{
    switch (substate)
    {
    case GRIND_SUBSTATE_CONTACT: return "Grind 5050 Contact";
    case GRIND_SUBSTATE_INVOLUNTARY_EXIT: return "Grind 5050 Inv. Exit";
    }
    XCORE_ASSERT(0);
    return NULL;
}

/**
  \brief Fills the common grind output and sets the grind type.
  \param physOut_outArg  The output to fill.
*/
// 0x82DCA918
void PhysState_Grind_5050::FillPhysOut(PhysOut *physOut_outArg) const
{
    PhysState_Grind_Common::FillPhysOut(physOut_outArg);
    physOut_outArg->GetGrinds()->SetGrindType(GRIND_TYPE_5050);
}

} // namespace Physics
} // namespace Sk8
