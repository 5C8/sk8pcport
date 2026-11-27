// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The tap detector: recognises a quick flick of a stick axis and scores how far it went.

#include "tapdetector.h"

/// A tap ends when the axis comes back inside this fraction of the start threshold.
static const float kReturnThresholdScalar = 0.670000017f;

namespace Sk8 {
namespace Input {

/**
  \brief A detector with the given thresholds.
  \param threshold          Deflection that starts a tap.
  \param fullScore          Accumulated deflection that scores 1.
  \param timeoutNumUpdates  Updates after which a tap that has not ended times out.
*/
// 0x82A80348
TapDetector::TapDetector(const float threshold, const float fullScore, const int timeoutNumUpdates)
    : mThreshold(threshold),
      mReturnThreshold(threshold * kReturnThresholdScalar),
      mFullScore(fullScore),
      mTimeout(timeoutNumUpdates)
{
    Reset();
}

/**
  \brief A detector with the default thresholds (0.05, full score 8, timeout 60 updates).
*/
// 0x82A80390
TapDetector::TapDetector()
    : mThreshold(GetDefaultThreshold()),
      mReturnThreshold(GetDefaultThreshold() * kReturnThresholdScalar),
      mFullScore(GetDefaultFullScore()),
      mTimeout(GetDefaultTimeout())
{
    Reset();
}

/**
  \brief Drops the tap in progress.
*/
// 0x82A7D8D8
void TapDetector::Reset()
{
    mTotalDeflection = 0.0f;
    mIsAccumulating = false;
    mAccumulationUpdates = 0;
}

/**
  \brief Biases a score in [-1, 1] towards its ends: the mean of the score and its signed square.
*/
// 0x82A7D900
float TapDetector::BiasResult(float rawScore)
{
    const float signedSquare = rawScore > 0.0f ? rawScore * rawScore : -(rawScore * rawScore);
    return (signedSquare + rawScore) * 0.5f;
}

/**
  \brief Feeds one update's axis value. A tap starts when the value leaves [-mThreshold, mThreshold], accumulates
         while it stays beyond the return threshold on the same side, and is scored when it comes back: the total
         deflection over mFullScore, limited to [-1, 1] and biased (BiasResult). A tap that lasts longer than
         mTimeout updates is dropped unscored.
  \param input  The axis value.
  \return       Whether a tap ended this update, its score, and whether the tap in progress timed out.
*/
// 0x82A7D938
TapResult TapDetector::Update(float input)
{
    TapResult result;
    result.mTapDetected = false;
    result.mTimedOut = mAccumulationUpdates > mTimeout;

    if (mIsAccumulating)
    {
        // The tap lasts while the axis stays beyond the return threshold on the side it went to.
        const bool stillDeflected = mTotalDeflection > 0.0f ? input > mReturnThreshold : input < -mReturnThreshold;
        if (stillDeflected)
        {
            mTotalDeflection += input;
            ++mAccumulationUpdates;
        }
        else if (result.mTimedOut)
        {
            Reset();
        }
        else
        {
            if (mTotalDeflection > 0.0f)
                result.mScore = mTotalDeflection > mFullScore ? 1.0f : mTotalDeflection / mFullScore;
            else
                result.mScore = mTotalDeflection < -mFullScore ? -1.0f : mTotalDeflection / mFullScore;
            result.mScore = BiasResult(result.mScore);
            result.mTapDetected = true;
            Reset();
        }
    }
    else if (input > mThreshold || input < -mThreshold)
    {
        mTotalDeflection = input;
        mIsAccumulating = true;
        mAccumulationUpdates = 1;
    }
    return result;
}

} // namespace Input
} // namespace Sk8
