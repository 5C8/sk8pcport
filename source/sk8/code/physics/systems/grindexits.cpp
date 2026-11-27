// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindJumper: jumping out of grinds. Keeps the grind geometry of the last grind, regenerates the jump
/// energy, and launches the board off the grind (up the grind normal, sideways from the stick and the geometry).
#include "grindexits.h"

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor: no grind yet (a thin rail along x, normal up), full jump energy.
  \param processedPhysIn  The processed physics input.
  \param skateboard       The skateboard launched off grinds.
*/
// 0x82DD0960
#line 20
GrindJumper::GrindJumper(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard)
: mProcessedPhysIn(processedPhysIn),
  mSkateboard(skateboard),
  mJustJumpedFromGrind(false),
  mFramesToAvoidJumpingToGrinds(0),
  mGrindGeometryType(GRIND_GEOMETRY_TYPE_THIN_RAIL),
  mLastGrindType(GRIND_TYPE_5_O)
{
    mHighSideDir.mV = rw::math::vpu::detail::gIVector;
    mGrindNormal.mV = rw::math::vpu::detail::gJVector;
    mMostVerticalNormal.mV = rw::math::vpu::detail::gJVector;
    mGrindDir.mV = rw::math::vpu::detail::gIVector;
    mPrimitiveLocation.mV = __vspltisw(0);
    mJumpEnergyFraction = 1.0f;
}

#line 35
static cVarIntRef kTrajSelectorAvoidGrindFrames("Physics_Grinds_Jumping", "kTrajSelectorAvoidGrindFrames", "Traj Selector Avoid Grind Frames", 10, 0, 200, NULL);

/**
  \brief Counts down the frames the trajectory selector keeps away from grinds (or restarts the count), and tells
         the physics input while it runs.
  \param reset  True to restart the count at kTrajSelectorAvoidGrindFrames.
*/
// 0x82DD5BE0
#line 38
void GrindJumper::UpdateTrajectoryInput(bool reset)
{
    int framesToAvoid;
    if (reset)
    {
        framesToAvoid = kTrajSelectorAvoidGrindFrames;
    }
    else
    {
        framesToAvoid = mFramesToAvoidJumpingToGrinds - 1;
        if (framesToAvoid < 0)
        {
            framesToAvoid = 0;
        }
    }
    mFramesToAvoidJumpingToGrinds = framesToAvoid;

    if (framesToAvoid > 0)
    {
        mProcessedPhysIn->mLowEnergyJumpAvoidGrinds = true;
    }
}

/**
  \brief Keeps the geometry of the grind being investigated and the last grind type for the next jump.
  \param grindInvestigation  The grind investigation.
*/
// 0x82DD5C50
#line 60
void GrindJumper::Update_GrindExits(const GrindInvestigation *grindInvestigation)
{
    mJustJumpedFromGrind = false;
    UpdateTrajectoryInput(false);

    if (grindInvestigation->mIsGrindPossible)
    {
        mGrindGeometryType = grindInvestigation->mGrindGeometry.mGrindGeometryType;
        mMostVerticalNormal = grindInvestigation->mGrindGeometry.mUpmostNormal;
        mHighSideDir = grindInvestigation->mGrindGeometry.mHighSideDir;
        mGrindNormal = grindInvestigation->mGrindNormal;
        mGrindDir = grindInvestigation->mGrindDir;
        mPrimitiveLocation = grindInvestigation->mPrimitiveLocation;
    }

    const eGrindType grindType = mProcessedPhysIn->mGrindType;
    if (grindType != GRIND_TYPE_NONE)
    {
        mLastGrindType = grindType;
    }
}

#line 87
static cVarFloatRef kJumpEnergyRegeneration("Physics_Grinds_Jumping", "kJumpEnergyRegeneration", "Jump Energy Regeneration", 0.0035f, 0.0, 0.2f, NULL);
static cVarFloatRef kJumpEnergyMinGrind("Physics_Grinds_Jumping", "kJumpEnergyMinGrind", "Jump Energy Min Grind", 0.15f, 0.0, 0.5, NULL);

/**
  \brief Regenerates the jump energy (up to full).
  \param grindInvestigation_outArg  The grind investigation (unused).
*/
// 0x82DD5D28
#line 91
void GrindJumper::Update_JumpEnergy(GrindInvestigation *grindInvestigation_outArg)
{
    mJumpEnergyFraction = rw::math::vpu::Min(1.0f, kJumpEnergyRegeneration + mJumpEnergyFraction);
}

/**
  \brief Updates the grind geometry kept for jumps and the jump energy.
  \param grindInvestigation_outArg  The grind investigation.
*/
// 0x82DD5D68
#line 106
void GrindJumper::Update(GrindInvestigation *grindInvestigation_outArg)
{
    Update_GrindExits(grindInvestigation_outArg);
    Update_JumpEnergy(grindInvestigation_outArg);
}

#line 116
static cVarFloatRef kGrindCommonJumpSide("Physics_Grinds_Jumping", "kGrindCommonJumpSide", "Jump Side Control", 1.8f, 0.0, 6.0, NULL);
static cVarFloatRef kGrindCommonJumpVertScalar("Physics_Grinds_Jumping", "kGrindCommonJumpVertScalar", "Jump Vert Global Scalar", 1.03f, 0.9f, 1.8f, NULL);
static cVarFloatRef kJumpEnergyCost("Physics_Grinds_Jumping", "kJumpEnergyCost", "Jump Energy Cost", 0.6f, 0.0, 1.0, NULL);
static cVarFloatRef kSideJumpEnergy("Physics_Grinds_Jumping", "kSideJumpEnergy", "Side Jump Energy", 0.31f, 0.0, 1.0, NULL);
static cVarFloatRef kMinSideJumpLowEnergy("Physics_Grinds_Jumping", "kMinSideJumpLowEnergy", "Min Side Jump Low Energy", 0.42f, 0.0, 1.0, NULL);
static cVarFloatRef kJumpNormalVertFraction("Physics_Grinds_Jumping", "kJumpNormalVertFraction", "Jump Normal Vert Fraction", 0.5, 0.0, 1.0, NULL);
static cVarFloatRef kTipslideSideJump("Physics_Grinds_Jumping", "kTipslideSideJump", "Tipslide Side Jump", 0.291f, 0.0, 1.0, NULL);
static cVarFloatRef kBackslashSideJump("Physics_Grinds_Jumping", "kBackslashSideJump", "Backslash Side Jump", 0.1093f, 0.0, 1.0, NULL);

/**
  \brief Launches the board off the grind: the velocity loses its part along the jump direction (the grind normal,
         tilted towards the most vertical normal, or for tip slides and backslashes towards the deck's side) and
         gains the vertical jump along it, plus a side jump from the left stick across the grind and away from the
         high side of the geometry, limited to kGrindCommonJumpSide. Low on jump energy, the side jump is at least
         kMinSideJumpLowEnergy and the trajectory selector keeps away from grinds for a while. Costs jump energy.
  \param geometrySideJumpScalar  How far the geometry pushes the jump off its high side (not on thin rails).
  \param verticalJump      The vertical jump speed.
  \return                        The launch velocity given to the board.
*/
// 0x82DE5E68
#line 126
rw::math::vpu::Vector3 GrindJumper::LaunchSkateboard(float geometrySideJumpScalar, float verticalJump)
{
    rw::math::vpu::Vector3 velocity = mProcessedPhysIn->mVelocity;
    rw::math::vpu::Vector3 jumpDir = mGrindNormal;

    rw::math::vpu::Vector3 jumpNormal;
    const bool isBackslash = mLastGrindType == GRIND_TYPE_BACKSLASH;
    if (mLastGrindType == GRIND_TYPE_TIPSLIDE || isBackslash)
    {
        // Tip slides and backslashes lean the jump to the side of the grind the deck is on.
        const rw::math::vpu::Vector3 toDeck = mProcessedPhysIn->mDeckTransform.wAxis - mPrimitiveLocation;
        const rw::math::vpu::Vector3 grindSide = rw::math::vpu::Cross(mGrindNormal, mGrindDir);
        const rw::math::vpu::Vector3 deckSide = rw::math::vpu::Dot(grindSide, toDeck) > 0.0f ? grindSide : -grindSide;
        jumpNormal = mGrindNormal + deckSide * (isBackslash ? -kBackslashSideJump : kTipslideSideJump);
    }
    else
    {
        jumpNormal = mMostVerticalNormal * kJumpNormalVertFraction + mGrindNormal * (1.0f - kJumpNormalVertFraction);
    }

    const float jumpNormalLength = rw::math::vpu::Magnitude(jumpNormal);
    if (jumpNormalLength > 0.1f)
    {
        jumpDir = jumpNormal / jumpNormalLength;
    }

    // Replace the velocity along the jump direction with the vertical jump.
    velocity = velocity - jumpDir * rw::math::vpu::Dot(velocity, jumpDir);
    velocity = jumpDir * (kGrindCommonJumpVertScalar * verticalJump) + velocity;

    // The side jump from the left stick, across the grind.
    float sideJump = mProcessedPhysIn->mLeftAnalogLR;
    const rw::math::vpu::Vector3 jumpSide = rw::math::vpu::Cross(mGrindDir, jumpDir);
    if (mJumpEnergyFraction < kSideJumpEnergy)
    {
        if (sideJump < 0.0f)
        {
            sideJump = rw::math::vpu::Min(sideJump, -kMinSideJumpLowEnergy);
        }
        else if (sideJump > 0.0f)
        {
            sideJump = rw::math::vpu::Max(sideJump, static_cast<float>(kMinSideJumpLowEnergy));
        }
        else
        {
            // No stick: jump to the side the deck is on.
            sideJump = rw::math::vpu::Dot(mProcessedPhysIn->mDeckTransform.wAxis - mProcessedPhysIn->mGrindInvestigation.mPrimitiveLocation, jumpSide) > 0.0f
                           ? kMinSideJumpLowEnergy : -kMinSideJumpLowEnergy;
        }
        UpdateTrajectoryInput(true);
        TheDebugOverlay::Get().DrawText2D(400, 585, xcore::tRGBA::kWhite, true, "avoiding grinds!");
    }

    rw::math::vpu::Vector3 sideVelocity = jumpSide * (kGrindCommonJumpSide * sideJump)
                                          - mHighSideDir * (mGrindGeometryType != GRIND_GEOMETRY_TYPE_THIN_RAIL ? geometrySideJumpScalar : 0.0f);
    const float sideSpeed = rw::math::vpu::Magnitude(sideVelocity);
    if (sideSpeed > kGrindCommonJumpSide)
    {
        sideVelocity = sideVelocity * (kGrindCommonJumpSide / sideSpeed);
    }
    velocity += sideVelocity;
    mSkateboard->SetVelocity(velocity);

    mJustJumpedFromGrind = true;
    mJumpEnergyFraction = rw::math::vpu::Max(0.0f, mJumpEnergyFraction - kJumpEnergyCost);
    return velocity;
}

/**
  \brief Fills the grind output: whether the skater just jumped out of a grind.
  \param physOut_outArg  The output to fill.
*/
// 0x82DD0A00
#line 245
void GrindJumper::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetGrinds()->SetDidJump(mJustJumpedFromGrind);
}

} // namespace Physics
} // namespace Sk8
