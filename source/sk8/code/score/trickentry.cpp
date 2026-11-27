// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TrickEntry: one performed trick of a sequence; collects its metrics and scores it when it lands.

#include "trickentry.h"

#include "juice/juiceskatesimmanager.h"
#include "scaffold/util/singletonholder.h"
#include "physics/physdata.h"

typedef SingletonHolder<Juice::SkateSimManager::JuiceSkateSimManager, DynamicMemorySingletonTypeTraits<Juice::SkateSimManager::JuiceSkateSimManager> > JuiceSkateSimManagerSingleton;

#define SCORING_WARNING(expr, ...) \
    if (!(expr)) { XCORE_PRINT("Scoring", "[Scoring][WARNING] (%s): ", #expr); XCORE_PRINT("Scoring", __VA_ARGS__); }

namespace Sk8 {
namespace Score {








/// The enumerator name of a trick status (no range check).
// 0x82F80F88
const char *TrickStatusToString(ETrickStatus trickStatus)
{
    static const char *sTrickStatusNames[] =
    {
        "eTrickStatusInvalid",
        "eTrickStatusInProgress",
        "eTrickStatusLanded",
        "eTrickStatusTransitioned",
        "eTrickStatusWipedOut",
        "eTrickStatusMax",
    };

    return sTrickStatusNames[trickStatus];
}

/// An unnamed trick in progress, without scoring settings.
// 0x82F87C98
TrickEntry::TrickEntry()
    : mTrickName(Sk8::Physics::AnimOutTrickData::kInvalidTrick)
    , mTrickStatus(eTrickStatusInProgress)
    , mScore(0)
    , mScoreMultiplier(1)
    , mStartedSwitched(false)
{
}

// 0x82F83838
TrickEntry::~TrickEntry()
{
}



/// Starts the entry as trick trickData in progress, scored with trickScoringSettings times scoreMultiplier.
// 0x82F87DE0
void TrickEntry::Start(const Sk8::Physics::AnimOutTrickData &trickData, const TrickScoringSettings &trickScoringSettings, unsigned int scoreMultiplier, bool startedSwitched)
{
    mScoreMultiplier = scoreMultiplier;
    mScore = 0;
    mTrickName = trickData.mName;
    mTrickStatus = eTrickStatusInProgress;

    for (int i = 0; i < MAX_METRICS_PER_TRICK; ++i)
    {
        mMetrics[i].Reset();
    }

    mScoringSettings.Set(trickScoringSettings);
    mStartedSwitched = startedSwitched;
}

/// Scores the trick from its scoring settings and metrics (0 without valid settings).
// 0x82F84BE0
void TrickEntry::CalculateReward()
{
    if (mScoringSettings.IsValid())
    {
        // The base score, plus the juice trick bonus when enabled, plus each set metric's points
        // per unit times its value, all times the score multiplier.
        mScore = mScoringSettings.GetBaseScore();

        Juice::SkateSimManager::JuiceSkateSimManager &juiceSkateSim = JuiceSkateSimManagerSingleton::Get();
        if (juiceSkateSim.GetEnableTrickBonus() == true)
        {
            mScore += juiceSkateSim.GetTrickBonusAmount();
        }

        for (int i = 0; i < MAX_METRICS_PER_TRICK; ++i)
        {
            if (mMetrics[i].GetType() != eTrickMetricTypeNone)
            {
                // Metrics count by magnitude: a negative yaw or pitch scores like a positive one.
                float metricValue = fabsf(mMetrics[i].GetFloatValue());
                mScore += static_cast<int>(mScoringSettings.GetMetricPoints(i) * metricValue);
            }
        }

        mScore *= mScoreMultiplier;
    }
    else
    {
        mScore = 0;
    }
}












// 0x82F84D80
void TrickEntry::UpdateReward()
{
    CalculateReward();
}

// 0x82F84D88
bool TrickEntry::Land()
{
    if (IsEligibleForScoring())    // not scored yet, not wiped out
    {
        mTrickStatus = eTrickStatusLanded;

        CalculateReward();

        return true;
    }

    return false;
}

// 0x82F84E30
bool TrickEntry::Transition()
{
    if (IsEligibleForScoring())    // not scored yet, not wiped out: it turns into another trick
    {
        mTrickStatus = eTrickStatusTransitioned;

        CalculateReward();

        return true;
    }

    return false;
}

/// Wipes the trick out (no score); a trick already scored is warned about.
// 0x82F83840
bool TrickEntry::Wipeout()
{
    SCORING_WARNING(!HasBeenScored(), "Wipeout() But already been scored! mTrickStatus = '%s'\n", TrickStatusToString(mTrickStatus));

    if (!HasWipedOut())
    {
        mTrickStatus = eTrickStatusWipedOut;
        mScore = 0;

        return true;
    }

    return false;
}


// 0x82F84ED8
bool TrickEntry::EndTrickSequence()
{
    if (IsEligibleForScoring())    // not scored yet, not wiped out: the sequence ends with it
    {
        mTrickStatus = eTrickStatusTransitioned;

        CalculateReward();

        return true;
    }

    return false;
}



// 0x82F80FA8
void TrickEntry::UpdateMetric(ETrickMetricType metricType, float metricVal)
{
    // Only a metric the trick's scoring settings list is kept.
    if (mScoringSettings.IsValid())
    {
        for (int i = 0; i < MAX_METRICS_PER_TRICK; ++i)
        {
            if (metricType == mScoringSettings.GetMetricType(i))
            {
                mMetrics[i].Set(metricType, metricVal);
                break;
            }
        }
    }
}

} // namespace Score
} // namespace Sk8
