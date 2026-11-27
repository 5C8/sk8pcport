// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_5_O: the 5-0 grind (back truck on the rail, nose up): player-controlled orientation,
/// centring on the truck, and the exit nudge off fat rails.
#include "grind_5_o.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/privatephysdata.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace Physics {

static cVarFloatRef k5_OFriction_ThinRail("Physics_States_5o", "k5_OFriction_ThinRail", "Friction Thin Rail", 50.0, 0.0, 200.0, NULL);
static cVarFloatRef k5_OFriction_FatRail("Physics_States_5o", "k5_OFriction_FatRail", "Friction Fat Rail", 40.0, 0.0, 400.0, NULL);
static cVarFloatRef k5_OFriction_Ledge("Physics_States_5o", "k5_OFriction_Ledge", "Friction Ledge", 40.0, 0.0, 400.0, NULL);
static cVarFloatRef k5_OCenterToTruck("Physics_States_5o", "k5_OCenterToTruck", "Center To Truck", 0.234f, 0.0, 0.5, NULL);
static cVarFloatRef k5_OTruckDown("Physics_States_5o", "k5_OTruckDown", "Truck Down", 0.07f, 0.0, 0.2f, NULL);
static cVarFloatRef k5_OCenterForce("Physics_States_5o", "k5_OCenterForce", "Center Force", 3000.0, 0.0, 10000.0, NULL);
static cVarFloatRef k5_OExitNudgeForce("Physics_States_5o", "k5_OExitNudgeForce", "Exit Nudge Force", 120.0, 0.0, 500.0, NULL);
static cVarFloatRef k5_OExitNudgeSpeed("Physics_States_5o", "k5_OExitNudgeSpeed", "Exit Nudge Speed", 0.9f, 0.0, 4.0, NULL);
static cVarFloatRef k5_OMinDecksideSideness("Physics_States_5o", "k5_OMinDecksideSideness", "Min Deckside Sideness", 0.23f, 0.0, 1.0, NULL);
static cVarFloatRef k5_OSideJumpScalar("Physics_States_5o", "k5_OSideJumpScalar", "Side Jump Scalar", 0.5, 0.0, 1.0, NULL);
static cVarFloatRef k5_OMatBlend("Physics_States_5o", "k5_OMatBlend", "Mat Blend", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef k5_OControlStrength("Physics_States_5o", "k5_OControlStrength", "Control Strength", 0.68f, 0.0, 1.0, NULL);
static cVarFloatRef k5_ONoise("Physics_States_5o", "k5_ONoise", "Noise", 0.09f, 0.0, 1.0, NULL);

/**
  \brief One frame on the rail: orientation first, then the centring force on the truck, pin force, friction,
         coping assistance and exit lean.
*/
// 0x82DCE9A8
void PhysState_Grind_5_O::Update_Contact()
{
    OrientBoard();
    ApplyAlignmentForce(k5_OCenterForce, k5_OCenterToTruck, k5_OTruckDown);
    ApplyPinForce();
    ApplyFriction(k5_OFriction_ThinRail, k5_OFriction_FatRail, k5_OFriction_Ledge);
    ApplyCopingAssistance();
    AssistExitLean();
}

/**
  \brief Leaving the rail without the player asking: nudge the board off, supporting its weight. On a fat
         rail the nudge goes towards the deck's side when the deck lies far enough across the grind skew.
*/
// 0x82DC2710
void PhysState_Grind_5_O::Update_InvoluntaryExit()
{
    bool useDeckSide = false;
    if (GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_FAT_RAIL)
    {
        // How far the deck lies across the grind.
        const float sideness = rw::math::vpu::Abs(rw::math::vpu::Dot(GetProcessedPhysIn()->mDeckTransform.zAxis, mGrindSkew));
        if (sideness > k5_OMinDecksideSideness)
        {
            useDeckSide = true;
        }
    }

    ApplyExitNudge(k5_OExitNudgeForce, k5_OExitNudgeSpeed, true, useDeckSide);
}

/**
  \brief How much of a side jump off the rail the 5-0 allows.
  \return The side jump scalar.
*/
// 0x82DC27D8
float PhysState_Grind_5_O::GetGeometrySideJumpScalar() const
{
    return k5_OSideJumpScalar;
}

/**
  \brief Turns the board as the player's truck control steers it, with some noise.
*/
// 0x82DCDC28
void PhysState_Grind_5_O::OrientBoard()
{
    const rw::math::vpu::Matrix44Affine controlResult = CalcOrientationControlResult(GetProcessedPhysIn()->mDeckTransform,
                                                                                     GetProcessedPhysIn()->mGrindInvestigation.mTruckGrindControlLR, k5_OControlStrength,
                                                                                     GetProcessedPhysIn()->mGrindInvestigation.mTruckGrindControlUD, k5_OControlStrength);
    ReorientSkateboard(controlResult, k5_OMatBlend, k5_ONoise);
    ApplyTruckControlCompensationForce();
}

/**
  \brief Names a substate of the grind.
  \param substate  The grind substate.
  \return          The name (NULL, after an assert, for a substate the grind does not have).
*/
// 0x82DBE808
#line 106
const char *PhysState_Grind_5_O::GetTypeString(eGrindSubstate substate) const
{
    switch (substate)
    {
    case GRIND_SUBSTATE_CONTACT: return "Grind 5_O Contact";
    case GRIND_SUBSTATE_INVOLUNTARY_EXIT: return "Grind 5_O Inv. Exit";
    }
    XCORE_ASSERT(0);
    return NULL;
}

/**
  \brief Fills the common grind output, the grind type and which truck grinds.
  \param physOut_outArg  The output to fill.
*/
// 0x82DCA9D0
void PhysState_Grind_5_O::FillPhysOut(PhysOut *physOut_outArg) const
{
    PhysState_Grind_Common::FillPhysOut(physOut_outArg);
    physOut_outArg->GetGrinds()->SetGrindType(GRIND_TYPE_5_O);
    physOut_outArg->GetGrinds()->SetIsGrindOnFront(GetProcessedPhysIn()->mGrindInvestigation.mGrindOnFront);
}

} // namespace Physics
} // namespace Sk8
