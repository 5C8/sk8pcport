// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TrickEntry: one performed trick in the trick list (name, status, score, metrics, scoring settings).

#ifndef SCORE_TRICKENTRY_H
#define SCORE_TRICKENTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trickmetric.h"
#include "trickscoringsettings.h"
#include "scaffold/util/FastString.h"
#include "xcore/impl/assert.h"
#include "score/scoreoutdata.h"
#line 17

namespace Sk8 {
namespace Physics {

struct AnimOutTrickData;

} // namespace Physics

namespace Score {

// Size of TrickEntry::mMetrics (the name the binary's GetMetric assert spells; no definition survives).
enum { MAX_METRICS_PER_TRICK = 7 };

/// A trick the skater performed: started from the animation's trick data with its scoring settings,
/// it collects metric values while in progress and is scored when it lands, transitions into another
/// trick or ends the sequence (a wipeout leaves it unscored).
class TrickEntry
{
    Util::FastString<36> mTrickName;
    ETrickStatus mTrickStatus;
    int mScore;
    unsigned int mScoreMultiplier;
    TrickMetric mMetrics[7];
    TrickScoringSettings mScoringSettings;
    bool mStartedSwitched;

public:
    TrickEntry();

    ~TrickEntry();

    void Start(const Sk8::Physics::AnimOutTrickData &trickData, const TrickScoringSettings &trickScoringSettings, unsigned int scoreMultiplier, bool startedSwitched);

    bool Land();

    bool Transition();

    bool Wipeout();

    bool EndTrickSequence();

    void UpdateReward();

    void UpdateMetric(ETrickMetricType metricType, float metricVal);

    // 0x82F7F750
    bool IsValid() const
    {
        return mTrickStatus > eTrickStatusInvalid && mTrickStatus < eTrickStatusMax;
    }

    bool IsInProgress() const;

    // 0x82D553C8
    bool HasBeenScored() const
    {
        return mTrickStatus == eTrickStatusLanded || mTrickStatus == eTrickStatusTransitioned;
    }

    // 0x82F7F780
    bool HasWipedOut() const
    {
        return mTrickStatus == eTrickStatusWipedOut;
    }

    // 0x82F7F7A0
    bool IsEligibleForScoring() const
    {
        return !HasWipedOut() && !HasBeenScored();
    }

    // 0x82F7F7F0
    const Util::FastString<36> &GetTrickName() const
    {
        return mTrickName;
    }

    // 0x82F7F7F8
    const char *GetTrickNameHal() const
    {
        if (mScoringSettings.IsValid())
            return mScoringSettings.GetTrickNameHal();
        else
            return NULL;
    }

    // 0x82F7F890
    int GetScore() const
    {
        return mScore;
    }

    // 0x82F7F8A0
    ETrickType GetTrickType() const
    {
        if (mScoringSettings.IsValid())
            return mScoringSettings.GetTrickType();
        else
            return eTrickTypeNone;
    }

    // 0x82F7F938
    int GetTrickIndex() const
    {
        if (mScoringSettings.IsValid())
            return mScoringSettings.GetTrickIndex();
        else
            return -1;
    }

    // 0x82F7F9D0
    bool GetStartedSwitched() const
    {
        return mStartedSwitched;
    }

    bool IsTrickLongEnough() const;

    // 0x82F7F6C8
    const TrickMetric *GetMetric(int i) const
    {
#line 56
        XCORE_ASSERT((i >= 0) && (i < MAX_METRICS_PER_TRICK));
        return &mMetrics[i];
    }

private:
    void CalculateReward();
};

const char *TrickStatusToString(ETrickStatus trickStatus);

} // namespace Score
} // namespace Sk8

#endif // SCORE_TRICKENTRY_H
