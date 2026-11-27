// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::RotationTracker: accumulates the rotation of a matrix about one axis from frame to frame.

#ifndef SCORE_SCORE2_NURSARY_ROTATIONTRACKER_H
#define SCORE_SCORE2_NURSARY_ROTATIONTRACKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"

namespace Sk8 {
namespace Score {

/// Tracks how far a transform has turned about the axis its ERotationType selects (yaw, roll or pitch),
/// summing the per-frame angle since the last Reset.
class RotationTracker
{
    rw::math::vpu::Matrix44Affine mLastFrameMatrix;
    float mAccumulatedAngleRadians;
    ERotationType mRotationType;

public:
    RotationTracker(ERotationType rotationType);

    ~RotationTracker();

    void Reset(const rw::math::vpu::Matrix44Affine &matrix);

    void Update(const rw::math::vpu::Matrix44Affine &matrix);

    float GetAccumulatedAngleInDegrees() const
    {
        return (float)(mAccumulatedAngleRadians * (float)57.29578f);
    }

    float GetAccumulatedAngleInRadians() const;

private:
    float CalculateRotation(const rw::math::vpu::Matrix44Affine &matrix);
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_ROTATIONTRACKER_H
