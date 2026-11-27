// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sequence: begins and ends a player's trick sequence, stores its last scorables and fills the scoring PhysOut.

#include "sequence.h"

#include "debug/debugoverlay.h"
#include "main/simpres/datasysman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_scoring2.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Score {

// Storage for the in-class constants (the linker map puts them in score2_lib.obj).
const unsigned int Sequence::MAX_SCORABLES_STORED;
const unsigned int Sequence::MAX_ACTIVE_SCORABLES;

/**
  \brief Creates an empty sequence that reports to the given PhysOut.
  \param physOut  The PhysOut whose scoring data FillPhysOut and End write.
*/
// 0x82F8E068
Sequence::Sequence(Sk8::Physics::PhysOut *physOut)
: mPhysOut(physOut)
{
    Reset();
}

/**
  \brief Clears the sequence: pattern matchers, match results, trick counts, active scorables, start
         ticks and the sequence flags.
*/
// 0x82F8B590
void Sequence::Reset()
{
    mTrickPatternMatchers.ResetAll();
    mPatternMatchResults.Reset();
    mTrickCount = 0;
    mTappedTrickCount = 0;
    ResetActiveScorables();
    mStartVisualGameTick = 0;
    mReplayStartFrameNumber = 0;
    mStartSimGameTick = 0;
    mInSequence = 0;
    mJustFinishedSequence = 0;
    mJustBeganSequence = 0;
}

/**
  \brief Starts a sequence: records the visual and simulation ticks and the replay frame it began on.
*/
// 0x82F8E178
void Sequence::Begin()
{
    mJustBeganSequence = 1;
    mStartVisualGameTick = TheSimulation::Get().GetVisualGameTick();
    mStartSimGameTick = TheSimulation::Get().GetGameTick();
    mReplayStartFrameNumber = TheSimulation::Get().GetDataSysMan().GetLastFrameNumberWritten();
}

/**
  \brief Finishes the sequence: copies its counts, start ticks, pattern matches and stored scorables
         to the PhysOut's finished-sequence data, then clears it for the next one.
*/
// 0x82F8E278
void Sequence::End()
{
    mJustFinishedSequence = 1;

    unsigned int storedTrickCount = mTrickCount;
    if (storedTrickCount >= MAX_SCORABLES_STORED)
        storedTrickCount = MAX_SCORABLES_STORED;

    mPhysOut->GetScoring2()->SetFinishedSequencePatternMatches(mPatternMatchResults);
    mPhysOut->GetScoring2()->SetFinishedSequenceTrickCount(mTrickCount);
    mPhysOut->GetScoring2()->SetFinishedSequenceTappedTrickCount(mTappedTrickCount);
    mPhysOut->GetScoring2()->SetFinishedSequenceStoredTrickCount(storedTrickCount);
    mPhysOut->GetScoring2()->SetFinishedSequenceStartVisualGameTick(mStartVisualGameTick);
    mPhysOut->GetScoring2()->SetFinishedSequenceReplayStartFrameNumber(mReplayStartFrameNumber);
    mPhysOut->GetScoring2()->SetFinishedSequenceStartSimGameTick(mStartSimGameTick);

    // The ring is walked from slot mTrickCount % MAX_SCORABLES_STORED: the oldest stored trick once
    // the ring is full (for shorter sequences this starts past the stored tricks, as in the binary).
    Quicklist<Scorable, MAX_SCORABLES_STORED> storedScorables;
    for (unsigned int i = 0; i < storedTrickCount; ++i)
    {
        const unsigned int index = (mTrickCount + i) % MAX_SCORABLES_STORED;
#line 72
        XCORE_ASSERT((index < MAX_SCORABLES_STORED));
        storedScorables.Add(mScorables[index]);
    }
    mPhysOut->GetScoring2()->SetFinishedSequenceScorables(storedScorables);

    mTrickPatternMatchers.ResetAll();
    mPatternMatchResults.Reset();
    mStartVisualGameTick = 0;
    mReplayStartFrameNumber = 0;
    mStartSimGameTick = 0;
    mTrickCount = 0;
    mTappedTrickCount = 0;
    ResetActiveScorables();
}

/**
  \brief Empties the list of active (still running) scorables.
*/
// 0x82F8B608
void Sequence::ResetActiveScorables()
{
    mActiveScorables.Reset();
}

/**
  \brief Adds a still running scorable to the active list.
  \param scorable  The scorable to add.
*/
// 0x82F8B618
void Sequence::AddActiveScorable(const Scorable &scorable)
{
    mActiveScorables.Add(scorable);
}

/**
  \brief Adds a finished trick to the sequence: runs it through the trick pattern matchers, stores it
         in the ring of the last MAX_SCORABLES_STORED tricks and counts it.
  \param scorable  The finished trick.
*/
// 0x82F89E08
void Sequence::AddScorable(const Scorable &scorable)
{
    const TrickPatternMatcherGroup::MatchResults matchResults = mTrickPatternMatchers.AddScorable(scorable.GetScorableID(), false);
    for (unsigned int i = 0; i < TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE; ++i)
        mPatternMatchResults.DidMatch[i] |= matchResults.DidMatch[i];

    const unsigned int index = TrickIndexToArrayIndex(mTrickCount++);
    if (scorable.WasATapTrick())
        ++mTappedTrickCount;
    mScorables[index] = scorable;
}

/**
  \brief Begins, ends or restarts the sequence for this frame and reports the trick count.
  \param isActivitySequenceWorthy  True while the skater's activity keeps a sequence going.
  \param resetSequence             True to end the current sequence and begin a new one at once.
*/
// 0x82F8E4C8
void Sequence::Update(bool isActivitySequenceWorthy, bool resetSequence)
{
    mJustFinishedSequence = 0;
    mJustBeganSequence = 0;

    if (mInSequence)
    {
        if (!isActivitySequenceWorthy)
        {
            End();
        }
        else if (resetSequence)
        {
            End();
            Begin();
        }
    }
    else if (isActivitySequenceWorthy)
    {
        Begin();
    }

    mInSequence = isActivitySequenceWorthy;
    mPhysOut->GetScoring2()->SetLiveCappedSequenceTrickCount(mTrickCount);
}

/**
  \brief Returns the latest scorable: the last active one, else the last stored trick.
  \return  The scorable, or NULL when the sequence has none.
*/
// 0x82F8B628
const Scorable *Sequence::GetMostRecentScorable() const
{
    if (mActiveScorables.GetNumEntries() > 0)
        return &mActiveScorables.GetByIndex(mActiveScorables.GetNumEntries() - 1);

    if (mTrickCount != 0)
        return &mScorables[TrickIndexToArrayIndex(mTrickCount - 1)];

    return NULL;
}

/**
  \brief Activates a trick pattern in one slot of the pattern matchers.
  \param index         The matcher slot.
  \param trickPattern  The pattern to match.
*/
// 0x82F89F10
void Sequence::ActivateTrickPattern(unsigned int index, const TrickPattern &trickPattern)
{
    mTrickPatternMatchers.ActivatePattern(index, trickPattern);
}

/**
  \brief Deactivates the trick pattern in one slot of the pattern matchers.
  \param index  The matcher slot.
*/
// 0x82F89F18
void Sequence::DeactivateTrickPattern(unsigned int index)
{
    mTrickPatternMatchers.DeactivatePattern(index);
}

/**
  \brief Writes the current sequence to the PhysOut: pattern matches, sequence flags, active tricks,
         trick counts and the stored scorables.
*/
// 0x82F8E590
void Sequence::FillPhysOut()
{
    mPhysOut->GetScoring2()->SetCurrentSequencePatternMatches(mPatternMatchResults);
    mPhysOut->GetScoring2()->SetSequenceCompleted(JustFinishedSequence());
    mPhysOut->GetScoring2()->SetSequenceBegun(JustBeganSequence());
    mPhysOut->GetScoring2()->SetInSequence(IsInSequence());
    mPhysOut->GetScoring2()->SetActiveTricks(mActiveScorables);

    unsigned int storedTrickCount = mTrickCount;
    if (storedTrickCount >= MAX_SCORABLES_STORED)
        storedTrickCount = MAX_SCORABLES_STORED;

    mPhysOut->GetScoring2()->SetCurrentSequenceTrickCount(mTrickCount);
    mPhysOut->GetScoring2()->SetCurrentSequenceStoredTrickCount(storedTrickCount);

    // Same ring walk as End.
    Quicklist<Scorable, MAX_SCORABLES_STORED> storedScorables;
    for (unsigned int i = 0; i < storedTrickCount; ++i)
    {
        const unsigned int index = (mTrickCount + i) % MAX_SCORABLES_STORED;
#line 210
        XCORE_ASSERT((index < MAX_SCORABLES_STORED));
        storedScorables.Add(mScorables[index]);
    }
    mPhysOut->GetScoring2()->SetCurrentSequenceScorables(storedScorables);
}

/**
  \brief Prints the sequence on the debug overlay: trick counts, the stored tricks, the active
         scorables with their running time, the pattern matchers and any matches.
  \param textX     Left edge of the text.
  \param outTextY  Line position, advanced past the printed lines.
*/
// 0x82F8E7B0
void Sequence::DebugDraw(int textX, int &outTextY) const
{
    Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();

    // Once more tricks were done than the ring holds, start at the oldest stored one and number
    // the tricks from their place in the whole sequence.
    unsigned int storedTrickCount = mTrickCount;
    unsigned int firstIndex = 0;
    unsigned int trickNumber = 0;
    if (storedTrickCount > MAX_SCORABLES_STORED)
    {
        firstIndex = storedTrickCount % MAX_SCORABLES_STORED;
        trickNumber = storedTrickCount - MAX_SCORABLES_STORED;
        storedTrickCount = MAX_SCORABLES_STORED;
    }

    debugOverlay.PrintTextLine(textX - 10, outTextY, "Seq: %u tricks (%u tapped)", mTrickCount, mTappedTrickCount);

    for (unsigned int i = 0; i < storedTrickCount; ++i, ++trickNumber)
    {
        const unsigned int index = (firstIndex + i) % MAX_SCORABLES_STORED;
#line 242
        XCORE_ASSERT((index < MAX_SCORABLES_STORED));
        const Scorable &scorable = mScorables[index];
        debugOverlay.PrintTextLine(textX + 35, outTextY, "%u) %s %s", trickNumber,
                                   GetScorableIDString(scorable.GetScorableID()),
                                   scorable.WasATapTrick() ? "(Tap)" : "");
    }

    // Active scorables in green with the ticks they have run; "(min)" until the beginning was
    // announced (the trick has not run its minimum time yet).
    const unsigned int currentTick = TheSimulation::Get().GetGameTick();
    for (int i = 0; i < mActiveScorables.GetNumEntries(); ++i, ++trickNumber)
    {
        const Scorable &scorable = mActiveScorables.GetByIndex(i);
        const char *scorableName = GetScorableIDString(scorable.GetScorableID());
        const char *state = scorable.WasATapTrick() ? "(Tap)" : (scorable.IsBeginningAnnounced() ? "" : "(min)");
        const unsigned int startTick = scorable.GetStartTick();
#line 261
        XCORE_ASSERT(currentTick >= startTick);
        debugOverlay.PrintTextLine(textX + 35, outTextY, xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, "%u) %s (%u) %s",
                                   trickNumber, scorableName, currentTick - startTick, state);
    }

    mTrickPatternMatchers.DebugDraw(debugOverlay, textX - 100, outTextY);

    const bool anyMatch = mPatternMatchResults.DidMatch[0] || mPatternMatchResults.DidMatch[1] || mPatternMatchResults.DidMatch[2];
    if (anyMatch)
    {
        debugOverlay.PrintTextLine(textX - 100, outTextY, "Matches %d, %d, %d",
                                   mPatternMatchResults.DidMatch[0], mPatternMatchResults.DidMatch[1], mPatternMatchResults.DidMatch[2]);
    }
}

} // namespace Score
} // namespace Sk8
