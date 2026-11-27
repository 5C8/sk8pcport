// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Score2DebugDraw: the score2 debug overlay (scores, the collector's state and the recent trick lists).

#include "debugdraw.h"

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "score/score2/nursary/nursary.h"
#include "score/score2/nursary/scoreholder.h"
#include "score/score2/types/publictypes.h"
#include "score/score2/types/sequence.h"
#include "sim/sim.h"

#include <string.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

namespace Sk8 {
namespace Score {

/**
  \brief Creates the overlay for one skater's score2 system, with empty trick histories.
  \param physOut        The skater's physics output.
  \param scoreHolder    The skater's score holder (scores and per-frame trick lists).
  \param lineTimer      The line timer.
  \param momentumMeter  The momentum meter.
*/
// 0x82F92340
Score2DebugDraw::Score2DebugDraw(Sk8::Physics::PhysOut *physOut, ScoreHolder *scoreHolder, LineTimer *lineTimer, MomentumMeter *momentumMeter)
: mPhysOut(physOut),
  mScoreHolder(scoreHolder),
  mLineTimer(lineTimer),
  mMomentumMeter(momentumMeter)
{
    Reset();
}

/**
  \brief Empties the four trick histories.
*/
// 0x82F8CDD0
void Score2DebugDraw::Reset()
{
    mTricksBegunHistory.ResetEmpty();
    mTricksEndedHistory.ResetEmpty();
    mTricksConvertedFromHistory.ResetEmpty();
    mTricksConvertedToHistory.ResetEmpty();
}

static cVarIntRef kTrickNamesX("Debug_Scoring_DebugDraw_ItemsPos", "kTrickNamesX", "kTrickNamesX", 1070, 0, 2000, NULL);
static cVarIntRef kTrickNameLabelX("Debug_Scoring_DebugDraw_ItemsPos", "kTrickNameLabelX", "kTrickNameLabelX", 965, 0, 2000, NULL);

static cVarIntRef kScoring2XOffset("Debug_Scoring_DebugDraw", "kScoring2XOffset", "kScoring2XOffset", 0, -1200, 2000, NULL);
static cVarIntRef kScoring2YOffset("Debug_Scoring_DebugDraw", "kScoring2YOffset", "kScoring2YOffset", 245, -1200, 2000, NULL);

static cVarBoolRef kScoring2DebugDraw("Debug_Scoring_DebugDraw", "kScoring2DebugDraw", "kScoring2DebugDraw", false, NULL);
static cVarBoolRef kScoring2DebugDrawLocalOnly("Debug_Scoring_DebugDraw", "kScoring2DebugDrawLocalOnly", "kScoring2DebugDrawLocalOnly", true, NULL);

/// Ticks a history entry stays on screen, fading out (two seconds).
enum { kScorableFadeTicks = 120 };

/**
  \brief Prints the scorables of a history that are younger than kScorableFadeTicks, youngest
         first, each fading out with its age; a blank line goes above the first one printed.
  \param scorableHistory  The history to print.
  \param x                Text column.
  \param outTextY         Text row, moved up by one line per line printed.
  \param baseTextColor    Text colour (its alpha is replaced by the fade).
*/
// 0x82F90918
void DrawScorableHistory(const Sk8::FiniteHistory<Scorable,4> &scorableHistory, int x, int &outTextY, xcore::tRGBA baseTextColor)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    bool printedAny = false;
    const unsigned int currentTick = SimulationSingleton::Get().GetGameTick();

    for (int age = 0; age < scorableHistory.GetNumEntries(); ++age)
    {
        const FiniteHistoryEntry<Scorable> &entry = scorableHistory.Retrieve(age);
        const unsigned int ticksAge = entry.GetAge(currentTick);
        if (ticksAge >= kScorableFadeTicks)
            continue;

        if (!printedAny)
        {
            printedAny = true;
            outTextY -= overlay.GetTextHeight();
        }

        const float fade = 1.0f - (float)ticksAge * (1.0f / kScorableFadeTicks);
        xcore::tRGBA textColor = baseTextColor;
        textColor.Alpha() = fade;
        xcore::tRGBA shadowColor = xcore::tRGBA::kBlack;
        shadowColor.Alpha() = fade;

        const Scorable &scorable = entry.GetEntry();
        const EScorableID scorableID = scorable.GetScorableID();
        const char *tapSuffix = scorable.WasATapTrick() ? " (Tap)" : "";
        overlay.PrintTextLine(x, outTextY, textColor, shadowColor, "%s%s (%u)", GetScorableIDString(scorableID), tapSuffix, ticksAge);
    }
}

/**
  \brief Prints every scorable of a list, one per line, under a blank line.
  \param scorableHistory  The list to print.
  \param x                Text column.
  \param outTextY         Text row, moved up by one line per line printed.
  \param textColor        Text colour (black shadow).
*/
// 0x82F90BF0
void DrawScorableCollection(const Sk8::Quicklist<Scorable,4> &scorableHistory, int x, int &outTextY, xcore::tRGBA textColor)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    for (int i = 0; i < scorableHistory.GetNumEntries(); ++i)
    {
        if (i == 0)
            outTextY -= overlay.GetTextHeight();

        const Scorable &scorable = scorableHistory.GetByIndex(i);
        const EScorableID scorableID = scorable.GetScorableID();
        const char *tapSuffix = scorable.WasATapTrick() ? " (Tap)" : "";
        // The binary passes the suffix first: it prints before the name.
        overlay.PrintTextLine(x, outTextY, textColor, xcore::tRGBA::kBlack, "%s%s", tapSuffix, GetScorableIDString(scorableID));
    }
}

/**
  \brief Draws the overlay when kScoring2DebugDraw is on (for the debug-render player only while
         kScoring2DebugDrawLocalOnly is on): the current collector's animation analysis, the
         scores, the trick histories (this frame's tricks begun, ended and converted are added to
         them first), the sequence and the collector's own state.
  \param currentCollector  The collector scoring the current period.
*/
// 0x82F947D0
void Score2DebugDraw::DoIt(Nursary *currentCollector)
{
    if (!kScoring2DebugDraw)
        return;
    if (kScoring2DebugDrawLocalOnly && !GetPhysOutVar(mPhysOut, State, IsDebugRenderPlayer))
        return;

    const int xOffset = kScoring2XOffset;
    int textY = kScoring2YOffset;
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    currentCollector->AnimAnalysisDebugDraw(kTrickNameLabelX + xOffset, textY);

    // Add this frame's lists to the histories.
    const int numTricksBegun = mScoreHolder->GetTricksBegun().GetNumEntries();
    const int numTricksEnded = mScoreHolder->GetTricksEnded().GetNumEntries();
    const unsigned int currentTick = SimulationSingleton::Get().GetGameTick();
    for (int i = 0; i < numTricksBegun; ++i)
        mTricksBegunHistory.Add(mScoreHolder->GetTricksBegun().GetByIndex(i), currentTick);
    for (int i = 0; i < numTricksEnded; ++i)
        mTricksEndedHistory.Add(mScoreHolder->GetTricksEnded().GetByIndex(i), currentTick);

    const int numTricksConvertedFrom = mScoreHolder->GetTricksConvertedFrom().GetNumEntries();
    const int numTricksConvertedTo = mScoreHolder->GetTricksConvertedTo().GetNumEntries();
    for (int i = 0; i < numTricksConvertedFrom; ++i)
        mTricksConvertedFromHistory.Add(mScoreHolder->GetTricksConvertedFrom().GetByIndex(i), currentTick);
    for (int i = 0; i < numTricksConvertedTo; ++i)
        mTricksConvertedToHistory.Add(mScoreHolder->GetTricksConvertedTo().GetByIndex(i), currentTick);

    const xcore::tRGBA beganColor(0.4f, 1.0f, 0.4f, 1.0f);
    const xcore::tRGBA endedColor(1.0f, 0.4f, 0.4f, 1.0f);

    // The sequence score here is sequence + air + pending, not GetSequenceScore's (pending + air) + sequence.
    ScoreHolder *scoreHolder = mScoreHolder;
    overlay.PrintTextLine(kTrickNameLabelX + xOffset - 10, textY, "Score: %2.1f (air %2.1f %2.1f) trick %2.1f",
                          scoreHolder->mSequenceScore + scoreHolder->mAirSequenceScore + scoreHolder->mAirSequenceScorePending,
                          mScoreHolder->GetAirSequenceScore(), mScoreHolder->GetAirSequenceScorePending(), mScoreHolder->GetTrickScore());

    overlay.PrintTextLine(kTrickNameLabelX + xOffset - 10, textY, "Tricks Begun :");
    DrawScorableHistory(mTricksBegunHistory, kTrickNamesX + xOffset, textY, beganColor);
    overlay.PrintTextLine(kTrickNameLabelX + xOffset - 10, textY, "Convert To :");
    DrawScorableHistory(mTricksConvertedToHistory, kTrickNamesX + xOffset, textY, beganColor);
    overlay.PrintTextLine(kTrickNameLabelX + xOffset - 10, textY, "Tricks Ended :");
    DrawScorableHistory(mTricksEndedHistory, kTrickNamesX + xOffset, textY, endedColor);
    overlay.PrintTextLine(kTrickNameLabelX + xOffset - 10, textY, "Convert From :");
    DrawScorableHistory(mTricksConvertedFromHistory, kTrickNamesX + xOffset, textY, endedColor);

    mScoreHolder->GetSequence()->DebugDraw(kTrickNameLabelX + xOffset, textY);

    overlay.PrintTextLine(kTrickNameLabelX + xOffset - 10, textY, "Collector  %s:", currentCollector->GetCollectorName());
    currentCollector->DebugDraw(kTrickNameLabelX + xOffset, textY);
}

} // namespace Score
} // namespace Sk8
