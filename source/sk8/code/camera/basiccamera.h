// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BasicCamera, the game's ICamera implementation: a camera matrix with projection settings,
/// tweakable from the rendering attributes, and its view frustum planes.

#ifndef CAMERA_BASICCAMERA_H
#define CAMERA_BASICCAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "camera/controllers/game/shotparameterdefinitions.h"
#include "generated/attribsys/classes/rendering.h"
#include "interfaces/icamera.h"
#include "rw/math/vpu/matrix44affine.h"
#include "entity/entitymanager.h"
namespace Sk8 {
namespace Camera {

/// The game's scene camera: placement matrix (x = side, y = up, z = heading, w = position), near and
/// far planes, vertical field of view and viewport size, with the six frustum planes recomputed at
/// SceneBegin. The rendering attributes can override the projection (CameraTweakingEnabled).
class BasicCamera : public ICamera
{
public:
    /// Viewport size in pixels.
    struct ViewPort
    {
        int width;
        int height;
    };

private:
    BasicCamera::ViewPort mViewport;
    float mZNear;
    float mZFar;
    float mFOV_Y;
    rw::math::vpu::Matrix44Affine mMat;
    Attrib::Gen::rendering mAttributes;
    tPlane plane[6];

public:
    BasicCamera();

    // 0x82961440
    virtual ~BasicCamera()
    {
    }

    // 0x82971108
    virtual void SetPosition(const rw::math::vpu::Vector3 &pos)
    {
        mMat.GetW() = pos;
    }

    // 0x82971120
    virtual void SetTarget(const rw::math::vpu::Vector3 &target)
    {
        mMat.GetZ() = rw::math::vpu::Normalize(target - GetPosition());
        // up x heading here; SetHeading and SetUp take heading x up (the opposite side vector), as the
        // binary does
        mMat.GetX() = rw::math::vpu::Cross(GetUp(), GetHeading());
    }

    // 0x82971260
    virtual void SetHeading(const rw::math::vpu::Vector3 &heading)
    {
        mMat.GetZ() = heading;
        mMat.GetX() = rw::math::vpu::Cross(GetHeading(), GetUp());
    }

    // 0x82971320
    virtual void SetUp(const rw::math::vpu::Vector3 &up)
    {
        mMat.GetY() = up;
        mMat.GetX() = rw::math::vpu::Cross(GetHeading(), GetUp());
    }

    // 0x829713E0
    virtual void SetMatrix(const rw::math::vpu::Matrix44Affine &mat)
    {
        mMat = mat;
    }

    // 0x829614A0
    virtual void SetNearPlane(float d)
    {
        mZNear = d;
    }

    // 0x829614B0
    virtual void SetFarPlane(float d)
    {
        mZFar = d;
    }

    // 0x829614C0
    virtual void SetFOVY(float f)
    {
        mFOV_Y = f;
    }

    // 0x829614D0
    virtual void SetViewportSize(int w, int h)
    {
        mViewport.width = w;
        mViewport.height = h;
    }

#if !defined(EA_PLATFORM_XENON)
    // PC: the cameras' viewport is the screen, which a live render size change resizes (the constructor's only
    // SetViewportSize took the screen size): the size is read from the screen (basiccamera.cpp).
    static int PcScreenWidth();
    static int PcScreenHeight();
#endif

    // 0x82971428
    virtual rw::math::vpu::Vector3 GetPosition() const
    {
        return mMat.GetW();
    }

    // 0x82971440
    virtual rw::math::vpu::Vector3 GetTarget() const
    {
        return GetPosition() + GetHeading();
    }

    // 0x829714C0
    virtual rw::math::vpu::Vector3 GetHeading() const
    {
        return mMat.GetZ();
    }

    // 0x829714D8
    virtual rw::math::vpu::Vector3 GetUp() const
    {
        return mMat.GetY();
    }

    // 0x829614E0
    virtual const rw::math::vpu::Matrix44Affine &GetMatrix() const
    {
        return mMat;
    }

    // 0x829614F0
    virtual float GetFOVY() const
    {
        return mFOV_Y;
    }

    // 0x82961500
    virtual float GetNearPlane() const
    {
        return mZNear;
    }

    // 0x82961510
    virtual float GetFarPlane() const
    {
        return mZFar;
    }

    // 0x82961520
    virtual float GetAspectRatio() const
    {
#if !defined(EA_PLATFORM_XENON)
        return static_cast<float>(GetViewportWidth()) / static_cast<float>(GetViewportHeight());
#else
        return static_cast<float>(mViewport.width) / static_cast<float>(mViewport.height);
#endif
    }

    // 0x82961568
    virtual int GetViewportWidth() const
    {
#if !defined(EA_PLATFORM_XENON)
        return PcScreenWidth();
#else
        return mViewport.width;
#endif
    }

    // 0x82961578
    virtual int GetViewportHeight() const
    {
#if !defined(EA_PLATFORM_XENON)
        return PcScreenHeight();
#else
        return mViewport.height;
#endif
    }

    virtual rw::math::vpu::Vector2 CalculatePlaneFrustumIntersectionRect(float parallelDistance) const;

    virtual bool SceneBegin();

    virtual void SceneEnd();

    virtual void DebugDraw();

    virtual eIntersectBitFlags TestPointListAgainstFrustum(const rw::math::vpu::Vector3 *pointList, unsigned int points) const;

    virtual eIntersectBitFlags TestPointAgainstFrustum(const rw::math::vpu::Vector3 &pos) const;

private:
    void ComputeFrustumPlanes();
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_BASICCAMERA_H
