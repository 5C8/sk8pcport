// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GroundCollector: scores what the skater does on the ground (powerslides, manuals, reverts, ground grabs).

#include "groundcollector.h"

#include "globalmetrics.h"
#include "scoreholder.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_state.h"
#include "score/score2/types/sequence.h"
#include "sim/sim.h"
namespace Sk8 {
namespace Score {

/**
  \brief Creates the ground collector: powerslides, manuals and ground grabs are tracked over time and
         distance through their scoring2_states graphs.
*/
// 0x82F96DF8
GroundCollector::GroundCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder)
: Nursary(physOut, globalMetrics, scoreHolder),
  mPowerslideTracker(physOut, scoreHolder, mScoring2_states.PoweslideDistScore(), mScoring2_states.PowerslideTimeScore()),
  mManualTracker(physOut, scoreHolder, mScoring2_states.ManualDistScore(), mScoring2_states.ManualTimeScore()),
  mGrabTracker(physOut, scoreHolder, mScoring2_states.GroundGrabDistScore(), mScoring2_states.GroundGrabTimeScore()),
  mManualsAreConnectors(false)
{
    // The trackers keep references into the scoring2_states layout (built by Nursary first).
    Reset();
}

// 0x82F8C880
GroundCollector::~GroundCollector()
{
}

/**
  \brief Clears the animation analysis, the trackers, the scorables and the powerslide and revert state.
*/
// 0x82F8C920
void GroundCollector::Reset()
{
    Nursary::Reset();

    mPowerslideTracker.Reset();
    mManualTracker.Reset();
    mGrabTracker.Reset();

    mPowerslideScorable.Reset();
    mManualScorable.Reset();
    mGrabScorable.Reset();
    mRevertScorable.Reset();

    mPowerslideState = POWERSLIDE_STATE_NOT_POWERSLIDING;
    mReverting = false;
    mNumFramesOnGround = 0;
    mMostRecentAnimRevertType = eRevertTypeNone;
}

/**
  \brief Enters the ground state with everything cleared.
*/
// 0x82F8CAF0
void GroundCollector::Enter()
{
    Nursary::Enter();
    Reset();
}

/**
  \brief Leaves the ground state; when tricks in progress are scored, ends and scores the powerslide
         (at least its scorable's score), the manual and the ground grab, and ends the revert.
  \param scoreTricksInProgress  Whether the tricks in progress are scored.
*/
// 0x82F92EB8
void GroundCollector::Exit(bool scoreTricksInProgress)
{
    if (scoreTricksInProgress)
    {
        if (mPowerslideState != POWERSLIDE_STATE_NOT_POWERSLIDING)
        {
            // A powerslide scores at least what its scorable earned.
            EndCurrentPowerslide();
            mPowerslideTracker.ForceExitAndScore(mPowerslideScorable.GetScorableID(), mPowerslideScorable.GetScore());
        }

        if (mManualTracker.InState())
        {
            EndCurrentManual();
            mManualTracker.ForceExitAndScore(mManualScorable.GetScorableID(), 0.0f);
        }

        // A revert scores when it ends (UpdateRevert); here it is only announced as ended.
        if (mReverting)
            mScoreHolder->AnnounceTrickEnding(mRevertScorable);

        // The grab's ending is announced before it is scored.
        if (mGrabTracker.InState())
        {
            mScoreHolder->AnnounceTrickEnding(mGrabScorable);
            mGrabTracker.ForceExitAndScore(mGrabScorable.GetScorableID(), 0.0f);
        }
    }
}

/**
  \brief Per-frame trick analysis on the ground: scores powerslides, reverts, ground grabs and manuals
         and counts the frame.
*/
// 0x82F97060
void GroundCollector::Update2_TrickAnalysis()
{
    mTotalTrickScore = 0.0f;
    mTotalTrickScore += UpdatePowerslide();
    mTotalTrickScore += UpdateRevert();
    mTotalTrickScore += UpdateGrabs();
    mTotalTrickScore += UpdateManual();

    // Frames since landing (IsActivitySequenceWorthy keeps a sequence alive over the first ones).
    ++mNumFramesOnGround;
}

/**
  \brief Ends the powerslide in progress, if any, and reports its length to the scoring2 physics
         output.
*/
// 0x82F91F78
void GroundCollector::EndCurrentPowerslide()
{
    if (mPowerslideState != POWERSLIDE_STATE_NOT_POWERSLIDING)
    {
        mScoreHolder->AnnounceTrickEnding(mPowerslideScorable);
        mPowerslideState = POWERSLIDE_STATE_NOT_POWERSLIDING;
        mPhysOut->GetScoring2()->SetJustFinishedPowerslide(true);
        mPhysOut->GetScoring2()->SetFinishedPowerslideLength(mPowerslideTracker.GetTotalDistance());
    }
}

/// Trick names the ground scorables are started with.
static Util::FastString<36> kBSPowerslideAnimName("bspowerslide");
static Util::FastString<36> kFSPowerslideAnimName("fspowerslide");
/// Starts a powerslide trick (newScorableID: eScorableID_fspowerslide or eScorableID_bspowerslide).
// 0x82F958A8
void GroundCollector::StartNewPowerslide(EScorableID newScorableID)
{
    XCORE_ASSERT(IsValidScorableID(newScorableID));
    const Util::FastString<36> &animName = (newScorableID == eScorableID_fspowerslide) ? kFSPowerslideAnimName : kBSPowerslideAnimName;
    StartScorable(animName, newScorableID, 1.0f, &mPowerslideScorable, TheSimulation::Get().GetGameTick(), 0.0f);
    mScoreHolder->AttemptToAnnounceTrickBeginning(mPowerslideScorable);
}

/**
  \brief Follows the animation's powerslide: starts a powerslide when its side changes, ends and
         scores it when the animation stops powersliding, and scores its time and distance.
  \return The larger of the ended powerslide's score and the current one's.
*/
// 0x82F959D8
float GroundCollector::UpdatePowerslide()
{
    const Sk8::Physics::AnimOutTrickData::AnimTrickBits animTrickBits = mAnimAnalysis.mAnimTrickData.mAnimTrickBits;
    const bool isPowersliding = animTrickBits.mIsFSPowerslide || animTrickBits.mIsBSPowerslide;
    float endedPowerslideScore = 0.0f;

    // A powerslide changing sides ends the old one and starts the new one; one that stops is ended
    // and scored right away.
    if (isPowersliding)
    {
        const ePowerslideState nextState = animTrickBits.mIsFSPowerslide ? POWERSLIDE_STATE_FRONTSIDE : POWERSLIDE_STATE_BACKSIDE;
        if (nextState != mPowerslideState)
        {
            EndCurrentPowerslide();
            StartNewPowerslide(animTrickBits.mIsFSPowerslide ? eScorableID_fspowerslide : eScorableID_bspowerslide);
            mPowerslideState = nextState;
        }
    }
    else
    {
        // The powerslide scores at least what its scorable earned.
        EndCurrentPowerslide();
        endedPowerslideScore = rw::math::fpu::Max<float>(mPowerslideTracker.GetScore(), mPowerslideScorable.GetScore());
        mPowerslideTracker.ForceExitAndScore(mPowerslideScorable.GetScorableID(), mPowerslideScorable.GetScore());
        mPowerslideScorable.Reset();
        mPowerslideTracker.Reset();
    }

    // Time and distance score once the powerslide is announced.
    mScoreHolder->UpdateActiveScorable(mPowerslideScorable);
    const bool isEligibleForScoring = mPowerslideScorable.IsValid() && mPowerslideScorable.IsBeginningAnnounced();
    mPowerslideTracker.Update(isPowersliding, isEligibleForScoring, mPowerslideScorable.GetPointRateScalar(), mPowerslideScorable.GetScorableID());

    const float powerslideScore = mPowerslideTracker.GetScore();
    if (powerslideScore > 0.0f)
        mScoreHolder->AddToTrickScore(mPowerslideScorable.GetScorableID(), powerslideScore);

    return rw::math::fpu::Max<float>(endedPowerslideScore, powerslideScore);
}

/**
  \brief Ends the manual in progress and reports its length.
*/
// 0x82F92000
void GroundCollector::EndCurrentManual()
{
    XCORE_ASSERT(IsValidScorableID(mManualScorable.GetScorableID()));
    mScoreHolder->AnnounceTrickEnding(mManualScorable);

    // Reports the finished manual's length to the scoring2 physics output.
    mPhysOut->GetScoring2()->SetJustFinishedManual(true);
    mPhysOut->GetScoring2()->SetFinishedManualLength(mManualTracker.GetTotalDistance());
}

/// Trick names of the manual scorables.
static Util::FastString<36> kNoseManualAnimName("nosemanual");
static Util::FastString<36> kTailManualAnimName("tailmanual");
/// Starts a manual trick (newScorableID: eScorableID_nosemanual or eScorableID_tailmanual).
// 0x82F95C00
void GroundCollector::StartNewManual(EScorableID newScorableID)
{
    XCORE_ASSERT(IsValidScorableID(newScorableID));
    const Util::FastString<36> &animName = (newScorableID == eScorableID_nosemanual) ? kNoseManualAnimName : kTailManualAnimName;
    StartScorable(animName, newScorableID, 1.0f, &mManualScorable, TheSimulation::Get().GetGameTick(), 0.0f);
    mScoreHolder->AttemptToAnnounceTrickBeginning(mManualScorable);
}

/**
  \brief Whether the skater is in a manual (the manual tracker is in its state).
  \return True while manualling.
*/
// 0x82F8CB20
bool GroundCollector::IsManualling() const
{
    return mManualTracker.InState();
}

/**
  \brief Follows the animation's manual: tracks the manual's time and distance (scored only once it is
         announced and fast enough), starts and ends the manual trick with the tracker's state.
  \return The manual's score so far.
*/
// 0x82F95D30
float GroundCollector::UpdateManual()
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    const Sk8::Physics::AnimOutTrickData::AnimTrickBits animTrickBits = mAnimAnalysis.mAnimTrickData.mAnimTrickBits;

    // A manual the animation plays while a revert finishes is part of the revert.
    bool isManualling = (animTrickBits.mIsNoseManual || animTrickBits.mIsTailManual)
                        && !GetPhysOutVar(physOut, State, RevertExitedNormally);
    // Announced: the manual lasted long enough to be shown as a trick.
    const bool isAnnounced = mManualScorable.IsValid() && mManualScorable.IsBeginningAnnounced();

    // A manual earns points only once announced and above ManualMinSpeed; slower it is only tracked.
    const bool isFastEnough = GetPhysOutVar(physOut, SkateboardMotion, DeckSpeed) > mScoring2_general.ManualMinSpeed();
    const bool isEligibleForScoring = isManualling && isAnnounced && isFastEnough;

    // Too slow a manual outside a sequence does not start one (an announced manual, or one inside a
    // sequence, keeps going however slow it gets).
    if (isManualling && !isFastEnough && !isAnnounced && !mScoreHolder->GetSequence()->IsInSequence())
        isManualling = false;

    // Unless manuals connect tricks, a manual after the sequence's tricks that scores nothing of its own
    // (no trick points this frame, no revert, no animation trick) ends.
    if (!mManualsAreConnectors && mManualTracker.InState() && isManualling && isAnnounced
        && static_cast<int>(mScoreHolder->GetSequence()->GetTrickCount()) > 0
        && mTotalTrickScore < 0.0001f && !mReverting && !animTrickBits.mIsTrick)
    {
        isManualling = false;
    }

    // Scores the frame; a manual that stops is scored and ended by the tracker.
    mManualTracker.Update(isManualling, isEligibleForScoring, mManualScorable.GetPointRateScalar(), mManualScorable.GetScorableID());
    const float manualScore = mManualTracker.GetScore();
    if (manualScore > 0.0f)
        mScoreHolder->AddToTrickScore(mManualScorable.GetScorableID(), manualScore);

    // The manual trick follows the tracker: it starts when the tracker enters its state (nose or tail
    // from the animation) and ends with it.
    if (mManualTracker.JustEnteredState())
    {
        StartNewManual(mAnimAnalysis.mAnimTrickData.mAnimTrickBits.mIsNoseManual ? eScorableID_nosemanual : eScorableID_tailmanual);
    }
    else if (mManualTracker.JustExitedState())
    {
        EndCurrentManual();
        mManualScorable.Reset();
        mManualTracker.Reset();
    }

    mScoreHolder->UpdateActiveScorable(mManualScorable);

    return manualScore;
}

/**
  \brief Ends the revert in progress and scores it with RevertPoints: a revert is scored when it
         ends, not while it lasts.
  \return The revert's points.
*/
// 0x82F920D0
float GroundCollector::EndCurrentRevert()
{
    XCORE_ASSERT(mRevertScorable.IsValid());
    mScoreHolder->AnnounceTrickEnding(mRevertScorable);

    // A revert is worth a fixed number of points, however long it lasted.
    const float revertPoints = mScoring2_states.RevertPoints();
    // EndTrick books the points into the line and sequence.
    mScoreHolder->EndTrick(mRevertScorable.GetScorableID(), revertPoints);
    return revertPoints;
}

/// Trick names of the revert scorables (the revert's side comes from the animation, see
/// UpdateRevert).
static Util::FastString<36> kBSRevertAnimName("bsrevert");
static Util::FastString<36> kFSRevertAnimName("fsrevert");
/// Starts a revert trick (newScorableID: eScorableID_fsrevert or eScorableID_bsrevert).
// 0x82F96050
void GroundCollector::StartNewRevert(EScorableID newScorableID)
{
    XCORE_ASSERT(IsValidScorableID(newScorableID));
    const Util::FastString<36> &animName = (newScorableID == eScorableID_fsrevert) ? kFSRevertAnimName : kBSRevertAnimName;
    StartScorable(animName, newScorableID, 1.0f, &mRevertScorable, TheSimulation::Get().GetGameTick(), 0.0f);
    mScoreHolder->AttemptToAnnounceTrickBeginning(mRevertScorable);
}

/**
  \brief Follows reverts: the animation tells the revert's side, the physics state whether a revert is
         finishing normally; a revert starts with that and ends (and scores) when it stops.
  \return The ended revert's points, else 0 (a revert scores nothing while it lasts; its points
          also go to the sequence through EndTrick, the return value only to mTotalTrickScore).
*/
// 0x82F96180
float GroundCollector::UpdateRevert()
{
    // The animation's revert bits tell the side of the revert in progress; the last side seen is kept.
    const Sk8::Physics::AnimOutTrickData::AnimTrickBits animTrickBits = mAnimAnalysis.mAnimTrickData.mAnimTrickBits;
    if (animTrickBits.mIsFSRevert)
        mMostRecentAnimRevertType = eRevertTypeFS;
    else if (animTrickBits.mIsBSRevert)
        mMostRecentAnimRevertType = eRevertTypeBS;

    float revertScore = 0.0f;
    const bool isReverting = GetPhysOutVar(mPhysOut, State, RevertExitedNormally);
    if (isReverting)
    {
        if (!mReverting)
        {
            // A revert starts when the physics finishes it normally; the animation showed its side
            // before that (mIsFSRevert / mIsBSRevert while it played), so the side is known here.
            // A finished revert the animation never showed would score with no side.
            XCORE_ASSERT(mMostRecentAnimRevertType != eRevertTypeNone);
            StartNewRevert(mMostRecentAnimRevertType == eRevertTypeFS ? eScorableID_fsrevert : eScorableID_bsrevert);
        }
    }
    else if (mReverting)
    {
        // The revert ended: score it and forget its side.
        revertScore = EndCurrentRevert();
        mRevertScorable.Reset();
        mMostRecentAnimRevertType = eRevertTypeNone;
    }

    // Kept for the next frame's start and end detection.
    mReverting = isReverting;
    mScoreHolder->UpdateActiveScorable(mRevertScorable);

    // Reverts have no tracker: they are not scored by time or distance, only when they end.
    return revertScore;
}

/**
  \brief Ends the ground grab in progress (the caller scores its tracker, before or after, and resets
         the scorable).
*/
// 0x82F921C0
void GroundCollector::EndCurrentGrab()
{
    XCORE_ASSERT(mGrabScorable.IsValid());
    mScoreHolder->AnnounceTrickEnding(mGrabScorable);
}

/// Starts a ground grab named after the animation's trick (newScorableID: the grab's scorable).
// 0x82F962D0
void GroundCollector::StartNewGrab(EScorableID newScorableID)
{
    XCORE_ASSERT(IsValidScorableID(newScorableID));
    StartScorable(mAnimAnalysis.mAnimTrickData.mName2, newScorableID, 1.0f, &mGrabScorable, TheSimulation::Get().GetGameTick(), 0.0f);
    mScoreHolder->AttemptToAnnounceTrickBeginning(mGrabScorable);
}

/**
  \brief Follows ground grabs (only the coffin counts on the ground): starts, changes and ends the grab
         trick and scores its time and distance.
  \return The grab's score so far.
*/
// 0x82F963E0
float GroundCollector::UpdateGrabs()
{
    const Sk8::Physics::AnimOutTrickData::AnimTrickBits animTrickBits = mAnimAnalysis.mAnimTrickData.mAnimTrickBits;
    bool isGrabbing = animTrickBits.mIsGrabbing != 0;
    if (isGrabbing && mAnimAnalysis.mScorableID != eScorableID_coffin)
    {
        isGrabbing = false;
        mAnimAnalysis.mScorableID = eScorableID_INVALID;
    }

    // Unless manuals connect tricks, a grab after the sequence's tricks that scores nothing of its own
    // ends (as in UpdateManual).
    const bool isAnnounced = mGrabScorable.IsValid() && mGrabScorable.IsBeginningAnnounced();
    if (!mManualsAreConnectors && mGrabTracker.InState() && isGrabbing && isAnnounced
        && static_cast<int>(mScoreHolder->GetSequence()->GetTrickCount()) > 0
        && mTotalTrickScore < 0.0001f && !mReverting && !animTrickBits.mIsTrick)
    {
        isGrabbing = false;
    }

    if (isGrabbing)
    {
        if (mGrabTracker.InState())
        {
            // The grab changed: score the old one and start the new one.
            if (mAnimAnalysis.mScorableID != mGrabScorable.GetScorableID() && IsValidScorableID(mAnimAnalysis.mScorableID))
            {
                mGrabTracker.ForceExitAndScore(mGrabScorable.GetScorableID(), 0.0f);
                EndCurrentGrab();
                if (IsValidScorableID(mAnimAnalysis.mScorableID))
                    StartNewGrab(mAnimAnalysis.mScorableID);
                else
                    mGrabScorable.Reset();
            }
        }
        else if (IsValidScorableID(mAnimAnalysis.mScorableID))
        {
            StartNewGrab(mAnimAnalysis.mScorableID);
        }
    }
    else if (mGrabTracker.InState())
    {
        EndCurrentGrab();
        mGrabTracker.ForceExitAndScore(mGrabScorable.GetScorableID(), 0.0f);
        mGrabScorable.Reset();
        mGrabTracker.Reset();
    }

    mScoreHolder->UpdateActiveScorable(mGrabScorable);
    const bool isEligibleForScoring = isGrabbing && mGrabScorable.IsValid() && mGrabScorable.IsBeginningAnnounced();
    mGrabTracker.Update(isGrabbing, isEligibleForScoring, mGrabScorable.GetPointRateScalar(), mGrabScorable.GetScorableID());

    const float grabScore = mGrabTracker.GetScore();
    if (grabScore > 0.0f)
        mScoreHolder->AddToTrickScore(mGrabScorable.GetScorableID(), grabScore);
    return grabScore;
}

/**
  \brief Whether the skater pumps (pumping acceleration above 0.1).
*/
// 0x82F8A8C8
bool GroundCollector::IsPumping() const
{
    return GetPhysOutVar(mPhysOut, Ground, PumpingAcceleration) > 0.1f;
}

/**
  \brief Whether the skater rides a wall: the board's up axis is less than 0.65 up (more than about
         50 degrees off vertical).
*/
// 0x82F8CB30
bool GroundCollector::IsWallRiding() const
{
    return rw::math::vpu::VecFloat(0.65f) > GetPhysOutVar(mPhysOut, SkateboardReckoning, EffectiveTransform).yAxis.GetY();
}

/**
  \brief Whether wall riding keeps the sequence going: only in the jump gap pro challenge.
*/
// 0x82F8FF70
bool GroundCollector::DoesWallRidingMaintainSequence() const
{
    const ChallengeRuntime::cActivity *activity = TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetChallengeActivity();
    if (activity == NULL)
        return false;
    if (activity->ProChallengeType() != Sk8::Challenge::eProChallengeType_Goal03_JumpGap)
        return false;
    return IsWallRiding();
}

/**
  \brief Whether the time on the ground counts toward an activity sequence: tricks scored, reverts,
         an announced ground grab or powerslide, the first frames after landing (or while wheels are
         off the ground before the sequence has tricks), and, inside a sequence, pumping or a wall
         ride that keeps it.
  \param wasInSequence  Whether the skater was already in a sequence.
*/
// 0x82F900D8
bool GroundCollector::IsActivitySequenceWorthy(bool wasInSequence) const
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    const Sk8::Physics::AnimOutTrickData::AnimTrickBits animTrickBits = mAnimAnalysis.mAnimTrickData.mAnimTrickBits;
    const bool isTrick = animTrickBits.mIsTrick != 0;

    bool isOffWheels = wasInSequence && !(GetPhysOutVar(physOut, Collision, NumWheelsInContact) >= 3);
    const bool justLanded = wasInSequence && mNumFramesOnGround < 3;
    if (!mManualsAreConnectors && static_cast<int>(mScoreHolder->GetSequence()->GetTrickCount()) > 0)
        isOffWheels = false;
    const bool isAnimReverting = animTrickBits.mIsFSRevert || animTrickBits.mIsBSRevert;
    const bool isRevertingInSequence = wasInSequence && isAnimReverting;

    return mTotalTrickScore > 0.0f
           || mReverting
           || isRevertingInSequence
           || isTrick
           || (mGrabScorable.IsValid() && mGrabScorable.IsBeginningAnnounced())
           || mPowerslideScorable.IsValid()
           || isOffWheels
           || justLanded
           || (wasInSequence && (IsPumping() || DoesWallRidingMaintainSequence()));
}

/**
  \brief Fraction of the line timer the ground uses up: all of it without trick points, else
         GroundTrickLineCountdown.
*/
// 0x82F8CB98
float GroundCollector::GetLineDecrimentFraction() const
{
    if (mTotalTrickScore > 0.0f)
        return mScoring2_states.GroundTrickLineCountdown();
    return 1.0f;
}

/**
  \brief Fraction of the momentum meter the ground uses up: all of it without trick points, else
         GroundTrickMomentumCountdown.
*/
// 0x82F8CBD0
float GroundCollector::GetMomentumDecrimentFraction() const
{
    if (mTotalTrickScore > 0.0f)
        return mScoring2_states.GroundTrickMomentumCountdown();
    return 1.0f;
}

/**
  \brief Writes the ground state and the manual and powerslide lengths to the scoring2 physics output.
*/
// 0x82F8CC08
void GroundCollector::FillPhysOut()
{
    mPhysOut->GetScoring2()->SetIsInState_Ground(true);
    mPhysOut->GetScoring2()->SetManualLength(mManualTracker.GetTotalDistance());
    mPhysOut->GetScoring2()->SetPowerslideLength(mPowerslideTracker.GetTotalDistance());
}

/**
  \brief Sets whether manuals connect tricks (then a manual never ends the sequence's scoring).
  \param manualsAreConnectors  The new setting.
*/
// 0x82F8A900
void GroundCollector::SetManualsAreConnectors(bool manualsAreConnectors)
{
    mManualsAreConnectors = manualsAreConnectors;
}

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Prints the powerslide, manual and grab trackers and the wheel contact count on the debug overlay.
  \param textX     Column of the text.
  \param outTextY  Row of the text; advanced by each line printed.
*/
// 0x82F90358
void GroundCollector::DebugDraw(int textX, int &outTextY) const
{
    mPowerslideTracker.DebugDraw(textX, outTextY, "Powerslide");
    mManualTracker.DebugDraw(textX, outTextY, "Manual");
    mGrabTracker.DebugDraw(textX, outTextY, "Grab");
    TheDebugOverlay::Get().PrintTextLine(textX, outTextY, "numWheelsOnGround = %d", GetPhysOutVar(mPhysOut, Collision, NumWheelsInContact));
}

} // namespace Score
} // namespace Sk8
