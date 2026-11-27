// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The Sk8::Camera::ICamera interface (scene camera: placement, projection, viewport, frustum
/// tests) and the tPlane frustum plane.

#ifndef INTERFACES_ICAMERA_H
#define INTERFACES_ICAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "irenderobject.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/matrix44affine.h"

namespace Sk8 {
namespace Camera {

/// Result bits of the frustum tests (ICamera::TestPointAgainstFrustum, TestPointListAgainstFrustum): the planes a
/// point is outside of; ALL_INSIDE when there is none.
enum eIntersectBitFlags
{
    ALL_INSIDE = 0,
    eTop = 1,
    eBottom = 2,
    eLeft = 4,
    eRight = 8,
    eNear = 16,
    eFar = 32,
    ePointListIntersects = 64,
};

/// A scene camera, drawn as a render object: position, target, heading and up vector or a full
/// matrix, near/far planes, vertical field of view and viewport size, and tests of points
/// against its view frustum (implemented by BasicCamera).
class ICamera : public Sk8::Render::IRenderObject
{
public:
    // 0x82970EE0
    ICamera()
    {
    }

    // 0x82961398
    virtual ~ICamera()
    {
    }

    virtual bool SceneBegin() = 0;

    virtual void SceneEnd() = 0;

    virtual void DebugDraw() = 0;

    virtual void SetPosition(const rw::math::vpu::Vector3 &) = 0;

    virtual void SetTarget(const rw::math::vpu::Vector3 &) = 0;

    virtual void SetHeading(const rw::math::vpu::Vector3 &) = 0;

    virtual void SetUp(const rw::math::vpu::Vector3 &) = 0;

    virtual void SetMatrix(const rw::math::vpu::Matrix44Affine &) = 0;

    virtual void SetNearPlane(float) = 0;

    virtual void SetFarPlane(float) = 0;

    virtual void SetFOVY(float) = 0;

    virtual void SetViewportSize(int, int) = 0;

    virtual rw::math::vpu::Vector3 GetPosition() const = 0;

    virtual rw::math::vpu::Vector3 GetTarget() const = 0;

    virtual rw::math::vpu::Vector3 GetHeading() const = 0;

    virtual rw::math::vpu::Vector3 GetUp() const = 0;

    virtual const rw::math::vpu::Matrix44Affine &GetMatrix() const = 0;

    virtual float GetFOVY() const = 0;

    virtual float GetNearPlane() const = 0;

    virtual float GetFarPlane() const = 0;

    virtual float GetAspectRatio() const = 0;

    virtual int GetViewportWidth() const = 0;

    virtual int GetViewportHeight() const = 0;

    virtual rw::math::vpu::Vector2 CalculatePlaneFrustumIntersectionRect(float) const = 0;

    virtual eIntersectBitFlags TestPointListAgainstFrustum(const rw::math::vpu::Vector3 *, unsigned int) const = 0;

    virtual eIntersectBitFlags TestPointAgainstFrustum(const rw::math::vpu::Vector3 &) const = 0;
};

/// A frustum plane: normal n, a point p on the plane, a cross vector and the plane distance.
struct tPlane
{
    rw::math::vpu::Vector3 n;
    rw::math::vpu::Vector3 p;
    rw::math::vpu::Vector3 cross;
    rw::math::vpu::VecFloat distance;

    /**
      \brief Sets the normal, point and cross vector of the plane (distance is left as it is).
      \param n      The plane normal.
      \param p      A point on the plane.
      \param cross  The cross vector.
    */
    // 0x82970F58
    void Set(const rw::math::vpu::Vector3 &n, const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 &cross)
    {
        this->n = n;
        this->p = p;
        this->cross = cross;
    }
};

} // namespace Camera
} // namespace Sk8

#endif // INTERFACES_ICAMERA_H
