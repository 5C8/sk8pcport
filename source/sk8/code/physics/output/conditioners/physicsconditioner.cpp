// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_Physics: derives the core physics part of the physics output (damped centre of mass velocity,
/// measured deck velocity and acceleration, filtered physics state, grind length, foot side of the deck, landing
/// sketchiness and the no-tricks-on-stairs rule).

#include "physicsconditioner.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_physics.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Constructs the conditioner and resets its state.
  \param physOut  The physics output the conditioner writes.
*/
// 0x82D65180
#line 33
PhysOutConditioner_Physics::PhysOutConditioner_Physics(PhysOut *physOut)
    : IPhysOutConditioner(physOut)
{
    Reset();
}

/**
  \brief Forgets the measured motion, the filtered state, the counters and the current grind.
*/
// 0x82D63228
#line 41
void PhysOutConditioner_Physics::Reset()
{
    const rw::math::vpu::Vector3 zero = rw::math::vpu::GetVector3_Zero();

    mDampedSystemVelocity = zero;
    mDeckPosition = zero;
    mLastDeckPosition = zero;
    mVelocity = zero;
    mLastGrindPos = zero;

    mLastFilteredPhysicsState = FILTERED_PHYSICS_STATE_INVALID;
    mFilteredPhysicsState = FILTERED_PHYSICS_STATE_INVALID;
    mCurrentGrindDist = 0.0f;
    mLastPhysicsState = PHYSICS_STATE_INVALID;
    mLastGrindDist = 0.0f;
    mFramesSinceReset = 0;
    mGrindCrouch = 0.0f;
    mAirCount = 0;
    mNonspecificCount = 0;
    mNonSpecificCollisionFreeCount = 0;
    mNonSpecificCollisionCount = 0;
    mFramesSinceGroundStairs = 0;
    mIsGrindOnFront = false;
    mWasGrinding = false;
    mGrindType = GRIND_TYPE_NONE;
    mGrindScorableID = Sk8::Score::eScorableID_INVALID;
    mMustChangeFilteredState = true;
    mSkatingGrindName = NULL_SKATINGGRINDNAME;
    mSkatingGrindName_Scoring = NULL_SKATINGGRINDNAME;
}

/**
  \brief Runs every part of the conditioner for the frame.
  \param externalInput  The frame's external input (not used here).
*/
// 0x82D65298
#line 76
void PhysOutConditioner_Physics::Update(const PhysOutConditionerExternalInput &)
{
    UpdateSystemVelocity();
    UpdateEmpericalMeasurements();
    UpdateFilteredPhysicsState();
    UpdateGrindLength();
    CalcFootSideOfDeck();
    CalcLandingQuality();
    WatchForStairs();
}

/**
  \brief Measures the deck's velocity and acceleration from its positions over the last frames (0 until there are
         enough frames since the reset).
*/
// 0x82D58B00
#line 96
void PhysOutConditioner_Physics::UpdateEmpericalMeasurements()
{
    const rw::math::vpu::Vector3 &deckPosition = GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();
    const float timestep = GetPhysOut()->GetPhysics()->GetTimestep();

    rw::math::vpu::Vector3 velocity = rw::math::vpu::GetVector3_Zero();
    rw::math::vpu::Vector3 acceleration = velocity;

    if (mFramesSinceReset > 0)
    {
        const rw::math::vpu::Vector3 displacement = deckPosition - mDeckPosition;
        velocity = displacement / timestep;

        if (mFramesSinceReset > 1)
        {
            const rw::math::vpu::Vector3 dv = velocity - mVelocity;
            acceleration = dv / timestep;
        }
    }

    ++mFramesSinceReset;
    mVelocity = velocity;
    mLastDeckPosition = mDeckPosition;
    mDeckPosition = deckPosition;

    GetPhysOut()->GetSkateboardMotion()->SetEmpericalDeckVelocity(velocity);
    GetPhysOut()->GetSkateboardMotion()->SetEmpericalDeckAcceleration(acceleration);
}

/**
  \brief Smooths the centre of mass velocity (a quarter of the new value per frame) into the damped velocity.
*/
// 0x82D58C68
#line 121
void PhysOutConditioner_Physics::UpdateSystemVelocity()
{
    mDampedSystemVelocity = mDampedSystemVelocity * 0.75f + GetPhysOut()->GetSystemReckoning()->GetCentreOfMassVelocity() * 0.25f;
    GetPhysOut()->GetSystemReckoning()->SetDampedCentreOfMassVelocity(mDampedSystemVelocity);
}

/**
  \brief Accumulates the distance the deck travelled during the current grind; the length of the last grind is kept
         when it ends.
*/
// 0x82D58D18
#line 132
void PhysOutConditioner_Physics::UpdateGrindLength()
{
    if (GetPhysOut()->GetFiltered()->GetIsGrinding())
    {
        const rw::math::vpu::Vector3 &deckPosition = GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();

        if (mWasGrinding)
        {
            mCurrentGrindDist += rw::math::vpu::Magnitude(deckPosition - mLastGrindPos);
            mLastGrindDist = mCurrentGrindDist;
        }
        else
        {
            mCurrentGrindDist = 0.0f;
        }

        mWasGrinding = true;
        mLastGrindPos = deckPosition;
    }
    else
    {
        if (mWasGrinding)
        {
            mLastGrindDist = mCurrentGrindDist;
        }

        mCurrentGrindDist = 0.0f;
        mWasGrinding = false;
    }
}

/**
  \brief Moves the filtered state to target when condition holds or a change is forced (mMustChangeFilteredState),
         else keeps it.
  \param target     The filtered state to change to.
  \param condition  Whether the change is due.
*/
// 0x82D51580
#line 173
void PhysOutConditioner_Physics::ConsiderStateChange(eFilteredPhysicsState target, bool condition)
{
    mFilteredPhysicsState = (condition || mMustChangeFilteredState) ? target : mFilteredPhysicsState;
}

#line 182
static cVarIntRef kFilteredNonspecificCollFreeStickyFrames("Debug_Physics_Conditioners", "kFilteredNonspecificCollFreeStickyFrames", "Filtered Nonspecific Coll Free Sticky Frames", 1, 0, 10, NULL);
static cVarIntRef kFilteredNonspecificCollStickyFrames("Debug_Physics_Conditioners", "kFilteredNonspecificCollStickyFrames", "Filtered Nonspecific Coll Sticky Frames", 3, 0, 10, NULL);
static cVarIntRef kGroundStairsFrames("Debug_Physics_Conditioners", "kGroundStairsFrames", "Ground Stairs Frames", 9, 0, 10, NULL);

/**
  \brief Filters the physics state into the coarse state the animation and scoring use (ground, air, grind, wipeout,
         teleport): air only after a few frames off the ground (and not while bumping down stairs), and the grind's
         data copied while grinding. Writes the result and the grind data to the filtered physics output.
*/
// 0x82D63368
#line 187
void PhysOutConditioner_Physics::UpdateFilteredPhysicsState()
{
    // Frames in the air before a ground state turns into air.
    enum { kMinAirFrames = 3 };
















    mLastFilteredPhysicsState = mFilteredPhysicsState;

    const ePhysicsCategory physCategory = GetPhysOut()->GetState()->GetPhysicsStateCategory();
    const ePhysicsState physState = GetPhysOut()->GetState()->GetPhysicsState();
    const bool wallRideExit = GetPhysOut()->GetGround()->GetWallRideExit();
    const bool isAnythingInContact = GetPhysOut()->GetCollision()->GetIsAnythingInContact();
    const bool isOnStairs = (physCategory == PHYSICS_CATEGORY_GROUND) && (GetPhysOut()->GetCollision()->GetPhysicsSurfaceType() == pegasus::ePhysicsSurfaceType_Stair);






    // Coming out of a wipeout, a reset or a teleport the filtered state follows the physics state at once
    // (ConsiderStateChange).
    mMustChangeFilteredState = (mLastFilteredPhysicsState == FILTERED_PHYSICS_STATE_WIPEOUT) || (mLastFilteredPhysicsState == FILTERED_PHYSICS_STATE_INVALID) || ((mLastPhysicsState == PHYSICS_STATE_TELEPORTING) && (physState != PHYSICS_STATE_TELEPORTING));

    // Frame counters of the states.
    mAirCount = (physCategory == PHYSICS_CATEGORY_AIR) ? (mAirCount + 1) : 0;
    mNonspecificCount = (physState == PHYSICS_STATE_NONSPECIFIC) ? (mNonspecificCount + 1) : 0;



    mNonSpecificCollisionFreeCount = ((physState == PHYSICS_STATE_NONSPECIFIC) && !GetPhysOut()->GetCollision()->GetIsAnythingInContact()) ? (mNonSpecificCollisionFreeCount + 1) : 0;



    mNonSpecificCollisionCount = ((physState == PHYSICS_STATE_NONSPECIFIC) && GetPhysOut()->GetCollision()->GetIsAnythingInContact()) ? (mNonSpecificCollisionCount + 1) : 0;

    mFramesSinceGroundStairs = isOnStairs ? 0 : (mFramesSinceGroundStairs + 1);



    switch (physState)
    {
    case PHYSICS_STATE_PHYSICS_GROUND:
        // Leaving a wall ride counts as air.
        mFilteredPhysicsState = wallRideExit ? FILTERED_PHYSICS_STATE_AIR : FILTERED_PHYSICS_STATE_GROUND;
        break;

    case PHYSICS_STATE_SLIDE_GROUND:
    case PHYSICS_STATE_REVERT_GROUND:
    case PHYSICS_STATE_GROUND_ANIMATION:
    case PHYSICS_STATE_FOLLOW_PATH:
        mFilteredPhysicsState = FILTERED_PHYSICS_STATE_GROUND;
        break;









    case PHYSICS_STATE_PHYSICS_AIR:
    {

        bool condition = mAirCount > kMinAirFrames;

        if (mLastFilteredPhysicsState == FILTERED_PHYSICS_STATE_GROUND)
        {
            condition = condition && (mFramesSinceGroundStairs > kGroundStairsFrames); // rolling down stairs is not air
        }

        ConsiderStateChange(FILTERED_PHYSICS_STATE_AIR, condition);


        break;
    }






    case PHYSICS_STATE_KNOWN_AIR:
        // Known air touching something is ground, unless the skater is heading for a grind.
        if (!isAnythingInContact || GetPhysOut()->GetAir()->GetIsTargetingGrind())
        {
            mFilteredPhysicsState = FILTERED_PHYSICS_STATE_AIR;
        }
        else
        {
            mFilteredPhysicsState = FILTERED_PHYSICS_STATE_GROUND;
        }
        break;



    case PHYSICS_STATE_WIPEOUT_GROUND:
        mFilteredPhysicsState = FILTERED_PHYSICS_STATE_WIPEOUT;
        break;






    case PHYSICS_STATE_GRIND_BOARDSLIDE:
    case PHYSICS_STATE_GRIND_5050:
    case PHYSICS_STATE_GRIND_TIPSLIDE:
    case PHYSICS_STATE_GRIND_5_O:
    case PHYSICS_STATE_GRIND_BACKSLASH:
        mGrindScorableID = GetPhysOut()->GetGrinds()->GetGrindScorableID();
        mSkatingGrindName = GetPhysOut()->GetGrinds()->GetSkatingGrindName();
        mSkatingGrindName_Scoring = GetPhysOut()->GetGrinds()->GetSkatingGrindName_Scoring();
        mGrindType = GetPhysOut()->GetGrinds()->GetGrindType();
        mIsGrindOnFront = GetPhysOut()->GetGrinds()->GetIsGrindOnFront();
        mGrindCrouch = GetPhysOut()->GetGrinds()->GetGrindCrouch();

        mFilteredPhysicsState = FILTERED_PHYSICS_STATE_GRIND;

        break;











    case PHYSICS_STATE_NONSPECIFIC:
        // Keeps the last filtered state.
        break;




    case PHYSICS_STATE_TELEPORTING:
        mFilteredPhysicsState = FILTERED_PHYSICS_STATE_TELEPORT;
        break;

    SK8_MOD_offboard(case Mods::OffBoard::kState_BipedGround: case Mods::OffBoard::kState_BipedAir: case Mods::OffBoard::kState_Pushing: case Mods::OffBoard::kState_LandingOnDeck: mFilteredPhysicsState = static_cast<eFilteredPhysicsState>(Mods::OffBoard::FilteredStateOf(*this, physState)); break;)  // MOD(offboard):
    default:
        // PHYSICS_STATE_SLEEPING and invalid states.
        XCORE_ASSERT(0);
        break;
    }






    mLastPhysicsState = physState;
    GetPhysOut()->GetFiltered()->SetFilteredPhysicsState(mFilteredPhysicsState);
    GetPhysOut()->GetFiltered()->SetLastGrindDist(mLastGrindDist);

    if (mFilteredPhysicsState == FILTERED_PHYSICS_STATE_GRIND)
    {
        XCORE_ASSERT(mGrindType != GRIND_TYPE_NONE);

        GetPhysOut()->GetFiltered()->SetGrindType(mGrindType);
        GetPhysOut()->GetFiltered()->SetIsGrinding(true);
        GetPhysOut()->GetFiltered()->SetIsGrindOnFront(mIsGrindOnFront);
        GetPhysOut()->GetFiltered()->SetSkatingGrindName(mSkatingGrindName);
        GetPhysOut()->GetFiltered()->SetSkatingGrindName_Scoring(mSkatingGrindName_Scoring);
        GetPhysOut()->GetFiltered()->SetGrindScorableID(mGrindScorableID);
        GetPhysOut()->GetFiltered()->SetGrindCrouch(mGrindCrouch);
    }
    else
    {
        GetPhysOut()->GetFiltered()->SetGrindType(GRIND_TYPE_NONE);
        GetPhysOut()->GetFiltered()->SetIsGrinding(false);
        GetPhysOut()->GetFiltered()->SetIsGrindOnFront(false);
        GetPhysOut()->GetFiltered()->SetSkatingGrindName(NULL_SKATINGGRINDNAME);
        GetPhysOut()->GetFiltered()->SetSkatingGrindName_Scoring(NULL_SKATINGGRINDNAME);
        GetPhysOut()->GetFiltered()->SetGrindScorableID(Sk8::Score::eScorableID_INVALID);
        GetPhysOut()->GetFiltered()->SetGrindCrouch(0.0f);
    }
}

/**
  \brief Works out which side of the deck the feet point to: the deck's side axis, flipped when the feet look the
         other way.
*/
// 0x82D58E58
#line 387
void PhysOutConditioner_Physics::CalcFootSideOfDeck()
{
    const rw::math::vpu::Vector3 &deckSide = GetPhysOut()->GetSkateboardReckoning()->GetTransform().xAxis;
    const rw::math::vpu::Vector3 footDir = GetPhysOut()->GetSkeleton()->GetSkeletonFootRightLook() + GetPhysOut()->GetSkeleton()->GetSkeletonFootLeftLook();
    const rw::math::vpu::Vector3 footSide = (rw::math::vpu::Dot(deckSide, footDir) > 0.0f) ? deckSide : -deckSide;

    GetPhysOut()->GetSystemReckoning()->SetFootSideOfDeck(footSide);
}

#line 400
static cVarFloatRef kBodySpinThresh("Physics_Landing", "kBodySpinThresh", "Body Spin Thresh", 0.1f, 0.0, 10.0, NULL);
static cVarFloatRef kLoBodySpin("Physics_Landing", "kLoBodySpin", "Lo Body Spin", 0.1f, 0.0, 20.0, NULL);
static cVarFloatRef kHiBodySpin("Physics_Landing", "kHiBodySpin", "Hi Body Spin", 7.0, 0.0, 20.0, NULL);
static cVarFloatRef kLoSideSpeed("Physics_Landing", "kLoSideSpeed", "Lo Side Speed", 0.1f, 0.0, 20.0, NULL);
static cVarFloatRef kHiSideSpeed("Physics_Landing", "kHiSideSpeed", "Hi Side Speed", 10.0, 0.0, 20.0, NULL);

#line 406
static cVarFloatRef kStraightSpeedThresh("Physics_Landing", "kStraightSpeedThresh", "Straight Speed Thresh", 2.0, 0.0, 10.0, NULL);
static cVarFloatRef kSideSpeedThresh("Physics_Landing", "kSideSpeedThresh", "Side Speed Thresh", 2.0, 0.0, 10.0, NULL);
static cVarFloatRef kStraightAngleThresh("Physics_Landing", "kStraightAngleThresh", "Straight Angle Thresh", 0.2f, 0.0, 1.0, NULL);
static cVarFloatRef kForceSpinThresh("Physics_Landing", "kForceSpinThresh", "Force Spin Thresh", 0.3f, 0.0, 1.0, NULL);

/**
  \brief On the frame the filtered state lands on the ground, rates the landing for the animation: straight, sketchy
         (sliding sideways) or spinning out, with a signed scalar for how much (written to the animation output).
*/
// 0x82D5C678
#line 411
void PhysOutConditioner_Physics::CalcLandingQuality()
{
    // Rated once, on the frame the filtered state lands.







    if ((mLastFilteredPhysicsState != FILTERED_PHYSICS_STATE_GROUND) && (mFilteredPhysicsState == FILTERED_PHYSICS_STATE_GROUND))
    {
        const rw::math::vpu::Vector3 &groundNormal = GetPhysOut()->GetCollision()->GetAverageGroundNormal();
        const rw::math::vpu::Vector3 &deckVelocity = GetPhysOut()->GetSkateboardMotion()->GetDeckVelocity();
        const bool skateboardFlipped = GetPhysOut()->GetSkateboardMotion()->GetSkateboardFlipped();
        const rw::math::vpu::Vector3 &deckNose = GetPhysOut()->GetSkateboardReckoning()->GetTransform().zAxis;

        // The deck's velocity and nose in the ground plane.
        rw::math::vpu::Vector3 planarVel = deckVelocity - groundNormal * rw::math::vpu::Dot(groundNormal, deckVelocity);
        rw::math::vpu::Vector3 planarNose = deckNose - groundNormal * rw::math::vpu::Dot(groundNormal, deckNose);

        const float dot = rw::math::vpu::Dot(planarVel, planarNose);

        float dotAbs = rw::math::fpu::Abs(dot);



        const float planarVelLen = rw::math::vpu::Magnitude(planarVel);

        // Speed across the deck.
        const rw::math::vpu::Vector3 planarSide = rw::math::vpu::Cross(planarNose, groundNormal);
        float sideSpeed = rw::math::vpu::Abs(rw::math::vpu::Dot(planarSide, deckVelocity));
        const float planarNoseLen = rw::math::vpu::Magnitude(planarNose);

        eSketchyAnimResult animResult;
        float sketchyness;

        if ((planarVelLen * planarNoseLen) < 0.00001f)
        {
            // No planar motion, or the nose points along the normal: nothing to rate.
            animResult = SKETCHY_ANIM_STRAIGHT;
            sketchyness = 0.0f;
            dotAbs = 0.0f;
            sideSpeed = 0.0f;
        }
        else
        {
            planarVel = planarVel / planarVelLen;
            planarNose = planarNose / planarNoseLen;

            // The sine of the angle between the deck and the direction of travel, signed by side (flipped boards
            // mirrored).
            const rw::math::vpu::Vector3 boardRotation = rw::math::vpu::Cross(planarNose, planarVel);
            rw::math::vpu::VecFloat angle = boardRotation.Y();
            if (skateboardFlipped)
            {
                angle = -angle;
            }
            const float angleFromStraight = angle;

            // Body spin and side speed mapped through the landing graphs.
            const float bodySpin = -GetPhysOut()->GetAir()->GetBodySpinSpeed();
            const float bodySpinMag = rw::math::fpu::Abs(bodySpin);
            const float spinFraction = rw::math::fpu::Min(1.0f, (bodySpinMag - kLoBodySpin) / (kHiBodySpin - kLoBodySpin));
            const float spinMapped = TheGlobalAttributeCollection::Get().physics_animation_default->LandingSketchyTwistSpin().Evaluate(spinFraction);
            const float sideFraction = rw::math::fpu::Min(1.0f, (sideSpeed - kLoSideSpeed) / (kHiSideSpeed - kLoSideSpeed));
            const float sideMapped = TheGlobalAttributeCollection::Get().physics_animation_default->LandingSketchySideSpeed().Evaluate(sideFraction);

            if (planarVelLen < kStraightSpeedThresh)
            {
                animResult = SKETCHY_ANIM_STRAIGHT;
                sketchyness = 0.0f;
            }
            else
            {
                const rw::math::vpu::Vector3 trueNose = skateboardFlipped ? -planarNose : planarNose;
                const bool forwards = rw::math::vpu::Dot(trueNose, planarVel) >= 0.0f;

                if (bodySpinMag > kBodySpinThresh)
                {
                    // The body spinning the way the deck is turned is a sketchy landing going forwards and a spin out
                    // going backwards, and the other way round.
                    const float dirProd = bodySpin * angleFromStraight;
                    if (forwards)
                    {
                        animResult = (dirProd > 0.0f) ? SKETCHY_ANIM_SKETCHY : SKETCHY_ANIM_SPIN;
                    }
                    else
                    {
                        animResult = (dirProd > 0.0f) ? SKETCHY_ANIM_SPIN : SKETCHY_ANIM_SKETCHY;
                    }

                    sketchyness = rw::math::fpu::Max(spinMapped, sideMapped);
                }
                else
                {
                    animResult = SKETCHY_ANIM_SKETCHY;
                    sketchyness = sideMapped;
                }

                sketchyness = Math::Fsel(bodySpin, sketchyness, -sketchyness);

                // A deck nearly in line with the travel lands straight, unless the body spin forces a spin out.
                if (rw::math::fpu::Abs(angleFromStraight) < kStraightAngleThresh)
                {
                    const bool isForcingSpin = rw::math::fpu::Abs(sketchyness) > kForceSpinThresh;

                    if (!((animResult == SKETCHY_ANIM_SPIN) && isForcingSpin))
                    {
                        animResult = SKETCHY_ANIM_STRAIGHT;
                        sketchyness = 0.0f;
                    }
                }
            }
        }




        GetPhysOut()->GetAnimation()->SetJustAnalyzedSketchyness(true);
        GetPhysOut()->GetAnimation()->SetSketchynessAnimResult(animResult);
        GetPhysOut()->GetAnimation()->SetSketchynessAnimScalar(sketchyness);
        GetPhysOut()->GetAnimation()->SetSketchynessCosine(dotAbs);
        GetPhysOut()->GetAnimation()->SetSketchynessSideSpeed(sideSpeed);
        GetPhysOut()->GetAnimation()->SetSketchyness(sketchyness);
    }


}

#line 543
static cVarFloatRef kMaxStairTrickDeckNoseUp("Physics_Conditioners_Physics", "kMaxStairTrickDeckNoseUp", "Max Stair Trick Deck Nose Up", 0.2f, 0.0, 1.0, NULL);
static cVarFloatRef kMinStairTrickSpeed("Physics_Conditioners_Physics", "kMinStairTrickSpeed", "Min Stair Trick Speed", 1.5, 0.0, 5.0, NULL);

/**
  \brief Disallows tricks while rolling down stairs fast with the nose tilted (shows "No Trick On Stairs!").
*/
// 0x82D5CCC8
#line 547
void PhysOutConditioner_Physics::WatchForStairs()
{
    if ((GetPhysOut()->GetState()->GetPhysicsState() == PHYSICS_STATE_PHYSICS_GROUND) && !GetPhysOut()->GetState()->GetIsManual() && (GetPhysOut()->GetCollision()->GetPhysicsSurfaceType() == pegasus::ePhysicsSurfaceType_Stair) && (GetPhysOut()->GetSkateboardMotion()->GetDeckSpeed() > kMinStairTrickSpeed))
    {
        const float deckNoseUp = rw::math::fpu::Abs(static_cast<float>(GetPhysOut()->GetSkateboardReckoning()->GetTransform().zAxis.Y()));

        if (deckNoseUp > kMaxStairTrickDeckNoseUp)
        {
            GetPhysOut()->GetAnimation()->SetShouldDisallowTricksDueToStairs(true);

            TheDebugOverlay::Get().DrawText2D(450, 450, xcore::tRGBA::kGreen, true, "No Trick On Stairs!");
        }
    }
}

} // namespace Physics
} // namespace Sk8
