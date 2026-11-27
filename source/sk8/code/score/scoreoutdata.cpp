// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::Output: the trick, sequence and line results the score code reports.

#include "scoreoutdata.h"

#include "linescorer.h"
#include "sequencescorer.h"
#include "trickentry.h"
#include "physics/physdata.h"
#include "physics/phystypes.h"
#include "util/stringutils.h"

namespace Sk8 {
namespace Score {
namespace Output {

/// Copies a scored trick.
// 0x82F86FD0
void TrickData::Set(const Sk8::Score::TrickEntry *trick)
{
    mName = trick->GetTrickName();
    mNameHal = trick->GetTrickNameHal();
    mScore = trick->GetScore();
    mTrickIndex = trick->GetTrickIndex();
    mType = trick->GetTrickType();

    for (int i = 0; i < MAX_METRICS_PER_TRICK; ++i)
    {
        mMetrics[i] = *trick->GetMetric(i);
    }
    mStartedSwitched = trick->GetStartedSwitched();
}

/// No trick: the invalid trick name, no score, index -1, no metrics.
// 0x82F87118
void TrickData::Reset()
{
    mName = Sk8::Physics::AnimOutTrickData::kInvalidTrick;
    mNameHal = NULL;
    mScore = 0;
    mTrickIndex = -1;
    mType = eTrickTypeNone;

    for (int i = 0; i < MAX_METRICS_PER_TRICK; ++i)
    {
        mMetrics[i].Reset();
    }
    mStartedSwitched = false;
}

/**
  \brief Appends the trick to a debug string: its name, then each metric set (" %2.2f%c", the value
         and its unit suffix).
  \param outString           Where to write; advanced past what was written.
  \param outStringMaxLength  Room left at outString; reduced by what was written.
  \return                    The number of characters written.
*/
// 0x82F871E8
unsigned int TrickData::GetTrickString(char *&outString, unsigned int &outStringMaxLength) const
{
    char nameString[Util::FastString<36>::MAX_SIZE];
    mName.ToUpperString(nameString);

    unsigned int length = Sk8::StringUtils::SequentialStringOutput(outString, outStringMaxLength, "%s", nameString);

    for (int i = 0; i < MAX_METRICS_PER_TRICK; ++i)
    {
        if (mMetrics[i].IsSet())
        {
            length += Sk8::StringUtils::SequentialStringOutput(outString, outStringMaxLength, " %2.2f%c", mMetrics[i].GetFloatValue(), mMetrics[i].GetSuffix());
        }
    }
    return length;
}

/// The value of the trick's metric of type metricType in outFloatVal (0 when the trick has no such
/// metric); returns whether it has one.
// 0x82F7FD30
bool TrickData::GetFloatMetric(Sk8::Score::ETrickMetricType metricType, float &outFloatVal) const
{
    for (int i = 0; i < MAX_METRICS_PER_TRICK; ++i)
    {
        if (mMetrics[i].IsSet() && mMetrics[i].GetType() == metricType)
        {
            outFloatVal = mMetrics[i].GetFloatValue();
            return true;
        }
    }

    outFloatVal = 0.0f;
    return false;
}

/// Reports a scored trick (once a frame: a second Set in the same frame asserts).
/// trick: the trick to report.
// 0x82F87668
void TrickEvent::Set(const Sk8::Score::TrickEntry *trick)
{
    XCORE_ASSERT_MSG(!(mbIsSet), "Overwriting set trick event in this frame!");
    mbIsSet = true;
    mSequenceData.Set(trick);
}

// 0x82F876E0
void TrickEvent::Reset()
{
    mbIsSet = false;
    mSequenceData.Reset();
}

/// No sequence: no trick counts, no tricks, no score.
// 0x82F876F0
void SequenceData::Reset()
{
    mTrickList.Reset();

    for (int i = 0; i < 4; ++i)
    {
        mTricks[i].Reset();
    }
    mStoredTrickCount = 0;
    mTotalTrickCount = 0;
    mScore = 0;
    mStartTick = 0;
}

/**
  \brief Writes the sequence as a debug string: its last two tricks, joined by " to ", and its score.
  \param outString           Where to write.
  \param outStringMaxLength  Room at outString.
  \return                    The number of characters written.
*/
// 0x82F87808
unsigned int SequenceData::GetSequenceString(char *outString, unsigned int outStringMaxLength) const
{
    XCORE_ASSERT_MSG(outString != NULL && outStringMaxLength > 0, "Invalid output string");

    int firstTrick = 0;
    unsigned int length = 0;

    if (mStoredTrickCount > 0)
    {
        // Only the last two tricks are written; "... to " stands for the ones before them (and for
        // tricks the sequence did not store).
        if (mStoredTrickCount > 2)
        {
            firstTrick = mStoredTrickCount - 2;
        }

        if (mTotalTrickCount > mStoredTrickCount || firstTrick > 0)
        {
            length = Sk8::StringUtils::SequentialStringOutput(outString, outStringMaxLength, "... to ");
        }

        // Each trick with its metrics (GetTrickString), joined by " to ".
        for (int i = firstTrick; i < mStoredTrickCount; ++i)
        {
            length += mTricks[i].GetTrickString(outString, outStringMaxLength);

            if (i < mStoredTrickCount - 1)
            {
                length += Sk8::StringUtils::SequentialStringOutput(outString, outStringMaxLength, " to ");
            }
        }
        length += Sk8::StringUtils::SequentialStringOutput(outString, outStringMaxLength, " - %d", mScore);
    }
    else
    {
        // No tricks: an empty string.
        *outString = '\0';
    }
    return length;
}

/**
  \brief Reports a scored sequence (once a frame: a second Set in the same frame asserts).
  \param sequenceScorer  The scorer that fills out the sequence data.
*/
// 0x82F88590
void SequenceEvent::Set(const Sk8::Score::SequenceScorer *sequenceScorer)
{
    XCORE_ASSERT_MSG(!(mbIsSet), "Overwriting set sequence event in this frame!");
    mbIsSet = true;
    sequenceScorer->FillOutSequenceData(&mSequenceData);
}

/// No sequence reported.
// 0x82F87980
void SequenceEvent::Reset()
{
    mSequenceData.Reset();
    mbIsSet = false;
}

/// No line: no score, no time, multiplier one.
// 0x82F7FDC8
void LineData::Reset()
{
    mTimeInSeconds = 0.0f;
    mScore = 0;
    mMultiplier = eMultiplier_One;
}

/**
  \brief Copies a line's score, length and multiplier.
  \param lineScorer  The line's scorer (its timer counts simulation ticks).
*/
// 0x82F7FDF0
void LineData::Set(const Sk8::Score::LineScorer *lineScorer)
{
    mScore = lineScorer->GetScore();
    mTimeInSeconds = lineScorer->GetTimerTicks() * kUpdateTime;
    mMultiplier = lineScorer->GetMultiplier();
}

/// Reports a finished line (once a frame: a second Set in the same frame asserts).
/// lineScorer: the line's scorer.
// 0x82F7FE40
void LineEvent::Set(const Sk8::Score::LineScorer *lineScorer)
{
    XCORE_ASSERT_MSG(!(mbIsSet), "Overwriting set line event in this frame!");
    mbIsSet = true;
    mLineData.Set(lineScorer);
}

// 0x82F7FEF0
void LineEvent::Reset()
{
    mLineData.Reset();
    mbIsSet = false;
}

} // namespace Output
} // namespace Score
} // namespace Sk8
