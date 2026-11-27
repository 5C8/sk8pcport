// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The scoring system's output: the trick, sequence and line results it reports each frame.

#ifndef SCORE_SCOREOUTDATA_H
#define SCORE_SCOREOUTDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "tricklist.h"
#include "trickmetric.h"
#include "trickscoringsettings.h"

namespace Sk8 {
namespace Score {

class LineScorer;
class SequenceScorer;
class TrickEntry;

namespace Output {

/// The result of a line (a run of sequences), copied from a LineScorer: score, length in seconds
/// and multiplier.
class LineData
{
    int mScore;
    float mTimeInSeconds;
    Sk8::Score::EMultiplier mMultiplier;

public:
    // 0x82D55440
    LineData()
    {
        Reset();
    }

    // 0x82D55480
    ~LineData()
    {
    }

    // 0x82D55488
    int GetScore() const
    {
        return mScore;
    }

    float GetTimeInSeconds() const;

    // 0x82D55498
    Sk8::Score::EMultiplier GetMultiplier() const
    {
        return mMultiplier;
    }

    void Reset();

    void Set(const Sk8::Score::LineScorer *lineScorer);
};

/// A line result and whether one was reported (set by Set, cleared by Reset).
class LineEvent
{
    LineData mLineData;
    bool mbIsSet;

public:
    // 0x82D554A8
    LineEvent()
    {
        Reset();
    }

    // 0x82D554F0
    ~LineEvent()
    {
    }

    // 0x82D554F8
    bool IsSet() const
    {
        return mbIsSet;
    }

    // 0x82D55508
    const LineData *GetLineData() const
    {
        return &mLineData;
    }

    void Set(const Sk8::Score::LineScorer *lineScorer);

    void Reset();
};

/// One scored trick as the output reports it, copied from a TrickEntry: name (and its HAL string),
/// score, index into the trick table, type, metrics and whether it started switch.
class TrickData
{
    Util::FastString<36> mName;
    const char *mNameHal;
    int mScore;
    int mTrickIndex;
    Sk8::Score::ETrickType mType;
    Sk8::Score::TrickMetric mMetrics[7];
    bool mStartedSwitched;

public:
    // 0x82D654C0
    TrickData()
    {
        Reset();
    }

    // 0x82D5A078
    ~TrickData()
    {
    }

    void Set(const Sk8::Score::TrickEntry *trick);

    void Reset();

    unsigned int GetTrickString(char *&outString, unsigned int &outStringMaxLength) const;

    bool GetFloatMetric(Sk8::Score::ETrickMetricType metricType, float &outFloatVal) const;

    // 0x827F0268
    const Util::FastString<36> &GetName() const
    {
        return mName;
    }

    // 0x82D553F8
    const char *GetNameHal() const
    {
        return mNameHal;
    }

    // 0x82D55408
    int GetScore() const
    {
        return mScore;
    }

    int GetTrickIndex() const;

    // 0x827F0270
    Sk8::Score::EScorableID GetTrickScorable() const
    {
        if (mTrickIndex >= 0)
        {
            Sk8::Score::TrickScoringSettings trickSettings(mTrickIndex);
            return trickSettings.GetScorableID();
        }
        return eScorableID_INVALID;
    }

    // 0x827F0300
    Sk8::Score::ETrickType GetType() const
    {
        return mType;
    }

    bool GetStartedSwitched() const;
};

/// A scored sequence (tricks linked into one combo), copied from a SequenceScorer: the count of each
/// trick done, the first four tricks, the stored and total trick counts, score and start tick.
class SequenceData
{
    Sk8::Score::TrickList mTrickList;
    TrickData mTricks[4];
    int mStoredTrickCount;
    int mTotalTrickCount;
    int mScore;
    unsigned int mStartTick;
    friend class Sk8::Score::SequenceScorer;    // FillOutSequenceData writes the members directly.
public:
    // 0x82D655B8
    SequenceData()
    {
        Reset();
    }

    // 0x82D5A0E0
    ~SequenceData()
    {
    }

    void Reset();

    unsigned int GetSequenceString(char *outString, unsigned int outStringMaxLength) const;

    const Sk8::Score::TrickList &GetTrickList() const;

    const TrickData *GetTrickData(int) const;

    int GetStoredTrickCount() const;

    // 0x82D55418
    int GetTotalTrickCount() const
    {
        return mTotalTrickCount;
    }

    int GetScore() const;

    unsigned int GetStartTick() const;
};

/// A sequence result and whether one was reported (set by Set, cleared by Reset).
class SequenceEvent
{
    SequenceData mSequenceData;
    bool mbIsSet;

public:
    // 0x82D65618
    SequenceEvent()
    {
        Reset();
    }

    // 0x82D5A150
    ~SequenceEvent()
    {
    }

    // 0x82D55428
    bool IsSet() const
    {
        return mbIsSet;
    }

    // 0x82D55438
    const SequenceData *GetSequenceData() const
    {
        return &mSequenceData;
    }

    void Set(const Sk8::Score::SequenceScorer *sequenceScorer);

    void Reset();
};

/// A trick result and whether one was reported (set by Set, cleared by Reset).
class TrickEvent
{
    TrickData mSequenceData;
    bool mbIsSet;

public:
    // 0x82D65570
    TrickEvent()
    {
        Reset();
    }

    // 0x82D5A0D8
    ~TrickEvent()
    {
    }

    // 0x827F0310
    bool IsSet() const
    {
        return mbIsSet;
    }

    // 0x827F0320
    const TrickData *GetTrickData() const
    {
        return &mSequenceData;
    }

    void Set(const Sk8::Score::TrickEntry *trick);

    void Reset();
};

} // namespace Output
} // namespace Score
} // namespace Sk8

#endif // SCORE_SCOREOUTDATA_H
