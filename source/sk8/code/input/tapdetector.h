// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Input::TapDetector: detects and scores quick flicks of one stick axis.

#ifndef INPUT_TAPDETECTOR_H
#define INPUT_TAPDETECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inputsk8.h"

namespace Sk8 {
namespace Input {

/// Detects a tap (a quick flick and return) on one stick axis and scores its size in [-1, 1].
class TapDetector
{
    const float mThreshold;
    const float mReturnThreshold;
    const float mFullScore;
    const int mTimeout;
    int mAccumulationUpdates;
    float mTotalDeflection;
    bool mIsAccumulating;

public:
    TapDetector();

    TapDetector(const float threshold, const float fullScore, const int timeoutNumUpdates);

    float GetDefaultThreshold() const
    {
        return 0.05f;
    }

    float GetDefaultFullScore() const
    {
        return 8.0;
    }

    int GetDefaultTimeout() const
    {
        return 60;
    }

    void Reset();

    TapResult Update(float input);

private:
    float BiasResult(float rawScore);
};

} // namespace Input
} // namespace Sk8

#endif // INPUT_TAPDETECTOR_H
