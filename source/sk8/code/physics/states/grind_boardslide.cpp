// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Boardslide: the boardslide (deck across the rail): orientation to the rail normal, steering
/// along the rail, the prepare-jump push, and the wipeout when the board stops on a rail.
#include "grind_boardslide.h"

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_physics.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/systems/physicswipeout.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Physics {

static cVarFloatRef kBoardslideFriction_ThinRail("Physics_States_Boardslide", "kBoardslideFriction_ThinRail", "Friction Thin Rail", 55.0, 0.0, 200.0, NULL);
static cVarFloatRef kBoardslideFriction_FatRail("Physics_States_Boardslide", "kBoardslideFriction_FatRail", "Friction Fat Rail", 55.0, 0.0, 400.0, NULL);
static cVarFloatRef kBoardslideFriction_Ledge("Physics_States_Boardslide", "kBoardslideFriction_Ledge", "Friction Ledge", 60.0, 0.0, 400.0, NULL);
static cVarFloatRef kBoardslideExitNudgeForce("Physics_States_Boardslide", "kBoardslideExitNudgeForce", "Exit Nudge Force", 90.0, 0.0, 500.0, NULL);
static cVarFloatRef kBoardslideExitNudgeSpeed("Physics_States_Boardslide", "kBoardslideExitNudgeSpeed", "Exit Nudge Speed", 0.75, 0.0, 4.0, NULL);
static cVarFloatRef kBoardslideWipeoutDeckSpeed("Physics_States_Boardslide", "kBoardslideWipeoutDeckSpeed", "Wipeout Deck Speed", 136.0, 0.0, 400.0, NULL);
static cVarFloatRef kBoardslideSideJumpScalar("Physics_States_Boardslide", "kBoardslideSideJumpScalar", "Side Jump Scalar", 0.9f, 0.0, 3.0, NULL);
static cVarFloatRef kBoardslideMatBlend("Physics_States_Boardslide", "kBoardslideMatBlend", "Boardslide Mat Blend", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kBoardslideNoise("Physics_States_Boardslide", "kBoardslideNoise", "Noise", 0.09f, 0.0, 1.0, NULL);
static cVarFloatRef kBoardslideTranslationForce("Physics_States_Boardslide", "kBoardslideTranslationForce", "Translation Control", 25.0, 0.0, 200.0, NULL);
static cVarFloatRef kPrepareJumpClearance("Physics_States_Boardslide", "kPrepareJumpClearance", "Prepare Jump Clearance", 0.12f, 0.0, 1.0, NULL);
static cVarFloatRef kPrepareJumpForce("Physics_States_Boardslide", "kPrepareJumpForce", "Prepare Jump Force", 201.0, 0.0, 300.0, NULL);
static cVarFloatRef kBoardslideJumpVert("Physics_Grinds_Jumping", "kBoardslideJumpVert", "boardslide Jump Vertical", 2.61f, 0.0, 6.0, NULL);

/**
  \brief Starts the grind with no wipeout impulse pending and no jump being prepared.
*/
// 0x82DC2228
void PhysState_Grind_Boardslide::Enter()
{
    PhysState_Grind_Common::Enter();
    mApplyWipeoutImpulse = false;
    mPreparingToJump = false;
}

/**
  \brief One frame on the rail: orientation to the rail normal, translation (or the prepare-jump push), pin
         force, friction, coping assistance, exit lean and the wheel spin.
*/
// 0x82DCE770
void PhysState_Grind_Boardslide::Update_Contact()
{
    OrientBoardToNormal();
    ApplyTranslation();
    ApplyPinForce();
    ApplyFriction(kBoardslideFriction_ThinRail, kBoardslideFriction_FatRail, kBoardslideFriction_Ledge);
    ApplyCopingAssistance();
    AssistExitLean();
    ManageWheelSpin();
}

/**
  \brief Leaving the rail without the player asking: off a ledge the board is nudged off; off a rail the
         skater wipes out (board stopped on the rail), with an impulse along the grind direction.
*/
// 0x82DC2270
void PhysState_Grind_Boardslide::Update_InvoluntaryExit()
{
    if (GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE)
    {
        ApplyExitNudge(kBoardslideExitNudgeForce, kBoardslideExitNudgeSpeed, false, false);
    }
    else
    {
        mApplyWipeoutImpulse = true;
        mWipeoutImpulse = GetProcessedPhysIn()->mGrindInvestigation.mGrindDir * kBoardslideWipeoutDeckSpeed;
        GetWipeout()->RegisterWipeoutRequest(Wipeout::kWipeoutBoardslideStopOnRail);
    }

    ClearWheelSpin();
}

/**
  \brief How much of a side jump off the rail the boardslide allows: only off a ledge.
  \return The side jump scalar, 0 on rails.
*/
// 0x82DC2370
float PhysState_Grind_Boardslide::GetGeometrySideJumpScalar() const
{
    if (GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE)
    {
        return kBoardslideSideJumpScalar;
    }
    return 0.0f;
}

/**
  \brief Turns the board across the rail: its X axis along the rail direction it already faces, the rail
         normal as up.
*/
// 0x82DCD5D8
void PhysState_Grind_Boardslide::OrientBoardToNormal()
{
    const rw::math::vpu::Vector3 xAxis = (rw::math::vpu::Dot(mGrindDir, GetProcessedPhysIn()->mDeckTransform.xAxis) > 0.0f) ? mGrindDir : -mGrindDir;
    const rw::math::vpu::Matrix44Affine target(xAxis, mGrindNormal, rw::math::vpu::Cross(xAxis, mGrindNormal), GetProcessedPhysIn()->mDeckTransform.wAxis);
    ReorientSkateboard(target, kBoardslideMatBlend, kBoardslideNoise);
}

/**
  \brief Moves the board along the rail's skew as the player steers; once a jump is being prepared, pushes
         the deck back towards the rail instead whenever it has drifted more than the clearance off it.
*/
// 0x82DCA688
void PhysState_Grind_Boardslide::ApplyTranslation()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    if (processedPhysIn->mPrepareJump)
    {
        mPreparingToJump = true;
    }

    if (mPreparingToJump)
    {
        const rw::math::vpu::Vector3 deckPos = processedPhysIn->mDeckTransform.wAxis;
        // Signed distance of the deck from the rail across it.
        const float offset = rw::math::vpu::Dot(deckPos - processedPhysIn->mGrindInvestigation.mPrimitiveLocation, mGrindSkew);
        if (fabsf(offset) > kPrepareJumpClearance)
        {
            const rw::math::vpu::Vector3 force = ((offset > 0.0f) ? -mGrindSkew : mGrindSkew) * kPrepareJumpForce;
            GetSkateboard()->ApplyWorldSpaceForceToDeck(force, deckPos);
            TheDebugOverlay::Get().DrawText2D(450, 480, xcore::tRGBA::kWhite, true, "center force");
        }
    }
    else
    {
        ApplyTranslationControl(kBoardslideTranslationForce);
    }
}

/**
  \brief The player can leave a ledge at will.
  \return True on a ledge when the player asks to exit the grind.
*/
// 0x82DBE608
bool PhysState_Grind_Boardslide::UserTriggeredExit() const
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    return (processedPhysIn->mGrindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE) ? processedPhysIn->mExitIfInGrind : false;
}

/**
  \brief Names a substate of the grind.
  \param substate  The grind substate.
  \return          The name (NULL, after an assert, for a substate the grind does not have).
*/
// 0x82DBE640
#line 161
const char *PhysState_Grind_Boardslide::GetTypeString(eGrindSubstate substate) const
{
    switch (substate)
    {
    case GRIND_SUBSTATE_CONTACT: return "Grind Boardslide Contact";
    case GRIND_SUBSTATE_INVOLUNTARY_EXIT: return "Grind Boardslide Inv. Exit";
    }
    XCORE_ASSERT(0);
    return NULL;
}

/**
  \brief The vertical speed of a jump out of the boardslide.
  \return The jump speed.
*/
// 0x82DC23B0
float PhysState_Grind_Boardslide::GetVerticalJump() const
{
    return kBoardslideJumpVert;
}

/**
  \brief Fills the common grind output and the grind type, and hands over a pending wipeout impulse.
  \param physOut_outArg  The output to fill.
*/
// 0x82DCA890
void PhysState_Grind_Boardslide::FillPhysOut(PhysOut *physOut_outArg) const
{
    PhysState_Grind_Common::FillPhysOut(physOut_outArg);
    physOut_outArg->GetGrinds()->SetGrindType(GRIND_TYPE_BOARDSLIDE);
    if (mApplyWipeoutImpulse)
    {
        physOut_outArg->GetPhysics()->SetIsImpulseForWipeout(true);
        physOut_outArg->GetPhysics()->SetWipeoutImpulse(mWipeoutImpulse);
    }
}

} // namespace Physics
} // namespace Sk8
