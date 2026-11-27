// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CameraFrame construction and blending, plus the float and matrix Lerp helpers camera blends use.

#include "cameraframe.h"

#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_platform_inline.h"

namespace Sk8 {
namespace Camera {

/**
  \brief Linear interpolation between two floats.
  \param floatA  The value at amount 0.
  \param floatB  The value at amount 1.
  \param amount  The blend amount.
  \return        floatA + (floatB - floatA) * amount.
*/
// 0x82962F78
float Lerp(const float floatA, const float floatB, float amount)
{
    return (floatB - floatA) * amount + floatA;
}

/**
  \brief Blends two affine matrices: spherical interpolation of the rotations (through quaternions),
         linear interpolation of the translations.
  \param mtxA    The matrix at amount 0.
  \param mtxB    The matrix at amount 1.
  \param amount  The blend amount.
  \return        The blended matrix.
*/
// 0x82983F58
rw::math::vpu::Matrix44Affine Lerp(const rw::math::vpu::Matrix44Affine &mtxA, const rw::math::vpu::Matrix44Affine &mtxB, float amount)
{
    const rw::math::vpu::Matrix33 rotMtxA(mtxA.GetX(), mtxA.GetY(), mtxA.GetZ());
    const rw::math::vpu::Matrix33 rotMtxB(mtxB.GetX(), mtxB.GetY(), mtxB.GetZ());
    const rw::math::vpu::Quaternion quatA = rw::math::vpu::QuaternionFromMatrix33(rotMtxA, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    const rw::math::vpu::Quaternion quatB = rw::math::vpu::QuaternionFromMatrix33(rotMtxB, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));

    const rw::math::vpu::Quaternion quat = rw::math::vpu::SLerp(quatA, quatB, rw::math::vpu::VecFloat(amount));

    rw::math::vpu::Matrix44Affine result = rw::math::vpu::Matrix44AffineFromQuaternion(quat);
    result.GetW() = rw::math::vpu::Lerp(mtxA.GetW(), mtxB.GetW(), rw::math::vpu::VecFloat(amount));
    return result;
}

/**
  \brief An identity frame at rest: 60 degree field of view, near plane 0.2, motion blur scale 1,
         no camera index override, no hard cut.
*/
// 0x829727D0
CameraFrame::CameraFrame()
{
    mMatrix = rw::math::vpu::GetMatrix44Affine_Identity();
    mMatrixPrevious = rw::math::vpu::GetMatrix44Affine_Identity();
    mVelocity = rw::math::vpu::GetVector3_Zero();
    mAngularVelocity = rw::math::vpu::GetVector3_Zero();
    mHardCut = false;
    mFOV = 60.0f;
    mCameraIndexOverride = -1;
    mNearPlane = 0.2f;
    mMotionBlurMultiplier = 1.0f;
}

/**
  \brief The blend of two frames: field of view, near plane, velocities and motion blur scale are
         interpolated linearly, both matrices with Lerp; the hard cut flag and camera index override
         are taken from frameB.
  \param frameA         The frame at interpolation 0.
  \param frameB         The frame at interpolation 1.
  \param interpolation  The blend amount.
*/
// 0x829840C0
CameraFrame::CameraFrame(const CameraFrame &frameA, const CameraFrame &frameB, const float interpolation)
{
    mFOV = Lerp(frameA.mFOV, frameB.mFOV, interpolation);
    mNearPlane = Lerp(frameA.mNearPlane, frameB.mNearPlane, interpolation);
    mMatrix = Lerp(frameA.mMatrix, frameB.mMatrix, interpolation);
    mMatrixPrevious = Lerp(frameA.mMatrixPrevious, frameB.mMatrixPrevious, interpolation);
    mVelocity = rw::math::vpu::Lerp(frameA.mVelocity, frameB.mVelocity, rw::math::vpu::VecFloat(interpolation));
    mAngularVelocity = rw::math::vpu::Lerp(frameA.mAngularVelocity, frameB.mAngularVelocity, rw::math::vpu::VecFloat(interpolation));
    mMotionBlurMultiplier = Lerp(frameA.mMotionBlurMultiplier, frameB.mMotionBlurMultiplier, interpolation);
    mHardCut = frameB.mHardCut;
    mCameraIndexOverride = frameB.mCameraIndexOverride;
}

} // namespace Camera
} // namespace Sk8
