// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LineScorer: banks sequence scores into the line score and runs the line timer and multiplier.

#include "linescorer.h"

#include "main/sk8units.h"
#include "physics/output/data/physout_scoring.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Score {

/**
  \brief Creates an empty line (no score, timer stopped, multiplier x1).
*/
// 0x82F81F60
LineScorer::LineScorer()
{
    // The binary clears mPhysicsOut first, then the line (Reset inlined).
    mPhysicsOut = NULL;
    Reset();
}

// 0x82F7FAA0
LineScorer::~LineScorer()
{
}

/**
  \brief Drops the current line without reporting it.
*/
// 0x82F7FAA8
void LineScorer::Reset()
{
    mScore = 0;
    mTimer = 0;
    mMultiplier = eMultiplier_One;
}

/**
  \brief Score factor of a multiplier step.
  \param multiplier  The step (eMultiplier_One to eMultiplier_Three).
  \return            1.0 for eMultiplier_One, rising by 0.5 per step to 3.0.
*/
// 0x82F7FAC8
static float CalcMultiplier(EMultiplier multiplier)
{
    return (float)multiplier * 0.5f + 1.0f;
}

/**
  \brief Banks a finished sequence into the line.

  The sequence score is added scaled by the current multiplier; then the line timer gets
  LineTimerSecondsRewarderPerPoint seconds per point (capped at LineTimerMaxSeconds), and the
  multiplier for the next sequence is set from how full the timer is.

  \param sequenceScore  Score of the sequence just landed.
*/
// 0x82F846F8
void LineScorer::AddSequence(int sequenceScore)
{
    const float points = (float)sequenceScore;
    const float ticksPerSecond = (float)kUpdateHz;

    mScore += (int)(CalcMultiplier(mMultiplier) * points);

    // Line timer reward in ticks per point (the binary scales the seconds first, then the points).
    const float rewardTicksPerPoint = TheGlobalAttributeCollection::Get().scoring_general_default->LineTimerSecondsRewarderPerPoint()
                                      * ticksPerSecond;
    const int timerBonus = (int)(rewardTicksPerPoint * points);
    if (timerBonus > 0)
        mTimer += timerBonus;

    const int maxTimer = (int)(TheGlobalAttributeCollection::Get().scoring_general_default->LineTimerMaxSeconds() * ticksPerSecond);
    if (mTimer > maxTimer)
        mTimer = maxTimer;

    // The timer's fill picks the multiplier step: empty is x1, full is x3. The small bias keeps
    // exact step boundaries from rounding down.
    int multiplier = (int)(((float)mTimer / (float)maxTimer + 0.0001f) * (float)eMultiplier_Three);
    if (multiplier < 0)
    {
        mMultiplier = eMultiplier_One;
    }
    else
    {
        if (multiplier > eMultiplier_Three)
            multiplier = eMultiplier_Three;
        mMultiplier = (EMultiplier)multiplier;
    }
}

/**
  \brief Ends the line: reports it as the completed line event and starts a new, empty one.
*/
// 0x82F81F80
void LineScorer::EndLine()
{
    mPhysicsOut->mCompletedLineEvent.Set(this);
    mScore = 0;
    mTimer = 0;
    mMultiplier = eMultiplier_One;
}

/**
  \brief Runs the line timer down; the line ends when it reaches zero.
  \param numTicks  Simulation ticks elapsed.
*/
// 0x82F81FE0
void LineScorer::CountdownTimer(int numTicks)
{
    if (mTimer > 0)
    {
        mTimer -= numTicks;
        if (mTimer <= 0)
            EndLine();
    }
}

/**
  \brief A wipeout ends the line and flags the wipeout in the scoring output.
*/
// 0x82F82058
void LineScorer::Wipeout()
{
    EndLine();
    mPhysicsOut->mWipedOut = true;
}

/**
  \brief Starts a physics update writing into the given scoring output.
  \param outScoringData  Scoring output of this update.
*/
// 0x82F7FB00
void LineScorer::StartUpdate(Sk8::Physics::PhysOut_Scoring *outScoringData)
{
    mPhysicsOut = outScoringData;
}

/**
  \brief Ends the physics update (no output until the next StartUpdate).
*/
// 0x82F7FB10
void LineScorer::EndUpdate()
{
    mPhysicsOut = NULL;
}

} // namespace Score
} // namespace Sk8
