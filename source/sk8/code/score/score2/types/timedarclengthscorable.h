// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TimedArcLengthScorable: scores a skater state by the time spent in it and the distance the board travels.

#ifndef SCORE_SCORE2_TYPES_TIMEDARCLENGTHSCORABLE_H
#define SCORE_SCORE2_TYPES_TIMEDARCLENGTHSCORABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_physics.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "score/score2/nursary/scoreholder.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

/// Scores a state the skater stays in for a while (grind, manual, powerslide, grab), 48 bytes: while in
/// the state it accumulates the time and the deck's arc length, earns points from a distance graph (T)
/// and a time graph (U), and hands the score to the ScoreHolder when the state ends.
template <typename T, typename U>
class TimedArcLengthScorable
{
    rw::math::vpu::Vector3 mLastPos;
    float mMetric_TotalTime;
    float mMetric_TotalDistance;
    float mScore;
    Sk8::Physics::PhysOut *mPhysOut;
    ScoreHolder *mScoreHolder;
    const T &mDistanceScorer;
    const U &mTimeScorer;
    unsigned int mInState : 1;
    unsigned int mJustEnteredState : 1;
    unsigned int mJustExitedState : 1;

public:
    TimedArcLengthScorable(Sk8::Physics::PhysOut *physOut, ScoreHolder *scoreHolder, const T &distanceScorer, const U &timeScorer);

    void Reset();

    void Update(bool inState, bool isEligibleForScoring, float pointRateScalar, EScorableID scorableID);

    void ForceExitAndScore(EScorableID scorableID, float tappedScore);

    // 0x82F8AF20: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
    bool InState() const { return mInState; }

    // 0x82F8AF30: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
    bool JustEnteredState() const { return mJustEnteredState != 0; }
    // 0x82F8AF40: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
    bool JustExitedState() const { return mJustExitedState != 0; }
    // 0x82F8AF50: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
    float GetScore() const { return mScore; }
    float GetTotalTime() const;
    // 0x82F8AF60: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
    float GetTotalDistance() const { return mMetric_TotalDistance; }

    void DebugDraw(int textX, int &outTextY, const char *scorableName) const;
};

/**
  \brief Creates the scorable outside its state, with nothing accumulated.
  \param physOut         The skater's physics output (deck position, timestep).
  \param scoreHolder     Receives the score when the state ends.
  \param distanceScorer  Graph of points over the total distance travelled.
  \param timeScorer      Graph of points per second over the total time in the state.
*/
// 0x82F8D7F8: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
template <typename T, typename U>
inline TimedArcLengthScorable<T, U>::TimedArcLengthScorable(Sk8::Physics::PhysOut *physOut, ScoreHolder *scoreHolder, const T &distanceScorer, const U &timeScorer)
: mPhysOut(physOut)
, mScoreHolder(scoreHolder)
, mDistanceScorer(distanceScorer)
, mTimeScorer(timeScorer)
{
    Reset();
}

/**
  \brief Clears the totals, the score and the state flags (the last position is kept).
*/
// 0x82F8B020: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
template <typename T, typename U>
inline void TimedArcLengthScorable<T, U>::Reset()
{
    mMetric_TotalDistance = 0.0f;
    mMetric_TotalTime = 0.0f;
    mScore = 0.0f;
    mInState = 0;
    mJustEnteredState = 0;
    mJustExitedState = 0;
}

/**
  \brief Leaves the state now and scores it, with at least the score of a tap trick.
  \param scorableID   The scorable the score is ended as.
  \param tappedScore  The least score to give.
*/
// 0x82F91570: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
template <typename T, typename U>
inline void TimedArcLengthScorable<T, U>::ForceExitAndScore(EScorableID scorableID, float tappedScore)
{
    mScore = (mScore - tappedScore >= 0.0f) ? mScore : tappedScore;
    Update(false, false, 0.0f, scorableID);
}

/**
  \brief Advances one frame.
  \param inState               True while the skater is in the scored state.
  \param isEligibleForScoring  False to track the state without earning points (and without
                               accumulating time or distance).
  \param pointRateScalar       Scale of the points earned this frame.
  \param scorableID            The scorable the score is ended as when the state is left.
*/
// 0x82F91300: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
template <typename T, typename U>
inline void TimedArcLengthScorable<T, U>::Update(bool inState, bool isEligibleForScoring, float pointRateScalar, EScorableID scorableID)
{
    mJustEnteredState = 0;
    mJustExitedState = 0;

    if (inState)
    {
        const float previousDistance = mMetric_TotalDistance;
        const rw::math::vpu::Vector3 &deckPosition = GetPhysOutVar(mPhysOut, SkateboardReckoning, DeckPosition);

        if (mInState)
        {
            if (isEligibleForScoring)
            {
                mMetric_TotalDistance += rw::math::vpu::Magnitude(deckPosition - mLastPos);
                mMetric_TotalTime += GetPhysOutVar(mPhysOut, Physics, Timestep);
            }
        }
        else
        {
            mMetric_TotalDistance = 0.0f;
            mMetric_TotalTime = 0.0f;
            mInState = 1;
            mJustEnteredState = 1;
        }

        mLastPos = deckPosition;

        if (isEligibleForScoring)
        {
            // Distance earns the gain of its graph over this frame's travel (never negative); time
            // earns its graph's value as a rate per second.
            const float previousDistancePoints = mDistanceScorer.Evaluate(previousDistance);
            const float distancePoints = mDistanceScorer.Evaluate(mMetric_TotalDistance) - previousDistancePoints;
            const float timePointRate = mTimeScorer.Evaluate(mMetric_TotalTime);
            mScore += (GetPhysOutVar(mPhysOut, Physics, Timestep) * timePointRate + ((-distancePoints >= 0.0f) ? 0.0f : distancePoints)) * pointRateScalar;
        }
    }
    else
    {
        if (mInState)
        {
            mJustExitedState = 1;
            mScoreHolder->EndTrick(scorableID, mScore);
        }
        mScore = 0.0f;
    }

    mInState = inState;
}

/**
  \brief Prints the total time, distance and score on the debug overlay.
  \param textX         Left edge of the text.
  \param outTextY      Line position, advanced past the line.
  \param scorableName  Label printed first.
*/
// 0x82F8D840: <Sk8::PointNegGraphData8,Sk8::PointNegGraphData8>
template <typename T, typename U>
inline void TimedArcLengthScorable<T, U>::DebugDraw(int textX, int &outTextY, const char *scorableName) const
{
    SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().PrintTextLine(
        textX, outTextY, "%s: %2.2fs %2.2fm: %2.2f", scorableName, mMetric_TotalTime, mMetric_TotalDistance, mScore);
}

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_TYPES_TIMEDARCLENGTHSCORABLE_H
