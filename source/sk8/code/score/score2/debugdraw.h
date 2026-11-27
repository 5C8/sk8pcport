// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::Score2DebugDraw: on-screen debug display of the score2 system.

#ifndef SCORE_SCORE2_DEBUGDRAW_H
#define SCORE_SCORE2_DEBUGDRAW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/finitehistory.h"
#include "util/simpledatastructures.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

class LineTimer;
class MomentumMeter;
class Nursary;
class ScoreHolder;

/// Debug overlay of the score2 system: DoIt draws the collector's score and the histories of tricks
/// begun, ended and converted from and to (Reset clears them) as text, using DrawScorableHistory and
/// DrawScorableCollection for each list.
class Score2DebugDraw
{
    Sk8::Physics::PhysOut *mPhysOut;
    ScoreHolder *mScoreHolder;
    LineTimer *mLineTimer;
    MomentumMeter *mMomentumMeter;
    Sk8::FiniteHistory<Scorable,4> mTricksBegunHistory;
    Sk8::FiniteHistory<Scorable,4> mTricksEndedHistory;
    Sk8::FiniteHistory<Scorable,4> mTricksConvertedFromHistory;
    Sk8::FiniteHistory<Scorable,4> mTricksConvertedToHistory;

public:
    Score2DebugDraw(Sk8::Physics::PhysOut *physOut, ScoreHolder *scoreHolder, LineTimer *lineTimer, MomentumMeter *momentumMeter);

    void Reset();

    void DoIt(Nursary *currentCollector);
};

void DrawScorableHistory(const Sk8::FiniteHistory<Scorable,4> &scorableHistory, int x, int &outTextY, xcore::tRGBA baseTextColor);

void DrawScorableCollection(const Sk8::Quicklist<Scorable,4> &scorableHistory, int x, int &outTextY, xcore::tRGBA textColor);

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_DEBUGDRAW_H
