// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RotationTracker: accumulates the per-frame rotation of a transform about its yaw, roll or pitch axis.

#include "rotationtracker.h"

#include "debug/debugoverlay.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Score {

// 0x82F8AA88
RotationTracker::RotationTracker(ERotationType rotationType)
: mAccumulatedAngleRadians(0.0f), mRotationType(rotationType)
{
}

// 0x82F8AAA8
RotationTracker::~RotationTracker()
{
}

/**
  \brief Starts tracking from matrix with no rotation accumulated.
*/
// 0x82F8AAB0
void RotationTracker::Reset(const rw::math::vpu::Matrix44Affine &matrix)
{
    mLastFrameMatrix = matrix;
    mAccumulatedAngleRadians = 0.0f;
}

/**
  \brief Adds the rotation from the last frame's matrix to matrix (wrapped to [-pi, pi]).
*/
// 0x82F92268
void RotationTracker::Update(const rw::math::vpu::Matrix44Affine &matrix)
{
    float angle = CalculateRotation(matrix);
    if (angle > rw::math::fpu::PI)
        angle -= rw::math::fpu::TWO_PI;
    else if (angle < -rw::math::fpu::PI)
        angle += rw::math::fpu::TWO_PI;

    mAccumulatedAngleRadians += angle;
    mLastFrameMatrix = matrix;
}

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/// Prints a scoring warning (the failed expression, then the message) when expr is false.
#define SCORING_WARNING(expr, ...) \
    if (!(expr)) { XCORE_PRINT("Scoring", "[Scoring][WARNING] (%s): ", #expr); XCORE_PRINT("Scoring", __VA_ARGS__); }

/**
  \brief The signed angle the tracked axis of matrix turned since the last frame.

  The vector measured lies in the plane of rotation (the axis turned about is the last frame's yaw,
  roll or pitch axis); this frame's vector is projected into that plane first. A projected vector
  more than 90 degrees from the last frame's is taken as a flip, not a rotation: it is reported and
  counts as no rotation.
  \return The angle in radians.
*/
// 0x82F904E0
float RotationTracker::CalculateRotation(const rw::math::vpu::Matrix44Affine &matrix)
{
    rw::math::vpu::Vector3 rotationAxis;
    rw::math::vpu::Vector3 lastFrameVector;
    rw::math::vpu::Vector3 thisFrameVectorOriginal;

    switch (mRotationType)
    {
    case eRotationTypeYaw:
        rotationAxis = mLastFrameMatrix.yAxis;
        lastFrameVector = mLastFrameMatrix.zAxis;
        thisFrameVectorOriginal = matrix.zAxis;
        break;
    case eRotationTypeRoll:
        rotationAxis = mLastFrameMatrix.zAxis;
        lastFrameVector = mLastFrameMatrix.yAxis;
        thisFrameVectorOriginal = matrix.yAxis;
        break;
    case eRotationTypePitch:
        rotationAxis = mLastFrameMatrix.xAxis;
        lastFrameVector = mLastFrameMatrix.yAxis;
        thisFrameVectorOriginal = matrix.yAxis;
        break;
    default:
// The original lines (the assert and the warning pass __LINE__).
#line 98
        XCORE_ASSERT(0);
        return 0.0f;
    }

    const rw::math::vpu::Vector3 planeNormal = Normalize(Cross(rotationAxis, thisFrameVectorOriginal));
    const rw::math::vpu::Vector3 thisFrameVectorModified = Normalize(Cross(planeNormal, rotationAxis));

    if (Dot(thisFrameVectorModified, lastFrameVector) < rw::math::vpu::VecFloat(0.0f))
    {
#line 119
        SCORING_WARNING(0, "Object vector has flipped 180 in 1 frame!? Type %d <%2.3f, %2.3f, %2.3f> (from <%2.3f, %2.3f, %2.3f>) vs <%2.3f, %2.3f, %2.3f>\n", mRotationType, thisFrameVectorModified.X().GetFloat(), thisFrameVectorModified.Y().GetFloat(), thisFrameVectorModified.Z().GetFloat(), thisFrameVectorOriginal.X().GetFloat(), thisFrameVectorOriginal.Y().GetFloat(), thisFrameVectorOriginal.Z().GetFloat(), lastFrameVector.X().GetFloat(), lastFrameVector.Y().GetFloat(), lastFrameVector.Z().GetFloat());
        TheDebugOverlay::Get().DrawText2DOutlined(400, 280 + 16 * mRotationType, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "Vector change > 90d! Type %d %2.3f, %2.3f, %2.3f vs %2.3f, %2.3f, %2.3f",
            mRotationType, thisFrameVectorOriginal.X().GetFloat(), thisFrameVectorOriginal.Y().GetFloat(), thisFrameVectorOriginal.Z().GetFloat(), lastFrameVector.X().GetFloat(), lastFrameVector.Y().GetFloat(), lastFrameVector.Z().GetFloat());
        return 0.0f;
    }

    return Math::AngleBetweenVectors(thisFrameVectorModified, lastFrameVector, rotationAxis).GetFloat();
}

#undef SCORING_WARNING

} // namespace Score
} // namespace Sk8
