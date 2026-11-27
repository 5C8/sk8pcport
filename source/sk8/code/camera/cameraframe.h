// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera frame: what a camera produces for one frame (transform, velocities, field of view, cut flag).

#ifndef CAMERA_CAMERAFRAME_H
#define CAMERA_CAMERAFRAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44affine.h"
#include "camera/controllers/game/gamecameradebug.h"
namespace Sk8 {
namespace Camera {

/// One frame of camera output: the camera transform and the previous frame's, linear and angular
/// velocity, field of view, near plane, motion blur scale, an optional camera index override and
/// whether this frame is a hard cut. The two-frame constructor blends two frames (camera blends).
class CameraFrame
{
    rw::math::vpu::Matrix44Affine mMatrix;
    rw::math::vpu::Matrix44Affine mMatrixPrevious;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mAngularVelocity;
    float mFOV;
    float mNearPlane;
    float mMotionBlurMultiplier;
    int mCameraIndexOverride;
    bool mHardCut;

public:
    CameraFrame(const CameraFrame &frameA, const CameraFrame &frameB, const float interpolation);

    CameraFrame();

    // 0x827F4608
    const rw::math::vpu::Matrix44Affine &GetMatrix() const
    {
        return mMatrix;
    }

    // 0x82EE2D80
    const rw::math::vpu::Matrix44Affine &GetMatrixPrevious() const
    {
        return mMatrixPrevious;
    }

    rw::math::vpu::Vector3 GetVelocity() const;

    rw::math::vpu::Vector3 GetAngularVelocity() const;

    // 0x82962D30
    float GetFOV() const
    {
        return mFOV;
    }

    // 0x82962D40
    float GetNearPlane() const
    {
        return mNearPlane;
    }

    float GetMotionBlurMultiplier() const;

    // 0x827F46F0
    int GetCameraIndexOverride() const
    {
        return mCameraIndexOverride;
    }

    // 0x82962D50
    bool GetHardCut() const
    {
        return mHardCut;
    }

    // 0x82972448
    void SetMatrix(const rw::math::vpu::Matrix44Affine &mtx)
    {
        mMatrix = mtx;
    }

    // 0x82972488
    void SetMatrixPrevious(const rw::math::vpu::Matrix44Affine &mtx)
    {
        mMatrixPrevious = mtx;
    }

    void SetVelocity(rw::math::vpu::Vector3 velocity);

    void SetAngularVelocity(rw::math::vpu::Vector3 angularVelocity);

    // 0x82E476A0
    void SetFOV(const float fov)
    {
        mFOV = fov;
    }

    // 0x82962D60
    void SetNearPlane(const float nearPlane)
    {
        mNearPlane = nearPlane;
    }

    void SetMotionBlurMultiplier(const float multiplier);

    // 0x82E476B0
    void SetCameraIndexOverride(const int indexOverride)
    {
        mCameraIndexOverride = indexOverride;
    }

    // 0x82962D70
    void SetHardCut(const bool hardCut)
    {
        mHardCut = hardCut;
    }
};

float Lerp(const float floatA, const float floatB, float amount);

rw::math::vpu::Matrix44Affine Lerp(const rw::math::vpu::Matrix44Affine &mtxA, const rw::math::vpu::Matrix44Affine &mtxB, float amount);

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CAMERAFRAME_H
