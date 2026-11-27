// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SequenceScorer: scores a sequence of tricks and reports its tricks to the physics output.

#include "sequencescorer.h"

#include "trickentry.h"
#include "physics/output/data/physout_scoring.h"
#include "sim/sim.h"

enum { kMaxStoredTricks = 4 };  ///< Tricks of a sequence kept (mTrickSequence is a ring of them).



namespace Sk8 {
namespace Score {
// 0x82F88608
SequenceScorer::SequenceScorer()
    : mPhysicsOut(NULL)
{
    mTrickSequence = new (kMemCategory_Physics, "TrickEntry", EA::Allocator::MEM_PERM) TrickEntry[kMaxStoredTricks];
    Reset();
}

/// Frees the trick entries.
// 0x82F84B00
SequenceScorer::~SequenceScorer()
{
    delete[] mTrickSequence;
}

// 0x82F825F8
void SequenceScorer::Reset()
{
    mTrickList.Reset();
    mStartTick = 0;
    mScore = 0;
    mTotalTricksInSequence = 0;
    mTrickSequenceStart = 0;
    mTrickSequenceCurrent = 0;
}

/// Starts a sequence at the current visual tick.
// 0x82F84B58
void SequenceScorer::StartNewSequence()
{
    mStartTick = TheSimulation::Get().GetVisualGameTick();
}

/// The trick entry for the next trick of the sequence (not yet started).
// 0x82F80C58
TrickEntry *SequenceScorer::NextTrick()
{
    // The entries are a ring of kMaxStoredTricks: once it is full, the next trick takes the oldest
    // entry and the ring starts one entry later.

    if (mTotalTricksInSequence < kMaxStoredTricks)
    {
        mTrickSequenceCurrent = mTotalTricksInSequence;
    }
    else
    {
        // Full: overwrite the oldest trick.
        mTrickSequenceCurrent = mTrickSequenceStart;
        ++mTrickSequenceStart;

        if (mTrickSequenceStart >= kMaxStoredTricks)
        {
            mTrickSequenceStart = 0;
        }
    }

    ++mTotalTricksInSequence;
    XCORE_ASSERT_MSG(mTrickSequenceCurrent >= 0 && mTrickSequenceCurrent < kMaxStoredTricks, "index out of range!");
    return &mTrickSequence[mTrickSequenceCurrent];
}

/// Starts a trick and reports it (the trick in progress turns into it, or a sequence starts).
// 0x82F886D0
void SequenceScorer::StartNewTrick(const Sk8::Physics::AnimOutTrickData &trickData, const TrickScoringSettings &trickScoringSettings, bool startedSwitched)
{
    TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick != NULL)
    {
        // The trick in progress turns into the new one.
        if (currentTrick->Transition())
        {
            ScoreTrick(currentTrick);
        }
    }
    else
    {
        StartNewSequence();
    }

    TrickEntry *newTrick = NextTrick();
    newTrick->Start(trickData, trickScoringSettings, 1, startedSwitched);
    mPhysicsOut->mStartedTrickEvent.Set(newTrick);
}

/// Lands the trick in progress (and scores it).
// 0x82F887C8
void SequenceScorer::LandTrick()
{
    TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick != NULL && currentTrick->Land())
    {
        ScoreTrick(currentTrick);
    }
}


/**
  \brief Reports a completed trick and adds it to the sequence's score and trick counts.
  \param trick  The landed or transitioned trick.
*/
// 0x82F879B8
void SequenceScorer::ScoreTrick(const TrickEntry *trick)
{
    mPhysicsOut->mCompletedTrickEvent.Set(trick);
    mScore += trick->GetScore();
    mTrickList.AddTrick(trick);
}

/// Whether a trick of the sequence is in progress (neither scored nor wiped out).
// 0x82F82640
bool SequenceScorer::IsInActiveTrickSequence() const
{
    const TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick == NULL)
    {
        return false;
    }
    return currentTrick->IsEligibleForScoring();
}

/// Ends the sequence (scoring the trick in progress), reports it and resets; returns its score.
// 0x82F88840
int SequenceScorer::EndTrickSequence()
{
    TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick != NULL)
    {
        if (currentTrick->EndTrickSequence())
        {
            ScoreTrick(currentTrick);
        }
        mPhysicsOut->mCompletedSequenceEvent.Set(this);
    }

    const int sequenceScore = mScore;
    Reset();
    return sequenceScore;
}


/// Ends the sequence with a wipeout: the trick in progress is reported as wiped out, the
/// sequence is reported and reset. Returns the score of the tricks done before.
// 0x82F88928
int SequenceScorer::Wipeout()
{
    TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick != NULL)
    {
        // The trick in progress is lost.
        if (currentTrick->Wipeout())
        {
            mPhysicsOut->mWipedoutTrickEvent.Set(currentTrick);
        }
        mPhysicsOut->mCompletedSequenceEvent.Set(this);
    }

    const int sequenceScore = mScore;
    Reset();
    return sequenceScore;
}

/// Sets the physics output this update's events go to
/// (cleared by EndUpdate).
// 0x82F80D38
void SequenceScorer::StartUpdate(Sk8::Physics::PhysOut_Scoring *outScoringData)
{
    mPhysicsOut = outScoringData;
}

// 0x82F80D48
void SequenceScorer::EndUpdate()
{
    mPhysicsOut = NULL;
}

// 0x82F826D8
int SequenceScorer::GetCurrentScore() const
{
    int score = mScore;
    const TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick != NULL && currentTrick->IsEligibleForScoring())
    {
        score += currentTrick->GetScore();
    }
    return score;
}




/**
  \brief The sequence's trick counts with the trick in progress.
  \param trickList  Set to the counts.
*/
// 0x82F82798
void SequenceScorer::GetCurrentTrickList(TrickList &trickList) const
{
    trickList = mTrickList;
    const TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick != NULL && currentTrick->IsEligibleForScoring())
    {
        trickList.AddTrick(currentTrick);
    }
}


/**
  \brief Copies the sequence (score, start tick, trick counts and its last stored tricks)
         to the output data.
*/
// 0x82F87A58
void SequenceScorer::FillOutSequenceData(Output::SequenceData *outSequenceData) const
{
    outSequenceData->mScore = GetCurrentScore();
    outSequenceData->mStartTick = mStartTick;
    outSequenceData->mTotalTrickCount = mTotalTricksInSequence;
    int storedTrickCount = mTotalTricksInSequence;
    if (storedTrickCount >= kMaxStoredTricks) storedTrickCount = kMaxStoredTricks;    // only the last ones are kept
    outSequenceData->mStoredTrickCount = storedTrickCount;
    GetCurrentTrickList(outSequenceData->mTrickList);

    XCORE_ASSERT_MSG(outSequenceData->mStoredTrickCount <= kMaxStoredTricks, "Not enough room to output trick names");

    // Oldest first: the ring starts at mTrickSequenceStart.
    for (int i = 0; i < outSequenceData->mStoredTrickCount; ++i)
    {
        outSequenceData->mTricks[i].Set(&mTrickSequence[(i + mTrickSequenceStart) % kMaxStoredTricks]);
    }
}

/// Reports the trick in progress (when there is a valid one).
// 0x82F87B68
void SequenceScorer::FillOutCurrentTrickData(Output::TrickEvent *trickEvent) const
{
    const TrickEntry *currentTrick = GetCurrentTrick();

    if (currentTrick != NULL && currentTrick->IsValid())
    {
        trickEvent->Set(currentTrick);
    }
}

/// The trick in progress or last done, or NULL before the first trick
/// of a sequence.
// 0x82F80D58
const TrickEntry *SequenceScorer::GetCurrentTrick() const
{
    if (mTotalTricksInSequence > 0)
    {
        XCORE_ASSERT_MSG(mTrickSequenceCurrent >= 0 && mTrickSequenceCurrent < kMaxStoredTricks, "index out of range!");
        return &mTrickSequence[mTrickSequenceCurrent];
    }
    return NULL;
}

/// The trick in progress or last done, or NULL before the first trick
/// of a sequence.
// 0x82F80E08
TrickEntry *SequenceScorer::GetCurrentTrick()
{
    if (mTotalTricksInSequence > 0)
    {
        XCORE_ASSERT_MSG(mTrickSequenceCurrent >= 0 && mTrickSequenceCurrent < kMaxStoredTricks, "index out of range!");
        return &mTrickSequence[mTrickSequenceCurrent];
    }
    return NULL;
}

} // namespace Score
} // namespace Sk8
