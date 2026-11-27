// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindInvestigator: looks for a grind the skater can start (board slide, 50-50, tip slide, 5-0) from
/// the grind collision tests of the deck, trucks and tips, with the entry angle and distance tests, and otherwise for
/// a primitive to hang on.
#include "grindinvestigator.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_grinds.h"
#include "physics/collision/grindcollision.h"
#include "physics/collision/grindgeometry.h"
#include "physics/grindutils.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/systems/grindengagement.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

static const float kMaxSpeedForConeAngleZVsSpeedGraph = 20.0f;

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor: no frames counted, no hang primitive.
  \param processedPhysIn  The processed physics input.
  \param skateboard       The skateboard.
  \param grindCollision   The grind collision tests.
*/
// 0x82DD2FD0
#line 31
GrindInvestigator::GrindInvestigator(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, GrindCollision *grindCollision)
: mProcessedPhysIn(processedPhysIn),
  mSkateboard(skateboard),
  mCollision(grindCollision),
  mAvoidGrindFrames(0),
  mAvoid5_OFrames(0),
  mGroundFrames(0),
  mGroundToBoardslideTimer(0),
  mNonGroundFrames(0),
  mHangPrimitiveExisted(false)
{
    mLastVelocity.mV = __vspltisw(0);
}

/**
  \brief Looks for a grind and, when there is one, points its direction along the travel.
  \param grindForbidden  True when no grind may start (a hang primitive is still looked for).
  \return                The grind investigation.
*/
// 0x82DEEB90
#line 37
GrindInvestigation GrindInvestigator::Update(const bool grindForbidden)
{
    GrindInvestigation result = CheckForLocalGrind(grindForbidden);
    if (result.mIsGrindPossible)
    {
        result.mGrindDir = CalcGrindDir(result.mGrindPrimitive);
    }

    DebugDraw();

    mLastVelocity = mProcessedPhysIn->mVelocity;
    return result;
}

/**
  \brief The direction of a grind primitive, pointing along the skater's velocity.
  \param primitive  The grind primitive.
  \return           The unit grind direction.
*/
// 0x82DD3018
#line 63
rw::math::vpu::Vector3 GrindInvestigator::CalcGrindDir(const GrindPrimitive &primitive) const
{
    rw::math::vpu::Vector3 grindDir = GrindUtils::CalcNormalizedGrindDir(primitive);
    if (static_cast<float>(rw::math::vpu::Dot(grindDir, mProcessedPhysIn->mVelocity)) < 0.0f)
    {
        grindDir = grindDir * -1.0f;
    }
    return grindDir;
}

#line 75
static cVarIntRef kGrindExitFrames("Physics_GrindInvestigator", "kGrindExitFrames", "Grind Exit Frames", 70, 0, 120, NULL);
static cVarFloatRef kGroundToBoardslideSpeed("Physics_GrindInvestigator", "kGroundToBoardslideSpeed", "Ground To Boardslide Speed", 0.8f, 0.0, 2.0, NULL);

/**
  \brief Looks for a local grind: first the grind type the skater is in, then 50-50, 5-0, tip slide and board slide in
         turn. While grinds are forbidden, or for a while after leaving one, and when none is found, looks for a
         primitive the trucks, deck or tips touch to hang on. Also counts the frames on and off the ground, to avoid
         grinds and 5-0s, and of slow ground boardsliding.
  \param grindForbidden  True when no grind may start.
  \return                The grind found, or an investigation without a grind (with the hang primitive, if any).
*/
// 0x82DECE68
#line 79
GrindInvestigation GrindInvestigator::CheckForLocalGrind(const bool grindForbidden)
{
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    const ePhysicsState physicsState = processedPhysIn->mPhysicsState;
    const bool slowGroundBoardslide = mHangPrimitiveExisted && physicsState == PHYSICS_STATE_PHYSICS_GROUND && processedPhysIn->mNumWheelsInContact < 2
                                      && processedPhysIn->mDeckSpeed < kGroundToBoardslideSpeed;

    mGroundToBoardslideTimer = slowGroundBoardslide ? mGroundToBoardslideTimer + 1 : 0;
    const bool involuntaryExit = processedPhysIn->mGrindSubstate == GRIND_SUBSTATE_INVOLUNTARY_EXIT;
    if (involuntaryExit)
    {
        mAvoidGrindFrames = kGrindExitFrames;
    }
    else
    {
        int avoidGrindFrames = mAvoidGrindFrames - 1;
        if (avoidGrindFrames < 0)
        {
            avoidGrindFrames = 0;
        }
        mAvoidGrindFrames = avoidGrindFrames;
    }
    int avoid5_OFrames = mAvoid5_OFrames - 1;
    if (avoid5_OFrames < 0)
    {
        avoid5_OFrames = 0;
    }
    mAvoid5_OFrames = avoid5_OFrames;
    const bool onGround = processedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_GROUND;
    mGroundFrames = onGround ? mGroundFrames + 1 : 0;
    mNonGroundFrames = onGround ? 0 : mNonGroundFrames + 1;

    GrindInvestigation defaultResult;
    defaultResult.mIsGrindPossible = false;
    defaultResult.mHangPrimitiveExists = false;

    if (mCollision->GetNearbyPrimitives().mNumResults > 0)
    {
        GrindCollTestResultPair truckCollisions;
        GrindCollTestResultPair tipCollisions;
        GrindCollTestResult boardslideCollision;

        if (!grindForbidden && (mAvoidGrindFrames == 0 || involuntaryExit))
        {
            GrindInvestigation test5050;
            GrindInvestigation testTipslide;
            GrindInvestigation testBoardslide;

            // The grind the skater is in first.
            switch (physicsState)
            {
            case PHYSICS_STATE_GRIND_5050:
            case PHYSICS_STATE_GRIND_5_O:
                {
                    truckCollisions = mCollision->CalcTruckCollisions();
                    test5050 = CheckFor5050(truckCollisions);
                    if (test5050.mIsGrindPossible)
                    {
                        return test5050;
                    }

                    const GrindInvestigation test5_O = CheckFor5_O(truckCollisions);
                    if (test5_O.mIsGrindPossible)
                    {
                        return test5_O;
                    }
                }
                break;

            case PHYSICS_STATE_GRIND_TIPSLIDE:
            case PHYSICS_STATE_GRIND_BACKSLASH:
                tipCollisions = mCollision->CalcTipCollisions();
                testTipslide = CheckForTipslide(tipCollisions);
                if (testTipslide.mIsGrindPossible)
                {
                    return testTipslide;
                }
                break;

            case PHYSICS_STATE_GRIND_BOARDSLIDE:
                boardslideCollision = mCollision->CalcBoardslideCollision();
                testBoardslide = CheckForBoardSlide(boardslideCollision);
                if (testBoardslide.mIsGrindPossible)
                {
                    return testBoardslide;
                }
                break;

            default:
                break;
            }

            // Then every grind type in turn (the tests already made are not repeated).
            if (!truckCollisions.mTestPerformed)
            {
                truckCollisions = mCollision->CalcTruckCollisions();
                test5050 = CheckFor5050(truckCollisions);
            }

            if (test5050.mIsGrindPossible)
            {
                return test5050;
            }

            {
                const GrindInvestigation test5_O = CheckFor5_O(truckCollisions);
                if (test5_O.mIsGrindPossible)
                {
                    return test5_O;
                }
            }

            if (!tipCollisions.mTestPerformed)
            {
                tipCollisions = mCollision->CalcTipCollisions();
                testTipslide = CheckForTipslide(tipCollisions);
            }

            if (testTipslide.mIsGrindPossible)
            {
                return testTipslide;
            }

            if (!boardslideCollision.mTestPerformed)
            {
                boardslideCollision = mCollision->CalcBoardslideCollision();
                testBoardslide = CheckForBoardSlide(boardslideCollision);
            }

            if (testBoardslide.mIsGrindPossible)
            {
                return testBoardslide;
            }
        }

        // No grind: a primitive the trucks, the deck or the tips touch to hang on.
        bool hangIsBoardslide = false;
        rw::math::vpu::Vector3 hangPrimitiveLocation = rw::math::vpu::GetVector3_Zero();
        int nearbyPrimitivesIndex;

        if (!truckCollisions.mTestPerformed)
        {
            truckCollisions = mCollision->CalcTruckCollisions();
        }

        bool truckHit = true;
        if (truckCollisions.mFront.mHit)
        {
            nearbyPrimitivesIndex = truckCollisions.mFront.mNearbyPrimitivesIndex;
            hangPrimitiveLocation = truckCollisions.mFront.mCustomCollInfo.mCollisionPoint;
        }
        else if (truckCollisions.mRear.mHit)
        {
            nearbyPrimitivesIndex = truckCollisions.mRear.mNearbyPrimitivesIndex;
            hangPrimitiveLocation = truckCollisions.mRear.mCustomCollInfo.mCollisionPoint;
        }
        else
        {
            truckHit = false;
        }

        bool found = true;
        if (!truckHit || nearbyPrimitivesIndex == -1)
        {
            if (!boardslideCollision.mTestPerformed)
            {
                boardslideCollision = mCollision->CalcBoardslideCollision();
            }

            if (boardslideCollision.mHit)
            {
                hangIsBoardslide = true;
                hangPrimitiveLocation = boardslideCollision.mCustomCollInfo.mCollisionPoint;
                nearbyPrimitivesIndex = boardslideCollision.mNearbyPrimitivesIndex;
            }

            if (!boardslideCollision.mHit || nearbyPrimitivesIndex == -1)
            {
                if (!tipCollisions.mTestPerformed)
                {
                    tipCollisions = mCollision->CalcTipCollisions();
                }

                if (tipCollisions.mFront.mHit)
                {
                    nearbyPrimitivesIndex = tipCollisions.mFront.mNearbyPrimitivesIndex;
                    hangPrimitiveLocation = tipCollisions.mFront.mCustomCollInfo.mCollisionPoint;
                }
                else if (tipCollisions.mRear.mHit)
                {
                    nearbyPrimitivesIndex = tipCollisions.mRear.mNearbyPrimitivesIndex;
                    hangPrimitiveLocation = tipCollisions.mRear.mCustomCollInfo.mCollisionPoint;
                }
                else
                {
                    found = false;
                }
            }
        }

        if (found && nearbyPrimitivesIndex > -1)
        {
            defaultResult.mHangPrimitive = mCollision->GetNearbyPrimitives().mPrimitives[nearbyPrimitivesIndex];
            defaultResult.mHangPrimitiveLocation = hangPrimitiveLocation;
            defaultResult.mHangPrimitiveExists = true;
            defaultResult.mHangPrimitiveIsBoardslide = hangIsBoardslide;
        }
    }

    defaultResult.mIsGrindPossible = false;
    mHangPrimitiveExisted = defaultResult.mHangPrimitiveExists;
    return defaultResult;
}

#line 289
static cVarFloatRef kLooseEndRiseThresh("Physics_GrindInvestigator", "kLooseEndRiseThresh", "Loose End Rise Thresh", 0.19f, 0.0, 1.0, NULL);
static cVarFloatRef k5_OBadAngle("Physics_GrindInvestigator", "k5_OBadAngle", "5_O Bad Angle Deg", 10.0, 0.0, 25.0, NULL);
static cVarFloatRef kHorizontalGrindAvoidSpeed("Physics_GrindInvestigator", "kHorizontalGrindAvoidSpeed", "Horizontal Grind Avoid Speed", 3.5, 0.0, 25.0, NULL);

static cVarIntRef kMinNonGroundStairFrames("Physics_GrindInvestigator", "kMinNonGroundStairFrames", "Min Non-Ground Stair Frames", 20, 0, 120, NULL);

/**
  \brief Adjusts an investigation for the grind geometry: no tip slide on stairs soon after leaving the ground, no
         board slide on stairs, a tip slide that is really a backslash becomes one, no grind against the balance
         lean or fast across a rail towards its high side, and 5-0s on ledges only with the loose end over the ledge
         (which then must rise when it is too low).
  \param grindInvestigation_outArg  The investigation to adjust.
  \param balanceLeanAngleDeg        The balance's exit lean angle in degrees.
  \param balanceLeanHighSideDir     The high side the balance leans away from.
*/
// 0x82DDD950
#line 296
void GrindInvestigator::TweakForGeometry(GrindInvestigation *grindInvestigation_outArg, float balanceLeanAngleDeg, const rw::math::vpu::Vector3 &balanceLeanHighSideDir)
{
    if (grindInvestigation_outArg->mGrindType == GRIND_TYPE_TIPSLIDE && grindInvestigation_outArg->mGrindGeometry.mIsStair
        && mProcessedPhysIn->mPhysicsCategory != PHYSICS_CATEGORY_GRIND && mNonGroundFrames < kMinNonGroundStairFrames)
    {
        grindInvestigation_outArg->mIsGrindPossible = false;
        TheDebugOverlay::Get().DrawText2D(500, 540, xcore::tRGBA::kWhite, true, "no tipslide on stairs now");
    }

    if (grindInvestigation_outArg->mGrindType == GRIND_TYPE_BOARDSLIDE && grindInvestigation_outArg->mGrindGeometry.mIsStair)
    {
        grindInvestigation_outArg->mIsGrindPossible = false;
        TheDebugOverlay::Get().DrawText2D(500, 540, xcore::tRGBA::kWhite, true, "no boardslide on stairs");
    }

    if (grindInvestigation_outArg->mIsGrindPossible && IsTipslideABackslash(grindInvestigation_outArg))
    {
        grindInvestigation_outArg->mGrindType = GRIND_TYPE_BACKSLASH;
    }

    if (grindInvestigation_outArg->mIsGrindPossible && balanceLeanAngleDeg > 0.0f
        && grindInvestigation_outArg->mGrindGeometry.mGrindGeometryType != GRIND_GEOMETRY_TYPE_LEDGE)
    {
        if (rw::math::vpu::Dot(balanceLeanHighSideDir, grindInvestigation_outArg->mGrindGeometry.mHighSideDir) < 0.0f)
        {
            grindInvestigation_outArg->mIsGrindPossible = false;
            TheDebugOverlay::Get().DrawText2D(500, 540, xcore::tRGBA::kWhite, true, "no grind against lean");
        }
    }

    // Fast across a rail or ledge towards its high side: no grind.
    if (grindInvestigation_outArg->mIsGrindPossible && grindInvestigation_outArg->mGrindGeometry.mGrindGeometryType != GRIND_GEOMETRY_TYPE_THIN_RAIL)
    {
        const rw::math::vpu::Vector3 velocity = mProcessedPhysIn->mVelocity;
        const float avoidSpeedSquared = kHorizontalGrindAvoidSpeed * kHorizontalGrindAvoidSpeed;
        rw::math::vpu::Vector3 acrossVelocity = grindInvestigation_outArg->mGrindDir * rw::math::vpu::Dot(grindInvestigation_outArg->mGrindDir, velocity) - velocity;
        acrossVelocity.SetY(0.0f);
        if (static_cast<float>(rw::math::vpu::Dot(acrossVelocity, acrossVelocity)) > avoidSpeedSquared)
        {
            if (rw::math::vpu::Dot(velocity, grindInvestigation_outArg->mGrindGeometry.mHighSideDir) < 0.0f)
            {
                grindInvestigation_outArg->mIsGrindPossible = false;
                TheDebugOverlay::Get().DrawText2D(510, 535, xcore::tRGBA::kWhite, true, "hs nogrind");
            }
        }
    }

    if (grindInvestigation_outArg->mGrindType == GRIND_TYPE_5_O && grindInvestigation_outArg->mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE)
    {
        if (mAvoid5_OFrames > 0)
        {
            grindInvestigation_outArg->mIsGrindPossible = false;
        }
        else
        {
            // The loose end of the deck, over the ledge, must not be below the ledge.
            rw::math::vpu::Vector3 looseEndDir = mProcessedPhysIn->mDeckTransform.zAxis;
            if (grindInvestigation_outArg->mGrindOnFront)
            {
                looseEndDir = looseEndDir * -1.0f;
            }

            if (rw::math::vpu::Dot(looseEndDir, grindInvestigation_outArg->mGrindGeometry.mHighSideDir) > 0.0f)
            {
                const float looseEndRise = rw::math::vpu::Dot(looseEndDir, grindInvestigation_outArg->mGrindGeometry.mUpmostNormal);
                grindInvestigation_outArg->mLooseEndMustRise = looseEndRise < kLooseEndRiseThresh;
                if (looseEndRise < 0.0f)
                {
                    grindInvestigation_outArg->mIsGrindPossible = false;
                    mAvoid5_OFrames = 30;
                    TheDebugOverlay::Get().DrawText2D(500, 520, xcore::tRGBA::kWhite, true, "5_O bad");
                }
            }
        }
    }
}

/**
  \brief Whether a tip slide is a backslash: the deck is on the higher side of a certain, uneven grind geometry.
  \param grindInvestigation  The investigation.
  \return                    True for a backslash.
*/
// 0x82DD31C0
#line 414
bool GrindInvestigator::IsTipslideABackslash(const GrindInvestigation *grindInvestigation) const
{
    if (grindInvestigation->mGrindType != GRIND_TYPE_TIPSLIDE || mProcessedPhysIn->mPhysicsState == PHYSICS_STATE_GRIND_TIPSLIDE
        || grindInvestigation->mGrindGeometry.mUncertain)
    {
        return false;
    }

    const rw::math::vpu::Vector3 toLine1HitPos = grindInvestigation->mGrindGeometry.mLine1HitPos - grindInvestigation->mPrimitiveLocation;
    const rw::math::vpu::Vector3 toLine2HitPos = grindInvestigation->mGrindGeometry.mLine2HitPos - grindInvestigation->mPrimitiveLocation;
    const rw::math::vpu::VecFloat line1Height = rw::math::vpu::Dot(toLine1HitPos, grindInvestigation->mGrindGeometry.mUpmostNormal);
    const rw::math::vpu::VecFloat line2Height = rw::math::vpu::Dot(toLine2HitPos, grindInvestigation->mGrindGeometry.mUpmostNormal);
    if (rw::math::vpu::Abs(static_cast<float>(line1Height) - static_cast<float>(line2Height)) <= GrindGeometryAnalyzer::GetGeometryCollisionOffset() * 0.1f)
    {
        return false;
    }

    const rw::math::vpu::Vector3 *toHighSide = &toLine1HitPos;
    if (static_cast<float>(line1Height) <= static_cast<float>(line2Height))
    {
        toHighSide = &toLine2HitPos;
    }

    if (rw::math::vpu::Dot(mProcessedPhysIn->mDeckTransform.wAxis - grindInvestigation->mPrimitiveLocation, *toHighSide) > 0.0f)
    {
        return true;
    }
    return false;
}

/**
  \brief Whether the skater's velocity across the upmost normal lies within an angle of the grind direction (either
         way along it). Too slow counts as within.
  \param primitiveTangent  The grind direction.
  \param angleDeg          The largest angle in degrees.
  \return                  True when within.
*/
// 0x82DDDEA0
#line 454
bool GrindInvestigator::EntryAngleTest(const rw::math::vpu::Vector3 &primitiveTangent, float angleDeg) const
{
    const rw::math::vpu::Vector3 upmostNormal = GrindUtils::CalcUpmostNormal(primitiveTangent);
    const rw::math::vpu::Vector3 flatVelocity = mProcessedPhysIn->mVelocity - upmostNormal * rw::math::vpu::Dot(mProcessedPhysIn->mVelocity, upmostNormal);
    const float flatSpeed = rw::math::vpu::Magnitude(flatVelocity);
    if (flatSpeed <= 0.001f)
    {
        return true;
    }

    bool isWithin = false;
    const rw::math::vpu::Vector3 flatDir = flatVelocity / flatSpeed;
    float cosAngle = rw::math::vpu::Dot(flatDir, primitiveTangent);
    if (cosAngle < 0.0f)
    {
        cosAngle = rw::math::vpu::Dot(flatDir, -primitiveTangent);
    }

    if (cosAngle > static_cast<float>(rw::math::vpu::Cos(rw::math::vpu::VecFloat(angleDeg * rw::math::fpu::DEGREES_TO_RADIANS))))
    {
        isWithin = true;
    }
    return isWithin;
}

#line 485
static cVarFloatRef kGDMinSpeedForAcuteAngle("Physics_GrindDetector", "kGDMinSpeedForAcuteAngle", "Min Speed For Acute Angle", 0.8f, 0.0, 5.0, NULL);
static cVarFloatRef kGDCopingVert("Physics_GrindDetector", "kGDCopingVert", "Coping Vert", 0.94f, 0.0, 1.0, NULL);
static cVarFloatRef kGDBelowVert("Physics_GrindDetector", "kGDBelowVert", "Below Vert", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kAirEntryAngle("Physics_GrindDetector", "kAirEntryAngle", "Air Entry Angle Deg", 30.0, 0.0, 90.0, NULL);
static cVarFloatRef kChangeEntryAngle("Physics_GrindDetector", "kChangeEntryAngle", "Change Entry Angle Deg", 24.0, 0.0, 90.0, NULL);
static cVarFloatRef kStayEntryAngle("Physics_GrindDetector", "kStayEntryAngle", "Stay Entry Angle Deg", 90.0, 0.0, 90.0, NULL);
static cVarFloatRef kAboveEntryAngle("Physics_GrindDetector", "kAboveEntryAngle", "Above Entry Angle Deg", 17.0, 0.0, 90.0, NULL);
static cVarFloatRef kMaxAirDV("Physics_GrindDetector", "kMaxAirDV", "Max Air DV", 3.2f, 0.0, 20.0, NULL);
static cVarFloatRef kMaxCopingDV0("Physics_GrindDetector", "kMaxCopingDV0", "Max Coping DV 0", 5.2f, 0.0, 20.0, NULL);
static cVarFloatRef kMaxCopingDV1("Physics_GrindDetector", "kMaxCopingDV1", "Max Coping DV 1", 2.8f, 0.0, 20.0, NULL);

static cVarBoolRef kSpamGrindEntryAngle("Physics_GrindDetector", "kSpamGrindEntryAngle", "kSpamGrindEntryAngle", false, NULL);

/**
  \brief Classifies how the skater enters a grind and whether the entry is acute enough for it: staying in or
         changing grinds and riding onto it from above take an entry angle test, riding up from below or into a
         coping limit the velocity change, and air and drop-in entries always pass.
  \param testingForState         The grind state tested.
  \param grindEntryType_outArg   Receives the entry type.
  \param primitiveTangent        The grind direction.
  \param dropInGrindType         True when the grind type can be dropped into.
  \return                        True when the entry is acute enough.
*/
// 0x82DDE0A8
#line 507
bool GrindInvestigator::IsEntryAngleAcuteEnough(ePhysicsState testingForState, eGrindEntryType *grindEntryType_outArg, const rw::math::vpu::Vector3 &primitiveTangent, bool dropInGrindType) const
{
    eGrindEntryType grindEntryType = GRIND_ENTRY_AIR_TO_GRIND;
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    const ePhysicsCategory physicsCategory = processedPhysIn->mPhysicsCategory;
    if (physicsCategory == PHYSICS_CATEGORY_GRIND || processedPhysIn->mPhysicsState == PHYSICS_STATE_NONSPECIFIC)
    {
        const ePhysicsState physicsState = processedPhysIn->mPhysicsState;
        const bool stayInGrind = testingForState == physicsState || (testingForState == PHYSICS_STATE_GRIND_TIPSLIDE && physicsState == PHYSICS_STATE_GRIND_BACKSLASH);
        grindEntryType = stayInGrind ? GRIND_ENTRY_STAY_IN_GRIND : GRIND_ENTRY_GRIND_TO_GRIND;
    }
    else if (physicsCategory == PHYSICS_CATEGORY_GROUND)
    {
        if (dropInGrindType && processedPhysIn->mDeckSpeed < GrindEngagement::GetMaxDropInSpeed())
        {
            grindEntryType = GRIND_ENTRY_DROP_IN;
        }
        else
        {
            const float approachSlopeSine = GrindUtils::CalcApproachSlopeSine(primitiveTangent, processedPhysIn->mVelocity);
            if (approachSlopeSine > 0.96f)
            {
                grindEntryType = GRIND_ENTRY_RIDE_INTO_COPING;
            }
            else
            {
                grindEntryType = approachSlopeSine > 0.25f ? GRIND_ENTRY_RIDE_FROM_BELOW : GRIND_ENTRY_RIDE_FROM_ABOVE;
            }
        }
    }

    bool isAcuteEnough = false;
    switch (grindEntryType)
    {
    case GRIND_ENTRY_AIR_TO_GRIND:
    case GRIND_ENTRY_DROP_IN:
        isAcuteEnough = true;
        break;

    case GRIND_ENTRY_STAY_IN_GRIND:
        isAcuteEnough = EntryAngleTest(primitiveTangent, kStayEntryAngle);
        break;

    case GRIND_ENTRY_GRIND_TO_GRIND:
        isAcuteEnough = EntryAngleTest(primitiveTangent, kChangeEntryAngle);
        break;

    case GRIND_ENTRY_RIDE_FROM_ABOVE:
        isAcuteEnough = EntryAngleTest(primitiveTangent, kAboveEntryAngle);
        break;

    case GRIND_ENTRY_RIDE_FROM_BELOW:
    case GRIND_ENTRY_RIDE_INTO_COPING:
        {
            // The velocity change onto the grind must be small enough: less the more the velocity is across the
            // grind, scaled by the approach slope.
            const rw::math::vpu::Vector3 velocity = processedPhysIn->mVelocity;
            const float speedSquared = rw::math::vpu::Dot(velocity, velocity);
            const rw::math::vpu::Vector3 velocityChange = primitiveTangent * rw::math::vpu::Dot(velocity, primitiveTangent) - velocity;
            const float velocityChangeSquared = rw::math::vpu::Dot(velocityChange, velocityChange);
            float acrossFraction;
            if (speedSquared <= 0.002f)
            {
                acrossFraction = 1.0f;
            }
            else
            {
                acrossFraction = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(velocityChangeSquared / speedSquared));
            }

            const float approachSlopeSine = GrindUtils::CalcApproachSlopeSine(primitiveTangent, processedPhysIn->mVelocity);
            const float slopeScalar = TheGlobalAttributeCollection::Get().physics_grinds_default->DVEntryThreshScalarVsSinSlope().Evaluate(approachSlopeSine);
            const float maxVelocityChange = ((kMaxCopingDV0 - kMaxCopingDV1) * (1.0f - acrossFraction) + kMaxCopingDV1) * slopeScalar;
            isAcuteEnough = velocityChangeSquared < maxVelocityChange * maxVelocityChange;
            TheDebugOverlay::Get().DrawText2D(500, 380, xcore::tRGBA::kWhite, true, "sine slope %f scalar %f : %s", approachSlopeSine, slopeScalar, isAcuteEnough ? "pass" : "fail");
        }
        break;

    default:













































































        XCORE_ASSERT(0); // an entry type without a test
        break;
    }

    if (kSpamGrindEntryAngle)
    {
        const char *stateName;
        int row;
        switch (testingForState)
        {
        case PHYSICS_STATE_GRIND_TIPSLIDE: stateName = "tipslide"; row = 0; break;
        case PHYSICS_STATE_GRIND_BOARDSLIDE: stateName = "boardslide"; row = 1; break;
        case PHYSICS_STATE_GRIND_5050: stateName = "5050"; row = 2; break;
        case PHYSICS_STATE_GRIND_5_O: stateName = "5_O"; row = 3; break;
        default: stateName = "?grind?"; row = 4; break;
        }
        TheDebugOverlay::Get().DrawText2D(500, 380 + row * 16, xcore::tRGBA::kWhite, true, "%s entry %d : %s", stateName, grindEntryType, isAcuteEnough ? "pass" : "fail");
    }

    *grindEntryType_outArg = grindEntryType;
    return isAcuteEnough;
}

/**
  \brief Whether a point is close enough to the deck, measured along the deck's up axis.
  \param primitiveLocation  The point.
  \param distance           The largest distance.
  \return                   True when close enough.
*/
// 0x82DD3378
#line 693
bool GrindInvestigator::IsWithinDistToDeck(const rw::math::vpu::Vector3 &primitiveLocation, float distance) const
{
    const rw::math::vpu::Vector3 offset = mProcessedPhysIn->mDeckTransform.yAxis
                                          * rw::math::vpu::Dot(mProcessedPhysIn->mDeckTransform.wAxis - primitiveLocation, mProcessedPhysIn->mDeckTransform.yAxis);
    return static_cast<float>(rw::math::vpu::Dot(offset, offset)) < distance * distance;
}

#line 705
static cVarFloatRef kContactDist_Boardslide("Physics_States_Boardslide", "kContactDist_Boardslide", "Contact Dist", 0.058f, 0.0, 1.0, NULL);
static cVarFloatRef kMinGrindSpeedBoardslide("Physics_States_Boardslide", "kMinGrindSpeedBoardslide", "Min Grind Speed", 0.75, 0.0, 3.0, NULL);
static cVarFloatRef kMinBoardslideDeckTilt("Physics_States_Boardslide", "kMinBoardslideDeckTilt", "Min Boardslide Deck Tilt", 0.65f, 0.0, 1.0, NULL);

static cVarIntRef kGroundToBoardslideFrames("Physics_GrindInvestigator", "kGroundToBoardslideFrames", "Ground To Boardslide Frames", 10, 0, 120, NULL);

/**
  \brief Tests for a board slide: the deck hits the grind, tilted enough, at an acute enough entry and close enough;
         slow on the ground only after a while; and the deck overhangs the grind by more than a truck to wheel.
  \param boardslideCollision  The deck's grind collision test.
  \return                     The board slide investigation, or one without a grind.
*/
// 0x82DDE658
#line 712
GrindInvestigation GrindInvestigator::CheckForBoardSlide(const GrindCollTestResult &boardslideCollision) const
{
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    if (!processedPhysIn->mIsGenerallyDoingCoffin && boardslideCollision.mHit)
    {
        const GrindPrimitive primitive = mCollision->GetNearbyPrimitives().mPrimitives[boardslideCollision.mNearbyPrimitivesIndex];
        const rw::math::vpu::Vector3 grindDir = primitive.mEndPoint - primitive.mStartPoint;
        const rw::math::vpu::Vector3 grindDirNorm = grindDir / rw::math::vpu::Magnitude(grindDir);
        const rw::math::vpu::Vector3 yAxis = processedPhysIn->mDeckTransform.yAxis;
        const rw::math::vpu::Vector3 upmostNormal = GrindUtils::CalcUpmostNormal(grindDirNorm);
        eGrindEntryType grindEntryType;
        if (static_cast<float>(rw::math::vpu::Dot(upmostNormal, yAxis)) > kMinBoardslideDeckTilt
            && IsEntryAngleAcuteEnough(PHYSICS_STATE_GRIND_BOARDSLIDE, &grindEntryType, grindDirNorm, false)
            && IsWithinDistToDeck(boardslideCollision.mCustomCollInfo.mCollisionPoint, kContactDist_Boardslide))
        {
            // Slow along the grind on the ground: only after a while.
            const float alongSpeed = rw::math::vpu::Abs(rw::math::vpu::Dot(mProcessedPhysIn->mVelocity, grindDirNorm));
            if (!(mProcessedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_GROUND && alongSpeed <= kMinGrindSpeedBoardslide
                  && mGroundToBoardslideTimer <= kGroundToBoardslideFrames))
            {
                // The deck must overhang the grind by more than a truck to wheel: from the deck centre to the
                // grind square to the deck's up axis, against half the deck's truck spacing, along the deck.
                const rw::math::vpu::Vector3 flatGrindDir = grindDir - yAxis * rw::math::vpu::Dot(grindDir, yAxis);
                const float flatGrindLength = rw::math::vpu::Magnitude(flatGrindDir);
                if (flatGrindLength > 0.0f)
                {
                    const float cosAngle = rw::math::vpu::Max(static_cast<float>(rw::math::vpu::Dot(flatGrindDir / flatGrindLength, mProcessedPhysIn->mDeckTransform.zAxis)), 0.0f);
                    const float sinAngle = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(1.0f - cosAngle * cosAngle));
                    const rw::math::vpu::Vector3 toCollision = boardslideCollision.mCustomCollInfo.mCollisionPoint - mProcessedPhysIn->mDeckTransform.wAxis;
                    const float collisionDistance = rw::math::vpu::Magnitude(toCollision - yAxis * rw::math::vpu::Dot(toCollision, yAxis));
                    const float deckCenterToTruck = TheGlobalAttributeCollection::Get().physics_grinds_default->DeckCenterToTruck();
                    const float truckToWheel = TheGlobalAttributeCollection::Get().physics_grinds_default->TruckToWheel();
                    const float overhang = cosAngle <= 0.0f ? 999.0f : (deckCenterToTruck - collisionDistance) / cosAngle * sinAngle;
                    if (overhang > truckToWheel)
                    {
                        GrindInvestigation result;
                        result.mPrimitiveLocation = boardslideCollision.mCustomCollInfo.mCollisionPoint;
                        result.mPrimitiveTangent = grindDirNorm;
                        result.mIsGrindPossible = true;
                        result.mGrindPrimitive = primitive;
                        result.mGrindType = GRIND_TYPE_BOARDSLIDE;
                        result.mGrindEntryType = grindEntryType;
                        return result;
                    }
                }
            }
        }
    }

    GrindInvestigation result;
    result.mIsGrindPossible = false;
    return result;
}

#line 811
static cVarFloatRef k5050ContactDist("Physics_States_5050", "k5050ContactDist", "Contact Dist", 0.13f, 0.0, 1.0, NULL);
static cVarFloatRef k5050MaxSteer("Physics_States_5050", "k5050MaxSteer", "Max Steer", 0.9f, 0.0, 1.0, NULL);
static cVarFloatRef k5050MaxSeparation("Physics_States_5050", "k5050MaxSeparation", "Max Separation", 0.1f, 0.0, 0.2f, NULL);

/**
  \brief Tests for a 50-50: both trucks hit the grind, not steering hard, both close enough to the deck, on one
         primitive or two that are not too far apart across the grind, at an acute enough entry.
  \param truckCollisions  The trucks' grind collision tests.
  \return                 The 50-50 investigation, or one without a grind.
*/
// 0x82DDEC58
#line 816
GrindInvestigation GrindInvestigator::CheckFor5050(const GrindCollTestResultPair &truckCollisions) const
{
    bool isPossible = true;
    GrindInvestigation result;
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    if (truckCollisions.mFront.mHit && truckCollisions.mRear.mHit
        && rw::math::vpu::Max(rw::math::vpu::Abs(processedPhysIn->mLeftAnalogLR), rw::math::vpu::Abs(processedPhysIn->mRightAnalogLR)) < k5050MaxSteer)
    {
        const CustomCollisionInfo rearCollInfo = truckCollisions.mRear.mCustomCollInfo;
        const CustomCollisionInfo frontCollInfo = truckCollisions.mFront.mCustomCollInfo;
        const rw::math::vpu::Vector3 deckPosition = processedPhysIn->mDeckTransform.wAxis;
        const rw::math::vpu::Vector3 separation = frontCollInfo.mCollisionPoint - rearCollInfo.mCollisionPoint;
        const rw::math::vpu::Vector3 yAxis = processedPhysIn->mDeckTransform.yAxis;
        const rw::math::vpu::Vector3 midPoint = (frontCollInfo.mCollisionPoint + rearCollInfo.mCollisionPoint) * 0.5f;
        const float frontDistance = rw::math::vpu::Dot(deckPosition - frontCollInfo.mCollisionPoint, yAxis);
        const rw::math::vpu::Vector3 grindDir = rw::math::vpu::Normalize(separation);
        const float rearDistance = rw::math::vpu::Dot(deckPosition - rearCollInfo.mCollisionPoint, yAxis);
        if (rw::math::vpu::Max(frontDistance, rearDistance) < k5050ContactDist)
        {
            bool tooFarApart = false;
            const GrindPrimitive &frontPrimitive = mCollision->GetNearbyPrimitives().mPrimitives[truckCollisions.mFront.mNearbyPrimitivesIndex];
            if (truckCollisions.mFront.mNearbyPrimitivesIndex != truckCollisions.mRear.mNearbyPrimitivesIndex)
            {
                // Two primitives: the trucks must not be too far apart across the front one.
                const rw::math::vpu::Vector3 frontGrindDir = GrindUtils::CalcNormalizedGrindDir(frontPrimitive);
                const rw::math::vpu::Vector3 upmostNormal = GrindUtils::CalcUpmostNormal(frontGrindDir);
                tooFarApart = static_cast<float>(rw::math::vpu::Dot(separation, rw::math::vpu::Cross(upmostNormal, frontGrindDir))) > k5050MaxSeparation;
            }

            if (!tooFarApart)
            {
                result.mIsGrindPossible = true;
                result.mGrindType = GRIND_TYPE_5050;
                result.mPrimitiveLocation = midPoint;
                result.mFrontPrimitiveLocation = frontCollInfo.mCollisionPoint;
                result.mRearPrimitiveLocation = rearCollInfo.mCollisionPoint;
                result.mPrimitiveTangent = grindDir;
                result.mGrindPrimitive = frontPrimitive;
            }
        }
        else
        {
            isPossible = false;
        }
    }
    else
    {
        isPossible = false;
    }

    if (isPossible)
    {
        isPossible = IsEntryAngleAcuteEnough(PHYSICS_STATE_GRIND_5050, &result.mGrindEntryType, result.mPrimitiveTangent, false);
    }

    if (!isPossible)
    {
        result.mIsGrindPossible = false;
    }
    return result;
}

#line 911
static cVarFloatRef kContactDist_Tipslide("Physics_States_Tipslide", "kContactDist_Tipslide", "Contact Dist", 0.05f, 0.0, 1.0, NULL);
static cVarFloatRef kMinSpeedWeightIgnore("Physics_States_Tipslide", "kMinSpeedWeightIgnore", "Min Speed Weight Ignore", 3.0, 0.0, 10.0, NULL);
static cVarFloatRef kMinDeckDZTipslideDropIn("Physics_States_Tipslide", "kMinDeckDZTipslideDropIn", "Min DeckDZ Tipslide Drop In", 0.0, -0.5, 0.5, NULL);

/**
  \brief Tests for a tip slide: a tip hits the grind at an acute enough entry; a drop-in, or falling onto it, needs
         the deck high enough over it; the tip must be close enough to the deck; and slowly across the grind the
         weight must suit it (balancing: the tip on the low side of the ground, otherwise the weight towards the
         tip after a while on the ground).
  \param tipCollisions  The tips' grind collision tests.
  \return               The tip slide investigation, or one without a grind.
*/
// 0x82DDEFB0
#line 916
GrindInvestigation GrindInvestigator::CheckForTipslide(const GrindCollTestResultPair &tipCollisions) const
{
    GrindInvestigation result;
    const bool tipHit = tipCollisions.mFront.mHit || tipCollisions.mRear.mHit;
    result.mIsGrindPossible = false;

    if (mProcessedPhysIn->mIsGenerallyDoingCoffin || !tipHit)
    {
        return result;
    }

    const GrindDataQueryResult &nearbyPrimitives = mCollision->GetNearbyPrimitives();
    if (tipCollisions.mFront.mHit)
    {
        result.mPrimitiveLocation = tipCollisions.mFront.mCustomCollInfo.mCollisionPoint;
        result.mGrindPrimitive = nearbyPrimitives.mPrimitives[tipCollisions.mFront.mNearbyPrimitivesIndex];
        result.mGrindOnFront = true;
    }
    else
    {
        result.mPrimitiveLocation = tipCollisions.mRear.mCustomCollInfo.mCollisionPoint;
        result.mGrindPrimitive = nearbyPrimitives.mPrimitives[tipCollisions.mRear.mNearbyPrimitivesIndex];
        result.mGrindOnFront = false;
    }
    result.mPrimitiveTangent = rw::math::vpu::Normalize(result.mGrindPrimitive.mEndPoint - result.mGrindPrimitive.mStartPoint);

    if (!IsEntryAngleAcuteEnough(PHYSICS_STATE_GRIND_TIPSLIDE, &result.mGrindEntryType, result.mPrimitiveTangent, true))
    {
        return result;
    }

    // A drop-in, or falling onto the grind from outside a grind: the deck must be high enough over it.
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    bool deckHighEnough = true;
    const rw::math::vpu::Vector3 velocity = processedPhysIn->mVelocity;
    if (result.mGrindEntryType == GRIND_ENTRY_DROP_IN || (static_cast<float>(velocity.GetY()) < 0.0f && processedPhysIn->mPhysicsCategory != PHYSICS_CATEGORY_GRIND))
    {
        deckHighEnough = static_cast<float>(processedPhysIn->mDeckTransform.wAxis.GetY() - result.mPrimitiveLocation.GetY()) > kMinDeckDZTipslideDropIn;
    }

    if (!deckHighEnough)
    {
        TheDebugOverlay::Get().DrawText2D(300, 290, xcore::tRGBA::kWhite, true, "tilted drop in tipslide rejected");
        return result;
    }

    if (!IsWithinDistToDeck(result.mPrimitiveLocation, kContactDist_Tipslide))
    {
        return result;
    }

    // Slowly across the grind the weight must suit the tip.
    bool weightSuits = true;
    const float minSpeedSquared = kMinSpeedWeightIgnore * kMinSpeedWeightIgnore;
    const rw::math::vpu::Vector3 acrossVelocity = velocity - result.mPrimitiveTangent * rw::math::vpu::Dot(result.mPrimitiveTangent, velocity);
    if (static_cast<float>(rw::math::vpu::Dot(acrossVelocity, acrossVelocity)) < minSpeedSquared)
    {
        if (rw::math::vpu::Abs(processedPhysIn->mBalance) > 0.0f)
        {
            weightSuits = rw::math::vpu::Dot(result.mPrimitiveLocation - processedPhysIn->mDeckTransform.wAxis, processedPhysIn->mGroundNormal) < 0.0f;
        }
        else if (DoesWeightForwardsRuleApply())
        {
            const bool tipAhead = rw::math::vpu::Dot(result.mPrimitiveLocation - processedPhysIn->mDeckTransform.wAxis, velocity) > 0.0f;
            weightSuits = tipAhead ? mProcessedPhysIn->mIsWeightForwards : !mProcessedPhysIn->mIsWeightForwards;
        }
    }

    if (weightSuits)
    {
        result.mGrindType = GRIND_TYPE_TIPSLIDE;
        result.mIsGrindPossible = true;
    }
    return result;
}

#line 1023
static cVarFloatRef k5_OLeanForward("Physics_GrindDetector_5_O", "k5_OLeanForward", "5_O Lean Forward", 0.68f, 0.0, 1.0, NULL);
static cVarFloatRef k5_OContactDist("Physics_GrindDetector_5_O", "k5_OContactDist", "5_O Contact Dist", 0.13f, 0.0, 0.5, NULL);
static cVarFloatRef kMaxTiltFor_5_O("Physics_GrindDetector_5_O", "kMaxTiltFor_5_O", "Max Tilt For 5_O", 0.46f, 0.0, 1.0, NULL);
static cVarFloatRef kMaxDipFor_5_O("Physics_GrindDetector_5_O", "kMaxDipFor_5_O", "Max Dip For 5_O", 0.707f, 0.0, 1.0, NULL);
static cVarFloatRef kMaxCos_5_O("Physics_GrindDetector_5_O", "kMaxCos_5_O", "Max Cos 5_O", 0.906f, 0.0, 1.0, NULL);

static cVarIntRef kAnimWeightGroundFrames("Physics_GrindDetector_5_O", "kAnimWeightGroundFrames", "Anim Weight Ground Frames", 30, 0, 120, NULL);

/**
  \brief Whether the deck lies along a grind enough, and not tilted too far across it, for a 5-0.
  \param primitiveTangent  The grind direction.
  \return                  True when it does.
*/
// 0x82DD33E0
#line 1033
bool GrindInvestigator::Is5_OOrientationOK(const rw::math::vpu::Vector3 &primitiveTangent) const
{
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    if (static_cast<float>(rw::math::vpu::Abs(rw::math::vpu::Dot(processedPhysIn->mDeckTransform.xAxis, primitiveTangent))) >= kMaxCos_5_O)
    {
        return false;
    }
    bool isOK = true;
    if (static_cast<float>(rw::math::vpu::Abs(rw::math::vpu::Dot(primitiveTangent, processedPhysIn->mDeckTransform.yAxis))) >= kMaxTiltFor_5_O)
    {
        isOK = false;
    }
    return isOK;
}

/**
  \brief Whether the animation's weight decides (after a while on the ground).
  \return True when it does.
*/
// 0x82DD3490
#line 1060
bool GrindInvestigator::DoesWeightForwardsRuleApply() const
{
    return mGroundFrames > kAnimWeightGroundFrames;
}

/**
  \brief Tests for a 5-0 on either truck: the truck close enough to the deck, at an acute enough entry, the deck
         along the grind. When both trucks qualify the weight (after a while on the ground) or the right stick picks
         the leading or trailing one; one alone grinds on the trailing truck, or on the leading one with the weight
         forwards.
  \param truckCollisions  The trucks' grind collision tests.
  \return                 The 5-0 investigation, or one without a grind.
*/
// 0x82DDF4B0
#line 1067
GrindInvestigation GrindInvestigator::CheckFor5_O(const GrindCollTestResultPair &truckCollisions)
{
    GrindInvestigation result;
    result.mGrindType = GRIND_TYPE_5_O;
    bool setupAftCollision = false;
    result.mIsGrindPossible = false;
    bool setupForeCollision = false;

    if ((!truckCollisions.mFront.mHit && !truckCollisions.mRear.mHit) || mProcessedPhysIn->mIsGenerallyDoingCoffin)
    {
        return result;
    }

    bool frontOK = false;
    const GrindDataQueryResult &nearbyPrimitives = mCollision->GetNearbyPrimitives();
    bool rearOK = false;
    rw::math::vpu::Vector3 frontPrimitiveTangent(rw::math::vpu::detail::gIVector);
    rw::math::vpu::Vector3 rearPrimitiveTangent(rw::math::vpu::detail::gIVector);
    eGrindEntryType frontGrindEntryType = GRIND_ENTRY_AIR_TO_GRIND;
    eGrindEntryType rearGrindEntryType = GRIND_ENTRY_AIR_TO_GRIND;

    if (truckCollisions.mFront.mHit)
    {
        frontOK = IsWithinDistToDeck(truckCollisions.mFront.mCustomCollInfo.mCollisionPoint, k5_OContactDist);
    }

    if (truckCollisions.mRear.mHit)
    {
        rearOK = IsWithinDistToDeck(truckCollisions.mRear.mCustomCollInfo.mCollisionPoint, k5_OContactDist);
    }

    if (frontOK)
    {
        const GrindPrimitive &frontPrimitive = nearbyPrimitives.mPrimitives[truckCollisions.mFront.mNearbyPrimitivesIndex];
        frontPrimitiveTangent = rw::math::vpu::Normalize(frontPrimitive.mEndPoint - frontPrimitive.mStartPoint);
        frontOK = IsEntryAngleAcuteEnough(PHYSICS_STATE_GRIND_5_O, &frontGrindEntryType, frontPrimitiveTangent, true);
        if (frontOK)
        {
            frontOK = Is5_OOrientationOK(frontPrimitiveTangent);
        }
    }

    if (rearOK)
    {
        const GrindPrimitive &rearPrimitive = nearbyPrimitives.mPrimitives[truckCollisions.mRear.mNearbyPrimitivesIndex];
        rearPrimitiveTangent = rw::math::vpu::Normalize(rearPrimitive.mEndPoint - rearPrimitive.mStartPoint);
        rearOK = IsEntryAngleAcuteEnough(PHYSICS_STATE_GRIND_5_O, &rearGrindEntryType, rearPrimitiveTangent, true);
        if (rearOK)
        {
            rearOK = Is5_OOrientationOK(rearPrimitiveTangent);
        }
    }

    // Leading (fore) and trailing (aft) trucks by the direction of travel.
    const bool movingForwards = rw::math::vpu::Dot(mProcessedPhysIn->mDeckTransform.zAxis, mProcessedPhysIn->mVelocity) > 0.0f;
    const bool foreOK = movingForwards ? frontOK : rearOK;
    const bool aftOK = movingForwards ? rearOK : frontOK;

    if (foreOK && aftOK)
    {
        if (DoesWeightForwardsRuleApply())
        {
            if (mProcessedPhysIn->mIsWeightForwards)
            {
                setupForeCollision = true;
            }
            else
            {
                setupAftCollision = true;
            }
        }
        else if (mProcessedPhysIn->mRightAnalogLR <= k5_OLeanForward)
        {
            setupAftCollision = true;
        }
        else
        {
            setupForeCollision = true;
        }
    }
    else if (aftOK)
    {
        setupAftCollision = true;
    }
    else if (foreOK)
    {
        if (DoesWeightForwardsRuleApply())
        {
            setupForeCollision = mProcessedPhysIn->mIsWeightForwards;
        }
        else
        {
            setupForeCollision = true;
        }
    }






































    XCORE_ASSERT(!(setupForeCollision && setupAftCollision));

    const bool grindOnFront = movingForwards ? setupForeCollision : setupAftCollision;
    const bool grindOnRear = movingForwards ? setupAftCollision : setupForeCollision;
    if (grindOnRear)
    {
        result.mPrimitiveTangent = rearPrimitiveTangent;
        result.mPrimitiveLocation = truckCollisions.mRear.mCustomCollInfo.mCollisionPoint;
        result.mFrontPrimitiveLocation = truckCollisions.mRear.mCustomCollInfo.mCollisionPoint;
        result.mGrindPrimitive = nearbyPrimitives.mPrimitives[truckCollisions.mRear.mNearbyPrimitivesIndex];
        result.mIsGrindPossible = true;
        result.mGrindEntryType = rearGrindEntryType;
        result.mGrindOnFront = false;
        return result;
    }

    if (grindOnFront)
    {
        result.mPrimitiveTangent = frontPrimitiveTangent;
        result.mPrimitiveLocation = truckCollisions.mFront.mCustomCollInfo.mCollisionPoint;
        result.mFrontPrimitiveLocation = truckCollisions.mFront.mCustomCollInfo.mCollisionPoint;
        result.mGrindPrimitive = nearbyPrimitives.mPrimitives[truckCollisions.mFront.mNearbyPrimitivesIndex];
        result.mIsGrindPossible = true;
        result.mGrindEntryType = frontGrindEntryType;
        result.mGrindOnFront = true;
    }
    return result;
}

#line 1239
static cVarBoolRef kDrawNearbyGrindPrimatives("Physics_Debug", "kDrawNearbyGrindPrimatives", "Draw Nearby Grind Primatives", false, NULL);

/**
  \brief Draws the nearby grind primitives.
*/
// 0x82DDFAF0
#line 1241
void GrindInvestigator::DebugDraw() const
{
    if (kDrawNearbyGrindPrimatives && mCollision->GetNearbyPrimitives().mNumResults > 0)
    {
        const int numResults = mCollision->GetNearbyPrimitives().mNumResults;
        for (int index = 0; index < numResults; ++index)
        {
            const GrindPrimitive &primitive = mCollision->GetNearbyPrimitives().mPrimitives[index];
            TheDebugOverlay::Get().DrawLine3D(primitive.mStartPoint, primitive.mEndPoint, 2, xcore::tRGBA::kRed, 1);
        }
    }
}

} // namespace Physics
} // namespace Sk8
