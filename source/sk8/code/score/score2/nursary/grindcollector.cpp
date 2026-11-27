// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindCollector: scores grinds by their length and time (the grind scorable and its time/arc-length tracker).

#include "grindcollector.h"

#include "globalmetrics.h"
#include "scoreholder.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_scoring2.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Score {

/**
  \brief Creates the grind collector; the grind tracker scores length and time through the
         GrindLengthScore and GrindTimeScore graphs.
*/
// 0x82F96D08
GrindCollector::GrindCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder)
: Nursary(physOut, globalMetrics, scoreHolder),
  mGrindTracker(physOut, scoreHolder, mScoring2_states.GrindLengthScore(), mScoring2_states.GrindTimeScore())
{
    Reset();
}

// 0x82F8C6B8
GrindCollector::~GrindCollector()
{
}

/**
  \brief Clears the animation analysis, the grind tracker and the grind scorable.
*/
// 0x82F8C738
void GrindCollector::Reset()
{
    Nursary::Reset();
    mGrindTracker.Reset();
    mGrindScorable.Reset();
}

/**
  \brief Enters the grind state with everything cleared.
*/
// 0x82F8C800
void GrindCollector::Enter()
{
    Nursary::Enter();
    Reset();
}

/**
  \brief Leaves the grind state: reports the finished grind's length and, when tricks in progress are
         scored, scores the grind and announces its ending.
  \param scoreTricksInProgress  Whether the grind in progress is scored.
*/
// 0x82F91DE0
void GrindCollector::Exit(bool scoreTricksInProgress)
{
    if (scoreTricksInProgress)
    {
        mPhysOut->GetScoring2()->SetJustFinishedGrind(true);
        mPhysOut->GetScoring2()->SetFinishedGrindLength(mGrindTracker.GetTotalDistance());
        if (mGrindScorable.IsValid())
        {
            mGrindTracker.ForceExitAndScore(mGrindScorable.GetScorableID(), 0.0f);
            mScoreHolder->AnnounceTrickEnding(mGrindScorable);
        }
    }
}

/**
  \brief Ends the grind trick in progress, if any: announces its ending and clears the scorable.
*/
// 0x82F91EF0
void GrindCollector::EndCurrentTrick()
{
    if (mGrindScorable.IsValid())
    {
        mScoreHolder->AnnounceTrickEnding(mGrindScorable);
        mGrindScorable.Reset();
    }
}

/**
  \brief Starts a grind trick named after the grind the physics reports (nothing for an invalid id).
  \param newScorableID  The grind's scorable.
*/
// 0x82F93848
void GrindCollector::StartNewTrick(EScorableID newScorableID)
{
    if (IsValidScorableID(newScorableID))
    {
        StartScorable(GetPhysOutVar(mPhysOut, Filtered, SkatingGrindName_Scoring), newScorableID, 1.0f, &mGrindScorable,
                      TheSimulation::Get().GetGameTick(), 0.0f);
        mScoreHolder->AttemptToAnnounceTrickBeginning(mGrindScorable);
    }
}

/**
  \brief Follows the physics' grind: starts a new grind trick when the grind changes, then scores the
         grind's length and time once its beginning is announced.
*/
// 0x82F93940
void GrindCollector::Update2_TrickAnalysis()
{
    const EScorableID grindScorableID = GetPhysOutVar(mPhysOut, Filtered, GrindScorableID);
    if (grindScorableID != mGrindScorable.GetScorableID())
    {
        EndCurrentTrick();
        StartNewTrick(grindScorableID);
    }

    mScoreHolder->UpdateActiveScorable(mGrindScorable);

    const bool isEligibleForScoring = mGrindScorable.IsValid() && mGrindScorable.IsBeginningAnnounced();
    mGrindTracker.Update(true, isEligibleForScoring, mGrindScorable.GetPointRateScalar(), mGrindScorable.GetScorableID());
    mScoreHolder->AddToTrickScore(mGrindScorable.GetScorableID(), mGrindTracker.GetScore());
}

/**
  \brief A grind always counts toward an activity sequence.
*/
// 0x82F8A858
bool GrindCollector::IsActivitySequenceWorthy(bool wasInSequence) const
{
    return true;
}

/**
  \brief Fraction of the line timer a grind uses up (GrindLineCountdown).
*/
// 0x82F8C830
float GrindCollector::GetLineDecrimentFraction() const
{
    return mScoring2_states.GrindLineCountdown();
}

/**
  \brief Fraction of the momentum meter a grind uses up (GrindMomentumCountdown).
*/
// 0x82F8C840
float GrindCollector::GetMomentumDecrimentFraction() const
{
    return mScoring2_states.GrindMomentumCountdown();
}

/**
  \brief Writes the grinding state and the current grind length to the scoring2 physics output.
*/
// 0x82F8C850
void GrindCollector::FillPhysOut()
{
    mPhysOut->GetScoring2()->SetIsInState_Grinding(true);
    mPhysOut->GetScoring2()->SetCurrentGrindLength(mGrindTracker.GetTotalDistance());
}

/**
  \brief Prints the grind tracker on the debug overlay.
  \param textX     Column of the text.
  \param outTextY  Row of the text; advanced by each line printed.
*/
// 0x82F8FEF0
void GrindCollector::DebugDraw(int textX, int &outTextY) const
{
    mGrindTracker.DebugDraw(textX, outTextY, "Grind");
}

} // namespace Score
} // namespace Sk8
