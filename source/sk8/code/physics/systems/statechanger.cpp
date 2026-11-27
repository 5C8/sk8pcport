// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysicalPlayerStateChanger: picks the skater's next physics state each frame from the current state,
/// contact, collision and air frame counters, the grind investigation and the Physics_States_StateChanger tuning.
#include "statechanger.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_airstates.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/states/knownair.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor: every counter at 0.
  \param physOut          The physics output.
  \param processedPhysIn  The processed physics input.
  \param skateboard       The skateboard.
  \param skeleton         The skeleton.
*/
// 0x82DCFFA8
#line 29
PhysicalPlayerStateChanger::PhysicalPlayerStateChanger(const PhysOut *physOut, const ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, Skeleton *skeleton)
: mPhysOut(physOut),
  mProcessedPhysIn(processedPhysIn),
  mSkateboard(skateboard),
  mSkeleton(skeleton),
  mNonSpecificCollisionFreeFrames(0),
  mNonSpecificCollisionFrames(0),
  mSomethingCollidingFrames(0),
  mTwoWheelCounter(0),
  mThreeWheelCounter(0),
  mPostGrindJumpCounter(0),
  mAirFrames(0),
  mTeleportCountdown(0),
  mRevertExitedNormally(false),
  mRequestTeleport(false)
{
}

#line 49
static cVarIntRef kNonspecificCollExitFrames("Physics_States_StateChanger", "kNonspecificCollExitFrames", "Nonspecific Coll Exit Frames", 60, 0, 200, NULL);
static cVarIntRef kNonspecificCollFreeStickyFrames("Physics_States_StateChanger", "kNonspecificCollFreeStickyFrames", "Nonspecific Coll Sticky Frames", 2, 0, 60, NULL);
static cVarIntRef kGrindJumpAirFrames("Physics_States_StateChanger", "kGrindJumpAirFrames", "Grind Jump Air Frames", 10, 0, 60, NULL);
static cVarIntRef kNonspecificToGroundNearGrindFrames("Physics_States_StateChanger", "kNonspecificToGroundNearGrindFrames", "Nonspecific To Ground Near Grind Frames", 10, 0, 60, NULL);
static cVarIntRef kFallThroughWorldResetFrames("Physics_States_StateChanger", "kFallThroughWorldResetFrames", "Fall Through World Reset Frames", 400, 0, 1000, NULL);

static cVarFloatRef kStateChangerMinTimeInAir("Physics_States_StateChanger", "kStateChangerMinTimeInAir", "Min Time In Air", 0.08f, 0.0, 2.0, NULL);
static cVarFloatRef kTimeForKnownAirWarning("Physics_States_StateChanger", "kTimeForKnownAirWarning", "Time For Known Air Warning", 0.04f, 0.0, 2.0, NULL);

static cVarIntRef kFramesForTeleportCountdown("Physics_Teleport", "kFramesForTeleportCountdown", "Frames To Stay in state", 10, 0, 60, NULL);

/**
  \brief After a teleport: clears the counters and holds the skater in its state for kFramesForTeleportCountdown
         frames (no air or ground animation change).
*/
// 0x82DD3F80
#line 62
void PhysicalPlayerStateChanger::TeleportReset()
{
    mNonSpecificCollisionFreeFrames = 0;
    mNonSpecificCollisionFrames = 0;
    mSomethingCollidingFrames = 0;
    mTwoWheelCounter = 0;
    mThreeWheelCounter = 0;
    mPostGrindJumpCounter = 0;
    mAirFrames = 0;
    mTeleportCountdown = kFramesForTeleportCountdown;
}

/**
  \brief The state the skater should be in this frame. Updates the frame counters first; a requested teleport or
         external reset teleports, too long in the air requests a teleport, AI path following without the local world
         follows the path; otherwise each state has its own exits (wipeouts, jumps, reverts, grinds, landing).
  \param currentState  The current state.
  \return              The suggested state (currentState to stay).
*/
// 0x82DE8E00
#line 75
ePhysicsState PhysicalPlayerStateChanger::CalcSuggestedState(ePhysicsState currentState)
{
    ePhysicsState newState = currentState;


    // Teleported: stay put for a few frames.
    if (mTeleportCountdown > 0)
    {
        mTeleportCountdown--;
    }

    mCurrentState = currentState;
    mRevertExitedNormally = false;
    mRequestTeleport = false;

    const int numWheelsInContact = mSkateboard->GetSkateboardBody()->mCollisionInfo.numWheelsInContact;
    const ePhysicsCategory category = mProcessedPhysIn->mPhysicsCategory;
    const bool isDoingChristAir = mProcessedPhysIn->mIsDoingChristAir != 0;





    const bool somethingInContact = mProcessedPhysIn->mNumWheelsInContact > 0 || mProcessedPhysIn->mIsDeckInContact || mProcessedPhysIn->mIsATruckInContact;





    const bool isNonspecific = currentState == PHYSICS_STATE_NONSPECIFIC;
    const bool isInAir = category == PHYSICS_CATEGORY_AIR;
    const bool isGrindJumping = category == PHYSICS_CATEGORY_GRIND && mProcessedPhysIn->mStartJump;

    mNonSpecificCollisionFreeFrames = (isNonspecific && !somethingInContact) ? mNonSpecificCollisionFreeFrames + 1 : 0;
    mNonSpecificCollisionFrames = (isNonspecific && somethingInContact) ? mNonSpecificCollisionFrames + 1 : 0;
    mTwoWheelCounter = (numWheelsInContact > 1) ? mTwoWheelCounter + 1 : 0;
    mThreeWheelCounter = (numWheelsInContact > 2) ? mThreeWheelCounter + 1 : 0;
    mSomethingCollidingFrames = somethingInContact ? mSomethingCollidingFrames + 1 : 0;
    mPostGrindJumpCounter = isGrindJumping ? 0 : mPostGrindJumpCounter + 1;
    mAirFrames = isInAir ? mAirFrames + 1 : 0;


    const bool teleport = mProcessedPhysIn->mExternalPlayerResetActive || mProcessedPhysIn->mPhysicsRequestedTeleport;

    if (teleport)
    {
        return PHYSICS_STATE_TELEPORTING;
    }

    // Falling for too long (through the world): ask for a teleport, unless an animation holds the skater up.



    if (mAirFrames > kFallThroughWorldResetFrames && !PhysState_KnownAir::IsSuspendingSkater())
    {
        mRequestTeleport = true;
        return currentState;
    }

    // The AI drives the skater along its path while the local world is not loaded.



    if (mProcessedPhysIn->mAIPhysicsInput.mDoAIAdjust && !mProcessedPhysIn->mAIPhysicsInput.mLocalWorldLoaded)
    {
        return PHYSICS_STATE_FOLLOW_PATH;
    }

    switch (currentState)
    {
    case PHYSICS_STATE_SLEEPING:
        {

            XCORE_ASSERT(0);   // sleeping skaters have no physics state change
        }
        break;

    case PHYSICS_STATE_SLIDE_GROUND:
        {
            if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
            else if (mProcessedPhysIn->mStartRevert != 0.0f)
            {
                newState = PHYSICS_STATE_REVERT_GROUND;
            }
            else
            {
                const ePhysicsState grindState = CheckForGrind();
                if (grindState != PHYSICS_STATE_INVALID)
                {
                    newState = grindState;
                }
                else if (ConditionIsInAir(somethingInContact))
                {
                    newState = PHYSICS_STATE_PHYSICS_AIR;
                }
                else if (mProcessedPhysIn->mSlide == 0.0f)
                {
                    newState = PHYSICS_STATE_PHYSICS_GROUND;
                }
            }
        }
        break;

    case PHYSICS_STATE_REVERT_GROUND:
        {
            if (ConditionIsInAir(somethingInContact))
            {
                newState = PHYSICS_STATE_PHYSICS_AIR;
            }
            else if (mProcessedPhysIn->mIsDeckInContact || mProcessedPhysIn->mIsSkeletonInCollision)
            {
                newState = PHYSICS_STATE_PHYSICS_GROUND;
            }
            else if (!mProcessedPhysIn->mIsReverting)
            {
                // The revert finished on its own.
                mRevertExitedNormally = true;
                newState = PHYSICS_STATE_PHYSICS_GROUND;
            }
            else if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
        }
        break;

    case PHYSICS_STATE_PHYSICS_GROUND:
        {
            if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
            else if (mProcessedPhysIn->mFramesSinceJump == 1)
            {
                newState = mProcessedPhysIn->mTrajectorySelectorReady ? PHYSICS_STATE_KNOWN_AIR : PHYSICS_STATE_PHYSICS_AIR;
            }
            else if (mProcessedPhysIn->mStartRevert != 0.0f)
            {
                newState = PHYSICS_STATE_REVERT_GROUND;
            }
            else
            {
                const ePhysicsState grindState = CheckForGrind();
                if (grindState != PHYSICS_STATE_INVALID)
                {
                    newState = grindState;
                }
                else if (ConditionIsInAir(somethingInContact) && mTeleportCountdown == 0)
                {
                    newState = PHYSICS_STATE_PHYSICS_AIR;
                }
                else if (mSkeleton->IsSkateboardAnimated() && mTeleportCountdown == 0)
                {
                    newState = PHYSICS_STATE_GROUND_ANIMATION;
                }
                else if (mProcessedPhysIn->mSlide != 0.0f)
                {
                    newState = PHYSICS_STATE_SLIDE_GROUND;
                }
            }
        }
        break;

    case PHYSICS_STATE_GROUND_ANIMATION:
        {
            if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
            else if (mProcessedPhysIn->mFramesSinceJump == 1)
            {
                newState = mProcessedPhysIn->mTrajectorySelectorReady ? PHYSICS_STATE_KNOWN_AIR : PHYSICS_STATE_PHYSICS_AIR;
            }
            else if (ConditionIsInAir(somethingInContact))
            {
                newState = PHYSICS_STATE_PHYSICS_AIR;
            }
            else if (!mSkeleton->IsSkateboardAnimated())
            {
                newState = PHYSICS_STATE_PHYSICS_GROUND;
            }
        }
        break;

    case PHYSICS_STATE_PHYSICS_AIR:
        {
            if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
            else if (isDoingChristAir)
            {
                // A christ air touching anything wipes out.
                if (somethingInContact || mProcessedPhysIn->mIsSkeletonInContact)
                {
                    newState = PHYSICS_STATE_WIPEOUT_GROUND;
                }
                else if (mProcessedPhysIn->mTrajectorySelectorReady)
                {
                    newState = PHYSICS_STATE_KNOWN_AIR;
                }
            }
            else
            {
                if (mProcessedPhysIn->mStateTimer > kStateChangerMinTimeInAir)
                {
                    if (somethingInContact)
                    {
                        // Landed.
                        if (!mProcessedPhysIn->mGrindStartIllegal)
                        {
                            newState = mSkeleton->IsSkateboardAnimated() ? PHYSICS_STATE_GROUND_ANIMATION : PHYSICS_STATE_PHYSICS_GROUND;
                        }
                        else
                        {
                            newState = PHYSICS_STATE_PHYSICS_AIR;
                        }
                        break;
                    }

                    if (mPostGrindJumpCounter > kGrindJumpAirFrames)
                    {
                        const ePhysicsState grindState = CheckForGrind();
                        if (grindState != PHYSICS_STATE_INVALID)
                        {
                            newState = grindState;
                            break;
                        }
                    }
                }

                if (mProcessedPhysIn->mTrajectorySelectorReady)
                {
                    newState = PHYSICS_STATE_KNOWN_AIR;
                }
            }
        }
        break;

    case PHYSICS_STATE_KNOWN_AIR:
        {
            if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
            else if (isDoingChristAir)
            {
                if (somethingInContact || mProcessedPhysIn->mIsSkeletonInContact)
                {
                    newState = PHYSICS_STATE_WIPEOUT_GROUND;
                }
            }
            else
            {
                if (mProcessedPhysIn->mStateTimer > kStateChangerMinTimeInAir && mPostGrindJumpCounter > kGrindJumpAirFrames)
                {
                    const ePhysicsState grindState = CheckForGrind();
                    if (grindState != PHYSICS_STATE_INVALID)
                    {
                        newState = grindState;
                        break;
                    }
                }

                if (somethingInContact)
                {
                    if (mProcessedPhysIn->mStateTimer >= kTimeForKnownAirWarning)
                    {
                        newState = mProcessedPhysIn->mGrindStartIllegal ? PHYSICS_STATE_PHYSICS_AIR : PHYSICS_STATE_PHYSICS_GROUND;
                        break;
                    }
                    // The deck touched down before the trajectory said it would.
                    TheDebugOverlay::Get().DrawText2DPersistent(202, 602, xcore::tRGBA::kBlack, true, 90, "WARNING! Skateboard deck hit ground early");
                    TheDebugOverlay::Get().DrawText2DPersistent(200, 600, xcore::tRGBA::kRed, true, 90, "WARNING! Skateboard deck hit ground early");
                }

                if (mProcessedPhysIn->mTrajCollisionTime < -0.2f)
                {
                    newState = mProcessedPhysIn->mIsBodyFlipping ? PHYSICS_STATE_KNOWN_AIR : PHYSICS_STATE_PHYSICS_AIR;
                }
                else if (mProcessedPhysIn->mIsSkeletonInContact)
                {
                    newState = mProcessedPhysIn->mIsBodyFlipping ? PHYSICS_STATE_WIPEOUT_GROUND : PHYSICS_STATE_PHYSICS_AIR;
                }
            }
        }
        break;

    case PHYSICS_STATE_WIPEOUT_GROUND:
        break;

    case PHYSICS_STATE_GRIND_BOARDSLIDE:
    case PHYSICS_STATE_GRIND_5050:
    case PHYSICS_STATE_GRIND_TIPSLIDE:
    case PHYSICS_STATE_GRIND_5_O:
    case PHYSICS_STATE_GRIND_BACKSLASH:
        {
            if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
            else if (mProcessedPhysIn->mGrindJump)
            {
                newState = mProcessedPhysIn->mTrajectorySelectorReady ? PHYSICS_STATE_KNOWN_AIR : PHYSICS_STATE_PHYSICS_AIR;
            }
            else
            {
                // Still grinding, or off the grind without a clear state.
                const ePhysicsState grindState = CheckForGrind();
                newState = (grindState == PHYSICS_STATE_INVALID) ? PHYSICS_STATE_NONSPECIFIC : grindState;
            }
        }
        break;

    case PHYSICS_STATE_NONSPECIFIC:
        {
            if (mProcessedPhysIn->mIsWipingOut)
            {
                newState = PHYSICS_STATE_WIPEOUT_GROUND;
            }
            else if (mProcessedPhysIn->mGrindJump)
            {
                newState = mProcessedPhysIn->mTrajectorySelectorReady ? PHYSICS_STATE_KNOWN_AIR : PHYSICS_STATE_PHYSICS_AIR;
            }
            else if (mProcessedPhysIn->mStartJump)
            {
                newState = PHYSICS_STATE_NONSPECIFIC;
            }
            else if (mProcessedPhysIn->mGrindIllegal)
            {
                newState = PHYSICS_STATE_PHYSICS_AIR;
            }
            else if (mProcessedPhysIn->mGrindStartIllegal)
            {
                newState = PHYSICS_STATE_NONSPECIFIC;
            }
            else
            {
                const ePhysicsState grindState = CheckForGrind();
                if (grindState != PHYSICS_STATE_INVALID)
                {
                    newState = grindState;
                    break;
                }

                // Near a grind, settle on three wheels; elsewhere two wheels are enough.
                if (mProcessedPhysIn->mGrindInvestigation.mHangPrimitiveExists)
                {
                    if (mThreeWheelCounter > kNonspecificToGroundNearGrindFrames)
                    {
                        newState = PHYSICS_STATE_PHYSICS_GROUND;
                        break;
                    }
                }
                else if (mTwoWheelCounter > 2)
                {
                    newState = mSkeleton->IsSkateboardAnimated() ? PHYSICS_STATE_GROUND_ANIMATION : PHYSICS_STATE_PHYSICS_GROUND;
                    break;
                }

                // Free of collisions for long enough: in the air; stuck in collision for too long: on the ground.
                if (mNonSpecificCollisionFreeFrames > kNonspecificCollFreeStickyFrames)
                {
                    newState = PHYSICS_STATE_PHYSICS_AIR;
                }
                else if (mNonSpecificCollisionFrames > kNonspecificCollExitFrames)
                {
                    newState = PHYSICS_STATE_PHYSICS_GROUND;
                }
            }
        }
        break;

    case PHYSICS_STATE_TELEPORTING:
        {































































































            XCORE_ASSERT(!mProcessedPhysIn->mIsTeleportFinished);
        }
        break;

    case PHYSICS_STATE_FOLLOW_PATH:
        {
            if (mProcessedPhysIn->mAIPhysicsInput.mLocalWorldLoaded)
            {
                newState = PHYSICS_STATE_PHYSICS_GROUND;
            }
        }
        break;

    default:
        {
            SK8_MOD_offboard(if (Mods::OffBoard::IsModState(currentState)) { newState = static_cast<ePhysicsState>(Mods::OffBoard::SuggestFromModState(*this, currentState)); break; })  // MOD(offboard):
            XCORE_ASSERT(0);   // unknown physics state
        }
        break;
    }
    SK8_MOD_offboard(newState = static_cast<ePhysicsState>(Mods::OffBoard::FilterSuggestedState(*this, currentState, newState));)  // MOD(offboard): dismounts
    return newState;
}

/**
  \brief Whether the skater has just left the ground or a grind jump, too recently to grind.
  \return True in the air before kStateChangerMinTimeInAir or within kGrindJumpAirFrames of a grind jump.
*/
// 0x82DD3FC8
#line 577
bool PhysicalPlayerStateChanger::WouldPreventGrind() const
{
    if (mProcessedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_AIR)
    {
        return !(mProcessedPhysIn->mStateTimer > kStateChangerMinTimeInAir && mPostGrindJumpCounter > kGrindJumpAirFrames);
    }
    return false;
}

/**
  \brief The grind state of the grind the investigation found possible.
  \return The grind state, or PHYSICS_STATE_INVALID when no grind is possible.
*/
// 0x82DCFFF8
#line 593
ePhysicsState PhysicalPlayerStateChanger::CheckForGrind() const
{
    if (!mProcessedPhysIn->mGrindInvestigation.mIsGrindPossible)
        return PHYSICS_STATE_INVALID;
    switch (mProcessedPhysIn->mGrindInvestigation.mGrindType)
    {
    case GRIND_TYPE_5050:       return PHYSICS_STATE_GRIND_5050;
    case GRIND_TYPE_BOARDSLIDE: return PHYSICS_STATE_GRIND_BOARDSLIDE;
    case GRIND_TYPE_TIPSLIDE:   return PHYSICS_STATE_GRIND_TIPSLIDE;
    case GRIND_TYPE_5_O:        return PHYSICS_STATE_GRIND_5_O;
    case GRIND_TYPE_BACKSLASH:  return PHYSICS_STATE_GRIND_BACKSLASH;
    default:
        XCORE_ASSERT(0);   // unknown grind type
        return PHYSICS_STATE_INVALID;
    }
}

/**
  \brief Whether the board has left the ground: no contact, and the wheels either higher than NaturalAirMaxDist or
         higher than NaturalAirMinDist for longer than NaturalAirTime.
  \param somethingInContact  Whether any wheel, truck or the deck touches something.
  \return                    True when in the air.
*/
// 0x82DDFF30
#line 618
bool PhysicalPlayerStateChanger::ConditionIsInAir(bool somethingInContact) const
{
    if (somethingInContact)
    {
        return false;
    }

    const float wheelHeightToGround = mSkateboard->GetSkateboardBody()->mCollisionInfo.wheelHeightToGround;
    const Attrib::Gen::physics_airstates *airAttribs = TheGlobalAttributeCollection::Get().physics_airstates_default;
    const bool aboveMaxDist = wheelHeightToGround > airAttribs->NaturalAirMaxDist();
    const bool aboveMinDist = wheelHeightToGround > airAttribs->NaturalAirMinDist();
    const bool longEnough = mSkateboard->GetSkateboardBody()->GetTimeSinceWheelsTouching() > TheGlobalAttributeCollection::Get().physics_airstates_default->NaturalAirTime();
    return aboveMaxDist || (aboveMinDist && longEnough);
}

/**
  \brief Writes whether a revert ended normally, and a teleport request, to the physics output.
  \param physOut_outArg  The physics output.
*/
// 0x82DD0118
#line 640
void PhysicalPlayerStateChanger::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetState()->SetRevertExitedNormally(mRevertExitedNormally);
    if (mRequestTeleport)
    {
        physOut_outArg->GetState()->SetPhysicsRequestedTeleport(true);
    }
}

} // namespace Physics
} // namespace Sk8
