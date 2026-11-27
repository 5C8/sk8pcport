// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ScoreHolder: banks trick, air sequence, sequence and line scores and reports them in the score2 PhysOut.

#include "scoreholder.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_scoring2.h"
#include "score/score2/types/publictypes.h"
#include "score/score2/types/sequence.h"

#include <string.h>

/// Key of the "default" attribute collection the score2 tunables are read from.
#define SCORING2_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Score {

/**
  \brief Creates the holder with a zero session score and its own sequence.
*/
// 0x82F8EBF8
ScoreHolder::ScoreHolder(Sk8::Physics::PhysOut *physOut)
: mPhysOut(physOut), mScoring2_general(SCORING2_COLLECTION_DEFAULT, 0)
{
    mSequence = new (kMemCategory_Physics, "Score::Sequence", EA::Allocator::MEM_PERM) Sequence(physOut);
    mSessionScore = 0.0f;
    Reset();
}

// 0x82F91988
ScoreHolder::~ScoreHolder()
{
    delete mSequence;
    mSequence = NULL;
}

/**
  \brief Clears the sequence, the trick counts and every score but the session score.
*/
// 0x82F8BB60
void ScoreHolder::Reset()
{
    mSequence->Reset();
    mLineAccumulator.Reset();
    mTricksInSequence.Reset();
    mTrickTypesInSequence.Reset();
    mInitialSequenceScore = 0;
    mLineScore = 0.0f;
    mSequenceScore = 0.0f;
    mBankedSequenceScore = 0.0f;
    mAirSequenceScore = 0.0f;
    mAirSequenceScorePending = 0.0f;
    mTrickScore = 0.0f;
    mPendingAirPeriodData.Reset();
    mAirSequenceRewardPendingFrameCount = 0;
    mAirSequenceRewardPending = false;
}

/**
  \brief The repetition penalty of a scorable: the DuplicateTrickPenalty graph at the number of times
         it was already done in this line (metrics and invalid IDs are never penalised).
  \param s  The scorable.
  \return   The point scalar.
*/
// 0x82F8EDC0
float ScoreHolder::CalcPointPenalty(EScorableID s) const
{
    if (IsScorableIDATrick(s))
        return mScoring2_general.DuplicateTrickPenalty().Evaluate(static_cast<float>(mLineAccumulator.GetCount(s)));

    return 1.0f;
}

/**
  \brief Announces the beginning of a scorable once it is ready to be announced.
*/
// 0x82F91A48
void ScoreHolder::AttemptToAnnounceTrickBeginning(Scorable &scorable)
{
    if (scorable.IsReadyToBeAnnounced())
    {
        scorable.AnnounceBeginning();
        mTricksBegun.Add(scorable);
    }
}

/**
  \brief Announces the scorable's beginning when it is ready and lists it among this frame's active
         scorables while it has not ended.
*/
// 0x82F91AC0
void ScoreHolder::UpdateActiveScorable(Scorable &scorable)
{
    AttemptToAnnounceTrickBeginning(scorable);

    if (scorable.IsValid() && !scorable.IsEndingAnnounced())
        mSequence->AddActiveScorable(scorable);
}

/**
  \brief Announces the end of a valid scorable and adds it to the sequence.
*/
// 0x82F91B90
void ScoreHolder::AnnounceTrickEnding(Scorable &scorable)
{
    if (scorable.IsValid())
    {
        scorable.AnnounceEnding();
        mTricksEnded.Add(scorable);
        mSequence->AddScorable(scorable);
    }
}

/**
  \brief Counts a finished trick in the line and, when it is a trick type, in the sequence.
*/
// 0x82F8EEC8
void ScoreHolder::EndTrickGeneric(EScorableID s)
{
    mLineAccumulator.Accumulate(s, 1);

    const ETrickType trickType = GetTrickType(s);
    if (trickType != eTrickTypeNone)
    {
        mTricksInSequence.Accumulate(s, 1);
        mTrickTypesInSequence.Accumulate(trickType, 1);
    }
}

/**
  \brief Banks a finished air trick into the air sequence score.

  Flip points stay pending (a wipeout loses them) until a trick of another category, other than a
  metric, ends; then they join the air sequence score.
  \param s       The trick.
  \param points  Its points.
*/
// 0x82F8EF40
void ScoreHolder::EndAirTrick(EScorableID s, float points)
{
    if (IsValidScorableID(s))
    {
        EndTrickGeneric(s);

        const EScorableIDCategory scorableCategory = GetScorableIDCategory(s);
        if (scorableCategory != eScorableIDCategory_METRIC)
        {
            mAirSequenceScore += mAirSequenceScorePending;
            mAirSequenceScorePending = 0.0f;
        }

        if (scorableCategory == eScorableIDCategory_FLIPS)
            mAirSequenceScorePending += points;
        else
            mAirSequenceScore += points;
    }
}

/**
  \brief Banks a finished (non-air) trick into the sequence score.
  \param s       The trick.
  \param points  Its points.
*/
// 0x82F8F050
void ScoreHolder::EndTrick(EScorableID s, float points)
{
    if (IsValidScorableID(s))
    {
        EndTrickGeneric(s);
        mSequenceScore += points;
    }
}

/**
  \brief One trick turned into another: both are announced and listed.
*/
// 0x82F91C30
void ScoreHolder::ConvertTrick(Scorable &oldTrick, Scorable &newTrick)
{
    oldTrick.AnnounceConvertedFrom();
    newTrick.AnnounceConvertedTo();
    mTricksConvertedFrom.Add(oldTrick);
    mTricksConvertedTo.Add(newTrick);
}

/**
  \brief Banks the line score into the session score and clears the line's trick counts.
*/
// 0x82F8BC48
void ScoreHolder::EndLine()
{
    mSessionScore += mLineScore;
    mLineScore = 0.0f;
    mLineAccumulator.Reset();
}

/**
  \brief A wipeout: reports the pending flip points lost and rewards a pending air sequence as wiped out
         (without the pending points).
*/
// 0x82F8BC88
void ScoreHolder::Wipeout()
{
    mPhysOut->GetScoring2()->SetWipedoutTrickScore(static_cast<int>(mAirSequenceScorePending));

    if (mAirSequenceRewardPending)
    {
        mAirSequenceScorePending = 0.0f;
        mPendingAirPeriodData.mJustLanded = false;
        mPendingAirPeriodData.mWipedOut = true;
        RewaredAirSequence(1.0f);
    }
}

/**
  \brief Taking off again rewards the previous air sequence if it is still pending.
*/
// 0x82F8BCF0
void ScoreHolder::StartAirSequence()
{
    RewaredAirSequence(1.0f);
}

/**
  \brief Banks the pending air sequence into the sequence score and reports the finished air period.
  \param pointScalar  Scalar of the air sequence's points.
*/
// 0x82F8A430
void ScoreHolder::RewaredAirSequence(float pointScalar)
{
    if (mAirSequenceRewardPending)
    {
        mSequenceScore += (mAirSequenceScorePending + mAirSequenceScore) * pointScalar;

        // An air period that ends without a landing analysis or a wipeout counts as a clean landing.
        if (!mPendingAirPeriodData.mJustLanded && !mPendingAirPeriodData.mWipedOut)
        {
            mPendingAirPeriodData.mJustLanded = true;
            mPendingAirPeriodData.mLandingWasSketchy = false;
        }

        mPhysOut->GetScoring2()->SetAirFinished(true);
        mPhysOut->GetScoring2()->SetAirFinishedData(mPendingAirPeriodData);
        mPendingAirPeriodData.Reset();
        mAirSequenceRewardPending = false;
        mAirSequenceRewardPendingFrameCount = 0;
        mAirSequenceScore = 0.0f;
        mAirSequenceScorePending = 0.0f;
    }
}

/**
  \brief While an air sequence reward is pending: takes the landing analysis (sketchy when the
         animation says so and the side speed exceeds MinSideSpeedForSketchyLanding) and counts down
         the frames the reward waits for it.
  \return Whether the pending reward is due now.
*/
// 0x82F8BD00
bool ScoreHolder::CheckForAirSequenceReward()
{
    if (mAirSequenceRewardPending)
    {
        if (GetPhysOutVar(mPhysOut, Animation, JustAnalyzedSketchyness))
        {
            bool landingWasSketchy = false;
            switch (GetPhysOutVar(mPhysOut, Animation, SketchynessAnimResult))
            {
            case Sk8::Physics::SKETCHY_ANIM_STRAIGHT:
                break;
            case Sk8::Physics::SKETCHY_ANIM_SKETCHY:
                landingWasSketchy = GetPhysOutVar(mPhysOut, Animation, SketchynessSideSpeed) > mScoring2_general.MinSideSpeedForSketchyLanding();
                break;
            case Sk8::Physics::SKETCHY_ANIM_SPIN:
                break;
            default:
// The original line (the assert passes __LINE__).
#line 260
                XCORE_ASSERT(0);
                break;
            }

            mPendingAirPeriodData.mLandingWasSketchy = landingWasSketchy;
            mPendingAirPeriodData.mJustLanded = true;
        }

        if (mAirSequenceRewardPendingFrameCount == 0)
            return true;
        --mAirSequenceRewardPendingFrameCount;
    }

    return false;
}

/**
  \brief Ends an air period: its reward waits two frames for the landing analysis.
  \param airPeriodData  What happened during the air period.
*/
// 0x82F8A508
void ScoreHolder::EndAirSequence(const AirPeriodData &airPeriodData)
{
    mAirSequenceRewardPending = true;
    mPendingAirPeriodData = airPeriodData;
    mAirSequenceRewardPendingFrameCount = 2;
}

/**
  \brief Ends the sequence: its adjusted score goes into the line (when the line timer runs) and the
         sequence's trick counts are reported as the completed sequence's.
  \param adjustedSequenceScore  The sequence score after multipliers and penalties.
  \param isLineTimerActive      Whether the line timer runs (the score joins the line).
*/
// 0x82F8BE10
void ScoreHolder::EndSequence(float adjustedSequenceScore, bool isLineTimerActive)
{
    if (isLineTimerActive)
    {
        if (mLineScore <= 0.0f && adjustedSequenceScore > 0.0f)
            mPhysOut->GetScoring2()->SetJustStartedLineTimer(true);
        mLineScore += adjustedSequenceScore;
    }

    mSequenceScore = 0.0f;
    mAirSequenceScore = 0.0f;
    mAirSequenceScorePending = 0.0f;
    mBankedSequenceScore = adjustedSequenceScore;
    mPhysOut->GetScoring2()->SetFinishedSequenceScore(static_cast<unsigned int>(adjustedSequenceScore));
    mPhysOut->GetScoring2()->SetTricksInCompletedSequence(mTricksInSequence);
    mPhysOut->GetScoring2()->SetTrickTypesInCompletedSequence(mTrickTypesInSequence);
    mTricksInSequence.Reset();
    mTrickTypesInSequence.Reset();
}

// 0x82F8A560
void ScoreHolder::ClearTrickScore()
{
    mTrickScore = 0.0f;
}

/**
  \brief Starts a frame: clears the per-frame lists and the trick and banked scores, and remembers the
         sequence score the frame starts from.
*/
// 0x82F8BF20
void ScoreHolder::StartUpdate()
{
    ResetPerFrameLists();
    mTrickScore = 0.0f;
    mBankedSequenceScore = 0.0f;
    mInitialSequenceScore = static_cast<int>(mSequenceScore);
}

// 0x82F8A578
void ScoreHolder::AddToTrickScore(EScorableID s, float points)
{
    mTrickScore += points;
}

/**
  \brief Reports the scores, this frame's trick lists and the sequence's trick counts in the score2
         PhysOut.
*/
// 0x82F8F100
void ScoreHolder::FillPhysOut()
{
    mPhysOut->GetScoring2()->SetSessionScore(static_cast<int>(mSessionScore));
    mPhysOut->GetScoring2()->SetLineScore(static_cast<int>(mLineScore));
    mPhysOut->GetScoring2()->SetSequenceScore(static_cast<int>(mSequenceScore + mAirSequenceScore + mAirSequenceScorePending));
    mPhysOut->GetScoring2()->SetTrickScore(static_cast<int>(mTrickScore));
    mPhysOut->GetScoring2()->SetHUDSequenceScore(static_cast<int>(mSequenceScore + mAirSequenceScore + mAirSequenceScorePending) + static_cast<int>(mTrickScore));

    if (mTricksBegun.GetNumEntries() > 0)
        mPhysOut->GetScoring2()->SetTricksBegun(mTricksBegun);
    if (mTricksEnded.GetNumEntries() > 0)
        mPhysOut->GetScoring2()->SetTricksEnded(mTricksEnded);
    if (mTricksConvertedFrom.GetNumEntries() > 0)
        mPhysOut->GetScoring2()->SetTricksConvertedFrom(mTricksConvertedFrom);
    if (mTricksConvertedTo.GetNumEntries() > 0)
        mPhysOut->GetScoring2()->SetTricksConvertedTo(mTricksConvertedTo);

    mPhysOut->GetScoring2()->SetTricksInCurrentSequence(mTricksInSequence);
    mPhysOut->GetScoring2()->SetTrickTypesInCurrentSequence(mTrickTypesInSequence);

    // Points banked this frame: a sequence that ended this frame left its score in
    // mBankedSequenceScore, otherwise the running sequence score counts.
    const float bankedScore = (mBankedSequenceScore - mSequenceScore >= 0.0f) ? mBankedSequenceScore : mSequenceScore;
    mPhysOut->GetScoring2()->SetBankedPointChangeThisFrame(static_cast<int>(bankedScore) - mInitialSequenceScore);

    mSequence->FillPhysOut();
}

} // namespace Score
} // namespace Sk8
