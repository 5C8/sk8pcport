// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::Wipeout: the skater's wipeout triggers. Each frame the ground, air or grind checks raise requests by
/// WipeoutType (skeleton contact and displacement, deck acceleration, flipped deck, bad landings, vehicles, off
/// balance, awkward contacts...); DoesPlayerRequestWipeout reports the enabled ones.
#include "physicswipeout.h"

#include "physicsreckoning.h"
#include "physicstrajectoryselector.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "physics/skeleton/physicsskeletoncollision.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

/// The names of the wipeout types (printed with each request).
const char *kWipeoutNames[23] = {
    "\"Skeleton Contact\"",
    "\"Skeleton Displacement\"",
    "\"Skateboard accelerated too much\"",
    "\"Skateboard has flipped\"",
    "\"Player upside down in air without grabbing\"",
    "\"Player landed at a poor angle while moving too fast\"",
    "\"Player landed too heavily\"",
    "\"Player collided with a vehicle\"",
    "\"Player was trying for a grind and hit something too hard\"",
    "\"Player engaged a grind to aggressively\"",
    "\"Player came to rest on a non-ledge during boardslide\"",
    "\"Player was off balanced for too long\"",
    "\"Player was hung up on a rail\"",
    "\"Player Up Vector too tilted for grind\"",
    "\"Player landed too hard horizontally into a grind\"",
    "\"Player upside down and falling\"",
    "\"Player was in awkward collision situation\"",
    "\"Player failed to involuntarily exit a grind\"",
    "\"Player was getting squashed too much\"",
    "\"Player was leaning too much in collision\"",
    "\"Player's deck was in an awkward collsion\"",
    "\"Skeleton contact when sensitive\"",
    "\"Skateboard was bad after solver\""
};
#line 19
static cVarBoolRef kWipeoutDisplayDebugInfo("Physics_Wipeouts", "kWipeoutDisplayDebugInfo", "Display Debug Info ", false, NULL);
static cVarBoolRef kWipeoutSkeletonDisplacementEnabled("Physics_Wipeouts", "kWipeoutSkeletonDisplacementEnabled", "Skeleton Displacment", true, NULL);
static cVarBoolRef kWipeoutSkeletonContactEnabled("Physics_Wipeouts", "kWipeoutSkeletonContactEnabled", "Skeleton Contact", true, NULL);
static cVarBoolRef kWipeoutDeckAccelerationEnabled("Physics_Wipeouts", "kWipeoutDeckAccelerationEnabled", "Planar Deck Acceleration", true, NULL);
static cVarBoolRef kWipeoutDeckFlippedEnabled("Physics_Wipeouts", "kWipeoutDeckFlippedEnabled", "Deck Flipped", true, NULL);
static cVarBoolRef kWipeoutBodyFlipEnabled("Physics_Wipeouts", "kWipeoutBodyFlipEnabled", "Upside down no grabbing", true, NULL);
static cVarBoolRef kWipeoutBadAngleLandingEnabled("Physics_Wipeouts", "kWipeoutBadAngleLandingEnabled", "Bad Angle Landing", true, NULL);
static cVarBoolRef kWipeoutHeavyLandingEnabled("Physics_Wipeouts", "kWipeoutHeavyLandingEnabled", "Landed Too Hard", true, NULL);
static cVarBoolRef kWipeoutVehicleCollisionEnabled("Physics_Wipeouts", "kWipeoutVehicleCollisionEnabled", "Hit Vehicle", true, NULL);
static cVarBoolRef kWipeoutAirToHardGrindEnabled("Physics_Wipeouts", "kWipeoutAirToHardGrindEnabled", "Air To Hard Grind", true, NULL);
static cVarBoolRef kWipeoutHardGrindEngagementEnabled("Physics_Wipeouts", "kWipeoutHardGrindEngagementEnabled", "Hard Grind Engagement", true, NULL);
static cVarBoolRef kWipeoutBoardslideStopOnRailEnabled("Physics_Wipeouts", "kWipeoutBoardslideStopOnRailEnabled", "Boardslide Stop On Rail", true, NULL);
static cVarBoolRef kWipeoutOffBalanceEnabled("Physics_Wipeouts", "kWipeoutOffBalanceEnabled", "Off Balance", true, NULL);
static cVarBoolRef kWipeoutHungUpOnRailEnabled("Physics_Wipeouts", "kWipeoutHungUpOnRailEnabled", "Hung Up On Rail", true, NULL);
static cVarBoolRef kWipeoutOffBalanceGrindEnabled("Physics_Wipeouts", "kWipeoutOffBalanceGrindEnabled", "Off Balance Grind", true, NULL);
static cVarBoolRef kWipeoutHardHorizontalGrindEnabled("Physics_Wipeouts", "kWipeoutHardHorizontalGrindEnabled", "Hard Horizontal Grind", true, NULL);
static cVarBoolRef kWipeoutUpsideDownFallingEnabled("Physics_Wipeouts", "kWipeoutUpsideDownFallingEnabled", "Upside down falling", true, NULL);
static cVarBoolRef kWipeoutOpposingContactsEnabled("Physics_Wipeouts", "kWipeoutOpposingContactsEnabled", "Skeleton Opposing contacts", true, NULL);
static cVarBoolRef kWipeoutFailureToInvExitEnabled("Physics_Wipeouts", "kWipeoutFailureToInvExitEnabled", "Auto Exit Failure", true, NULL);
static cVarBoolRef kWipeoutSkeletonSquashedEnabled("Physics_Wipeouts", "kWipeoutSkeletonSquashedEnabled", "Skeleton Squashed", true, NULL);
static cVarBoolRef kWipeoutLeaningContactEnabled("Physics_Wipeouts", "kWipeoutLeaningContactEnabled", "Skeleton Leaning Contact", true, NULL);
static cVarBoolRef kWipeoutDeckOpposingContactsEnabled("Physics_Wipeouts", "kWipeoutDeckOpposingContactsEnabled", "Deck Opposing Contacts", true, NULL);
static cVarBoolRef kWipeoutSensitiveSkeletonCollEnabled("Physics_Wipeouts", "kWipeoutSensitiveSkeletonCollEnabled", "Sensitive Skeleton", true, NULL);
static cVarBoolRef kWipeoutBadSkateboardEnabled("Physics_Wipeouts", "kWipeoutBadSkateboardEnabled", "Bad Skateboard", true, NULL);

/**
  \brief No wipeout state (the next Check sets one up).
*/
// 0x82DD0320
#line 45
void Wipeout::Reset()
{
    mWipeoutState = WIPEOUT_NOSTATE;
}

/**
  \brief Switches the set of active triggers, initialising them when the state changes.
  \param state  The new state.
*/
// 0x82DD4F88
#line 51
void Wipeout::SetState(Wipeout::eWipeoutState state)
{
    if (state != mWipeoutState)
    {
        mWipeoutState = state;
        switch (state)
        {
        case WIPEOUT_GROUND:
            InitGroundWipeoutTriggers();
            break;
        case WIPEOUT_AIR:
            InitAirWipeoutTriggers();
            break;
        case WIPEOUT_GRIND:
            InitGrindWipeoutTriggers();
            break;
        }
    }
}

/**
  \brief Ground triggers start with no off-balance time.
*/
// 0x82DD0330
#line 78
void Wipeout::InitGroundWipeoutTriggers()
{
    mOffBalanceTotal = 0.0f;
}

/**
  \brief Air triggers start with no recent deck contact.
*/
// 0x82DD0348
#line 83
void Wipeout::InitAirWipeoutTriggers()
{
    mDeckInContactCounter = 0;
}

/**
  \brief Grind triggers keep no state.
*/
// 0x82DD0358
#line 88
void Wipeout::InitGrindWipeoutTriggers()
{
}

/**
  \brief The ground triggers, plus the air skeleton contact force and the deck's opposing contacts, for the skater
         on the ground in an animation.
*/
// 0x82DEDCF8
#line 96
void Wipeout::CheckForAnimatedGroundWipeout()
{
    CheckForGroundWipeout();

    const Attrib::Gen::physics_wipeout *wipeoutAttribs = TheGlobalAttributeCollection::Get().physics_wipeout_default;
    if (mSkeleton->CheckForCollisionForceWipeout(wipeoutAttribs->Wipeout_AirSkeletonMaxContact(), wipeoutAttribs->Wipeout_AirSkeletonMaxContactArms()))
    {
        mWipeoutRequest[kWipeoutSkeletonContact] = true;
        if (kWipeoutDisplayDebugInfo)
        {
            TheDebugOverlay::Get().DrawText2D(200, 341, xcore::tRGBA::kRed, true, "force wipeout");
        }
    }

    const float opposingContactDelta = mSkateboard->GetSkateboardBody()->mCollisionInfo.upDownOpposingContactDelta;
    if (opposingContactDelta > TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundOpposingContact())
    {
        if (kWipeoutDisplayDebugInfo)
        {
            TheDebugOverlay::Get().DrawText2D(200, 341, xcore::tRGBA::kRed, true, "Opposing contact = %f", mSkateboard->GetSkateboardBody()->mCollisionInfo.upDownOpposingContactDelta);
        }
        mWipeoutRequest[kWipeoutDeckOpposingContacts] = true;
    }
}

/**
  \brief The ground triggers (unless invincible, which counts down instead): squashed skeleton, skeleton displacement
         or contact force (looser against other skaters), vehicles, a flipped deck, deck acceleration (trick or
         ground limits, scaled when the board touches another skateboard), off balance, awkward and leaning contacts.
*/
// 0x82DEB880
#line 126
void Wipeout::CheckForGroundWipeout()
{
    SetState(WIPEOUT_GROUND);

    // Invincible: count down instead.
    if (mInvincibleTimer > 0.0f)
    {
        mInvincibleTimer = mInvincibleTimer - mProcessedPhysIn->mTimeDelta;
    }
    else
    {
        float maxSquash;
        if (!mProcessedPhysIn->mIsGenerallyDoingCoffin)
        {
            maxSquash = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundMaxSquash();
        }
        else
        {
            maxSquash = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundMaxSquashCoffin();
        }

        // Bumping into another skater is allowed more.
        float collisionScalar = 1.0f;
        if (!mProcessedPhysIn->mIsAIPathFollowing && mSkeleton->GetSkeletonBody()->GetCollisionInfo().DidHitSkater())
        {
            collisionScalar = TheGlobalAttributeCollection::Get().physics_wipeout_default->SkaterSkaterThresholdScalar();
        }

        if (mSkeleton->CheckForSquashedWipeout(maxSquash))
        {
            mWipeoutRequest[kWipeoutSkeletonSquashed] = true;
        }
        else if (mSkeleton->CheckForCollisionWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundSkeletonMaxDisp() * collisionScalar))
        {
            mWipeoutRequest[kWipeoutSkeletonDisplacement] = true;
        }
        else if (mSkeleton->CheckForCollisionForceWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundSkeletonMaxContact() * collisionScalar, TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundSkeletonMaxContactArms()))
        {
            mWipeoutRequest[kWipeoutSkeletonContact] = true;
        }

        CheckForVehicleWipeout();
        CheckForDeckFlippedWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundMaxAngularDeckError());
        float xzMaxAcceleration;
        float yMaxAcceleration;
        if (mProcessedPhysIn->mAnimationDangerZone)
        {
            const Attrib::Gen::physics_wipeout *wipeoutAttribs = TheGlobalAttributeCollection::Get().physics_wipeout_default;
            xzMaxAcceleration = wipeoutAttribs->Wipeout_AirXZTrick();
            yMaxAcceleration = wipeoutAttribs->Wipeout_AirYTrick();
        }
        else
        {
            const Attrib::Gen::physics_wipeout *wipeoutAttribs = TheGlobalAttributeCollection::Get().physics_wipeout_default;
            xzMaxAcceleration = wipeoutAttribs->Wipeout_GroundXZAcceleration();
            yMaxAcceleration = wipeoutAttribs->Wipeout_GroundYAcceleration();
            // Touching another skateboard: the limits scale (AI skaters have their own scalar).
            if (mSkateboard->GetSkateboardBody()->mCollisionInfo.inContactWithSkateboard)
            {
                float scalar;
                if (mProcessedPhysIn->mIsAIPathFollowing)
                {
                    scalar = TheGlobalAttributeCollection::Get().physics_wipeout_default->DeckAccAIScalar();
                }
                else
                {
                    scalar = TheGlobalAttributeCollection::Get().physics_wipeout_default->DeckAccPlayerScalar();
                }
                if (kWipeoutDisplayDebugInfo)
                {
                    XCORE_PRINT("Physics", "Skater Scaling deckAcc threshold AI=%d Scalar=%f\n", mProcessedPhysIn->mIsAIPathFollowing != 0, scalar);
                }
                xzMaxAcceleration = scalar * xzMaxAcceleration;
                yMaxAcceleration = scalar * yMaxAcceleration;
            }
        }

        CheckForDeckAccelerationWipeout(xzMaxAcceleration, yMaxAcceleration);
        CheckForOffBalanceWipeout();
        CheckForAwkwardCollisionWipeout();
        CheckForLeaningContactWipeout();
    }
}

/**
  \brief Opposing contacts on the skeleton (squeezed between two surfaces).
*/
// 0x82DD0360
#line 214
void Wipeout::CheckForAwkwardCollisionWipeout()
{
    if (mSkeleton->GetSkeletonBody()->GetCollisionInfo().GetOpposingContactsPresent())
    {
        mWipeoutRequest[kWipeoutOpposingContacts] = true;
    }
}

/**
  \brief The air triggers (unless invincible, which counts down instead): vehicles, deck acceleration (trick limits
         in the animation's danger zone after the first frames, ground limits while the board touched something in
         the last 4 frames, else air limits; scaled while flipping), squashed skeleton, skeleton displacement or contact
         force, body flips, bad landings, leaning and sensitive contacts.
  \param useCOM  Landings measure the centre of mass velocity rather than the deck's.
*/
// 0x82DEBD50
#line 227
void Wipeout::CheckForAirWipeout(bool useCOM)
{
    SetState(WIPEOUT_AIR);

    // The board counts as in contact for 4 frames after its deck touched.
    if (mSkateboard->GetSkateboardBody()->mCollisionInfo.numPartsInContact > 0)
    {
        mDeckInContactCounter = 4;
    }
    bool skateboardInContact = false;
    if (mDeckInContactCounter > 0)
    {
        mDeckInContactCounter--;
        skateboardInContact = true;
    }
    if (mSkateboard->GetSkateboardBody()->mCollisionInfo.numWheelsInContact > 0)
    {
        skateboardInContact = true;
    }

    if (kWipeoutDisplayDebugInfo)
    {
        const int numWheelsInContact = mSkateboard->GetSkateboardBody()->mCollisionInfo.numWheelsInContact;
        const int numPartsInContact = mSkateboard->GetSkateboardBody()->mCollisionInfo.numPartsInContact;
        TheDebugOverlay::Get().DrawText2D(200, 351, xcore::tRGBA::kRed, true, "wheels %d parts %d sicoll %d", numWheelsInContact, numPartsInContact, skateboardInContact);
    }

    // Invincible: count down instead.
    if (mInvincibleTimer > 0.0f)
    {
        mInvincibleTimer = mInvincibleTimer - mProcessedPhysIn->mTimeDelta;
    }
    else
    {
        CheckForVehicleWipeout();

        const int dangerZoneIgnoreFrames = TheGlobalAttributeCollection::Get().physics_wipeout_default->FramesAtStartOfAirToIgnoreDangerZone();
        // The board in animation space, never used (shipped code, kept).
        const rw::math::vpu::Matrix44Affine deckInAnimationSpace = rw::math::vpu::Mult(mSkateboard->GetEffectiveTransform(), mSkeleton->GetWorldToAnimTransform());

        float bodyFlipScalar = 1.0f;
        float deckAccelerationScalar = 1.0f;
        if (mProcessedPhysIn->mIsBodyFlipping)
        {
            const Attrib::Gen::physics_wipeout *wipeoutAttribs = TheGlobalAttributeCollection::Get().physics_wipeout_default;
            bodyFlipScalar = wipeoutAttribs->Wipeout_AirBodyFlipScalar();
            deckAccelerationScalar = wipeoutAttribs->DeckAccBodyFlipScalar();
        }

        float xzMaxAcceleration;
        float yMaxAcceleration;
        if (mProcessedPhysIn->mAnimationDangerZone && mProcessedPhysIn->mFramesSinceJumpCorrect > dangerZoneIgnoreFrames)
        {
            xzMaxAcceleration = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirXZTrick();
            yMaxAcceleration = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirYTrick();
            TheDebugOverlay::Get().DrawText2D(71, 351, xcore::tRGBA::kRed, true, "Phys Filtered Danger Zone!");
        }
        else if (skateboardInContact)
        {
            xzMaxAcceleration = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundXZAcceleration() * deckAccelerationScalar;
            yMaxAcceleration = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundYAcceleration();
        }
        else
        {
            xzMaxAcceleration = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirXZAcceleration() * deckAccelerationScalar;
            yMaxAcceleration = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirYAcceleration();
        }
        CheckForDeckAccelerationWipeout(xzMaxAcceleration, yMaxAcceleration);

        if (mSkeleton->CheckForSquashedWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirMaxSquash() * bodyFlipScalar))
        {
            mWipeoutRequest[kWipeoutSkeletonSquashed] = true;
        }
        else if (mSkeleton->CheckForCollisionWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirSkeletonMaxDisp() * bodyFlipScalar))
        {
            mWipeoutRequest[kWipeoutSkeletonDisplacement] = true;
        }
        else if (mSkeleton->CheckForCollisionForceWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirSkeletonMaxContact() * bodyFlipScalar, TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirSkeletonMaxContactArms()))
        {
            mWipeoutRequest[kWipeoutSkeletonContact] = true;
            if (kWipeoutDisplayDebugInfo)
            {
                TheDebugOverlay::Get().DrawText2D(200, 341, xcore::tRGBA::kRed, true, "force wipeout");
            }
        }

        if (mReckoning->DoesRequestBodyFlipWipeout())
        {
            mWipeoutRequest[kWipeoutBodyFlip] = true;
        }
        CheckForBadLandingWipeout(useCOM);
        CheckForLeaningContactWipeout();
        CheckForSensitiveCollisionWipeout();
    }
}

/**
  \brief Any skeleton collision while body flipping, or any collision of the skeleton or deck during a christ air.
*/
// 0x82DD0390
#line 345
void Wipeout::CheckForSensitiveCollisionWipeout()
{
    if (mProcessedPhysIn->mIsBodyFlipping && mSkeleton->IsSkeletonInCollision())
    {
        mWipeoutRequest[kWipeoutSensitiveSkeletonColl] = true;
    }
    if (mProcessedPhysIn->mIsDoingChristAir && (mSkeleton->IsSkeletonInCollision() || mSkateboard->GetSkateboardBody()->mCollisionInfo.numPartsInContact > 0))
    {
        mWipeoutRequest[kWipeoutSensitiveSkeletonColl] = true;
    }
}

/**
  \brief Off balance: the skater's tilt from vertical, the more the slower (none at Wipeout_GroundBalanceMinSpeed),
         not while grabbing or pinning, less Wipeout_GroundBalanceBase, adds up while positive (back to 0 when not);
         over Wipeout_GroundBalanceTotal the skater wipes out.
*/
// 0x82DE2180
#line 367
void Wipeout::CheckForOffBalanceWipeout()
{
    const Attrib::Gen::physics_wipeout *wipeoutAttribs = TheGlobalAttributeCollection::Get().physics_wipeout_default;
    const float kWipeout_GroundBalanceMinSpeed = wipeoutAttribs->Wipeout_GroundBalanceMinSpeed();
    const float kWipeout_GroundBalanceBase = wipeoutAttribs->Wipeout_GroundBalanceBase();
    const float kWipeout_GroundBalanceTotal = wipeoutAttribs->Wipeout_GroundBalanceTotal();

    XCORE_ASSERT(kWipeout_GroundBalanceMinSpeed > 0.0f);

    const float pinningScale = mProcessedPhysIn->mIsPinning ? 0.0f : 1.0f;
    const float grabbingScale = mProcessedPhysIn->mIsGrabbing ? 0.0f : 1.0f;
    const float slowness = (kWipeout_GroundBalanceMinSpeed - mProcessedPhysIn->mDeckSpeed) / kWipeout_GroundBalanceMinSpeed;
    const rw::math::vpu::Vector3 upVector = mProcessedPhysIn->mUpVector;
    const rw::math::vpu::VecFloat tilt(1.0f - static_cast<float>(upVector.GetY()));
    const float offBalance = static_cast<float>(tilt) * slowness * grabbingScale * pinningScale - kWipeout_GroundBalanceBase;

    mOffBalanceTotal = (offBalance > 0.0f) ? mOffBalanceTotal + offBalance : 0.0f;

    if (kWipeoutDisplayDebugInfo)
    {
        TheDebugOverlay::Get().DrawText2D(600, 500, xcore::tRGBA::kRed, true, "Balance = %f Total = %f", offBalance, mOffBalanceTotal);
    }

    if (mOffBalanceTotal > kWipeout_GroundBalanceTotal)
    {
        mWipeoutRequest[kWipeoutOffBalance] = true;
    }
}

/**
  \brief The grind triggers: skeleton displacement or contact force, and a flipped deck.
*/
// 0x82DE23D8
#line 400
void Wipeout::CheckForGrindWipeout()
{
    SetState(WIPEOUT_GRIND);

    if (mSkeleton->CheckForCollisionWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GrindSkeletonMaxDisp()))
    {
        mWipeoutRequest[kWipeoutSkeletonDisplacement] = true;
    }
    else
    {
        const Attrib::Gen::physics_wipeout *wipeoutAttribs = TheGlobalAttributeCollection::Get().physics_wipeout_default;
        if (mSkeleton->CheckForCollisionForceWipeout(wipeoutAttribs->Wipeout_GroundSkeletonMaxContact(), wipeoutAttribs->Wipeout_GroundSkeletonMaxContactArms()))
        {
            mWipeoutRequest[kWipeoutSkeletonContact] = true;
        }
    }

    CheckForDeckFlippedWipeout(TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GrindMaxAngularDeckError());
}

/**
  \brief Drops every wipeout request.
*/
// 0x82DD0468
#line 420
void Wipeout::ClearWipeoutRequests()
{
    for (int type = 0; type < kNumWipeoutTypes; ++type)
    {
        mWipeoutRequest[type] = false;
    }
}

/**
  \brief The deck turned too far from the orientation the skater expects: the smallest cosine between matching axes
         of the deck transform and the expected orientation, as an angle, over maxAngle.
  \param maxAngle  The largest angle allowed (radians).
*/
// 0x82DD4FD8
#line 434
void Wipeout::CheckForDeckFlippedWipeout(float maxAngle)
{
    const rw::math::vpu::VecFloat minusOne(-1.0f);
    const rw::math::vpu::VecFloat one(1.0f);
    const rw::math::vpu::Matrix44Affine transform = mSkateboard->GetTransform();
    const rw::math::vpu::Matrix44Affine orientation = mProcessedPhysIn->mSkateboardOrientation;
    rw::math::vpu::VecFloat determinant;
    // The deck relative to the expected orientation, never used (shipped code, kept).
    const rw::math::vpu::Matrix44Affine relative = rw::math::vpu::Mult(transform, rw::math::vpu::Inverse(orientation, determinant));

    const rw::math::vpu::VecFloat minCos = rw::math::vpu::Min(rw::math::vpu::Dot(transform.xAxis, orientation.xAxis), rw::math::vpu::Dot(transform.yAxis, orientation.yAxis), rw::math::vpu::Dot(transform.zAxis, orientation.zAxis));
    const rw::math::vpu::VecFloat angle = rw::math::vpu::ACos(rw::math::vpu::Clamp(minCos, minusOne, one));
    if (angle > rw::math::vpu::VecFloat(maxAngle))
    {






        XCORE_PRINT("Physics", "Deck Flipped angleFloat=%f, maxAngle=%f\n", static_cast<float>(angle), maxAngle);
        mWipeoutRequest[kWipeoutDeckFlipped] = true;
    }
}

/**
  \brief The deck's sharpest contact velocity change, in animation space, over the limits: its length across y over
         xzMaxAcceleration or its y over yMaxAcceleration. Only while the deck touches something.
  \param xzMaxAcceleration  The limit across y.
  \param yMaxAcceleration   The limit along y.
*/
// 0x82DD51F0
#line 463
void Wipeout::CheckForDeckAccelerationWipeout(float xzMaxAcceleration, float yMaxAcceleration)
{
    if (mSkateboard->GetSkateboardBody()->mCollisionInfo.numPartsInContact != 0)
    {
        const rw::math::vpu::Matrix44Affine worldToAnim = mSkeleton->GetWorldToAnimTransform();
        rw::math::vpu::Vector3 acceleration = rw::math::vpu::TransformVector(mSkateboard->GetSkateboardBody()->mCollisionInfo.maxContactVel, worldToAnim);
        const rw::math::vpu::VecFloat yAcceleration = rw::math::vpu::Abs(acceleration.GetY());
        acceleration.SetY(0.0f);
        if (static_cast<float>(rw::math::vpu::Magnitude(acceleration)) > xzMaxAcceleration || static_cast<float>(yAcceleration) > yMaxAcceleration)
        {
            mWipeoutRequest[kWipeoutDeckAcceleration] = true;
        }
    }
}

/**
  \brief A vehicle hit the skeleton harder than Wipeout_GroundVehicleContact.
*/
// 0x82DE2538
#line 493
void Wipeout::CheckForVehicleWipeout()
{
    const float kWipeout_GroundVehicleContact = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundVehicleContact();
    if (mSkeleton->GetSkeletonBody()->GetCollisionInfo().GetVehicleContact() > kWipeout_GroundVehicleContact)
    {
        mWipeoutRequest[kWipeoutVehicleCollision] = true;
    }
}

/**
  \brief Landing checks while the deck touches something. The speed into the ground (along its average normal) wipes
         out over the grind limit when going for a grind; otherwise over the ground (or stairs) limit, and the faster
         along the ground, the smaller the deck angle to the velocity may be (MaxLandingAngleForWipeoutGraph).
  \param useCOM  Measure the centre of mass velocity rather than the deck's.
*/
// 0x82DE25E8
#line 503
void Wipeout::CheckForBadLandingWipeout(bool useCOM)
{
    const SkateboardBody::CollisionInfo &collisionInfo = mSkateboard->GetSkateboardBody()->mCollisionInfo;
    if (collisionInfo.numPartsInContact >= 1)
    {
        const Attrib::Gen::physics_wipeout *wipeoutAttribs = TheGlobalAttributeCollection::Get().physics_wipeout_default;
        const float minSpeed = wipeoutAttribs->MinSpeedBeforeCaringAboutLandingWipeout();
        const float maxSpeedIntoGrind = wipeoutAttribs->Wipeout_AirMaxSpeedIntoCollisionNearGrind();
        float maxSpeedIntoGround;
        if (collisionInfo.inContactWithStairs)
        {
            maxSpeedIntoGround = wipeoutAttribs->Wipeout_AirMaxSpeedIntoStairs();
        }
        else
        {
            maxSpeedIntoGround = wipeoutAttribs->Wipeout_AirMaxSpeedIntoGround();
        }

        rw::math::vpu::Vector3 velocity(0.0f, 0.0f, 0.0f);
        velocity = useCOM ? mProcessedPhysIn->mCentreOfMassVelocity : mProcessedPhysIn->mVelocity;
        const rw::math::vpu::Vector3 groundNormal = mSkateboard->GetSkateboardBody()->mCollisionInfo.averageGroundNormal;
        const float landingSpeed = -rw::math::vpu::Dot(groundNormal, velocity);

        if (mTrajectorySelector->IsTargetingGrind())
        {
            if (landingSpeed > maxSpeedIntoGrind)
            {
                if (kWipeoutDisplayDebugInfo)
                {
                    TheDebugOverlay::Get().DrawText2DOutlined(600, 600, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "landingSpeed=%f kMaxSpeedIntoGrind=%f", landingSpeed, maxSpeedIntoGrind);
                }
                mWipeoutRequest[kWipeoutAirToHardGrind] = true;
            }
        }
        else
        {
            // Speed along the ground.
            const float planarSpeed = rw::math::vpu::Magnitude(groundNormal * landingSpeed + velocity);
            if (planarSpeed > minSpeed)
            {
                const float normalizedSpeed = (planarSpeed - minSpeed) / (TheGlobalAttributeCollection::Get().physics_wipeout_default->MaxSpeedForLandingWipeout() - minSpeed);
                const float goodLandingAngle = TheGlobalAttributeCollection::Get().physics_wipeout_default->MaxAngleForGoodLandingAtMaxSpeed();
                const float maxAngle = TheGlobalAttributeCollection::Get().physics_wipeout_default->MaxLandingAngleForWipeoutGraph().Evaluate(normalizedSpeed) * (rw::math::fpu::HALF_PI - goodLandingAngle) + goodLandingAngle;
                if (rw::math::fpu::Abs(mProcessedPhysIn->mDeckToSurfaceVelocityAngle) > maxAngle)
                {
                    mWipeoutRequest[kWipeoutBadAngleLanding] = true;
                }
                if (kWipeoutDisplayDebugInfo)
                {
                    TheDebugOverlay::Get().DrawText2DOutlined(400, 600, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "maxAngle=%f actualAngle=%f normalizedSpeed=%f", maxAngle, mProcessedPhysIn->mDeckToSurfaceVelocityAngle, normalizedSpeed);
                }
            }

            if (landingSpeed > maxSpeedIntoGround)
            {
                if (kWipeoutDisplayDebugInfo)
                {
                    TheDebugOverlay::Get().DrawText2DOutlined(600, 600, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "landingSpeed=%f kMaxSpeedIntoGround=%f stairs=(%d)", landingSpeed, maxSpeedIntoGround, collisionInfo.inContactWithStairs);
                }
                mWipeoutRequest[kWipeoutHeavyLanding] = true;
            }
        }
    }
}

/**
  \brief Leaning over (up vector below Wipeout_GroundLeanContactYThresh) into a collision whose most vertical normal
         points up (y over 0.707).
*/
// 0x82DE2AE0
#line 588
void Wipeout::CheckForLeaningContactWipeout()
{
    const rw::math::vpu::Vector3 upVector = mProcessedPhysIn->mUpVector;
    const float leanThreshold = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_GroundLeanContactYThresh();
    if (static_cast<float>(upVector.GetY()) < leanThreshold && mSkeleton->IsSkeletonInCollision())
    {
        if (mSkeleton->GetSkeletonBody()->GetCollisionInfo().GetMostVerticalContactNormal().GetY() > 0.707f)
        {
            mWipeoutRequest[kWipeoutLeaningContact] = true;
        }
    }
}

/**
  \brief Whether any enabled wipeout was requested. Prints and draws every request, enabled or ignored.
  \return True when an enabled wipeout type was requested.
*/
// 0x82DE2C20
#line 624
bool Wipeout::DoesPlayerRequestWipeout() const
{
    bool requestWipeout = false;
    int y = 561;

    const bool enabled[kNumWipeoutTypes] = {
        kWipeoutSkeletonContactEnabled, kWipeoutSkeletonDisplacementEnabled, kWipeoutDeckAccelerationEnabled, kWipeoutDeckFlippedEnabled,
        kWipeoutBodyFlipEnabled, kWipeoutBadAngleLandingEnabled, kWipeoutHeavyLandingEnabled, kWipeoutVehicleCollisionEnabled,
        kWipeoutAirToHardGrindEnabled, kWipeoutHardGrindEngagementEnabled, kWipeoutBoardslideStopOnRailEnabled, kWipeoutOffBalanceEnabled,
        kWipeoutHungUpOnRailEnabled, kWipeoutOffBalanceGrindEnabled, kWipeoutHardHorizontalGrindEnabled, kWipeoutUpsideDownFallingEnabled,
        kWipeoutOpposingContactsEnabled, kWipeoutFailureToInvExitEnabled, kWipeoutSkeletonSquashedEnabled, kWipeoutLeaningContactEnabled,
        kWipeoutDeckOpposingContactsEnabled, kWipeoutSensitiveSkeletonCollEnabled, kWipeoutBadSkateboardEnabled };

    for (int type = 0; type < kNumWipeoutTypes; ++type)
    {
        requestWipeout |= mWipeoutRequest[type] && enabled[type];
        if (mWipeoutRequest[type])
        {
            // Every request is printed and drawn, the ignored (disabled) ones too.






            XCORE_PRINT("Physics", "WIPEOUT:(%d) %s (enabled=%d)\n", type, kWipeoutNames[type], enabled[type]);
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            if (enabled[type])
            {
                overlay.DrawText2DPersistent(71, y - 200, xcore::tRGBA::kBlue, true, 240, "WIPEOUT %s ", kWipeoutNames[type]);
                overlay.DrawText2DPersistent(70, y - 201, xcore::tRGBA::kWhite, true, 240, "WIPEOUT %s ", kWipeoutNames[type]);
            }
            else
            {
                // Drawn twice at the same place (shipped code, kept).
                overlay.DrawText2DPersistent(71, y, xcore::tRGBA::kBlack, true, 240, "IGNORED %s ", kWipeoutNames[type]);
                overlay.DrawText2DPersistent(71, y, xcore::tRGBA::kBlue, true, 240, "IGNORED %s ", kWipeoutNames[type]);
            }
            y += 14;
        }
    }
    return requestWipeout;
}

} // namespace Physics
} // namespace Sk8
