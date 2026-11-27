// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PathController: drives an AI skater along a recorded AI path (look-ahead nodes, recorded and swapped
/// tricks, steering, pushing and braking, wipeouts and respawns, rubber banding) and draws its debug displays.

#include "pathcontroller.h"

#include "ai/aipaths/aipath.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/output/data/aiout_audio.h"
#include "ai/skater/skaterprofile.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/locationmanager.h"
#include "challenge/sk8challengesystem.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/ai_skater.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "interfaces/iskateranim.h"
#include "physics/output/data/physout.h"
#include "recipes/marqueeskaterloader.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/phystypes.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/math/mathstd.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "score/scoredebug.h"
#include "score/trickdatabase.h"
#include "sim/sim.h"
#include "state/content/skaterintentnames.h"
#include "util/globalattributecollection.h"
#include "util/simpledatastructures.h"

namespace Sk8 {
namespace AI {

/// Most candidate paths CheckForBranch considers at a branch node (the name its assert message prints).
enum { MAX_PATH_RESULTS = 64 };

#line 48
static cVarBoolRef kbAlwaysRespawnOnPath("AI_Path", "kbAlwaysRespawnOnPath", "Always Respawn Skaters On Paths (not locators)", false, NULL);
static cVarBoolRef kbShowAllPathsInFilter("AI_Path", "kbShowAllPathsInFilter", "List all paths for filters in debug menu", false, NULL);
static cVarFloatRef kfRespawnOnPathVelocityScalar("AI_Path", "kfRespawnOnPathVelocityScalar", "kfRespawnOnPathVelocityScalar", 0.5, 0.0, 1.0, NULL);

static cVarFloatRef kLookAheadSoonFrameAmount("AI_Path_Following", "kLookAheadSoonFrameAmount", "kLookAheadSoonFrameAmount", 2.0, 0.0, 180.0, NULL);
static cVarFloatRef kLookAheadFarFrameAmount("AI_Path_Following", "kLookAheadFarFrameAmount", "kLookAheadFarFrameAmount", 45.0, 0.0, 180.0, NULL);
static cVarFloatRef kLookAheadSpeedFrameAmount("AI_Path_Following", "kLookAheadSpeedFrameAmount", "kLookAheadSpeedFrameAmount", 30.0, 0.0, 180.0, NULL);
static cVarFloatRef kLookAheadAvoidanceFrameAmount("AI_Path_Following", "kLookAheadAvoidanceFrameAmount", "kLookAheadAvoidanceFrameAmount", 15.0, 0.0, 180.0, NULL);

static cVarFloatRef kSignificantSpeedupFraction("AI_Path_Following", "kSignificantSpeedupFraction", "kSignificantSpeedupFraction", 0.95f, -1.0, 1.0, NULL);
static cVarFloatRef kSignificantSpeedupFractionTrickApproach("AI_Path_Following", "kSignificantSpeedupFractionTrickApproach", "kSignificantSpeedupFractionTrickApproach", 0.3f, -1.0, 1.0, NULL);
static cVarFloatRef kSignificantSpeedupFractionSteepScalar("AI_Path_Following", "kSignificantSpeedupFractionSteepScalar", "kSignificantSpeedupFractionSteepScalar", 0.3f, -1.0, 1.0, NULL);

static cVarFloatRef kSignificantBrakingFraction("AI_Path_Following", "kSignificantBrakingFraction", "kSignificantBrakingFraction", 0.3f, -1.0, 1.0, NULL);
static cVarFloatRef kSignificantBrakingFractionSteepScalar("AI_Path_Following", "kSignificantBrakingFractionSteepScalar", "kSignificantBrakingFractionSteepScalar", 0.4f, -1.0, 1.0, NULL);

static cVarFloatRef kSteepUpGradient("AI_Path_Following", "kSteepUpGradient", "kSteepUpGradient", 0.22f, -2.0, 2.0, NULL);
static cVarFloatRef kSteepDownGradient("AI_Path_Following", "kSteepDownGradient", "kSteepDownGradient", -0.22f, -2.0, 2.0, NULL);

static cVarFloatRef kMinSpeedForApproachingTrick("AI_Path_Following", "kMinSpeedForApproachingTrick", "kMinSpeedForApproachingTrick", 2.0, -0.1f, 10.0, NULL);
static cVarIntRef kMaxFramesAwayForApproachingTrick("AI_Path_Following", "kMaxFramesAwayForApproachingTrick", "kMaxFramesAwayForApproachingTrick", 40, 0, 60, NULL);

static cVarFloatRef kMinimumFrameAdvanceRatio("AI_Path_Following_Stuck", "kMinimumFrameAdvanceRatio", "kMinimumFrameAdvanceRatio", 0.25, -1.0, 1.0, NULL);
static cVarFloatRef kMinimumFrameAdvanceForNotStuckRatio("AI_Path_Following_Stuck", "kMinimumFrameAdvanceForNotStuckRatio", "kMinimumFrameAdvanceForNotStuckRatio", 0.05f, -1.0, 1.0, NULL);

static cVarIntRef kNumFramesStuckBeforeWipeout("AI_Path_Following_Stuck", "kNumFramesStuckBeforeWipeout", "kNumFramesStuckBeforeWipeout", 90, 0, 180, NULL);
static cVarIntRef kNumFramesStuckPreStartNodeBeforeWipeout("AI_Path_Following_Stuck", "kNumFramesStuckPreStartNodeBeforeWipeout", "kNumFramesStuckPreStartNodeBeforeWipeout", 150, 0, 180, NULL);

static cVarBoolRef kEnablePhysicsAiAdjust("AI_Path_Following_Physics", "kEnablePhysicsAiAdjust", "kEnablePhysicsAiAdjust", true, NULL);
static cVarBoolRef kEnablePhysicsAiDeckPosition("AI_Path_Following_Physics", "kEnablePhysicsAiDeckPosition", "kEnablePhysicsAiDeckPosition", true, NULL);
static cVarBoolRef kEnablePhysicsAiDeckVelocity("AI_Path_Following_Physics", "kEnablePhysicsAiDeckVelocity", "kEnablePhysicsAiDeckVelocity", true, NULL);
static cVarBoolRef kEnablePhysicsAiDeckOrientation("AI_Path_Following_Physics", "kEnablePhysicsAiDeckOrientation", "kEnablePhysicsAiDeckOrientation", true, NULL);
static cVarBoolRef kEnableOrientationWhenInPath("AI_Path_Following_Physics", "kEnableOrientationWhenInPath", "kEnableOrientationWhenInPath", false, NULL);
static cVarBoolRef kEnableVelocityWhenInPath("AI_Path_Following_Physics", "kEnableVelocityWhenInPath", "kEnableVelocityWhenInPath", true, NULL);

static cVarFloatRef kMaxCachedTransformDistance("AI_Path_Following_Physics", "kMaxCachedTransformDistance", "kMaxCachedTransformDistance", 3.0, 0.0, 20.0, NULL);

/**
  \brief Creates a path controller that is not on any path yet.
*/
// 0x8282C5F8
// The binary clears mPathID (its constructor), mPath, mFilter and mTrickPatternNextTrickIndex before
// the body (zd 0x827F81C0: stw r11 = 0 to this+0xAC4..0xADC; f 0x82202D54 the same); the decomp had no
// initializer list, so mPath / mFilter kept the heap's new-block fill (decomp_errata.md).
PathController::PathController()
    : mPath(NULL),
      mFilter(NULL),
      mTrickPatternNextTrickIndex(0)
#line 104
{
    mCachedDeckTransformForPhysics.SetIdentity();
    mImpendingTrickDesiredAnticipation = 0.0f;
    mLastTrickIndexStarted = -1;
    mImpendingTrickDesiredAnticipationAngle = 0.0f;
    mImpendingTrickNodeIndex = 0;
    mImpendingTrickNodeFrameCount = 0;
    mImpendingTrickNode = false;
    mLocalWorldIsLoaded = true;
    mImpendingTrickWillRequireLaunching = false;
    mIsWipingOut = false;
    mIsFadingOut = false;
    mHasCachedDeckTransformForPhysics = false;
    mHasBeenExternallyReset = false;
    FullReset();
}

/**
  \brief Destroys the path controller (the member nodes free their extended node data).
*/
// 0x82824D30
PathController::~PathController()
#line 111
{
}

/**
  \brief Resets the per-path following state: the current and predicted nodes, trick, landing and
         stuck tracking. Called when the skater changes path.
*/
// 0x82824E30
void PathController::MinimalReset()
#line 116
{
    mCurrentNodeIndex = 0;
    mPredictedNode.Reset();
    mApproximatedNode.Reset();
    mDeviationFromPathInRadians = 0.0f;
    mLastFramePredictedNodeIndex = 0;
    mDistanceFromPath = 0.0f;
    mCurrentTrickType = Sk8::Score::eTrickTypeNone;
    mManualTrickValue = 0.0f;
    mHasJoinedPath = false;
    mDesiredPlayerYawForTrick = 0.0f;
    mHasEverBeenJoinedToThisPath = false;
    mBoardAdjustAngle = 0.0f;
    mLastTrickIndexStarted = -1;
    mBoardAdjustMagnitude = 0.0f;
    mImpendingTrickNode = false;
    mAccumulatedDistanceError = 0.0f;
    mPushIntentUsedThisFrame = false;
    mAccumulatedAngleError = 0.0f;
    mPlayerIsFlipped = false;
    mIsAirborne = false;
    mIsScoringInAirState = false;
    mMostRecentAirSpin180Count = 0;
    mNumFramesStuck = 0;
    mNumFramesStuckBeforeStart = 0;
    mStuckResetCount = 0;
    mNumFramesNotStuck = 0;
    mGrabScorableID = Sk8::Score::eScorableID_INVALID;
    mLastTrickScorableID = Sk8::Score::eScorableID_INVALID;
    mIsBoardAdjustRequired = false;
    mHasLandingNodeBeenFound = false;
    mRequiresHoldPattern = false;
    mCurrentPathFrame = 0;
    mAccumulatedErrorFrameCount = 0;
}

/**
  \brief Resets everything the controller tracks: all nodes, velocity, wipeout, rubber banding and
         gesture state, then the per-path state (MinimalReset).
*/
// 0x82824F50
void PathController::FullReset()
#line 165
{
    mApproximatedNode.Reset();
    mPredictedNode.Reset();
    mLookAheadNodeSoon.Reset();
    mLookAheadNodeFar.Reset();
    mLookAheadNodeSpeed.Reset();
    mLandingNode.Reset();
    mPositionLastFrame.SetZero();
    mVelocity.SetZero();
    mEffectiveBoardDirection.SetZero();
    mNumFramesLeftUntilSettled = 30;
    mCurrentSpeed = 0.0f;
    mNumFramesInWipeout = 0;
    mPathWidthRatio = 0.0f;
    mIsWithinPathWidth = false;
    mRubberBandSpeedScalar = 0.0f;
    mIsSteeringToAvoid = false;
    mMaxWipeoutDurationInSeconds = 2.0f;
    mGestureType = eGestureTypeNone;
    mTrickPatternNextTrickIndex = 0;
    mRespawnNodeIndex = -1;
    mRespawnNodeFound = false;
    mIsPhysicsFixupAllowedYet = false;
    mExternalWipeoutRequest = false;
    mEnableFollowMeRubberBanding = true;
    MinimalReset();
}

/**
  \brief Fully resets the controller on request of its owner, and remembers that it was reset.
*/
// 0x82825090
void PathController::ExternalReset()
#line 203
{
    FullReset();
    mHasBeenExternallyReset = true;
}

/**
  \brief Asks the controller to wipe the skater out (ignored while already wiping out).
*/
// 0x827F0600
void PathController::ExternalWipeoutRequest()
#line 210
{
    if (!mIsWipingOut)
    {
        mExternalWipeoutRequest = true;
    }
}

/**
  \brief Clears a pending external wipeout request.
*/
// 0x827F0620
void PathController::ClearExternalWipeoutRequest()
#line 219
{
    mExternalWipeoutRequest = false;
}

/**
  \brief Whether an external wipeout request is pending.
*/
// 0x827F0630
bool PathController::HasExternalWipeoutRequest() const
#line 225
{
    return mExternalWipeoutRequest;
}

/**
  \brief Switches to another path, starting at one of its nodes.
  \param pathID    The path to follow.
  \param newIndex  The node index to start from.
*/
// 0x828250D8
void PathController::ChangePath(const Sk8::AIPath::AIPathID &pathID, int newIndex)
#line 231
{
    mPathID = pathID;
    MinimalReset();
    mCurrentNodeIndex = newIndex;
    mPath = Sk8::AIPath::ThePathManager::Get().GetAIPath(mPathID);
}

/**
  \brief The direction an actor pushes in: its forward (z) axis, reversed when riding fakie.
  \param actor  The skater.
  \return       The push direction.
*/
// 0x827F0640
rw::math::vpu::Vector3 GetPushDirection(const Sk8::Actor *actor)
#line 243
{
    rw::math::vpu::Vector3 pushDirection = actor->GetEffectiveTransform().ZAxis();

    if (GetPhysOutVar(actor->GetPhysOut(), Animation, IsRidingFakie))
    {
        pushDirection = -pushDirection;
    }

    return pushDirection;
}

/**
  \brief Whether a trick is a nollie variant (its scorable name starts with 'N' or 'n').
  \param scorableID  The trick.
  \return            True for a nollie trick.
*/
// 0x827F06F0
bool IsNollieType(Sk8::Score::EScorableID scorableID)
#line 257
{
    const char firstLetter = Sk8::Score::GetScorableIDString(scorableID)[0];

    if (firstLetter == 'N' || firstLetter == 'n')
    {
        return true;
    }

    return false;
}

/**
  \brief Whether the next trick the skater does will be a nollie trick, which needs the opposite
         anticipation: the recorded trick when tricks are not swapped, the next exact trick of the
         trick pattern when following one, unknown (false) when swapping randomly.
  \param trickNode  The path node of the next trick.
  \return           True for a nollie trick.
*/
// 0x8280C610
bool PathController::NextTrickWillBeNollieType(const Sk8::AIPath::Node *trickNode)
#line 269
{
    switch (mInfluence.GetTrickSwapMode())
    {
    case PathFollowing::eTrickSwapMode_DoNotSwap:
        return IsNollieType(trickNode->GetTrickScorable());

    case PathFollowing::eTrickSwapMode_RandomSwap:
        // The random swap only picks the trick when it starts.
        return false;

    case PathFollowing::eTrickSwapMode_FollowTrickPattern:
        {
#line 284
            XCORE_ASSERT(mTrickPatternNextTrickIndex >= 0);
            if (mTrickPatternNextTrickIndex < mInfluence.GetTrickPattern().GetLength())
            {
                const Sk8::Score::TrickPatternItem &item = mInfluence.GetTrickPattern().GetItem(mTrickPatternNextTrickIndex);
                if (item.GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeExactTrick)
                {
                    Sk8::Score::TrickScoringSettings trickScoringSettings(item.GetTrickIndex());
                    if (trickScoringSettings.IsValid())
                    {
                        return IsNollieType(trickScoringSettings.GetScorableID());
                    }
                }
            }

            return false;
        }

    default:
#line 313
        XCORE_ASSERT(0);
        return false;
    }
}

/**
  \brief Looks up to 60 frames ahead for the next trick node, and sets the anticipation the skater
         needs for it (launching tricks: air and flip; nollie tricks anticipate the other way).
*/
// 0x8280C7D8
void PathController::CheckForImpendingTrick()
#line 320
{
    if (mDistanceFromPath > 3.0f)
    {
        mImpendingTrickNode = false;
    }
    else
    {
        Sk8::AIPath::ENodeEventType nodeEventTypes[] = { Sk8::AIPath::eNodeEventTypeStartTrick };

        mImpendingTrickNodeIndex = mPath->GetNextEventNodeIndex(mApproximatedNode.GetNodeIndex(), mApproximatedNode.GetNodeRatio(), 60, mImpendingTrickNodeFrameCount, nodeEventTypes, 1);
        if (mImpendingTrickNodeIndex >= 0)
        {
            mImpendingTrickNode = true;

            const Sk8::AIPath::Node *trickNode = mPath->GetNode(mImpendingTrickNodeIndex);
            const Sk8::Score::ETrickType trickType = trickNode->GetTrickType();

            // Air and flip tricks need the skater to launch (ollie) into them.
            mImpendingTrickWillRequireLaunching = (trickType == Sk8::Score::eTrickTypeAir || trickType == Sk8::Score::eTrickTypeFlip);
            mImpendingTrickDesiredAnticipation = mImpendingTrickWillRequireLaunching ? 1.0f : 0.0f;
            mImpendingTrickDesiredAnticipationAngle = 0.0f;

            // A nollie trick is anticipated facing the other way.
            if (mImpendingTrickDesiredAnticipation > 0.0f && NextTrickWillBeNollieType(trickNode))
            {
                mImpendingTrickDesiredAnticipationAngle = Math::PI;
            }
        }
        else
        {
            mImpendingTrickNode = false;
        }
    }
}

/**
  \brief Sets the manual balance the skater holds: the ai_skater ManualAmount, negated for a tail manual.
  \param trickScorable  The manual trick.
*/
// 0x8280C910
void PathController::SetManualIntent(Sk8::Score::EScorableID trickScorable)
#line 359
{
    const float manualAmount = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->ManualAmount();

    mManualTrickValue = manualAmount;
    if (trickScorable == Sk8::Score::eScorableID_tailmanual)
    {
        mManualTrickValue = -manualAmount;
    }
}

/**
  \brief Whether two trick types are close enough to swap one for the other: equal, or both
         launching tricks (air or flip).
  \param trickTypeA  One trick type.
  \param trickTypeB  The other trick type.
  \return            True when they roughly match.
*/
// 0x827F0740
bool DoTrickTypesRoughlyMatch(Sk8::Score::ETrickType trickTypeA, Sk8::Score::ETrickType trickTypeB)
#line 374
{
    if (trickTypeA == trickTypeB)
    {
        return true;
    }

    const bool isALaunchingTrick = (trickTypeA == Sk8::Score::eTrickTypeAir || trickTypeA == Sk8::Score::eTrickTypeFlip);
    const bool isBLaunchingTrick = (trickTypeB == Sk8::Score::eTrickTypeAir || trickTypeB == Sk8::Score::eTrickTypeFlip);

    return isALaunchingTrick && isBLaunchingTrick;
}

/**
  \brief Starts a trick: sets the trick intent and the intent named after the trick, plus the
         height and mirroring intents for air and flip tricks. A variant of a base trick (other
         than an ollie) needs the hold pattern (see SetPerFrameAerialTrickIntents).
  \param actionGraphIntents  The intents to set.
  \param trickScorable       The trick to do.
  \param nodeIndex           The path node the trick starts at (for the warning).
*/
// 0x82837D90
void PathController::SetTrickIntent(Sk8::Intents *actionGraphIntents, Sk8::Score::EScorableID trickScorable, int nodeIndex)
#line 390
{
    const Sk8::Score::EScorableID baseScorableID = Sk8::Score::GetBaseScorableID(trickScorable);

    if (Sk8::Score::IsValidScorableID(baseScorableID))
    {
        const char *baseScorableName = Sk8::Score::GetScorableIDString(baseScorableID);
        Sk8::Score::TrickScoringSettings baseScorableTrickInfo(baseScorableName);

        if (baseScorableTrickInfo.IsValid())
        {
            if (!DoTrickTypesRoughlyMatch(baseScorableTrickInfo.GetTrickType(), mCurrentTrickType))
            {
                char pathNameString[64];
                Sk8::AIPath::AIPathID::GetFriendlyString(mPath, pathNameString, sizeof(pathNameString));
#line 405
                AIPATH_WARNING(0, "Path '%s' Has Invalid Trick Data - ignoring trick at node %d!\n", pathNameString, nodeIndex);
                return;
            }

            (*actionGraphIntents)[Sk8::Skater::TrickIntent] = 1.0f;

            // The action graph picks the trick by an intent named after it.
            const Util::FastString<36> trickName(baseScorableTrickInfo.GetTrickName());
            (*actionGraphIntents)[trickName] = 1.0f;
            (*actionGraphIntents)[Sk8::Skater::GestureSpeedIntent] = 1.0f;

            const bool isLaunchingTrick = (mCurrentTrickType == Sk8::Score::eTrickTypeAir || mCurrentTrickType == Sk8::Score::eTrickTypeFlip);
            if (isLaunchingTrick)
            {
                (*actionGraphIntents)[Sk8::Skater::TrickHeightIntent] = 1.0f;
                (*actionGraphIntents)[Sk8::Skater::DontMirrorTrickIntent] = 1.0f;
            }

            // A variant of a base trick (e.g. a late or held version) is done by holding the base trick.
            mRequiresHoldPattern = (baseScorableID != trickScorable && baseScorableID != Sk8::Score::eScorableID_ollie);
            mLastTrickScorableID = trickScorable;
        }
        else
        {
#line 430
            AIPATH_WARNING(0, "SetTrickIntent with invalid scorable %d '%s'- ignoring trick\n", trickScorable, baseScorableName);
        }
    }
    else
    {
#line 435
        AIPATH_WARNING(0, "SetTrickIntent with invalid scorable %d '%s' - ignoring trick\n", trickScorable, Sk8::Score::GetScorableIDString(trickScorable));
    }
}

/**
  \brief Whether a grab uses both hands (coffin, double grab, ground double grab).
  \param grabScorableID  The grab.
  \return                True for a two-handed grab.
*/
// 0x827F07C8
bool IsDoubleGrab(Sk8::Score::EScorableID grabScorableID)
#line 441
{
    if (grabScorableID == Sk8::Score::eScorableID_coffin || grabScorableID == Sk8::Score::eScorableID_dblgrab || grabScorableID == Sk8::Score::eScorableID_gnd_dblgrab)
    {
        return true;
    }

    return false;
}

/**
  \brief Whether a grab is a frontside grab (the frontside, stale and tail grab ranges, ground
         frontside grab, no-foot air).
  \param grabScorableID  The grab.
  \return                True for a frontside grab.
*/
// 0x827F07F8
bool IsFSGrab(Sk8::Score::EScorableID grabScorableID)
#line 454
{
    if ((grabScorableID >= Sk8::Score::eScorableID_fsgrab && grabScorableID <= Sk8::Score::eScorableID_fsgrab_up) ||
        (grabScorableID >= Sk8::Score::eScorableID_stalegrab && grabScorableID <= Sk8::Score::eScorableID_stalegrab_up) ||
        (grabScorableID >= Sk8::Score::eScorableID_tailgrab && grabScorableID <= Sk8::Score::eScorableID_tailgrab_right) ||
        grabScorableID == Sk8::Score::eScorableID_gnd_fsgrab ||
        grabScorableID == Sk8::Score::eScorableID_nofoot_air)
    {
        return true;
    }

    return false;
}

/**
  \brief Whether a grab is done with the right hand (the frontside grabs).
  \param grabScorableID  The grab.
  \return                True for a right-hand grab.
*/
// 0x827F0858
bool IsRightGrab(Sk8::Score::EScorableID grabScorableID)
#line 469
{
    return IsFSGrab(grabScorableID) != false;
}

/**
  \brief Whether a grab takes a foot off the board, so the skater must dismount (coffin, christ
         air, no-foot air).
  \param grabScorableID  The grab.
  \return                True when the grab needs the dismount intent.
*/
// 0x827F08D0
bool DoesGrabRequireDismount(Sk8::Score::EScorableID grabScorableID)
#line 480
{
    if (grabScorableID == Sk8::Score::eScorableID_coffin || grabScorableID == Sk8::Score::eScorableID_christ_air || grabScorableID == Sk8::Score::eScorableID_nofoot_air)
    {
        return true;
    }

    return false;
}

/**
  \brief Holds the current grab: the left or right (or both) grab intents, and the dismount intent
         for grabs that need it.
  \param actor               The skater (unused).
  \param actionGraphIntents  The intents to set.
*/
// 0x82838B80
void PathController::SetPerFrameGrabIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 493
{
    if (Sk8::Score::IsValidScorableID(mGrabScorableID))
    {
        const bool isDoubleGrab = IsDoubleGrab(mGrabScorableID);
        const bool isRightGrab = IsRightGrab(mGrabScorableID);
        const bool isLeftGrab = !isDoubleGrab && !isRightGrab;

        if (isDoubleGrab || isLeftGrab)
        {
            (*actionGraphIntents)[Sk8::Skater::LeftGroundGrabIntent] = 1.0f;
            (*actionGraphIntents)[Sk8::Skater::LeftAirGrabIntent] = 1.0f;
        }

        if (isDoubleGrab || isRightGrab)
        {
            (*actionGraphIntents)[Sk8::Skater::RightGroundGrabIntent] = 1.0f;
            (*actionGraphIntents)[Sk8::Skater::RightAirGrabIntent] = 1.0f;
        }

        if (DoesGrabRequireDismount(mGrabScorableID))
        {
            (*actionGraphIntents)[Sk8::Skater::DismountIntent] = 1.0f;
        }
    }
}

/**
  \brief Keeps a trick variant going with the hold pattern intent until the trick shows up among
         the skater's active tricks (and no new trick is being started this frame).
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
*/
// 0x82838D88
void PathController::SetPerFrameAerialTrickIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 521
{
    if (mRequiresHoldPattern)
    {
        const Sk8::Quicklist<Sk8::Score::Scorable, 4> &activeTricks = actor->GetPhysOut()->GetScoring2()->GetActiveTricks();
        bool isTrickActive = false;

        for (int i = 0; i < activeTricks.GetNumEntries(); ++i)
        {
            if (activeTricks.GetByIndex(i).GetScorableID() == mLastTrickScorableID)
            {
                isTrickActive = true;
                break;
            }
        }

        if (isTrickActive)
        {
            mRequiresHoldPattern = false;
        }
        else if (actionGraphIntents->find(Sk8::Skater::TrickIntent) == actionGraphIntents->end())
        {
            (*actionGraphIntents)[Sk8::Skater::HoldPatternIntent] = 1.0f;
        }
    }
}

/**
  \brief Sets the intents a trick needs every frame: the anticipation (wind-up) before a launching
         trick, crouching where the recorded skater crouched, and the per-trick-type holds (aerial
         hold pattern, grab, manual balance).
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
*/
// 0x82838F10
void PathController::GeneratePerFrameTrickIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 555
{
    bool isAnticipating = false;

    // Anticipate only when the skater is not pushing, heads roughly along the path (within 45
    // degrees) and is not in a manual.
    if (mImpendingTrickNode && mImpendingTrickDesiredAnticipation > 0.0f && !mPushIntentUsedThisFrame &&
        rw::math::fpu::Abs(mDeviationFromPathInRadians) < 0.7853982f && mCurrentTrickType != Sk8::Score::eTrickTypeManual)
    {
        isAnticipating = true;
        (*actionGraphIntents)[Sk8::Skater::AnticMagIntent] = mImpendingTrickDesiredAnticipation;
        (*actionGraphIntents)[Sk8::Skater::AnticAngleIntent] = mImpendingTrickDesiredAnticipationAngle;
    }

    if (mApproximatedNode.GetNode()->IsCrouched() && !mPushIntentUsedThisFrame && !isAnticipating && mCurrentTrickType == Sk8::Score::eTrickTypeNone)
    {
        (*actionGraphIntents)[Sk8::Skater::CrouchIntent] = 1.0f;
    }

    switch (mCurrentTrickType)
    {
    case Sk8::Score::eTrickTypeNone:
    case Sk8::Score::eTrickTypeGrind:
    case Sk8::Score::eTrickTypeSlide:
        break;

    case Sk8::Score::eTrickTypeManual:
        (*actionGraphIntents)[Sk8::Skater::ManualIntent] = mManualTrickValue;
        break;

    case Sk8::Score::eTrickTypeGrab:
        SetPerFrameGrabIntents(actor, actionGraphIntents);
        break;

    case Sk8::Score::eTrickTypeAir:
    case Sk8::Score::eTrickTypeFlip:
        SetPerFrameAerialTrickIntents(actor, actionGraphIntents);
        break;

    case Sk8::Score::eTrickTypeGap:
    case Sk8::Score::eTrickTypeInvert:
    case Sk8::Score::eTrickTypeLip:
    case Sk8::Score::eTrickTypeSpin:
#line 615
        XCORE_ASSERT_MSG(false, "Unexpected trick type");
        break;

    default:
#line 621
        XCORE_ASSERT_MSG(false, "Unknown trick type");
        break;
    }
}

/**
  \brief Picks a random trick of the same type (and substitute group) to do in place of a recorded
         one: weighted by the skater profile for air and flip tricks, uniformly from the trick
         database otherwise.
  \param trickType      The type of the recorded trick.
  \param trickScorable  The recorded trick.
  \return               The trick to do; the recorded one when none can be substituted.
*/
// 0x8280C998
Sk8::Score::EScorableID PathController::GetSuitableTrick(Sk8::Score::ETrickType trickType, Sk8::Score::EScorableID trickScorable)
#line 629
{
    Sk8::Score::EScorableID newTrickScorable = trickScorable;

    if (Sk8::Score::IsValidScorableID(trickScorable))
    {
        const char *trickName = Sk8::Score::GetScorableIDString(trickScorable);
        Sk8::Score::TrickScoringSettings trickScoringSettings(trickName);

        if (trickScoringSettings.IsValid())
        {
            const Sk8::Score::TrickDatabase &trickDatabase = SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::Get();
            const unsigned int substituteTrickGroup = trickScoringSettings.GetSubstituteTrickGroup();
            const unsigned int trickCount = trickDatabase.GetTrickCount(trickType, substituteTrickGroup);

            if (trickCount != 0)
            {
                if (trickType == Sk8::Score::eTrickTypeAir || trickType == Sk8::Score::eTrickTypeFlip)
                {
                    newTrickScorable = mInfluence.GetSkaterProfile()->GetRandomFlipTrickWeighted();
                }
                else
                {
                    const unsigned int trickEntry = rw::math::Random() % trickCount;
                    newTrickScorable = trickDatabase.GetScorableID(trickType, trickEntry, substituteTrickGroup);
#line 658
                    XCORE_ASSERT_MSG(Sk8::Score::IsValidScorableID(newTrickScorable), "Invalid scorable %u from initial trick %s\n", trickEntry, trickName);
                }

#line 661
                XCORE_PRINT("AiPath", "[AIPATH] Substituting trick '%s' with '%s'\n", trickName, Sk8::Score::GetScorableIDString(newTrickScorable));
            }
            else
            {
#line 665
                AIPATH_WARNING(0, "Can't substitute for scorable '%s' when no tricks of this type are available\n", trickName);
            }
        }
        else
        {
#line 670
            AIPATH_WARNING(0, "Can't substitute for scorable not in attribsys '%s'\n", trickName);
        }
    }
    else
    {
#line 675
        AIPATH_WARNING(0, "Can't substitute for invalid scorable '%s'\n", Sk8::Score::GetScorableIDString(trickScorable));
    }

    return newTrickScorable;
}

/**
  \brief The yaw the skater should have for a trick (the recorded yaw, unchanged).
  \param originalYaw  The recorded yaw.
  \return             The yaw to use.
*/
// 0x827F0900
float PathController::GetSuitableYawForTrick(float originalYaw)
#line 683
{
    return originalYaw;
}

/**
  \brief Finds the trick start or end node the predicted node passed this frame (searching back from
         the predicted node), when it advanced by 1 to 3 nodes (one node from the path start).
  \param outTrickNodeIndex  In: nodes up to this index are ignored. Out: the crossed node's index,
                            or -1.
  \return                   The crossed trick node, or NULL.
*/
// 0x827F0908
const Sk8::AIPath::Node *PathController::GetTrickNodeCrossed(int &outTrickNodeIndex) const
#line 695
{
    const int nodesAdvanced = mPredictedNode.GetNodeIndex() - mLastFramePredictedNodeIndex;

    // A bigger jump is a teleport or a path change, not the skater crossing a node.
    if (nodesAdvanced > 0 && ((mLastFramePredictedNodeIndex > 0 && nodesAdvanced < 4) || (mLastFramePredictedNodeIndex == 0 && nodesAdvanced < 2)))
    {
        for (int nodeIndex = mPredictedNode.GetNodeIndex(); nodeIndex > mLastFramePredictedNodeIndex; --nodeIndex)
        {
            if (nodeIndex > outTrickNodeIndex)
            {
                const Sk8::AIPath::Node *node = mPath->GetNode(nodeIndex);
                const Sk8::AIPath::ENodeEventType eventType = node->GetEventType();
                if (eventType == Sk8::AIPath::eNodeEventTypeStartTrick || eventType == Sk8::AIPath::eNodeEventTypeEndTrick)
                {
                    outTrickNodeIndex = nodeIndex;
                    return node;
                }
            }
        }
    }

    outTrickNodeIndex = -1;
    return NULL;
}

/**
  \brief Whether the second trick continues a multi-flip of the first (the trick the second one
         consumes is the first).
  \param trickScorable1  The earlier trick.
  \param trickScorable2  The later trick.
  \return                True when they form one multi-flip sequence.
*/
// 0x827F09E0
bool IsMultiFlipTrickSequence(Sk8::Score::EScorableID trickScorable1, Sk8::Score::EScorableID trickScorable2)
#line 735
{
    const Sk8::Score::EScorableID consumedScorableID = Sk8::Score::IsValidScorableID(trickScorable2) ? Sk8::Score::GetScorableIDConsumed(trickScorable2) : trickScorable2;

    return consumedScorableID == trickScorable1;
}

/**
  \brief The trick to do at a trick node when tricks are swapped randomly: a random trick of the same
         type when the recorded trick is held long (its end is over 50 frames away) or starts a
         multi-flip sequence, else the recorded trick.
  \param trickNode       The trick's start node.
  \param trickNodeIndex  Its index.
  \return                The trick to do.
*/
// 0x8280CCF8
Sk8::Score::EScorableID PathController::RandomTrickSwap(const Sk8::AIPath::Node *trickNode, int trickNodeIndex)
#line 744
{
    const Sk8::Score::EScorableID trickScorable = trickNode->GetTrickScorable();
    Sk8::AIPath::ENodeEventType nodeEventTypes[] = { Sk8::AIPath::eNodeEventTypeStartTrick, Sk8::AIPath::eNodeEventTypeEndTrick };
    int frameCount;

    const int nextEventNodeIndex = mPath->GetNextEventNodeIndex(trickNodeIndex, 0.0f, 600, frameCount, nodeEventTypes, 2);
    if (nextEventNodeIndex >= 0)
    {
        const Sk8::AIPath::Node *nextEventNode = mPath->GetNode(nextEventNodeIndex);
        const Sk8::AIPath::ENodeEventType nextEventType = nextEventNode->GetEventType();

        const bool isTrickEnd = (nextEventType == Sk8::AIPath::eNodeEventTypeEndTrick);
        const bool isTrickStart = (nextEventType == Sk8::AIPath::eNodeEventTypeStartTrick);
        const bool isLongTrick = (isTrickEnd && frameCount > 50);
        const bool isMultiFlipTrick = (isTrickStart && IsMultiFlipTrickSequence(trickScorable, nextEventNode->GetTrickScorable()));

        if (isLongTrick || isMultiFlipTrick)
        {
            return GetSuitableTrick(mCurrentTrickType, trickScorable);
        }
    }

    return trickScorable;
}

/**
  \brief The trick to do at a trick node when following a trick pattern: the pattern's next exact
         trick, or the recorded trick when the pattern asks for a trick type; either must fit the
         current trick type. Advances the pattern on success.
  \param trickNode       The trick's start node.
  \param trickNodeIndex  Its index (unused).
  \return                The trick to do, or eScorableID_INVALID to skip the trick.
*/
// 0x8280CE38
Sk8::Score::EScorableID PathController::TrickPatternTrickSwap(const Sk8::AIPath::Node *trickNode, int trickNodeIndex)
#line 784
{
    XCORE_ASSERT(mTrickPatternNextTrickIndex >= 0);

    if (mTrickPatternNextTrickIndex < mInfluence.GetTrickPattern().GetLength())
    {
        const Sk8::Score::TrickPatternItem &item = mInfluence.GetTrickPattern().GetItem(mTrickPatternNextTrickIndex);
        const Sk8::Score::ETrickPatterMatchType trickPatternMathType = item.GetTrickPatternMatchType();

        if (trickPatternMathType == Sk8::Score::eTrickPatterMatchTypeExactTrick)
        {
            Sk8::Score::TrickScoringSettings trickScoringSettings(item.GetTrickIndex());
            if (trickScoringSettings.IsValid())
            {
                if (DoTrickTypesRoughlyMatch(trickScoringSettings.GetTrickType(), mCurrentTrickType))
                {
                    ++mTrickPatternNextTrickIndex;

                    const Sk8::Score::EScorableID trickScorable = trickScoringSettings.GetScorableID();
#line 806
                    XCORE_ASSERT(Score::IsValidScorableID(trickScorable));
                    return trickScorable;
                }
                else
                {
#line 813
                    AIPATH_WARNING(0, "ExactTrick pattern switching - can't swap trick to a different tricktype\n");
                }
            }
        }
        else
        {
#line 820
            XCORE_ASSERT(Score::eTrickPatterMatchTypeTrickType == trickPatternMathType);
            if (item.GetTrickType() == mCurrentTrickType)
            {
                ++mTrickPatternNextTrickIndex;
                return trickNode->GetTrickScorable();
            }
            else
            {
#line 832
                AIPATH_WARNING(0, "TrickType pattern switching - can't swap trick to a different tricktype\n");
            }
        }
    }

#line 839
    AIPATH_WARNING(0, "TrickPatternSwap - reached end of pattern! Ignoring tricks.\n");
    return Sk8::Score::eScorableID_INVALID;
}

/**
  \brief Starts a grind: the grind itself comes from the physics, so this only picks the trick.
  \param actionGraphIntents  The intents (unused).
  \param trickNode           The trick's start node.
  \param trickNodeIndex      Its index.
  \return                    True when there is a valid trick to do.
*/
// 0x8280D100
bool PathController::StartGrindTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex)
#line 846
{
    Sk8::Score::EScorableID trickScorable = Sk8::Score::eScorableID_INVALID;

    switch (mInfluence.GetTrickSwapMode())
    {
    case PathFollowing::eTrickSwapMode_DoNotSwap:
        trickScorable = trickNode->GetTrickScorable();
        break;

    case PathFollowing::eTrickSwapMode_RandomSwap:
        trickScorable = trickNode->GetTrickScorable();
        break;

    case PathFollowing::eTrickSwapMode_FollowTrickPattern:
        trickScorable = TrickPatternTrickSwap(trickNode, trickNodeIndex);
        break;

    default:
#line 869
        XCORE_ASSERT(0);
        break;
    }

    return Sk8::Score::IsValidScorableID(trickScorable) != false;
}

/**
  \brief Starts a slide: the slide itself comes from the physics, so this only picks the trick.
  \param actionGraphIntents  The intents (unused).
  \param trickNode           The trick's start node.
  \param trickNodeIndex      Its index.
  \return                    True when there is a valid trick to do.
*/
// 0x8280D1C0
bool PathController::StartSlideTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex)
#line 882
{
    Sk8::Score::EScorableID trickScorable = Sk8::Score::eScorableID_INVALID;

    switch (mInfluence.GetTrickSwapMode())
    {
    case PathFollowing::eTrickSwapMode_DoNotSwap:
        trickScorable = trickNode->GetTrickScorable();
        break;

    case PathFollowing::eTrickSwapMode_RandomSwap:
        trickScorable = trickNode->GetTrickScorable();
        break;

    case PathFollowing::eTrickSwapMode_FollowTrickPattern:
        trickScorable = TrickPatternTrickSwap(trickNode, trickNodeIndex);
        break;

    default:
#line 905
        XCORE_ASSERT(0);
        break;
    }

    return Sk8::Score::IsValidScorableID(trickScorable) != false;
}

/**
  \brief Starts a manual: picks the trick and sets the manual balance for it.
  \param actionGraphIntents  The intents (unused; the balance is set every frame).
  \param trickNode           The trick's start node.
  \param trickNodeIndex      Its index.
  \return                    True when there is a valid trick to do.
*/
// 0x8280D280
bool PathController::StartManualTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex)
#line 918
{
    Sk8::Score::EScorableID trickScorable = Sk8::Score::eScorableID_INVALID;

    switch (mInfluence.GetTrickSwapMode())
    {
    case PathFollowing::eTrickSwapMode_DoNotSwap:
        trickScorable = trickNode->GetTrickScorable();
        break;

    case PathFollowing::eTrickSwapMode_RandomSwap:
        trickScorable = trickNode->GetTrickScorable();
        break;

    case PathFollowing::eTrickSwapMode_FollowTrickPattern:
        trickScorable = TrickPatternTrickSwap(trickNode, trickNodeIndex);
        break;

    default:
#line 941
        XCORE_ASSERT(0);
        break;
    }

    if (Sk8::Score::IsValidScorableID(trickScorable))
    {
        SetManualIntent(trickScorable);
        return true;
    }

    return false;
}

/**
  \brief Starts a grab, if the skater's profile allows grabs: picks the grab held every frame by
         SetPerFrameGrabIntents.
  \param actionGraphIntents  The intents (unused).
  \param trickNode           The trick's start node.
  \param trickNodeIndex      Its index.
  \return                    True when there is a valid grab to do.
*/
// 0x8280D368
bool PathController::StartGrabTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex)
#line 955
{
    if (!mInfluence.GetSkaterProfile()->CanExecuteTrickType(Sk8::Score::eTrickTypeGrab))
    {
        return false;
    }

    Sk8::Score::EScorableID trickScorable = Sk8::Score::eScorableID_INVALID;

    switch (mInfluence.GetTrickSwapMode())
    {
    case PathFollowing::eTrickSwapMode_DoNotSwap:
    case PathFollowing::eTrickSwapMode_RandomSwap:
        trickScorable = trickNode->GetTrickScorable();
        break;

    case PathFollowing::eTrickSwapMode_FollowTrickPattern:
        trickScorable = TrickPatternTrickSwap(trickNode, trickNodeIndex);
        break;

    default:
#line 980
        XCORE_ASSERT(0);
        break;
    }

    if (Sk8::Score::IsValidScorableID(trickScorable))
    {
        mGrabScorableID = trickScorable;
        return true;
    }

    return false;
}

/**
  \brief Whether a trick is a variant of a base trick other than the ollie (done as the base trick
         plus the hold pattern, e.g. the later flips of a multi-flip).
  \param trickScorable  The trick.
  \return               True for such a variant.
*/
// 0x827F0A58
bool IsMultiFlipTrick(Sk8::Score::EScorableID trickScorable)
#line 994
{
    if (Sk8::Score::IsValidScorableID(trickScorable))
    {
        const Sk8::Score::EScorableID baseScorableID = Sk8::Score::GetBaseScorableID(trickScorable);
        if (baseScorableID != trickScorable && baseScorableID != Sk8::Score::eScorableID_ollie)
        {
            return true;
        }
    }

    return false;
}

/**
  \brief The aerial trick recorded at a trick node, following the multi-flip sequence it starts (the
         next trick nodes within 120 frames whose trick consumes it).
  \param trickScorable   The trick recorded at the node.
  \param trickNodeIndex  The node's index.
  \return                The trick to do.
*/
// 0x8280D450
Sk8::Score::EScorableID PathController::GetRecordedAerialScorable(Sk8::Score::EScorableID trickScorable, int trickNodeIndex)
#line 1003
{
    Sk8::Score::EScorableID recordedScorable = trickScorable;

    if (Sk8::Score::IsValidScorableID(trickScorable))
    {
        Sk8::AIPath::ENodeEventType nodeEventTypes[] = { Sk8::AIPath::eNodeEventTypeStartTrick };
        int frameCount;

        int nodeIndex = mPath->GetNextEventNodeIndex(trickNodeIndex, 0.0f, 120, frameCount, nodeEventTypes, 1);
        while (nodeIndex >= 0)
        {
            const Sk8::Score::EScorableID consumedScorable = Sk8::Score::GetScorableIDConsumed(mPath->GetNode(nodeIndex)->GetTrickScorable());
            if (consumedScorable != recordedScorable)
            {
                break;
            }

            // Shipped bug, kept: this stores the consumed trick, which equals recordedScorable, so the
            // sequence is never followed and the recorded trick always comes back (the next node's
            // own trick was probably meant).
            recordedScorable = consumedScorable;
            nodeIndex = mPath->GetNextEventNodeIndex(nodeIndex, 0.0f, 120, frameCount, nodeEventTypes, 1);
        }
    }

    return recordedScorable;
}

/**
  \brief Starts an air or flip trick: the recorded trick (with its player yaw) or a swapped one. The
         later tricks of a multi-flip need nothing: the first trick's hold pattern does them.
  \param actionGraphIntents  The intents to set.
  \param trickNode           The trick's start node.
  \param trickNodeIndex      Its index.
  \return                    True when the trick was started (or needs nothing).
*/
// 0x82839178
bool PathController::StartAerialTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex)
#line 1046
{
    Sk8::Score::EScorableID trickScorable = Sk8::Score::eScorableID_INVALID;
    const Sk8::Score::EScorableID recordedTrickScorable = trickNode->GetTrickScorable();

    if (IsMultiFlipTrick(recordedTrickScorable))
    {
        return true;
    }

    switch (mInfluence.GetTrickSwapMode())
    {
    case PathFollowing::eTrickSwapMode_DoNotSwap:
        trickScorable = GetRecordedAerialScorable(recordedTrickScorable, trickNodeIndex);
        mDesiredPlayerYawForTrick = trickNode->GetTrickMetric(Sk8::Score::eTrickMetricTypePlayerYaw);
        break;

    case PathFollowing::eTrickSwapMode_RandomSwap:
        trickScorable = RandomTrickSwap(trickNode, trickNodeIndex);
        break;

    case PathFollowing::eTrickSwapMode_FollowTrickPattern:
        trickScorable = TrickPatternTrickSwap(trickNode, trickNodeIndex);
        break;

    default:
#line 1077
        XCORE_ASSERT(0);
        break;
    }

    if (Sk8::Score::IsValidScorableID(trickScorable))
    {
        SetTrickIntent(actionGraphIntents, trickScorable, trickNodeIndex);
        return true;
    }

    return false;
}

/**
  \brief Starts a recorded wipeout (bail).
  \param actionGraphIntents  The intents to set.
  \return                    True.
*/
// 0x828392F8
bool PathController::StartWipeout(Sk8::Intents *actionGraphIntents)
#line 1090
{
    (*actionGraphIntents)[Sk8::Skater::WipeOutRequestIntent] = 1.0f;
    return true;
}

/**
  \brief Starts the trick of a trick start node the skater just crossed (by its trick type), ends
         the trick at a trick end node, then sets the per-frame trick intents.
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
*/
// 0x82839348
void PathController::GenerateTrickIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 1096
{
    int trickNodeIndex = mLastTrickIndexStarted;
    const Sk8::AIPath::Node *trickNode = GetTrickNodeCrossed(trickNodeIndex);

    const bool isTrickStart = (trickNode != NULL && trickNode->GetEventType() == Sk8::AIPath::eNodeEventTypeStartTrick);
    const bool isTrickEnd = (trickNode != NULL && trickNode->GetEventType() == Sk8::AIPath::eNodeEventTypeEndTrick);

    if (isTrickStart)
    {
        mLastTrickIndexStarted = trickNodeIndex;
        mCurrentTrickType = trickNode->GetTrickType();

        bool trickStarted = true;

        switch (mCurrentTrickType)
        {
        case Sk8::Score::eTrickTypeManual:
            trickStarted = StartManualTrick(actionGraphIntents, trickNode, trickNodeIndex);
            break;

        case Sk8::Score::eTrickTypeSlide:
            trickStarted = StartSlideTrick(actionGraphIntents, trickNode, trickNodeIndex);
            break;

        case Sk8::Score::eTrickTypeAir:
        case Sk8::Score::eTrickTypeFlip:
            trickStarted = StartAerialTrick(actionGraphIntents, trickNode, trickNodeIndex);
            break;

        case Sk8::Score::eTrickTypeGrab:
            trickStarted = StartGrabTrick(actionGraphIntents, trickNode, trickNodeIndex);
            break;

        case Sk8::Score::eTrickTypeGrind:
            trickStarted = StartGrindTrick(actionGraphIntents, trickNode, trickNodeIndex);
            break;

        case Sk8::Score::eTrickTypeGap:
        case Sk8::Score::eTrickTypeInvert:
        case Sk8::Score::eTrickTypeLip:
        case Sk8::Score::eTrickTypeSpin:
#line 1152
            XCORE_ASSERT_MSG(false, "Unexpected trick type");
            break;

        case Sk8::Score::eTrickTypeNone:
#line 1158
            AIPATH_WARNING(0, "Setting trick with 'eTrickTypeNone'\n");
            break;

        default:
#line 1164
            XCORE_ASSERT_MSG(false, "Unknown trick type");
            break;
        }

        // A trick that could not be started leaves the skater without a trick.
        if (!trickStarted)
        {
            mRequiresHoldPattern = false;
            mCurrentTrickType = Sk8::Score::eTrickTypeNone;
        }
    }
    else if (isTrickEnd)
    {
        mRequiresHoldPattern = false;
        mCurrentTrickType = Sk8::Score::eTrickTypeNone;
    }

    GeneratePerFrameTrickIntents(actor, actionGraphIntents);
}

/**
  \brief The signed angle from one vector to another around an axis, in (-PI, PI].
  \param vectorA  The vector to measure from.
  \param vectorB  The vector to measure to.
  \param axis     The axis the angle winds around.
  \return         The angle in radians.
*/
// 0x827F0AC8
float MinimumAngleBetweenVectors(const rw::math::vpu::Vector3 &vectorA, const rw::math::vpu::Vector3 &vectorB, const rw::math::vpu::Vector3 &axis)
#line 1188
{
    float angle = Math::AngleBetweenVectors(vectorA, vectorB, axis);

    if (angle > Math::PI)
    {
        angle -= rw::math::fpu::TWO_PI;
    }

    return angle;
}

/**
  \brief Tracks take-offs and landings: on take-off records whether the skater faces against the
         recorded skater; while airborne finds the landing node once the physics predicts the
         landing; on landing (or leaving the air state) may make the skater bail per its profile.
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
*/
// 0x82839610
void PathController::UpdateAirborneStatus(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 1203
{
    const bool wasAirborne = mIsAirborne;
    const bool wasScoringInAirState = mIsScoringInAirState;

    mIsAirborne = GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne);
    mIsScoringInAirState = GetPhysOutVar(actor->GetPhysOut(), Scoring2, IsInState_Air);
    if (mIsScoringInAirState)
    {
        mMostRecentAirSpin180Count = GetPhysOutVar(actor->GetPhysOut(), Scoring2, AirPlayerSpin180Count);
    }

    const bool hasTakenOff = !wasAirborne && mIsAirborne;
    const bool hasLanded = wasAirborne && !mIsAirborne;
    const bool hasLeftAirState = wasScoringInAirState && !mIsScoringInAirState;

    if (hasTakenOff)
    {
        // The skater took off facing the other way than the recorded skater (e.g. fakie).
        const rw::math::vpu::Matrix44Affine recordedSkaterMatrix = mApproximatedNode.GetNode()->GetSkaterOrientationAsMatrix();
        if (rw::math::vpu::Dot(GetPhysOutVar(actor->GetPhysOut(), Skeleton, SkeletonRootMatrix).ZAxis(), recordedSkaterMatrix.ZAxis()) < 0.0f)
        {
            mPlayerIsFlipped = true;
        }
        else
        {
            mPlayerIsFlipped = false;
        }
        mHasLandingNodeBeenFound = false;
    }

    const bool isTrajectoryValid = GetPhysOutVar(actor->GetPhysOut(), Air, IsTrajValid);
    if (mIsAirborne && isTrajectoryValid && !mHasLandingNodeBeenFound)
    {
        const float framesUntilLanding = GetPhysOutVar(actor->GetPhysOut(), Air, TrajCollisionTime) * kfUpdateHz;
        if (framesUntilLanding > 0.00001f)
        {
            mHasLandingNodeBeenFound = true;
            SetLookAheadNode(&mLandingNode, mApproximatedNode.GetNodeIndex(), mApproximatedNode.GetNodeRatio(), framesUntilLanding);
            CalculateRequiredBoardAdjustForLanding();
        }
    }

    if (hasLanded || hasLeftAirState)
    {
        if (mLastTrickScorableID != Sk8::Score::eScorableID_INVALID)
        {
            if (mInfluence.GetSkaterProfile()->GetRandomShouldWipeout(mLastTrickScorableID, rw::math::fpu::Abs(mMostRecentAirSpin180Count)))
            {
                (*actionGraphIntents)[Sk8::Skater::WipeOutRequestIntent] = 1.0f;
            }
            mLastTrickScorableID = Sk8::Score::eScorableID_INVALID;
        }
    }

    if (hasLanded)
    {
        mRequiresHoldPattern = false;
    }
}

/**
  \brief Removes a vector's component along another vector (projects it onto the plane normal to it).
  \param inVec         The vector.
  \param componentVec  The direction to remove (not zero).
  \return              inVec without its componentVec component.
*/
// 0x827F0B40
rw::math::vpu::Vector3 RemoveComponentFromVector(const rw::math::vpu::Vector3 &inVec, const rw::math::vpu::Vector3 &componentVec)
#line 1275
{
    const float lengthComponentVecSquared = rw::math::vpu::Dot(componentVec, componentVec);
    const float component = rw::math::vpu::Dot(inVec, componentVec);

#line 1282
    XCORE_ASSERT(lengthComponentVecSquared > 0.000001f);

    return inVec - componentVec * (component / lengthComponentVecSquared);
}

/**
  \brief Measures how far the skater heads off the path: the angle from its push direction to the
         look-ahead node's board direction and to the direction of the far look-ahead node; near the
         path (and not avoiding) the average of both, else the far node's angle.
  \param actor  The skater.
*/
// 0x8280D610
void PathController::CalculatePathDeviation(Sk8::Actor *actor)
#line 1293
{
    const rw::math::vpu::Vector3 pushDirection = GetPushDirection(actor);
    const rw::math::vpu::Vector3 actorUpDirection = actor->GetEffectiveTransform().YAxis();
    rw::math::vpu::Vector3 desiredBoardDirection = mLookAheadNodeSoon.GetEffectiveBoardOrientationAsMatrix().ZAxis();

    // Once on the path, the board may be ridden either way round.
    if (mHasJoinedPath && rw::math::vpu::Dot(desiredBoardDirection, pushDirection) < 0.0f)
    {
        desiredBoardDirection = -desiredBoardDirection;
    }

    const float boardDeviation = MinimumAngleBetweenVectors(pushDirection, desiredBoardDirection, actor->GetTransform().YAxis());

    rw::math::vpu::Vector3 desiredFutureNodeDirection = mLookAheadNodeFar.GetPos() - actor->GetPosition();
    desiredFutureNodeDirection = RemoveComponentFromVector(desiredFutureNodeDirection, actorUpDirection);

    float futureNodeDeviation;
    if (rw::math::vpu::MagnitudeSquared(desiredFutureNodeDirection) > 0.00001f)
    {
        futureNodeDeviation = MinimumAngleBetweenVectors(pushDirection, desiredFutureNodeDirection, actor->GetTransform().YAxis());
    }
    else
    {
        futureNodeDeviation = boardDeviation;
    }

    const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
    if (mIsSteeringToAvoid || mDistanceFromPath >= aiSkaterAttributes->MaximumDistanceForUsingPathOrientation())
    {
        mDeviationFromPathInRadians = futureNodeDeviation;
    }
    else
    {
        mDeviationFromPathInRadians = (futureNodeDeviation + boardDeviation) * 0.5f;
    }
}

/**
  \brief Sets the turn intents: in the air or on the ground.
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
*/
// 0x8283AA50
void PathController::GenerateTurnIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 1347
{
    if (GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne))
    {
        GenerateTurnIntentsAir(actor, actionGraphIntents);
    }
    else
    {
        GenerateTurnIntentsGround(actor, actionGraphIntents);
    }
}

/**
  \brief Brings a yaw difference into (-PI, PI), then into (-PI/2, PI/2) by turning it half a turn
         (the board is symmetric end to end); warns when it stays out of range.
  \param yawDifference  The yaw difference in radians.
  \return               The normalized yaw difference.
*/
// 0x827F0C28
float NormalizeYawDifference(float yawDifference)
#line 1362
{
    if (yawDifference > Math::PI)
    {
        yawDifference -= rw::math::fpu::TWO_PI;
    }
    else if (yawDifference < -Math::PI)
    {
        yawDifference += rw::math::fpu::TWO_PI;
    }

#line 1375
    AIPATH_WARNING((yawDifference > -Math::PI) && (yawDifference < Math::PI), "yawDifference (%f) out of range 1", yawDifference);

    if (yawDifference > rw::math::fpu::HALF_PI)
    {
        yawDifference -= Math::PI;
    }
    else if (yawDifference < -rw::math::fpu::HALF_PI)
    {
        yawDifference += Math::PI;
    }

#line 1386
    AIPATH_WARNING((yawDifference > (-0.5f * Math::PI)) && (yawDifference < (0.5f * Math::PI)), "yawDifference (%f) out of range 2", yawDifference);

    return yawDifference;
}

/**
  \brief Decides whether the board must be turned in the air to land matching the landing node:
         when the board yaw differs from the skater yaw there by more than PI/10, adjusts by a
         quarter turn either way, with the magnitude scaled so a quarter turn is 1.
*/
// 0x8280D978
void PathController::CalculateRequiredBoardAdjustForLanding()
#line 1393
{
    const rw::math::vpu::Matrix44Affine desiredBoardMatrixAtLand = mLandingNode.GetBoardOrientationAsMatrix();
    const rw::math::vpu::Matrix44Affine desiredSkaterMatrixAtLand = mLandingNode.GetSkaterOrientationAsMatrix();

    const float boardYaw = Math::AngleBetweenVectors(desiredBoardMatrixAtLand.ZAxis(), rw::math::vpu::GetVector3_ZAxis(), rw::math::vpu::GetVector3_YAxis());
    const float skaterYaw = Math::AngleBetweenVectors(desiredSkaterMatrixAtLand.ZAxis(), rw::math::vpu::GetVector3_ZAxis(), rw::math::vpu::GetVector3_YAxis());
    const float yawDifference = NormalizeYawDifference(boardYaw - skaterYaw);
    const float absYawDifference = rw::math::fpu::Abs(yawDifference);

    if (absYawDifference > 0.1f * Math::PI)
    {
        mIsBoardAdjustRequired = true;
        mBoardAdjustAngle = (yawDifference >= 0.0f) ? (0.5f * Math::PI) : (-0.5f * Math::PI);
        mBoardAdjustMagnitude = absYawDifference * (2.0f / Math::PI);
    }
    else
    {
        mIsBoardAdjustRequired = false;
    }
}

/**
  \brief Turns the skater in the air towards the look-ahead node's skater orientation (scaled
         between the ai_skater air deviation thresholds), and requests the board adjust found for
         the landing.
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
*/
// 0x82839950
void PathController::GenerateTurnIntentsAir(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 1431
{
    rw::math::vpu::Matrix44Affine desiredSkaterMatrix = mLookAheadNodeSoon.GetSkaterOrientationAsMatrix();

    if (mPlayerIsFlipped)
    {
        desiredSkaterMatrix.XAxis() = -desiredSkaterMatrix.XAxis();
        desiredSkaterMatrix.ZAxis() = -desiredSkaterMatrix.ZAxis();
    }

    const rw::math::vpu::Matrix44Affine &skeletonRootMatrix = GetPhysOutVar(actor->GetPhysOut(), Skeleton, SkeletonRootMatrix);
    const float yawDifference = MinimumAngleBetweenVectors(skeletonRootMatrix.ZAxis(), desiredSkaterMatrix.ZAxis(), skeletonRootMatrix.YAxis());
    const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
    const float absYawDifference = rw::math::fpu::Abs(yawDifference);
    const float minTurnDeviation = aiSkaterAttributes->AirDeviationForMinTurnDegrees() * rw::math::fpu::DEGREES_TO_RADIANS;
    const float maxTurnDeviation = aiSkaterAttributes->AirDeviationForMaxTurnDegrees() * rw::math::fpu::DEGREES_TO_RADIANS;

    if (absYawDifference > minTurnDeviation)
    {
        float turnAmount = (absYawDifference < maxTurnDeviation) ? (absYawDifference - minTurnDeviation) / (maxTurnDeviation - minTurnDeviation) : 1.0f;

        if (yawDifference > 0.0f)
        {
            turnAmount = -turnAmount;
        }

        (*actionGraphIntents)[Sk8::Skater::TurnIntent] = turnAmount;
        (*actionGraphIntents)[Sk8::Skater::BodySpinIntent] = turnAmount;
        (*actionGraphIntents)[Sk8::Skater::KickTurnIntent] = turnAmount;
    }

    if (mHasLandingNodeBeenFound && mIsBoardAdjustRequired)
    {
        (*actionGraphIntents)[Sk8::Skater::BoardAdjustAngleIntent] = mBoardAdjustAngle;
        (*actionGraphIntents)[Sk8::Skater::BoardAdjustMagIntent] = mBoardAdjustMagnitude;
    }
}

#line 1480
static cVarFloatRef kCullSmallTurns("Animation_Skater", "kCullSmallTurns", "Cull small turns for AI", 0.0, 0.0, 1.0, NULL);

/**
  \brief Turns the skater on the ground towards the path, in proportion to its deviation (full turn
         at the ai_skater FullTurnThreshold), dropping turns below kCullSmallTurns; while sliding on
         the path also slides to the side it turns to.
  \param actor               The skater (unused).
  \param actionGraphIntents  The intents to set.
*/
// 0x82839BD0
void PathController::GenerateTurnIntentsGround(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 1482
{
    const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
    const float deviationFromPath = mDeviationFromPathInRadians;
    const float fullTurnThreshold = aiSkaterAttributes->FullTurnThreshold() * rw::math::fpu::DEGREES_TO_RADIANS;
    const float absDeviationFromPath = rw::math::fpu::Abs(deviationFromPath);

    mAccumulatedAngleError += absDeviationFromPath;

    float turnAmount = (absDeviationFromPath > fullTurnThreshold) ? 1.0f : absDeviationFromPath / fullTurnThreshold;
    if (deviationFromPath > 0.0f)
    {
        turnAmount = -turnAmount;
    }

    if (rw::math::fpu::Abs(turnAmount) < kCullSmallTurns)
    {
        turnAmount = 0.0f;
    }

    (*actionGraphIntents)[Sk8::Skater::TurnIntent] = turnAmount;
    (*actionGraphIntents)[Sk8::Skater::BodySpinIntent] = turnAmount;
    (*actionGraphIntents)[Sk8::Skater::KickTurnIntent] = turnAmount;

    if (mCurrentTrickType == Sk8::Score::eTrickTypeSlide && mHasJoinedPath)
    {
        if (turnAmount > 0.0f)
        {
            (*actionGraphIntents)[Sk8::Skater::RightSlideStartIntent] = 1.0f;
            (*actionGraphIntents)[Sk8::Skater::RightSlideIntent] = 0.4f;
        }
        else
        {
            (*actionGraphIntents)[Sk8::Skater::LeftSlideStartIntent] = 1.0f;
            (*actionGraphIntents)[Sk8::Skater::LeftSlideIntent] = 0.4f;
        }
    }
}

/**
  \brief Pushes when the skater is clearly slower than it should be (a smaller margin when
         approaching a trick, a scaled one downhill), heads roughly along the path (ai_skater
         MaximumPathDeviationForPush) and the path does not point against its push direction. The
         push foot follows the stance (riding fakie or mirrored).
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
  \param desiredSpeed        The speed to reach.
  \param gradient            The path's gradient ahead.
*/
// 0x82839DC8
void PathController::GeneratePushIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, float desiredSpeed, float gradient)
#line 1535
{
    const rw::math::vpu::Vector3 pushDirection = GetPushDirection(actor);

    // Never push against the direction of the path.
    if (rw::math::vpu::Dot(mApproximatedNode.GetDirection(), pushDirection) < 0.0f)
    {
        return;
    }

    const bool isSteepDownhill = (gradient < kSteepDownGradient);
    cVarFloatRef &speedupFraction = (mImpendingTrickNode && mImpendingTrickNodeFrameCount < kMaxFramesAwayForApproachingTrick && mCurrentSpeed > kMinSpeedForApproachingTrick)
                                    ? kSignificantSpeedupFractionTrickApproach
                                    : kSignificantSpeedupFraction;

    float significantSpeedupFraction = speedupFraction;
    if (isSteepDownhill)
    {
        significantSpeedupFraction = kSignificantSpeedupFractionSteepScalar * speedupFraction;
    }

    if (mCurrentSpeed < significantSpeedupFraction * desiredSpeed)
    {
        const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
        if (rw::math::fpu::Abs(mDeviationFromPathInRadians) < aiSkaterAttributes->MaximumPathDeviationForPush() * rw::math::fpu::DEGREES_TO_RADIANS)
        {
            const Sk8::Skater::ISkaterAnim *skaterAnim = UCOM::QueryInterface<Sk8::Skater::ISkaterAnim>(actor);
            const bool pushWithRightFoot = (skaterAnim != NULL && skaterAnim->GetIsRidingFakie() != skaterAnim->GetIsMirrored());

            (*actionGraphIntents)[pushWithRightFoot ? Sk8::Skater::RightPushIntent : Sk8::Skater::LeftPushIntent] = 1.0f;
            (*actionGraphIntents)[Sk8::Skater::NewPushIntent] = 1.0f;
            (*actionGraphIntents)[Sk8::Skater::PushingIntent] = 1.0f;
            mPushIntentUsedThisFrame = true;
        }
    }
}

/**
  \brief Brakes (or manual-brakes in a manual) when the skater is clearly faster than it should be
         (a scaled margin uphill), past the path's first node and heading roughly along the path
         (ai_skater MaximumPathDeviationForBrake); full braking at the FullBrakeThreshold excess.
  \param actor               The skater (unused).
  \param actionGraphIntents  The intents to set.
  \param desiredSpeed        The speed to reach.
  \param gradient            The path's gradient ahead.
*/
// 0x8283A0F0
void PathController::GenerateBrakeIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, float desiredSpeed, float gradient)
#line 1596
{
    if (mApproximatedNode.GetNodeIndex() >= 1)
    {
        const bool isSteepUphill = (gradient > kSteepUpGradient);
        float significantBrakingFraction = kSignificantBrakingFraction;
        if (isSteepUphill)
        {
            significantBrakingFraction = kSignificantBrakingFractionSteepScalar * kSignificantBrakingFraction;
        }

        const float significantSpeed = mCurrentSpeed * significantBrakingFraction;
        if (significantSpeed > desiredSpeed)
        {
            const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
            if (rw::math::fpu::Abs(mDeviationFromPathInRadians) < aiSkaterAttributes->MaximumPathDeviationForBrake() * rw::math::fpu::DEGREES_TO_RADIANS)
            {
                const float fullBrakeThreshold = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->FullBrakeThreshold();
                const float excessSpeed = significantSpeed - desiredSpeed;
                const float brakeAmount = (excessSpeed > fullBrakeThreshold) ? 1.0f : excessSpeed / fullBrakeThreshold;

                (*actionGraphIntents)[(mCurrentTrickType == Sk8::Score::eTrickTypeManual) ? Sk8::Skater::ManualBrakeIntent : Sk8::Skater::BrakeIntent] = brakeAmount;
            }
        }
    }
}

/**
  \brief The gradient (rise over horizontal run) from one position to another.
  \param futurePosition   The position ahead.
  \param currentPosition  The current position.
  \return                 The gradient; 0 when the positions are (almost) above each other.
*/
// 0x827FF810
float CalculateGradient(const rw::math::vpu::Vector3 &futurePosition, const rw::math::vpu::Vector3 &currentPosition)
#line 1652
{
    const float deltaX = futurePosition.X() - currentPosition.X();
    const float deltaZ = futurePosition.Z() - currentPosition.Z();
    const float deltaY = futurePosition.Y() - currentPosition.Y();
    const float horizontalDistance = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(deltaX * deltaX + deltaZ * deltaZ));

    if (horizontalDistance > 0.001f)
    {
        return deltaY / horizontalDistance;
    }

    return 0.0f;
}

/**
  \brief Pushes or brakes towards the speed of the speed look-ahead node (at least the ai_skater
         MinimumSpeedToGetToPath when far from the path), adjusted for rubber banding and the
         skater profile. Nothing in the air.
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
*/
// 0x8283A298
void PathController::GenerateSpeedIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents)
#line 1665
{
    if (!GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne))
    {
        float desiredSpeed = rw::math::vpu::Magnitude(mLookAheadNodeSpeed.GetVelocity());
        const float gradient = CalculateGradient(mLookAheadNodeSpeed.GetPos(), mApproximatedNode.GetPos());

        const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
        if (mDistanceFromPath > aiSkaterAttributes->MaximumDistanceForUsingPathSpeed())
        {
            // Far from the path, keep enough speed to get back to it.
            desiredSpeed = rw::math::fpu::Max(desiredSpeed, aiSkaterAttributes->MinimumSpeedToGetToPath());
        }

        float adjustedSpeed;
        AdjustDesiredSpeed(desiredSpeed, adjustedSpeed);

        if (mCurrentSpeed < adjustedSpeed)
        {
            GeneratePushIntents(actor, actionGraphIntents, adjustedSpeed, gradient);
        }
        else
        {
            GenerateBrakeIntents(actor, actionGraphIntents, adjustedSpeed, gradient);
        }
    }
}

/**
  \brief Updates the skater's velocity (from its position change, or the actor's velocity on the
         first frame), its speed (negative when moving backwards along its board) and board direction.
  \param actor  The skater.
*/
// 0x827F0DD8
void PathController::UpdateVelocity(const Sk8::Actor *actor)
#line 1713
{
    if (rw::math::vpu::IsZero(mPositionLastFrame))
    {
        mVelocity = actor->GetVelocity();
    }
    else
    {
        mVelocity = (actor->GetPosition() - mPositionLastFrame) * kfUpdateHz;
    }

    mCurrentSpeed = rw::math::vpu::Magnitude(mVelocity);
    mEffectiveBoardDirection = actor->GetEffectiveTransform().ZAxis();

    if (mCurrentSpeed > 0.01f && rw::math::vpu::Dot(mEffectiveBoardDirection, mVelocity) < 0.0f)
    {
        mCurrentSpeed = -mCurrentSpeed;
    }
}

/**
  \brief At a branch node, picks between staying on the path and taking one of its branches (that
         the filter allows), and switches to the chosen path at its node nearest the skater. Not in
         the air, grinding or doing an air or flip trick, nor while the skater's world is unloaded.
  \param actor  The skater.
*/
// 0x8282CA90
void PathController::CheckForBranch(const Sk8::Actor *actor)
#line 1737
{
    if (mInfluence.GetBranchMode() != PathFollowing::eBranchMode_DoNotBranch && !GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne))
    {
        if (mCurrentTrickType != Sk8::Score::eTrickTypeGrind && mCurrentTrickType != Sk8::Score::eTrickTypeAir &&
            mCurrentTrickType != Sk8::Score::eTrickTypeFlip && mLocalWorldIsLoaded)
        {
            const Sk8::AIPath::BranchGroup *branchGroup = mPath->GetBranchGroup(mCurrentNodeIndex);
            if (branchGroup != NULL)
            {
                const unsigned int branchCount = branchGroup->GetBranchCount();
                if (branchCount != 0)
                {
#line 1767
                    XCORE_ASSERT_MSG(branchCount + 1 <= MAX_PATH_RESULTS, "WARNING: branch count exceeds maximum - branchCount+1 = %d, MAX_PATH_RESULTS = %d", branchCount + 1, MAX_PATH_RESULTS);

                    // The first candidate is staying on this path.
                    Sk8::AIPath::PathQueryResult pathQueryResults[MAX_PATH_RESULTS];
                    unsigned int resultCount = 1;
                    pathQueryResults[0].path = mPath;
                    pathQueryResults[0].nodeIndex = mCurrentNodeIndex;
                    pathQueryResults[0].distSqr = 0.0f;

                    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
                    for (unsigned int branchIndex = 0; branchIndex < branchCount; ++branchIndex)
                    {
                        const Sk8::AIPath::Branch *branch = branchGroup->GetBranch(branchIndex);
                        const Sk8::AIPath::Path *branchPath = pathManager.GetAIPath(branch->GetDestinationPathID());
                        if (branchPath != NULL && (mInfluence.GetFilter() == NULL || mInfluence.GetFilter()->IsPathIDIncluded(branchPath->GetID())))
                        {
                            pathQueryResults[resultCount].path = branchPath;
                            pathQueryResults[resultCount].nodeIndex = branch->GetDestinationNodeIndex();
                            pathQueryResults[resultCount].distSqr = 0.0f;
                            ++resultCount;
                        }
                    }

                    const unsigned int bestResult = PickBestPath(actor, pathQueryResults, resultCount);
                    if (bestResult != 0)
                    {
                        // Join the branch at the node nearest the skater, up to 3 nodes before its destination.
                        const Sk8::AIPath::Path *branchPath = pathQueryResults[bestResult].path;
                        const int destinationNodeIndex = pathQueryResults[bestResult].nodeIndex;
                        int nodeIndex = rw::math::fpu::Max(destinationNodeIndex - 3, 0);
                        const int nodesToSearch = destinationNodeIndex - nodeIndex;
                        if (nodesToSearch > 0)
                        {
                            nodeIndex = branchPath->GetNearestNodeIndex(actor->GetPosition(), nodeIndex, nodesToSearch);
                        }
                        ChangePath(branchPath->GetID(), nodeIndex);
                    }
                }
            }
        }
    }
}

/**
  \brief Sets an interpolated look-ahead node some frames ahead of a position on the path.
  \param node               The node to set.
  \param nodeIndex          The node index of the position.
  \param nodeRatio          The ratio towards the next node of the position.
  \param frameAdvanceCount  How many frames ahead (from the path's start, the start itself).
*/
// 0x8281B788
void PathController::SetLookAheadNode(Sk8::AIPath::InterpolatedNode *node, int nodeIndex, float nodeRatio, float frameAdvanceCount)
#line 1839
{
    if (nodeIndex <= 0 && nodeRatio <= 0.001f)
    {
        // At the start of the path: the start itself.
        node->Set(mPath, nodeIndex, nodeRatio);
    }
    else
    {
        float futureNodeRatio = nodeRatio;
        const int futureNodeIndex = mPath->GetFutureNodeIndex(nodeIndex, futureNodeRatio, frameAdvanceCount);
        node->Set(mPath, futureNodeIndex, futureNodeRatio);
    }
}

/**
  \brief Sets a look-ahead node some frames ahead of a position on the path.
  \param node               The node to set.
  \param nodeIndex          The node index of the position.
  \param nodeRatio          The ratio towards the next node of the position.
  \param frameAdvanceCount  How many frames ahead (from the path's start, the start itself).
*/
// 0x8281B840
void PathController::SetLookAheadNode(Sk8::AIPath::Node *node, int nodeIndex, float nodeRatio, float frameAdvanceCount)
#line 1858
{
    if (nodeIndex <= 0 && nodeRatio <= 0.001f)
    {
        // At the start of the path: the start itself.
        mPath->SetInterpolatedNode(node, nodeIndex, nodeRatio);
    }
    else
    {
        float futureNodeRatio = nodeRatio;
        const int futureNodeIndex = mPath->GetFutureNodeIndex(nodeIndex, futureNodeRatio, frameAdvanceCount);
        mPath->SetInterpolatedNode(node, futureNodeIndex, futureNodeRatio);
    }
}

/**
  \brief The candidate path with the lowest score (see CalculatePathScore).
  \param actor             The skater.
  \param pathQueryResults  The candidates.
  \param resultCount       How many there are (at least 1).
  \return                  The index of the best candidate.
*/
// 0x82825170
unsigned int PathController::PickBestPath(const Sk8::Actor *actor, const Sk8::AIPath::PathQueryResult *pathQueryResults, unsigned int resultCount)
#line 1877
{
    XCORE_ASSERT(resultCount >= 1);

    unsigned int bestScore = 0xFFFFFFFF;
    unsigned int bestResult = 0;

    for (unsigned int resultIndex = 0; resultIndex < resultCount; ++resultIndex)
    {
        const unsigned int score = CalculatePathScore(actor, pathQueryResults[resultIndex].path, pathQueryResults[resultIndex].nodeIndex, pathQueryResults[resultIndex].ambitionLevel);
        if (score < bestScore)
        {
            bestResult = resultIndex;
            bestScore = score;
        }
    }

    return bestResult;
}

/**
  \brief Scores a candidate path (lower is better): how many skaters use it near the node (scaled by
         PATH_USAGE_SCORE_SCALE), a random part and the angle the skater must turn to its next node.
         Paths more than 50 degrees off the skater's heading, or matching a trick pattern the
         skater must not do, are ruled out.
  \param actor          The skater.
  \param path           The candidate path.
  \param nodeIndex      The candidate node.
  \param ambitionLevel  The path's ambition level (unused).
  \return               The score; 0xFFFFFFFF for a ruled out path.
*/
// 0x8281B8E0
unsigned int PathController::CalculatePathScore(const Sk8::Actor *actor, const Sk8::AIPath::Path *path, int nodeIndex, float ambitionLevel)
#line 1901
{
    // Not const in the binary: the score scale is read from memory (tunable in a debugger).
    static unsigned int PATH_USAGE_SCORE_SCALE = 1024;

    const rw::math::vpu::Vector3 actorPosition = actor->GetPosition();
    const rw::math::vpu::Vector3 currentBoardDirection = actor->GetEffectiveTransform().ZAxis();

    if (nodeIndex + 1 < path->GetNodeCount())
    {
        const rw::math::vpu::Vector3 actorToNode = path->GetNode(nodeIndex + 1)->GetPos() - actorPosition;
        const float angleToNode = rw::math::fpu::Abs(MinimumAngleBetweenVectors(currentBoardDirection, actorToNode, actor->GetTransform().YAxis()));

        // Only paths within 50 degrees of the skater's heading.
        if (angleToNode < 0.87266463f)
        {
            // 10 points per degree.
            const unsigned int angleScore = static_cast<unsigned int>(angleToNode * 572.9578f);

            for (int patternIndex = 0; patternIndex < mInfluence.GetNumInvalidTrickPatterns(); ++patternIndex)
            {
                if (path->MatchesPattern(mInfluence.GetInvalidTrickPattern(patternIndex), false))
                {
                    return 0xFFFFFFFF;
                }
            }

            // Up to 400 points at random, so equal paths are picked evenly.
            const float randomUnit = static_cast<float>(rw::math::Random() % 100000) * 0.00001f;
            const unsigned int randomScore = static_cast<unsigned int>(randomUnit * 400.0f);
            const unsigned int pathScore = PATH_USAGE_SCORE_SCALE * Sk8::AIPath::Path::CalculateCurrentUsage(path->GetID(), nodeIndex, 5, actor->GetPlayerID()) + randomScore + angleScore;
            return pathScore;
        }
    }

    return 0xFFFFFFFF;
}

/**
  \brief Joins the best path starting within the ai_skater RadiusForPathSearch of a position, else
         the nearest path start (with a warning).
  \param actor  The skater.
  \param pos    The position to search around.
*/
// 0x8282CD28
void PathController::FindNewPath(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &pos)
#line 1993
{
    PROFILE_FUNCTION();

    const float searchRadius = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->RadiusForPathSearch();
    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
    Sk8::AIPath::PathQueryResult pathQueryResults[16];

    const unsigned int resultCount = pathManager.GetPathsInRadius(pos, searchRadius, pathQueryResults, 16, Sk8::AIPath::ePathQueryTypeStart, NULL, mInfluence.GetFilter());
    if (resultCount != 0)
    {
        const unsigned int bestResult = PickBestPath(actor, pathQueryResults, resultCount);
        ChangePath(pathQueryResults[bestResult].path->GetID(), pathQueryResults[bestResult].nodeIndex);
    }
    else if (pathManager.GetNearestPath(pos, &pathQueryResults[0], Sk8::AIPath::ePathQueryTypeStart, NULL, mInfluence.GetFilter()))
    {
        const float nearestDistance = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(pathQueryResults[0].distSqr));

        char pathNameString[64];
        Sk8::AIPath::AIPathID::GetFriendlyString(mPath, pathNameString, sizeof(pathNameString));

        char modelName[64];
        modelName[0] = '\0';
        Schema::MarqueeSkaterLoader::GetSkaterName(modelName, sizeof(modelName), actor->GetAIController()->GetRecipeId());

#line 2038
        AIPATH_WARNING(0, "FindNewPath() - no paths in radius %2.2fm from path '%s' (%2.2f, %2.2f, %2.2f) for skater '%s' (%s) - nearest fallback %2.2fm!\n", searchRadius, pathNameString, static_cast<float>(pos.X()), static_cast<float>(pos.Y()), static_cast<float>(pos.Z()), actor->GetAIController()->GetSkaterProfileName(), modelName, nearestDistance);
        ChangePath(pathQueryResults[0].path->GetID(), pathQueryResults[0].nodeIndex);
    }
    else
    {
#line 2047
        AIPATH_WARNING(0, "FindNewPath() - even nearest path search failed!?\n");
    }
}

/**
  \brief Finds where along the path the skater is now (the approximated node): the path node nearest
         its position, or the predicted node when that is about as near. When the skater advanced
         much less than predicted, a node forced forward is used if the skater is near it, and the
         skater counts as stuck. Also updates the distance from the path, the stuck counters and
         the accumulated distance error.
  \param actor  The skater.
*/
// 0x82825230
void PathController::UpdateApproximatedNode(const Sk8::Actor *actor)
#line 2054
{
    const int previousNodeIndex = mApproximatedNode.GetNodeIndex();
    const float previousNodeRatio = mApproximatedNode.GetNodeRatio();

    float newApproximatedNodeRatio = 0.0f;
    int newApproximatedNodeIndex = mPath->GetApproximatedNodeIndex(actor->GetPosition(), mCurrentNodeIndex, newApproximatedNodeRatio);
    float approximatedNodeRatio = newApproximatedNodeRatio;
    bool isStuck = false;

    const float predictedNodeDistanceSquared = rw::math::vpu::MagnitudeSquared(mPredictedNode.GetPos() - actor->GetPosition());

    Sk8::AIPath::Node approximatedNode;
    mPath->SetInterpolatedNode(&approximatedNode, newApproximatedNodeIndex, newApproximatedNodeRatio);
    const float approximatedNodeDistanceSquared = rw::math::vpu::MagnitudeSquared(approximatedNode.GetPos() - actor->GetPosition());

    // The predicted node is about as near: stay on it (the nearest node can jump between path parts).
    if (predictedNodeDistanceSquared < approximatedNodeDistanceSquared + 0.01f)
    {
        newApproximatedNodeIndex = mPredictedNode.GetNodeIndex();
        approximatedNodeRatio = mPredictedNode.GetNodeRatio();
    }

    if (mPredictedNode.OccursAfter(newApproximatedNodeIndex, approximatedNodeRatio) && mApproximatedNode.OccursAfter(0, 0.1f))
    {
        const float framesAdvanced = mPath->GetNodeFrameDifferenceUnordered(previousNodeIndex, previousNodeRatio, newApproximatedNodeIndex, approximatedNodeRatio);
        const float framesPredicted = mPath->GetNodeFrameDifferenceUnordered(previousNodeIndex, previousNodeRatio, mPredictedNode.GetNodeIndex(), mPredictedNode.GetNodeRatio());
        const float minimumFrameAdvance = kMinimumFrameAdvanceRatio * framesPredicted;

        if (framesPredicted > 0.0f && framesAdvanced < minimumFrameAdvance)
        {
            // Advanced too little: move on by the minimum, when the skater is (horizontally) within
            // 0.75m of that node.
            float forcedForwardApproximatedNodeRatio = previousNodeRatio;
            const int forcedForwardApproximatedNodeIndex = mPath->GetFutureNodeIndex(previousNodeIndex, forcedForwardApproximatedNodeRatio, minimumFrameAdvance);
            mPath->SetInterpolatedNode(&approximatedNode, forcedForwardApproximatedNodeIndex, forcedForwardApproximatedNodeRatio);

            rw::math::vpu::Vector3 actorToNode = approximatedNode.GetPos() - actor->GetPosition();
            actorToNode.SetY(0.0f);
            if (rw::math::vpu::MagnitudeSquared(actorToNode) < 0.5625f)
            {
                newApproximatedNodeIndex = forcedForwardApproximatedNodeIndex;
                approximatedNodeRatio = forcedForwardApproximatedNodeRatio;
            }

            if (framesAdvanced < kMinimumFrameAdvanceForNotStuckRatio * framesPredicted)
            {
                isStuck = true;
            }
        }
    }

    // A skater that brakes on purpose or is in the air is not stuck.
    const bool canBeStuck = !actor->IsForceBraking() && !GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne);

    if (isStuck)
    {
        if (canBeStuck)
        {
            mNumFramesNotStuck = 0;
            ++mNumFramesStuck;
        }
    }
    else
    {
        ++mNumFramesNotStuck;
        if (mNumFramesNotStuck > 45)
        {
            mNumFramesStuck = 0;
            mStuckResetCount = 0;
        }
    }

    mApproximatedNode.Set(mPath, newApproximatedNodeIndex, approximatedNodeRatio);
    if (mApproximatedNode.GetNodeIndex() > mCurrentNodeIndex)
    {
        mCurrentNodeIndex = mApproximatedNode.GetNodeIndex();
    }

    const float previousDistanceFromPath = mDistanceFromPath;
    CalculatePathWidthRatio(actor);

    // Before the path's start the skater counts as stuck while it gets no nearer to the path.
    if (mApproximatedNode.OccursAfter(0, 0.1f))
    {
        mNumFramesStuckBeforeStart = 0;
    }
    else
    {
        const bool isGettingNearer = (mDistanceFromPath < previousDistanceFromPath);
        if (canBeStuck && !isGettingNearer)
        {
            ++mNumFramesStuckBeforeStart;
        }
    }

    mAccumulatedDistanceError += mDistanceFromPath;
    ++mAccumulatedErrorFrameCount;
}

/**
  \brief Measures the skater's distance from the approximated node and its ratio to the path's half
         width there, negative on the left of the path (MAX_FLOAT for a path of no width).
  \param actor  The skater.
*/
// 0x827FF928
void PathController::CalculatePathWidthRatio(const Sk8::Actor *actor)
#line 2186
{
    const rw::math::vpu::Vector3 nodeToActor = actor->GetPosition() - mApproximatedNode.GetPos();
    const float pathHalfWidth = mApproximatedNode.GetNode()->GetHalfWidthInMeters();

    mDistanceFromPath = rw::math::vpu::Magnitude(nodeToActor);
    mIsWithinPathWidth = (mDistanceFromPath < pathHalfWidth);

    if (pathHalfWidth > 0.0001f)
    {
        mPathWidthRatio = mDistanceFromPath / mApproximatedNode.GetNode()->GetHalfWidthInMeters();

        const rw::math::vpu::Vector3 pathRight = rw::math::vpu::Cross(rw::math::vpu::Normalize(mApproximatedNode.GetDirection()), rw::math::vpu::GetVector3_YAxis());
        if (rw::math::vpu::Dot(nodeToActor, pathRight) < 0.0f)
        {
            mPathWidthRatio = -mPathWidthRatio;
        }
    }
    else
    {
        mPathWidthRatio = rw::math::fpu::MAX_FLOAT;
    }
}

/**
  \brief Moves a skater stuck on the path: on a steep climb (gradient over 1 two nodes ahead) to the
         first node within 240 frames further on that is lower than its node, otherwise to the
         path node nearest it.
  \param actor  The skater.
*/
// 0x828257C8
void PathController::AttemptToUnstickSkater(const Sk8::Actor *actor)
#line 2218
{
    int newNodeIndex = -1;
    const int nodeCount = mPath->GetNodeCount();

    if (mCurrentNodeIndex + 2 < nodeCount)
    {
        const Sk8::AIPath::Node *currentNode = mPath->GetNode(mCurrentNodeIndex);
        const Sk8::AIPath::Node *futureNode = mPath->GetNode(mCurrentNodeIndex + 2);
        const rw::math::vpu::Vector3 currentNodePos = currentNode->GetPos();
        const rw::math::vpu::Vector3 futureNodePos = futureNode->GetPos();

        if (CalculateGradient(futureNodePos, currentNodePos) > 1.0f)
        {
            const float currentNodeHeight = currentNodePos.Y();
            int frameCount = 0;
            for (int nodeIndex = mCurrentNodeIndex + 1; nodeIndex < nodeCount; ++nodeIndex)
            {
                const Sk8::AIPath::Node *node = mPath->GetNode(nodeIndex);
                frameCount += node->GetFrameCountSinceLastNode();

                if (nodeIndex > mCurrentNodeIndex + 2)
                {
                    const rw::math::vpu::Vector3 nodePos = node->GetPos();
                    if (static_cast<float>(nodePos.Y()) < currentNodeHeight)
                    {
                        newNodeIndex = nodeIndex;
                        break;
                    }

                    if (frameCount > 240)
                    {
                        break;
                    }
                }
            }
        }
    }

    // MinimalReset clears the reset count.
    const unsigned int stuckResetCount = mStuckResetCount;

    if (newNodeIndex >= 0)
    {
#line 2271
        XCORE_PRINT("AiPath", "[AI] Skater %d has been stuck for %u frames - resetting future low node (%d from %d)!\n", actor->GetPlayerID(), mNumFramesStuck, newNodeIndex, mCurrentNodeIndex);
        MinimalReset();
        mCurrentNodeIndex = newNodeIndex;
    }
    else
    {
        const int nearestNodeIndex = mPath->GetNearestNodeIndex(actor->GetPosition());
#line 2278
        XCORE_PRINT("AiPath", "[AI] Skater %d has been stuck for %u frames - resetting nearest node (%d from %d)!\n", actor->GetPlayerID(), mNumFramesStuck, nearestNodeIndex, mCurrentNodeIndex);
        MinimalReset();
        mCurrentNodeIndex = nearestNodeIndex;
    }

    mStuckResetCount = stuckResetCount + 1;
}

/**
  \brief Moves the current node to the path node nearest the skater (up to 4 ahead), checks for a
         branch when it changed, and near the path's end looks for a new path from its end.
         Unsticks a skater stuck for over 30 frames (at most twice).
  \param actor  The skater.
*/
// 0x8282D0E0
void PathController::AdvanceAndBranch(const Sk8::Actor *actor)
#line 2288
{
    if (mNumFramesStuck > 30 && mStuckResetCount < 2)
    {
        AttemptToUnstickSkater(actor);
    }

    const int previousNodeIndex = mCurrentNodeIndex;
    mCurrentNodeIndex = mPath->GetNearestNodeIndex(actor->GetPosition(), previousNodeIndex, 4);

    const int nodeCount = mPath->GetNodeCount();

    if ((mHasJoinedPath && mPredictedNode.GetNodeIndex() >= nodeCount - 2) || (!mHasJoinedPath && mCurrentNodeIndex >= nodeCount - 1))
    {
        // Near the path's end: carry on with a path starting from there.
        if (!mHasJoinedPath || mPredictedNode.OccursAfter(nodeCount - 2, 0.8f))
        {
            const rw::math::vpu::Vector3 pathEndPos = mPath->GetNode(nodeCount - 1)->GetPos();
            FindNewPath(actor, pathEndPos);
        }
    }
    else if (previousNodeIndex != mCurrentNodeIndex)
    {
        CheckForBranch(actor);
    }
}

/**
  \brief Updates the nodes the skater follows: current, approximated (joining the path when near),
         predicted and the look-ahead nodes; lets the obstacle avoider pick an avoidance node and
         drops grabs and manuals when braking hard behind an obstacle.
  \param actor  The skater.
*/
// 0x8282D260
void PathController::UpdateNodes(const Sk8::Actor *actor)
#line 2331
{
    PROFILE_FUNCTION();

    AdvanceAndBranch(actor);
    UpdateApproximatedNode(actor);

    if (!mHasJoinedPath)
    {
        AttemptToJoinPath(actor);
    }

    // The physics fixes up the skater only once it is a few nodes into the path.
    if (mHasJoinedPath && !mIsPhysicsFixupAllowedYet)
    {
        mIsPhysicsFixupAllowedYet = mApproximatedNode.OccursAfter(4, 0.0001f);
    }

    UpdatePredictedNode(actor);

    SetLookAheadNode(&mLookAheadNodeSoon, mApproximatedNode.GetNodeIndex(), mApproximatedNode.GetNodeRatio(), kLookAheadSoonFrameAmount);
    SetLookAheadNode(&mLookAheadNodeFar, mApproximatedNode.GetNodeIndex(), mApproximatedNode.GetNodeRatio(), kLookAheadFarFrameAmount);
    SetLookAheadNode(&mLookAheadNodeSpeed, mApproximatedNode.GetNodeIndex(), mApproximatedNode.GetNodeRatio(), kLookAheadSpeedFrameAmount);

    mObstacleAvoider.Update(actor, rw::math::vpu::Magnitude(mLookAheadNodeSoon.GetVelocity()), mImpendingTrickNode && mImpendingTrickWillRequireLaunching);

    if (mObstacleAvoider.GetAvoidDecision() == eAvoidDecisionGoAround)
    {
        Sk8::AIPath::InterpolatedNode avoidanceNode;
        SetLookAheadNode(&avoidanceNode, mApproximatedNode.GetNodeIndex(), mApproximatedNode.GetNodeRatio(), kLookAheadAvoidanceFrameAmount);
        mIsSteeringToAvoid = mObstacleAvoider.AdjustDesiredDestinationNode(&mLookAheadNodeFar, avoidanceNode);
    }
    else
    {
        mIsSteeringToAvoid = false;
    }

    // Braking hard to pass behind an obstacle: no grab or manual.
    if (mObstacleAvoider.IsBrakingHardToAvoid() && !GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne))
    {
        if (mCurrentTrickType == Sk8::Score::eTrickTypeGrab || mCurrentTrickType == Sk8::Score::eTrickTypeManual)
        {
            mCurrentTrickType = Sk8::Score::eTrickTypeNone;
        }
    }

    CheckForImpendingTrick();
}

/**
  \brief Adds the predicted node's recorded trajectory (if it has one) to the physics input, and
         whether the trajectory leads into a grind.
  \param outAiPhysicsInput  The physics input to fill.
*/
// 0x8280DAE0
void PathController::AddTrajectory(Sk8::Physics::AIPhysicsInput &outAiPhysicsInput)
#line 2388
{
    if (mPredictedNode.GetNode()->HasValidTrajectory())
    {
        outAiPhysicsInput.mValidTrajectory = true;
        outAiPhysicsInput.mTrajectory = mPredictedNode.GetNode()->GetTrajectory();
        outAiPhysicsInput.mTrajectoryOffset = mPredictedNode.GetNode()->GetTrajectoryOffset();
        outAiPhysicsInput.mTrajectoryEntersGrind = mPath->DoesNextTrajectoryLeadToGrind(mPredictedNode.GetNodeIndex());
    }
}

/**
  \brief Builds the skater's physics input from the predicted node (when on the path, out of the
         air, past its first nodes and not force braking, or always outside the loaded world) and
         applies it; leaves the path when the skater is beyond the ai_skater PathLeaveThreshold.
  \param actor  The skater.
*/
// 0x82825AD0
void PathController::BlendToPath(Sk8::Actor *actor)
#line 2400
{
    Sk8::Physics::AIPhysicsInput aiPhysicsInput;
    aiPhysicsInput.mLocalWorldLoaded = mLocalWorldIsLoaded;
    AddTrajectory(aiPhysicsInput);

    const bool isAirborne = GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne);
    bool isFollowingPath = mHasJoinedPath && !isAirborne;

    if (mLocalWorldIsLoaded && isFollowingPath)
    {
        const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
        if (!mIsWithinPathWidth && mDistanceFromPath > aiSkaterAttributes->PathLeaveThreshold())
        {
            LeavePath();
            isFollowingPath = false;
        }
    }

    if ((isFollowingPath && mIsPhysicsFixupAllowedYet && !actor->IsForceBraking()) || !mLocalWorldIsLoaded)
    {
        GeneratePhysicsInput(actor, mPredictedNode, aiPhysicsInput);
    }

    actor->ApplyAIPhysicsInput(aiPhysicsInput);
}

/**
  \brief The deck transform used for a skater outside the loaded world: the skater's transform,
         cached and kept until it moves more than kMaxCachedTransformDistance from it.
  \param actor  The skater.
  \return       The cached transform.
*/
// 0x827FFBB8
rw::math::vpu::Matrix44Affine PathController::GetCachedDeckTransformForPhysics(const Sk8::Actor *actor)
#line 2431
{
    const float maxCachedTransformDistanceSquared = kMaxCachedTransformDistance * kMaxCachedTransformDistance;

    if (!mHasCachedDeckTransformForPhysics ||
        rw::math::vpu::MagnitudeSquared(mCachedDeckTransformForPhysics.WAxis() - actor->GetEffectiveTransform().WAxis()) > maxCachedTransformDistanceSquared)
    {
        mCachedDeckTransformForPhysics = actor->GetEffectiveTransform();
        mHasCachedDeckTransformForPhysics = true;
    }

    return mCachedDeckTransformForPhysics;
}

/**
  \brief Fills the physics input from a path node: its board matrix (turned round when the skater
         rides the other way) and velocity at the adjusted speed, and which corrections the physics
         applies (none of position, orientation or velocity while well within the path or steering
         round an obstacle, per the AI_Path_Following_Physics console variables). Outside the
         loaded world all are applied; an ambient skater far from its path keeps its cached deck
         transform.
  \param actor           The skater.
  \param node            The node to follow.
  \param aiPhysicsInput  The physics input to fill.
*/
// 0x8281BBD0
void PathController::GeneratePhysicsInput(Sk8::Actor *actor, const Sk8::AIPath::InterpolatedNode &node, Sk8::Physics::AIPhysicsInput &aiPhysicsInput)
#line 2446
{
    rw::math::vpu::Matrix44Affine boardOrientationMatrix = node.GetMatrix();

    if (rw::math::vpu::Dot(boardOrientationMatrix.ZAxis(), actor->GetTransform().ZAxis()) < 0.0f)
    {
        boardOrientationMatrix.XAxis() = -boardOrientationMatrix.XAxis();
        boardOrientationMatrix.ZAxis() = -boardOrientationMatrix.ZAxis();
    }

    rw::math::vpu::Vector3 desiredDeckVelocity = node.GetVelocity();
    const float nodeSpeed = rw::math::vpu::Magnitude(desiredDeckVelocity);
    float adjustedDeckSpeed;
    if (nodeSpeed > 0.001f && AdjustDesiredSpeed(nodeSpeed, adjustedDeckSpeed))
    {
        desiredDeckVelocity = desiredDeckVelocity * (adjustedDeckSpeed / nodeSpeed);
    }

    aiPhysicsInput.mDesiredDeckTransform = boardOrientationMatrix;
    aiPhysicsInput.mDesiredDeckVelocity = desiredDeckVelocity;

    if (mLocalWorldIsLoaded)
    {
        const bool isWellWithinPath = mIsWithinPathWidth && rw::math::fpu::Abs(mPathWidthRatio) < 0.75f;

        aiPhysicsInput.mDoAIAdjust = kEnablePhysicsAiAdjust;
        aiPhysicsInput.mDoDeckPosition = kEnablePhysicsAiDeckPosition && !isWellWithinPath && !mIsSteeringToAvoid;
        aiPhysicsInput.mDoDeckOrientation = kEnablePhysicsAiDeckOrientation && (!isWellWithinPath || kEnableOrientationWhenInPath) && !mIsSteeringToAvoid;
        aiPhysicsInput.mDoDeckVelocity = kEnablePhysicsAiDeckVelocity && (!isWellWithinPath || kEnableVelocityWhenInPath) && !mIsSteeringToAvoid;
    }
    else
    {
        const bool isAmbientSkater = (actor->GetAIController()->GetClientType() == AC_AMBIENT);
        if (isAmbientSkater && mDistanceFromPath > 10.0f)
        {
            aiPhysicsInput.mDesiredDeckTransform = GetCachedDeckTransformForPhysics(actor);
            aiPhysicsInput.mDesiredDeckVelocity.SetZero();
        }

        aiPhysicsInput.mDoAIAdjust = true;
        aiPhysicsInput.mDoDeckPosition = true;
        aiPhysicsInput.mDoDeckOrientation = true;
        aiPhysicsInput.mDoDeckVelocity = true;
    }
}

/**
  \brief Joins the path at the approximated node once the skater is past the path's start and within
         its width or the ai_skater PathJoinThreshold of it.
  \param actor  The skater (unused).
*/
// 0x82825CB0
void PathController::AttemptToJoinPath(const Sk8::Actor *actor)
#line 2513
{
    if (mApproximatedNode.OccursAfter(0, 0.0001f))
    {
        const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
        if (mIsWithinPathWidth || mDistanceFromPath < aiSkaterAttributes->PathJoinThreshold())
        {
            JoinPath(mApproximatedNode);
        }
    }
}

/**
  \brief Joins the path at a node (it becomes the predicted node); joining near the path's start
         restarts the path frame and the error accumulation.
  \param node  The node to join at.
*/
// 0x8281C068
void PathController::JoinPath(const Sk8::AIPath::InterpolatedNode &node)
#line 2527
{
    XCORE_ASSERT(!mHasJoinedPath);

    if (node.GetNodeIndex() < 2)
    {
        mCurrentPathFrame = mPath->GetNodeFrame(node.GetNodeIndex(), node.GetNodeRatio());
        mAccumulatedDistanceError = 0.0f;
        mAccumulatedErrorFrameCount = 0;
        mAccumulatedAngleError = 0.0f;
    }

    mPredictedNode.Set(node);
    mHasJoinedPath = true;
    mHasEverBeenJoinedToThisPath = true;
}

/**
  \brief Leaves the path (and any trick).
*/
// 0x827F1088
void PathController::LeavePath()
#line 2548
{
    XCORE_ASSERT(mHasJoinedPath);
    mHasJoinedPath = false;
    mCurrentTrickType = Sk8::Score::eTrickTypeNone;
}

/**
  \brief Moves the predicted node (where the skater will be next frame) one frame ahead of the
         approximated node, scaled by the adjusted speed; remembers last frame's.
  \param actor  The skater (unused).
*/
// 0x8281C140
void PathController::UpdatePredictedNode(const Sk8::Actor *actor)
#line 2557
{
    float frameAdvanceCount = 1.0f;

    mLastFramePredictedNodeIndex = mPredictedNode.GetNodeIndex();

    const float nodeSpeed = rw::math::vpu::Magnitude(mApproximatedNode.GetVelocity());
    float adjustedDeckSpeed;
    if (nodeSpeed > 0.001f && AdjustDesiredSpeed(nodeSpeed, adjustedDeckSpeed))
    {
        frameAdvanceCount = adjustedDeckSpeed / nodeSpeed;
    }

    float predictedNodeRatio = mApproximatedNode.GetNodeRatio();
    int predictedNodeIndex = mApproximatedNode.GetNodeIndex();
    if (frameAdvanceCount > 0.00001f)
    {
        predictedNodeIndex = mPath->GetFutureNodeIndex(predictedNodeIndex, predictedNodeRatio, frameAdvanceCount);
    }

    mPredictedNode.Set(mPath, predictedNodeIndex, predictedNodeRatio);
}

/**
  \brief Teleports the skater onto a path node and resets the controller there.
  \param actor      The skater.
  \param nodeIndex  The node.
*/
// 0x82825DB0
void PathController::TeleportToNode(Sk8::Actor *actor, int nodeIndex)
#line 2589
{
    const rw::math::vpu::Matrix44Affine nodeMatrix = mPath->GetNode(nodeIndex)->GetMatrix();
    actor->Teleport(nodeMatrix);
    FullReset();
    mCurrentNodeIndex = nodeIndex;
}

/**
  \brief The squared distance from a spawn position to the nearest other skater (where a skater
         being reset by the game will be put).
  \param spawnMatrix  The spawn transform.
  \param thisActor    The skater to spawn (not counted).
  \return             The smallest squared distance; MAX_FLOAT with no other skater.
*/
// 0x8280DBF0
float GetClosestObstacleDistanceSquared(const rw::math::vpu::Matrix44Affine &spawnMatrix, Sk8::Actor *thisActor)
#line 2603
{
    const Sk8::SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const rw::math::vpu::Vector3 spawnPosition = spawnMatrix.WAxis();
    float closestDistanceSquared = rw::math::fpu::MAX_FLOAT;

    for (unsigned int skaterIndex = 0; skaterIndex < skaterManager.GetCount(); ++skaterIndex)
    {
        const Sk8::Actor *skater = skaterManager.GetActor(skaterIndex);
        if (thisActor->GetPlayerID() != skater->GetPlayerID())
        {
            rw::math::vpu::Vector3 actorPosition = skater->GetPosition();
            if (skater->IsExternalPlayerResetActive())
            {
                actorPosition = skater->GetExternalPlayerResetTransform().WAxis();
            }

            const float distanceSquared = rw::math::vpu::MagnitudeSquared(spawnPosition - actorPosition);
            if (distanceSquared < closestDistanceSquared)
            {
                closestDistanceSquared = distanceSquared;
            }
        }
    }

    return closestDistanceSquared;
}

/**
  \brief The spawn locator to respawn the skater at: the only one, or of the others (locator 0 is
         skipped when there are more) the one farthest from any other skater.
  \param actor  The skater.
  \return       The spawn transform.
*/
// 0x8280DDD0
rw::math::vpu::Matrix44Affine PathController::GetSpawnLocation(Sk8::Actor *actor)
#line 2640
{
    const Sk8::cLocationManager &locationManager = TheSimulation::Get().GetLocationManager();
    const unsigned int spawnLocationCount = locationManager.GetNumSpawnLocations();

    if (spawnLocationCount > 1)
    {
        rw::math::vpu::Matrix44Affine chosenSpawnMatrix = locationManager.GetSpawnLocation(1);
        float chosenDistanceSquared = GetClosestObstacleDistanceSquared(chosenSpawnMatrix, actor);

        for (unsigned int spawnIndex = 2; spawnIndex < spawnLocationCount; ++spawnIndex)
        {
            const rw::math::vpu::Matrix44Affine spawnMatrix = locationManager.GetSpawnLocation(spawnIndex);
            const float distanceSquared = GetClosestObstacleDistanceSquared(spawnMatrix, actor);
            if (distanceSquared > chosenDistanceSquared)
            {
                chosenDistanceSquared = distanceSquared;
                chosenSpawnMatrix = spawnMatrix;
            }
        }

        return chosenSpawnMatrix;
    }

    return locationManager.GetSpawnLocation(0);
}

/**
  \brief Respawns the skater at a spawn locator and looks for a path from there.
  \param actor  The skater.
*/
// 0x8282D6E8
void PathController::TeleportToSpawnLocator(Sk8::Actor *actor)
#line 2674
{
    const rw::math::vpu::Matrix44Affine spawnMatrix = GetSpawnLocation(actor);
    actor->Teleport(spawnMatrix);
    FullReset();
    FindNewPath(actor, spawnMatrix.WAxis());
}

/**
  \brief Whether the active challenge is a game of S.K.A.T.E.
*/
// 0x827F10F8
bool IsInSkateChallenge()
#line 2686
{
    return Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_SKATE;
}

/**
  \brief Whether a skater is a challenge AI in the tutorial.
  \param actor  The skater.
*/
// 0x827F1130
bool IsChallengeAiInTutorialChallenge(const Sk8::Actor *actor)
#line 2694
{
    const bool isChallengeAi = (actor->GetAIController()->GetClientType() == AC_CHALLENGE);
    const Sk8::Challenge::eChallengeTypes missionType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();

    return isChallengeAi && missionType == Sk8::Challenge::eChallengeTypes_Tutorial;
}

/**
  \brief Whether the active challenge is a follow challenge.
*/
// 0x827F11A0
bool IsInFollowChallenge()
#line 2706
{
    return Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_Follow;
}

/**
  \brief Whether the active challenge is a race (death race or spot race).
*/
// 0x827F11D8
bool IsInRaceChallenge()
#line 2714
{
    const Sk8::Challenge::eChallengeTypes missionType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();

    return missionType == Sk8::Challenge::eChallengeTypes_DeathRace || missionType == Sk8::Challenge::eChallengeTypes_SpotRace;
}

/**
  \brief Whether a skater respawns on its path after a wipeout (rather than at a spawn locator): in
         races, follow challenges and the tutorial, with no challenge, for ambient skaters and the
         player, or always with AI_Path kbAlwaysRespawnOnPath.
  \param actor  The skater.
*/
// 0x827FFD08
bool PathController::ShouldRespawnOnPath(const Sk8::Actor *actor) const
#line 2723
{
    const AIClientType clientType = actor->GetAIController()->GetClientType();
    const Sk8::Challenge::eChallengeTypes missionType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();

    const bool isPathChallenge = (missionType == Sk8::Challenge::eChallengeTypes_DeathRace || missionType == Sk8::Challenge::eChallengeTypes_SpotRace ||
                                  missionType == Sk8::Challenge::eChallengeTypes_Follow || missionType == Sk8::Challenge::eChallengeTypes_Tutorial);
    const bool isNoChallenge = (missionType == Sk8::Challenge::eChallengeTypes_Unknown);
    const bool isAmbientOrPlayer = (clientType == AC_AMBIENT || clientType == AC_PLAYER);

    return isPathChallenge || isNoChallenge || isAmbientOrPlayer || kbAlwaysRespawnOnPath;
}

/**
  \brief How long an AI wipeout lasts before the respawn (ai_skater attributes, longer in races and
         follow challenges).
  \return  The duration in seconds.
*/
// 0x8280DFE8
float GetMaxWipeoutDurationInSeconds()
#line 2742
{
    switch (Sk8::BE::MissionBackEndManager::GetActiveMissionType())
    {
    case Sk8::Challenge::eChallengeTypes_DeathRace:
    case Sk8::Challenge::eChallengeTypes_SpotRace:
        return SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->MaxWipeoutDurationInSecondsInRaceChallenge();

    case Sk8::Challenge::eChallengeTypes_Follow:
        return SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->MaxWipeoutDurationInSecondsInFollowChallenge();

    default:
        return SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->MaxWipeoutDurationInSeconds();
    }
}

/**
  \brief Runs a wipeout: fades the skater out towards its end, then respawns it on its path (at a
         safe node), at a spawn locator, or just resets it without a path.
  \param actor  The skater.
*/
// 0x8282D780
void PathController::UpdateWipingOut(Sk8::Actor *actor)
#line 2768
{
    mLastTrickScorableID = Sk8::Score::eScorableID_INVALID;
    ++mNumFramesInWipeout;
    const float wipeoutTime = mNumFramesInWipeout * kUpdateTime;

    if (wipeoutTime > mMaxWipeoutDurationInSeconds)
    {
        if (ShouldRespawnOnPath(actor))
        {
            if (mPath != NULL)
            {
                if (!mRespawnNodeFound)
                {
                    mRespawnNodeIndex = FindRespawnNode();
                    mRespawnNodeFound = true;
                }
                TeleportToNode(actor, mRespawnNodeIndex);
                mNumFramesLeftUntilSettled = 8;
            }
            else
            {
                FullReset();
                mNumFramesLeftUntilSettled = 0;
            }
        }
        else
        {
            TeleportToSpawnLocator(actor);
            mNumFramesLeftUntilSettled = 30;
        }
    }
    else
    {
        const bool isFadeOutTime = (wipeoutTime > mMaxWipeoutDurationInSeconds - actor->GetFadeOutTime() && wipeoutTime < mMaxWipeoutDurationInSeconds);
        if (isFadeOutTime && !mIsFadingOut)
        {
            actor->SetFadingOut(true);
            actor->DisableNonWorldCollisionsForFadeout();
            mIsFadingOut = true;
        }
    }
}

/**
  \brief The node to respawn at: a safe node from two nodes ahead (or the path's last node).
  \return  The node index.
*/
// 0x8281C2C8
int PathController::FindRespawnNode()
#line 2826
{
    XCORE_ASSERT(mPath != 0);
    return mPath->FindSafeNodeIndex(rw::math::fpu::Min(mPath->GetNodeCount() - 1, mCurrentNodeIndex + 2));
}

/**
  \brief Starts a wipeout: picks its duration and, when the skater respawns on its path, the respawn
         node; a non-ambient skater gets extra time for the frames it loses (the duration clamped
         to 1.5 to 4.5 seconds).
  \param actor  The skater.
*/
// 0x8281C360
void PathController::WipeoutBegin(Sk8::Actor *actor)
#line 2838
{
    mNumFramesInWipeout = 0;
    mMaxWipeoutDurationInSeconds = GetMaxWipeoutDurationInSeconds();
    mExternalWipeoutRequest = false;

    if (mPath != NULL && ShouldRespawnOnPath(actor))
    {
        mRespawnNodeIndex = FindRespawnNode();
        mRespawnNodeFound = true;

        if (actor->GetAIController()->GetClientType() != AC_AMBIENT)
        {
            const float advantageFrames = mPath->GetNodeFrameDifferenceUnordered(mApproximatedNode.GetNodeIndex(), mApproximatedNode.GetNodeRatio(), mRespawnNodeIndex, 0.0f);
            const float advantageSeconds = advantageFrames * kUpdateTime;
            mMaxWipeoutDurationInSeconds += advantageSeconds;
            mMaxWipeoutDurationInSeconds = rw::math::fpu::Clamp(mMaxWipeoutDurationInSeconds, 1.5f, 4.5f);
#line 2863
            XCORE_PRINT("AiPath", "[AI] Path respawn - %2.2f frame (%2.2f seconds) advantage given (wipeout duration now %2.2f)!\n", advantageFrames, advantageSeconds, mMaxWipeoutDurationInSeconds);
        }
    }
    else
    {
        mRespawnNodeFound = false;
        mRespawnNodeIndex = -1;
    }
}

/**
  \brief Ends a wipeout: the skater stops fading out.
  \param actor  The skater.
*/
// 0x827F1228
void PathController::WipeoutEnd(Sk8::Actor *actor)
#line 2875
{
    actor->SetFadingOut(false);
    mIsFadingOut = false;
}

/**
  \brief Counts down the frames until a respawned skater has settled (only on the ground, or outside
         the loaded world), taking the actor's velocity meanwhile.
  \param actor  The skater.
*/
// 0x827F1278
void PathController::UpdateSettling(Sk8::Actor *actor)
#line 2882
{
    if (mNumFramesLeftUntilSettled > 0)
    {
        if (!GetPhysOutVar(actor->GetPhysOut(), Air, IsSkateboardAirborne) || !mLocalWorldIsLoaded)
        {
            --mNumFramesLeftUntilSettled;
        }
        mVelocity = actor->GetVelocity();
    }
}

/**
  \brief Starts and ends wipeouts as the physics reports them, then runs the wipeout or the settling.
  \param actor  The skater.
*/
// 0x8282D980
void PathController::HandleWipeouts(Sk8::Actor *actor)
#line 2897
{
    const bool wasWipingOut = mIsWipingOut;
    mIsWipingOut = GetPhysOutVar(actor->GetPhysOut(), State, IsWipingOut);

    const bool hasStartedWipingOut = mIsWipingOut && !wasWipingOut;
    const bool hasStoppedWipingOut = wasWipingOut && !mIsWipingOut;

    if (hasStartedWipingOut)
    {
        WipeoutBegin(actor);
    }
    else if (hasStoppedWipingOut)
    {
        WipeoutEnd(actor);
    }

    if (mIsWipingOut)
    {
        UpdateWipingOut(actor);
    }
    else
    {
        UpdateSettling(actor);
    }
}

/**
  \brief Race rubber banding: speeds the skater up when it is behind the player in estimated time to
         finish, slows it down when ahead, scaled between the ai_skater time differences (at most
         the wipeout scale while the player is wiping out).
  \param actor            The AI skater.
  \param challengeStatus  The race's status.
*/
// 0x8280E120
void PathController::CalculateRubberBandingForRace(const Sk8::Actor *actor, Sk8::Challenge::cChallengeStatus &challengeStatus)
#line 2926
{
    const int playerIndex = challengeStatus.GetLocalPlayerID();
    const int aiPlayerIndex = actor->GetPlayerID();
    const float timeDifference = challengeStatus.GetSkaterInfo(playerIndex).GetEstimatedTimeToFinish() - challengeStatus.GetSkaterInfo(aiPlayerIndex).GetEstimatedTimeToFinish();
    const float absTimeDifference = rw::math::fpu::Abs(timeDifference);

    const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
    const float timeDiffForMinRubberBanding = aiSkaterAttributes->TimeDiffForMinRubberBanding();
    const float timeDiffForMaxRubberBanding = aiSkaterAttributes->TimeDiffForMaxRubberBanding();
#line 2942
    XCORE_ASSERT(timeDiffForMaxRubberBanding >= timeDiffForMinRubberBanding);

    if (absTimeDifference > timeDiffForMinRubberBanding)
    {
        mRubberBandSpeedScalar = (absTimeDifference < timeDiffForMaxRubberBanding)
                                 ? (absTimeDifference - timeDiffForMinRubberBanding) / (timeDiffForMaxRubberBanding - timeDiffForMinRubberBanding)
                                 : 1.0f;
    }

    // The skater finishes later than the player when the difference is positive: slow down.
    if (timeDifference > 0.0f)
    {
        mRubberBandSpeedScalar = -mRubberBandSpeedScalar;
    }

    if (GetPhysOutVar(TheSimulation::Get().GetSkaterManager().GetLocal()->GetPhysOut(), State, IsWipingOut))
    {
        mRubberBandSpeedScalar = rw::math::fpu::Min(mRubberBandSpeedScalar, SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->MaxRubberBandingScaleDuringPlayerWipeoutInRace());
    }
}

/**
  \brief Follow-me rubber banding: in a follow challenge the skater speeds up with the player's
         distance ahead of it and slows down when the player falls behind, scaled between the
         ai_skater separation distances (at most the wipeout scale while the player is wiping out).
  \param aIActor      The AI skater.
  \param playerActor  The player.
*/
// 0x8280E3D8
void PathController::CalculateRubberBandingForFollow(const Sk8::Actor *aIActor, const Sk8::Actor *playerActor)
#line 2978
{
    if (!mEnableFollowMeRubberBanding)
    {
        mRubberBandSpeedScalar = 0.0f;
        return;
    }

    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_Follow)
    {
        const rw::math::vpu::Vector3 aiToPlayer = playerActor->GetPosition() - aIActor->GetPosition();
        const rw::math::vpu::Vector3 aiPushDirection = GetPushDirection(aIActor);
        const bool isPlayerBehind = rw::math::vpu::Dot(aiPushDirection, aiToPlayer) < 0.0f;
        const float separationDistance = rw::math::vpu::Magnitude(aiToPlayer);

        const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
        const float seperationDistanceForMinRubberBanding = aiSkaterAttributes->SeperationDistanceForMinRubberBanding();
        const float seperationDistanceForMaxRubberBanding = aiSkaterAttributes->SeperationDistanceForMaxRubberBanding();
#line 2996
        XCORE_ASSERT(seperationDistanceForMaxRubberBanding >= seperationDistanceForMinRubberBanding);

        if (separationDistance > seperationDistanceForMinRubberBanding)
        {
            mRubberBandSpeedScalar = (separationDistance < seperationDistanceForMaxRubberBanding)
                                     ? (separationDistance - seperationDistanceForMinRubberBanding) / (seperationDistanceForMaxRubberBanding - seperationDistanceForMinRubberBanding)
                                     : 1.0f;
        }

        if (isPlayerBehind)
        {
            mRubberBandSpeedScalar = -mRubberBandSpeedScalar;
        }
    }
    else
    {
        mRubberBandSpeedScalar = 0.0f;
    }

    if (GetPhysOutVar(playerActor->GetPhysOut(), State, IsWipingOut))
    {
        mRubberBandSpeedScalar = rw::math::fpu::Min(mRubberBandSpeedScalar, SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default->MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe());
    }
}

/**
  \brief Rubber banding against the player in races, follow challenges and the tutorial (none
         otherwise, nor for the player's own skater).
  \param actor  The AI skater.
*/
// 0x8280E6E0
void PathController::UpdateRubberBanding(const Sk8::Actor *actor)
#line 3038
{
    mRubberBandSpeedScalar = 0.0f;

    const bool isInRaceChallenge = IsInRaceChallenge();
    const bool isInFollowChallenge = IsInFollowChallenge() || IsChallengeAiInTutorialChallenge(actor);

    if (isInRaceChallenge || isInFollowChallenge)
    {
        Sk8::Challenge::cChallengeStatus &challengeStatus = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
        if (challengeStatus.GetChallengeActivity() != NULL)
        {
            const Sk8::Actor *playerActor = TheSimulation::Get().GetSkaterManager().GetLocal();
            if (playerActor != NULL && playerActor != actor)
            {
                if (isInRaceChallenge)
                {
                    CalculateRubberBandingForRace(actor, challengeStatus);
                }
                else
                {
#line 3061
                    XCORE_ASSERT(isInFollowChallenge);
                    CalculateRubberBandingForFollow(actor, playerActor);
                }
            }
        }
    }
}

/**
  \brief Prepares the frame: resets on an external player reset, finds a new path when the filter
         changed or after a reset, refreshes the path pointer and clears per-frame state.
  \param actor  The skater.
*/
// 0x8282DA98
void PathController::PreUpdate(const Sk8::Actor *actor)
#line 3071
{
    if (actor->IsExternalPlayerResetActive())
    {
        ExternalReset();
    }

    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();

    const bool isNewPathNeeded = (mInfluence.GetFilter() != mFilter || mHasBeenExternallyReset);
    mFilter = mInfluence.GetFilter();
    if (isNewPathNeeded)
    {
        FindNewPath(actor, actor->GetPosition());
    }

    // The path pointer is only kept for the frame (paths can be unloaded between frames).
    mPath = pathManager.GetAIPath(mPathID);

    const Sk8::Physics::PhysOut *physOut = actor->GetPhysOut();
    if (mHasBeenExternallyReset && !actor->IsExternalPlayerResetActive() && !GetPhysOutVar(physOut, State, IsTeleportFinished))
    {
        mHasBeenExternallyReset = false;
    }

    mPushIntentUsedThisFrame = false;
}

/**
  \brief The frame's update of a skater that can skate: follows its path (finding one if needed),
         wipes it out when stuck too long, and generates its trick, speed and turn intents and
         physics input.
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
  \param aiOut               The AI output (avoidance decision).
*/
// 0x8283AAC8
void PathController::Update(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, AIOut *aiOut)
#line 3101
{
    PROFILE_FUNCTION();

    if (mPath == NULL)
    {
        FindNewPath(actor, actor->GetPosition());
    }

    if (mExternalWipeoutRequest)
    {
        (*actionGraphIntents)[Sk8::Skater::WipeOutRequestIntent] = 1.0f;
    }

    if (mPath != NULL)
    {
        UpdateVelocity(actor);
        UpdateRubberBanding(actor);

        if (mNumFramesStuck > static_cast<unsigned int>(kNumFramesStuckBeforeWipeout))
        {
#line 3130
            XCORE_PRINT("AiPath", "[AI] Skater %d has been stuck for %u frames (reset %u times) - Wiping out!\n", actor->GetPlayerID(), mNumFramesStuck, mStuckResetCount);
            (*actionGraphIntents)[Sk8::Skater::WipeOutRequestIntent] = 1.0f;
        }
        else if (mNumFramesStuckBeforeStart > static_cast<unsigned int>(kNumFramesStuckPreStartNodeBeforeWipeout))
        {
#line 3135
            XCORE_PRINT("AiPath", "[AI] Skater %d stuck before start node for %u frames (reset %u times) - Wiping out!\n", actor->GetPlayerID(), mNumFramesStuckBeforeStart, mStuckResetCount);
            (*actionGraphIntents)[Sk8::Skater::WipeOutRequestIntent] = 1.0f;
        }

        UpdateNodes(actor);
        mObstacleAvoider.OutputAvoidanceDecision(aiOut);
        UpdateAirborneStatus(actor, actionGraphIntents);
        CalculatePathDeviation(actor);

        if (!actor->IsForceBraking())
        {
            GenerateSpeedIntents(actor, actionGraphIntents);
            GenerateTrickIntents(actor, actionGraphIntents);
        }

        GenerateTurnIntents(actor, actionGraphIntents);
        BlendToPath(actor);
    }
}

/**
  \brief Whether the skater can skate (not wiping out or settling after a respawn).
*/
// 0x827F1340
bool PathController::CanSkateCurrently() const
#line 3162
{
    return !mIsWipingOut && mNumFramesLeftUntilSettled == 0;
}

/**
  \brief The AI skater's frame: updates the controller and sets the skater's intents and physics
         input (while wiping out or settling outside the loaded world, the deck is held at its
         cached transform; on the last settling frame after a respawn on the path the skater gets
         kfRespawnOnPathVelocityScalar of the path's speed), its gestures, then draws its debug
         displays.
  \param actor               The skater.
  \param actionGraphIntents  The intents to set.
  \param aiOut               The AI output.
*/
// 0x8283ADC0
void PathController::GenerateActionGraphIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, AIOut *aiOut)
#line 3168
{
    PROFILE_FUNCTION();

    if (actor->GetAIController()->GetClientType() == AC_AMBIENT && actor->IsForceBraking())
    {
#line 3173
        XCORE_PRINT("AiPath", "[AI] Releasing force brake that was somehow placed on an ambient skater!\n");
        actor->ReleaseForceBrake();
    }

    PreUpdate(actor);
    HandleWipeouts(actor);

    if (CanSkateCurrently())
    {
        Update(actor, actionGraphIntents, aiOut);
    }
    else
    {
        if (!mLocalWorldIsLoaded && !mIsWipingOut)
        {
            Sk8::Physics::AIPhysicsInput aiPhysicsInput;
            aiPhysicsInput.mDesiredDeckTransform = GetCachedDeckTransformForPhysics(actor);
            aiPhysicsInput.mDoAIAdjust = true;
            aiPhysicsInput.mDoDeckPosition = true;
            aiPhysicsInput.mDoDeckOrientation = true;
            aiPhysicsInput.mDoDeckVelocity = true;
            aiPhysicsInput.mDesiredDeckVelocity.SetZero();
            actor->ApplyAIPhysicsInput(aiPhysicsInput);
        }

        if (!mIsWipingOut && mPath != NULL && mNumFramesLeftUntilSettled == 1 && ShouldRespawnOnPath(actor))
        {
            actor->SetVelocityUnsafe(mPath->GetNode(mCurrentNodeIndex)->GetVelocity() * kfRespawnOnPathVelocityScalar);
        }
    }

    GenerateGestureIntents(actionGraphIntents, aiOut);
    PostUpdate(actor);
}

/**
  \brief Turns follow-me rubber banding off.
*/
// 0x827F1378
void PathController::SwitchOffFollowMeRubberBanding()
#line 3222
{
    mEnableFollowMeRubberBanding = false;
}

/**
  \brief Ends the frame: remembers the skater's position, advances the path frame, draws the debug
         displays and drops the path pointer.
  \param actor  The skater.
*/
// 0x82832CB8
void PathController::PostUpdate(const Sk8::Actor *actor)
#line 3228
{
    mPositionLastFrame = actor->GetPosition();
    ++mCurrentPathFrame;
    Draw(actor);
    mPath = NULL;
}

/**
  \brief Sets a pending gesture's intent (left or right at random for a positive one, down for a
         negative one); celebrates (sometimes, per the skater profile) a big trick it saw or did
         when idle outside a game of S.K.A.T.E.
  \param actionGraphIntents  The intents to set.
  \param aiOut               The AI output (big trick seen or completed).
*/
// 0x82835B88
void PathController::GenerateGestureIntents(Sk8::Intents *actionGraphIntents, AIOut *aiOut)
#line 3239
{
    if (mGestureType == eGestureTypeNone && mCurrentTrickType == Sk8::Score::eTrickTypeNone &&
        Sk8::BE::MissionBackEndManager::GetActiveMissionType() != Sk8::Challenge::eChallengeTypes_SKATE)
    {
        if ((aiOut->GetAudio()->GetBigTrickSeen() || aiOut->GetAudio()->GetBigTrickCompleted()) && mInfluence.GetSkaterProfile()->GetRandomShouldCelebrate())
        {
            mGestureType = eGestureTypePositive;
        }
    }

    switch (mGestureType)
    {
    case eGestureTypeNone:
        break;

    case eGestureTypePositive:
        switch (rw::math::Random() % 2)
        {
        case 0:
            actionGraphIntents->Insert(Sk8::Skater::GestureLeftIntent, 1.0f);
            break;

        case 1:
            actionGraphIntents->Insert(Sk8::Skater::GestureRightIntent, 1.0f);
            break;

        default:
#line 3266
            XCORE_ASSERT(0);
            break;
        }
        break;

    case eGestureTypeNegative:
        actionGraphIntents->Insert(Sk8::Skater::GestureDownIntent, 1.0f);
        break;

    default:
#line 3278
        XCORE_ASSERT(0);
        break;
    }

    mGestureType = eGestureTypeNone;
}

/**
  \brief Adjusts a desired speed for rubber banding and the skater's speed adjustment (fractions of
         it per the ai_skater attributes), then for obstacles.
  \param desiredSpeedIn   The speed the path asks for.
  \param desiredSpeedOut  The adjusted speed.
  \return                 True when the speed was adjusted (by more than 0.01 or by the obstacles).
*/
// 0x8280E940
bool PathController::AdjustDesiredSpeed(float desiredSpeedIn, float &desiredSpeedOut)
#line 3287
{
    const Attrib::Gen::ai_skater *aiSkaterAttributes = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().ai_skater_default;
    const float skaterSpeedAdjustmentFraction = aiSkaterAttributes->SkaterSpeedAdjustmentFraction();
    const float rubberBandingAdjustmentFraction = aiSkaterAttributes->RubberBandingAdjustmentFraction();

#line 3295
    XCORE_ASSERT_MSG(rubberBandingAdjustmentFraction + skaterSpeedAdjustmentFraction < 0.99f, "Overall adjustment fractions too large!\n");

    const float maxSkaterSpeedAdjustment = skaterSpeedAdjustmentFraction * desiredSpeedIn;
    const float maxRubberBandingAdjustment = rubberBandingAdjustmentFraction * desiredSpeedIn;
    const float speedAdjustment = maxRubberBandingAdjustment * mRubberBandSpeedScalar + maxSkaterSpeedAdjustment * mInfluence.GetSpeedAdjustment();
    const bool isSpeedAdjusted = rw::math::fpu::Abs(speedAdjustment) > 0.01f;
    const bool isSpeedAdjustedForObstacles = mObstacleAvoider.AdjustDesiredSpeed(speedAdjustment + desiredSpeedIn, desiredSpeedOut);

    return isSpeedAdjusted || isSpeedAdjustedForObstacles;
}

/**
  \brief Whether one trick may be swapped for another: roughly matching trick types (see
         DoTrickTypesRoughlyMatch) in the same substitute trick group.
  \param trickIndexA  One trick.
  \param trickIndexB  The other trick.
*/
// 0x827F1460
bool PathController::CanSubstituteTricks(int trickIndexA, int trickIndexB)
#line 3316
{
    const Sk8::Score::TrickScoringSettings settingsA(trickIndexA);
    const Sk8::Score::TrickScoringSettings settingsB(trickIndexB);

    return DoTrickTypesRoughlyMatch(settingsA.GetTrickType(), settingsB.GetTrickType()) && settingsA.GetSubstituteTrickGroup() == settingsB.GetSubstituteTrickGroup();
}

/**
  \brief Sets each candidate path's ambition level from its scoring heuristic, scaled to 0 to 1
         across the candidates (0.5 when all are equal).
  \param queryResults     The candidate paths.
  \param numQueryResults  How many there are.
*/
// 0x8280EAA0
void PathController::CalculatePathAmbitionLevels(Sk8::AIPath::PathQueryResult *queryResults, int numQueryResults)
#line 3328
{
    float minScore = rw::math::fpu::MAX_FLOAT;
    float maxScore = -rw::math::fpu::MAX_FLOAT;

    for (int resultIndex = 0; resultIndex < numQueryResults; ++resultIndex)
    {
        const float score = queryResults[resultIndex].path->GetScoringHeuristicValue(queryResults[resultIndex].nodeIndex);
        if (score > maxScore)
        {
            maxScore = score;
        }
        if (score < minScore)
        {
            minScore = score;
        }
        queryResults[resultIndex].ambitionLevel = score;
    }

    for (int resultIndex = 0; resultIndex < numQueryResults; ++resultIndex)
    {
        if (maxScore - minScore > 0.0f)
        {
            queryResults[resultIndex].ambitionLevel = (queryResults[resultIndex].ambitionLevel - minScore) / (maxScore - minScore);
        }
        else
        {
            queryResults[resultIndex].ambitionLevel = 0.5f;
        }
    }
}

/**
  \brief Asks the skater to gesture; a positive gesture happens only sometimes (per the skater
         profile) unless guaranteed.
  \param gestureType  The gesture.
  \param guaranteed   Whether the gesture always happens.
*/
// 0x8280EBB0
void PathController::TriggerGesture(EGestureType gestureType, bool guaranteed)
#line 3374
{
    if (guaranteed || gestureType != eGestureTypePositive || mInfluence.GetSkaterProfile()->GetRandomShouldCelebrate())
    {
        mGestureType = gestureType;
    }
}

/**
  \brief Draws the full debug display: the node the skater should be at by now, the predicted and
         look-ahead nodes with arrows to them, and the skater's heading.
  \param debugOverlay  The overlay to draw on.
  \param actor         The skater.
*/
// 0x82825E28
void PathController::FullDebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const
#line 3389
{
    if (mPath != NULL)
    {
        // Where the recorded skater was at this path frame.
        Sk8::AIPath::Node expectedNode;
        mPath->GetInterpolatedNode(&expectedNode, mCurrentPathFrame);
        expectedNode.Draw(debugOverlay, 0, 0.2f, xcore::tRGBA::kTransparent);

        if (mHasJoinedPath)
        {
            mPredictedNode.GetNode()->Draw(debugOverlay, 0, 0.15f, xcore::tRGBA::kTransparent);
        }

        mLookAheadNodeSoon.Draw(debugOverlay, 0, 0.1f, xcore::tRGBA::kTransparent);
        debugOverlay.DrawArrow(actor->GetPosition(), mLookAheadNodeSoon.GetPos(), xcore::tRGBA::kBlack, xcore::tRGBA::kGreen, 1);

        mLookAheadNodeSpeed.Draw(debugOverlay, 0, 0.1f, xcore::tRGBA::kTransparent);
        debugOverlay.DrawArrow(actor->GetPosition(), mLookAheadNodeSpeed.GetPos(), xcore::tRGBA::kBlack, xcore::tRGBA::kPurple, 1);
    }

    debugOverlay.DrawArrow(actor->GetPosition(), actor->GetPosition() + actor->GetEffectiveTransform().ZAxis() * 2.0f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlue, 1);
}

/**
  \brief Draws the path debug display: the approximated node (with a line to it), the far
         look-ahead node (with an arrow), the landing node in the air, the obstacles and the
         skater's velocity.
  \param debugOverlay  The overlay to draw on.
  \param actor         The skater.
*/
// 0x8281C4D8
void PathController::DrawPathItems(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const
#line 3419
{
    mApproximatedNode.GetNode()->Draw(debugOverlay, 0, 0.1f, xcore::tRGBA::kTransparent);
    debugOverlay.DrawLine3D(actor->GetPosition(), mApproximatedNode.GetPos(), 1, xcore::tRGBA::kWhite, 1);

    mLookAheadNodeFar.GetNode()->Draw(debugOverlay, 0, 0.1f, xcore::tRGBA::kTransparent);
    debugOverlay.DrawArrow(actor->GetPosition(), mLookAheadNodeFar.GetPos(), xcore::tRGBA::kBlack, xcore::tRGBA::kGreen, 1);

    if (mHasLandingNodeBeenFound && mIsAirborne)
    {
        debugOverlay.DrawSphere(mLandingNode.GetDrawPos(), 0.1f, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
    }

    mObstacleAvoider.Draw(debugOverlay, actor);

    debugOverlay.DrawArrow(actor->GetPosition(), actor->GetPosition() + mVelocity * 0.25f, xcore::tRGBA::kBlack, xcore::tRGBA::kRed, 1);
}

/**
  \brief The name of an AI client type, for debug output.
  \param aiClientType  The client type.
  \return              Its name, or "Invalid".
*/
// 0x827F16B0
const char *AIClientTypeToString(AIClientType aiClientType)
#line 3445
{
    const char *AI_CLIENT_TYPE_STRINGS[AC_MAX] =
    {
        "Ambient",
        "Challenge",
        "Test",
        "TestScenario",
        "Player",
    };

    if (aiClientType >= AC_AMBIENT && aiClientType < AC_MAX)
    {
        return AI_CLIENT_TYPE_STRINGS[aiClientType];
    }
    return "Invalid";
}

/**
  \brief Prints the controller's state for the selected skater: who it is, its path, filter, speeds,
         distance and angle from the path, influence modes, trick, wipeout, gesture and stuck state,
         then the obstacle avoider's.
  \param debugOverlay  The overlay to print on.
  \param actor         The skater.
*/
// 0x8280EC28
void PathController::DrawTextItems(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const
#line 3465
{
    const int textX = 580;
    const AIController *aiController = actor->GetAIController();
    int textY = 260;

    char modelName[64];
    if (Schema::MarqueeSkaterLoader::GetSkaterName(modelName, sizeof(modelName), aiController->GetRecipeId()) == NULL)
    {
        rw::core::stdc::Snprintf(modelName, sizeof(modelName), "INVALID");
    }

    debugOverlay.PrintTextLine(textX, textY, "Actor: %d, Type: '%s', '%s' '%s'", actor->GetPlayerID(), AIClientTypeToString(aiController->GetClientType()), aiController->GetSkaterProfileName(), modelName);

    char pathIDString[40];
    mPathID.GetFriendlyString(pathIDString, sizeof(pathIDString), false);
    debugOverlay.PrintTextLine(textX, textY, "Path: '%s' (0x%p)", pathIDString, mPath);
    debugOverlay.PrintTextLine(textX, textY, "Path: %sJoined @ %d (%2.2f .. %2.2f) - %s PhysicsFixup %sallowed",
                               mHasJoinedPath ? "" : "NOT ", mCurrentNodeIndex, mApproximatedNode.GetNodeFloat(), mPredictedNode.GetNodeFloat(),
                               mLocalWorldIsLoaded ? "In World" : "Out of world", mIsPhysicsFixupAllowedYet ? "" : "Not ");

    const Sk8::AIPath::IFilter *filter = mInfluence.GetFilter();
    if (filter != NULL)
    {
        const int pathCount = filter->GetListSize();

        char pathIDString[64];
        if (pathCount > 0)
        {
            filter->GetPathID(0).GetFriendlyString(pathIDString, sizeof(pathIDString), false);
        }
        else
        {
            pathIDString[0] = '\0';
        }

        debugOverlay.PrintTextLine(textX, textY, "Filter: %d path(s) (%s%s)", pathCount, pathIDString, (pathCount > 1) ? ", ..." : "");

        if (pathCount > 1 && kbShowAllPathsInFilter)
        {
            for (int pathIndex = 1; pathIndex < pathCount; ++pathIndex)
            {
                filter->GetPathID(pathIndex).GetFriendlyString(pathIDString, sizeof(pathIDString), false);
                debugOverlay.PrintTextLine(textX, textY, "  %s, ", pathIDString);
            }
        }
    }
    else
    {
        debugOverlay.PrintTextLine(textX, textY, "Filter: NULL");
    }

    debugOverlay.PrintTextLine(textX, textY, "Speed Adjust: %2.3f (RB = %2.3f)", mInfluence.GetSpeedAdjustment(), mRubberBandSpeedScalar);

    if (mPath != NULL)
    {
        debugOverlay.PrintTextLine(textX, textY, "Speed: %2.2f m/s (%2.2f, %2.2f, %2.2f)", mCurrentSpeed, static_cast<float>(mVelocity.X()), static_cast<float>(mVelocity.Y()), static_cast<float>(mVelocity.Z()));
        debugOverlay.PrintTextLine(textX, textY, "Node Speed: %2.2f m/s .. %2.2f m/s", static_cast<float>(rw::math::vpu::Magnitude(mPredictedNode.GetVelocity())), static_cast<float>(rw::math::vpu::Magnitude(mLookAheadNodeSpeed.GetVelocity())));
        debugOverlay.PrintTextLine(textX, textY, "Dist From Path: %2.3f %s %2.3f (%2.2f)", mDistanceFromPath, mIsWithinPathWidth ? "<" : ">", mApproximatedNode.GetNode()->GetHalfWidthInMeters(), rw::math::fpu::Min(mPathWidthRatio, 999.99f));
        debugOverlay.PrintTextLine(textX, textY, "Angle From Path: %3.1fd", mDeviationFromPathInRadians * rw::math::fpu::RADIANS_TO_DEGREES);
    }

    debugOverlay.PrintTextLine(textX, textY, "Branch Mode: '%s'", PathFollowing::Influence::BranchModeToString(mInfluence.GetBranchMode()));
    debugOverlay.PrintTextLine(textX, textY, "Trick Swap Mode: '%s'", PathFollowing::Influence::TrickSwapModeToString(mInfluence.GetTrickSwapMode()));
    if (mInfluence.GetTrickSwapMode() == PathFollowing::eTrickSwapMode_FollowTrickPattern)
    {
        debugOverlay.PrintTextLine(textX, textY, "mTrickPatternNextTrickIndex: %d", mTrickPatternNextTrickIndex);
    }

    if (mCurrentTrickType != Sk8::Score::eTrickTypeNone)
    {
        const bool isLaunchingTrick = (mCurrentTrickType == Sk8::Score::eTrickTypeAir || mCurrentTrickType == Sk8::Score::eTrickTypeFlip);
        const bool isGrab = (mCurrentTrickType == Sk8::Score::eTrickTypeGrab);

        const char *trickName = isLaunchingTrick ? Sk8::Score::GetScorableIDString(mLastTrickScorableID) : (isGrab ? Sk8::Score::GetScorableIDString(mGrabScorableID) : "");
        debugOverlay.PrintTextLine(textX, textY, "Trick - '%s' %s (%0.1f)(air=(sc=%d,ph=%d) spin=%d)", Sk8::Score::TrickTypeToString(mCurrentTrickType), trickName, mManualTrickValue,
                                   mIsScoringInAirState, mIsAirborne, mMostRecentAirSpin180Count * 180);
    }

    if (mImpendingTrickNode)
    {
        debugOverlay.PrintTextLine(textX, textY, "%sTrick In %d frames, node %d (%1.1f %1.2f)", mImpendingTrickWillRequireLaunching ? "Launched " : "",
                                   mImpendingTrickNodeFrameCount, mImpendingTrickNodeIndex, mImpendingTrickDesiredAnticipation, mImpendingTrickDesiredAnticipationAngle);
    }

    if (mIsWipingOut || mNumFramesLeftUntilSettled > 0 || mNumFramesInWipeout > 0)
    {
        debugOverlay.PrintTextLine(textX, textY, "%sWiping Out (%u frames) %u frames until settled", mIsWipingOut ? "" : "Not ", mNumFramesInWipeout, mNumFramesLeftUntilSettled);
    }

    if (mGestureType != eGestureTypeNone)
    {
        debugOverlay.PrintTextLine(textX, textY, "Gesture: %s", (mGestureType == eGestureTypePositive) ? "Positive" : "Negative");
    }

    if (mNumFramesStuck > 0 || mNumFramesStuckBeforeStart > 0)
    {
        debugOverlay.PrintTextLine(textX, textY, "Stuck for %u frames (%u pre) (%u unstuck) (%u reset)", mNumFramesStuck, mNumFramesStuckBeforeStart, mNumFramesNotStuck, mStuckResetCount);
    }

    if (mIsFadingOut)
    {
        debugOverlay.PrintTextLine(textX, textY, "Collision Disabled! (mIsFadingOut = %d)", mIsFadingOut);
    }

    if (mPath != NULL)
    {
        mObstacleAvoider.DrawDebugText(debugOverlay, textX, textY);
    }
}

/**
  \brief Draws the debug displays when AI path debug info is on, for the selected skater (or all):
         the full display when enabled, the path items, the path itself (unless all paths are
         drawn anyway) and, for the selected skater, the text.
  \param actor  The skater.
*/
// 0x828316B8
void PathController::Draw(const Sk8::Actor *actor) const
#line 3604
{
    const Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
    const bool isSelectedActor = (actor->GetPlayerID() == pathManager.GetSelectedDebugPlayerID());

    if (pathManager.IsDebugInfoEnabled() && (pathManager.ShowDebugInfoForAllActors() || isSelectedActor))
    {
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();

        if (pathManager.IsFullDebugInfoEnabled())
        {
            FullDebugDraw(debugOverlay, actor);
        }

        if (mPath != NULL)
        {
            DrawPathItems(debugOverlay, actor);

            // With path drawing on, the path manager draws every path already.
            if (!pathManager.IsPathDrawingEnabled())
            {
                mPath->Draw(debugOverlay, actor->GetPosition(), isSelectedActor);
            }
        }

        if (isSelectedActor)
        {
            DrawTextItems(debugOverlay, actor);
        }
    }
}

} // namespace AI
} // namespace Sk8
