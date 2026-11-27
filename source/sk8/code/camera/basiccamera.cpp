// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BasicCamera: construction from the rendering attributes, frustum planes and tests, debug drawing.

#include "basiccamera.h"

#include "debug/debugoverlay.h"
#include "render/renderman.h"
#include "scaffold/util/singletonholder.h"

#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Camera {

#if !defined(EA_PLATFORM_XENON)
int BasicCamera::PcScreenWidth()
{
    return Sk8::Render::GfxMan != NULL ? (int)Sk8::Render::GfxMan->GetScreenWidth() : 1280;
}

int BasicCamera::PcScreenHeight()
{
    return Sk8::Render::GfxMan != NULL ? (int)Sk8::Render::GfxMan->GetScreenHeight() : 720;
}
#endif

/**
  \brief A camera at (-7, 1, 0) looking at the origin with y up, projection from the default
         rendering attributes and the viewport the size of the screen.
*/
// 0x82981330
BasicCamera::BasicCamera()
    : mAttributes(0xD7EDBD362D7D2152ull, 0)    // the default collection
{
    rw::math::vpu::Vector3 up;
    up = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    SetUp(up);

    const float fovY = mAttributes.CameraFOV();
    const float farPlane = mAttributes.CameraFarPlane();
    SetNearPlane(mAttributes.CameraNearPlane());
    SetFarPlane(farPlane);
    SetFOVY(fovY);
    SetViewportSize(Sk8::Render::GfxMan->GetScreenWidth(), Sk8::Render::GfxMan->GetScreenHeight());

    SetPosition(rw::math::vpu::Vector3(-7.0f, 1.0f, 0.0f));
    rw::math::vpu::Vector3 target;
    target = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    SetTarget(target);
}

/**
  \brief The half size of the frustum's cross section at a distance from the camera.
  \param parallelDistance  The distance along the heading.
  \return                  Half the width (x) and half the height (y) of the cross section.
*/
// 0x829814C8
rw::math::vpu::Vector2 BasicCamera::CalculatePlaneFrustumIntersectionRect(float parallelDistance) const
{
    // tan of half the vertical field of view (degrees), times the distance
    const rw::math::vpu::VecFloat halfHeight = rw::math::vpu::Tan(rw::math::vpu::VecFloat(GetFOVY() * (rw::math::fpu::DEGREES_TO_RADIANS * 0.5f))) * parallelDistance;
    return rw::math::vpu::Vector2(halfHeight * GetAspectRatio(), halfHeight);
}

/**
  \brief Starts a scene: takes the projection from the rendering attributes when tweaking is
         enabled, then recomputes the frustum planes.
  \return  Always true.
*/
// 0x829974B8
bool BasicCamera::SceneBegin()
{
    if (mAttributes.CameraTweakingEnabled())
    {
        const float fovY = mAttributes.CameraFOV();
        const float farPlane = mAttributes.CameraFarPlane();
        SetNearPlane(mAttributes.CameraNearPlane());
        SetFarPlane(farPlane);
        SetFOVY(fovY);
    }

    ComputeFrustumPlanes();
    return true;
}

// 0x82961638
void BasicCamera::SceneEnd()
{
}

/**
  \brief Draws the frustum (orange lines from the camera to the near corners, green near and far
         rectangles, the far one at distance 1, and the edges between them) and the camera axes.
*/
// 0x829815E8
void BasicCamera::DebugDraw()
{
    /// The corners of the drawn rectangles (the function's own copy of Camera::Corner).
    enum Corner
    {
        TOP_LEFT = 0,
        TOP_RIGHT = 1,
        BOTTOM_RIGHT = 2,
        BOTTOM_LEFT = 3,
        NUM_CORNERS = 4,
    };

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    const xcore::tRGBA frustumColour = xcore::tRGBA::kGreen;
    const xcore::tRGBA cameraColour = xcore::tRGBA::kOrange;
    const float frustumSize = 1.0f;

    const rw::math::vpu::Vector2 boxSizeNear = CalculatePlaneFrustumIntersectionRect(GetNearPlane());
    const rw::math::vpu::Vector2 boxSizeFar = CalculatePlaneFrustumIntersectionRect(frustumSize);

    // corners in camera space, then in world space
    rw::math::vpu::Vector3 nearPoints[NUM_CORNERS] =
    {
        rw::math::vpu::Vector3(-boxSizeNear.GetX(), -boxSizeNear.GetY(), rw::math::vpu::VecFloat(GetNearPlane())),
        rw::math::vpu::Vector3(boxSizeNear.GetX(), -boxSizeNear.GetY(), rw::math::vpu::VecFloat(GetNearPlane())),
        rw::math::vpu::Vector3(boxSizeNear.GetX(), boxSizeNear.GetY(), rw::math::vpu::VecFloat(GetNearPlane())),
        rw::math::vpu::Vector3(-boxSizeNear.GetX(), boxSizeNear.GetY(), rw::math::vpu::VecFloat(GetNearPlane()))
    };
    rw::math::vpu::Vector3 farPoints[NUM_CORNERS] =
    {
        rw::math::vpu::Vector3(-boxSizeFar.GetX(), -boxSizeFar.GetY(), rw::math::vpu::VecFloat(frustumSize)),
        rw::math::vpu::Vector3(boxSizeFar.GetX(), -boxSizeFar.GetY(), rw::math::vpu::VecFloat(frustumSize)),
        rw::math::vpu::Vector3(boxSizeFar.GetX(), boxSizeFar.GetY(), rw::math::vpu::VecFloat(frustumSize)),
        rw::math::vpu::Vector3(-boxSizeFar.GetX(), boxSizeFar.GetY(), rw::math::vpu::VecFloat(frustumSize))
    };

    for (int i = 0; i < NUM_CORNERS; ++i)
    {
        nearPoints[i] = rw::math::vpu::TransformPoint(nearPoints[i], GetMatrix());
        farPoints[i] = rw::math::vpu::TransformPoint(farPoints[i], GetMatrix());
    }

    for (int i = 0; i < NUM_CORNERS; ++i)
    {
        overlay.DrawLine3D(GetMatrix().GetW(), nearPoints[i], 1, cameraColour, 1);
        overlay.DrawLine3D(nearPoints[i], farPoints[i], 1, frustumColour, 1);
        overlay.DrawLine3D(nearPoints[i], nearPoints[(i + 1) % NUM_CORNERS], 1, frustumColour, 1);
        overlay.DrawLine3D(farPoints[i], farPoints[(i + 1) % NUM_CORNERS], 1, frustumColour, 1);
    }

    overlay.DrawAxes(GetMatrix(), 0.1f, 1);
}

/**
  \brief Recomputes the six frustum planes (top, bottom, left, right, near, far) from the corners of
         the near and far plane rectangles in world space. Each normal points out of the frustum.
*/
// 0x82981BC8
void BasicCamera::ComputeFrustumPlanes()
{
    const rw::math::vpu::VecFloat nearPlaneDistance(GetNearPlane());
    const rw::math::vpu::VecFloat farPlaneDistance(GetFarPlane());

    const rw::math::vpu::Vector2 boxSizeNear = CalculatePlaneFrustumIntersectionRect(nearPlaneDistance);
    const rw::math::vpu::Vector2 boxSizeFar = CalculatePlaneFrustumIntersectionRect(farPlaneDistance);

    rw::math::vpu::Vector3 nearPoints[4] =
    {
        rw::math::vpu::Vector3(-boxSizeNear.GetX(), -boxSizeNear.GetY(), nearPlaneDistance),
        rw::math::vpu::Vector3(boxSizeNear.GetX(), -boxSizeNear.GetY(), nearPlaneDistance),
        rw::math::vpu::Vector3(boxSizeNear.GetX(), boxSizeNear.GetY(), nearPlaneDistance),
        rw::math::vpu::Vector3(-boxSizeNear.GetX(), boxSizeNear.GetY(), nearPlaneDistance)
    };
    rw::math::vpu::Vector3 farPoints[4] =
    {
        rw::math::vpu::Vector3(-boxSizeFar.GetX(), -boxSizeFar.GetY(), farPlaneDistance),
        rw::math::vpu::Vector3(boxSizeFar.GetX(), -boxSizeFar.GetY(), farPlaneDistance),
        rw::math::vpu::Vector3(boxSizeFar.GetX(), boxSizeFar.GetY(), farPlaneDistance),
        rw::math::vpu::Vector3(-boxSizeFar.GetX(), boxSizeFar.GetY(), farPlaneDistance)
    };

    const rw::math::vpu::Matrix44Affine &matrix = GetMatrix();
    for (int i = 0; i < 4; ++i)
    {
        nearPoints[i] = rw::math::vpu::TransformPoint(nearPoints[i], matrix);
        farPoints[i] = rw::math::vpu::TransformPoint(farPoints[i], matrix);
    }

    // the cross vector of each plane is the cross product of two of its edges
    const rw::math::vpu::Vector3 topCross = rw::math::vpu::Cross(farPoints[1] - nearPoints[1], nearPoints[0] - nearPoints[1]);
    const rw::math::vpu::Vector3 bottomCross = rw::math::vpu::Cross(farPoints[3] - nearPoints[3], nearPoints[2] - nearPoints[3]);
    const rw::math::vpu::Vector3 leftCross = rw::math::vpu::Cross(farPoints[0] - nearPoints[0], nearPoints[3] - nearPoints[0]);
    const rw::math::vpu::Vector3 rightCross = rw::math::vpu::Cross(farPoints[2] - nearPoints[2], nearPoints[1] - nearPoints[2]);
    const rw::math::vpu::Vector3 nearCross = rw::math::vpu::Cross(nearPoints[0] - nearPoints[1], nearPoints[2] - nearPoints[1]);
    const rw::math::vpu::Vector3 farCross = rw::math::vpu::Cross(farPoints[3] - farPoints[2], farPoints[1] - farPoints[2]);

    const rw::math::vpu::Vector3 topNormal = rw::math::vpu::Normalize(topCross);
    const rw::math::vpu::Vector3 bottomNormal = rw::math::vpu::Normalize(bottomCross);
    const rw::math::vpu::Vector3 leftNormal = rw::math::vpu::Normalize(leftCross);
    const rw::math::vpu::Vector3 rightNormal = rw::math::vpu::Normalize(rightCross);
    const rw::math::vpu::Vector3 nearNormal = rw::math::vpu::Normalize(nearCross);
    const rw::math::vpu::Vector3 farNormal = rw::math::vpu::Normalize(farCross);

    plane[0].Set(topNormal, nearPoints[1], topCross);
    plane[1].Set(bottomNormal, nearPoints[3], bottomCross);
    plane[2].Set(leftNormal, nearPoints[0], leftCross);
    plane[3].Set(rightNormal, nearPoints[2], rightCross);
    plane[4].Set(nearNormal, nearPoints[1], nearCross);
    plane[5].Set(farNormal, farPoints[2], farCross);

    // Distance of each plane from the origin along its normal. Binary bug, kept: the left and right
    // planes take the point of the top and bottom planes (nearPoints[1], nearPoints[3]), which do
    // not lie on them, instead of their own points.
    plane[0].distance = topNormal.GetX() * nearPoints[1][0] + topNormal.GetY() * nearPoints[1][1] + topNormal.GetZ() * nearPoints[1][2];
    plane[1].distance = bottomNormal.GetX() * nearPoints[3][0] + bottomNormal.GetY() * nearPoints[3][1] + bottomNormal.GetZ() * nearPoints[3][2];
    plane[2].distance = leftNormal.GetX() * nearPoints[1][0] + leftNormal.GetY() * nearPoints[1][1] + leftNormal.GetZ() * nearPoints[1][2];
    plane[3].distance = rightNormal.GetX() * nearPoints[3][0] + rightNormal.GetY() * nearPoints[3][1] + rightNormal.GetZ() * nearPoints[3][2];
    plane[4].distance = nearNormal.GetX() * nearPoints[1][0] + nearNormal.GetY() * nearPoints[1][1] + nearNormal.GetZ() * nearPoints[1][2];
    plane[5].distance = farNormal.GetX() * farPoints[2][0] + farNormal.GetY() * farPoints[2][1] + farNormal.GetZ() * farPoints[2][2];
}

/**
  \brief Tests a point against the six frustum planes.
  \param pos  The point.
  \return     The planes the point is outside of (ALL_INSIDE when none).
*/
// 0x82971638
eIntersectBitFlags BasicCamera::TestPointAgainstFrustum(const rw::math::vpu::Vector3 &pos) const
{
    // signed distances of the point from the planes; positive is outside
    const rw::math::vpu::VecFloat topDistance = rw::math::vpu::Dot(pos, plane[0].n) - plane[0].distance;
    const rw::math::vpu::VecFloat bottomDistance = rw::math::vpu::Dot(pos, plane[1].n) - plane[1].distance;
    const rw::math::vpu::VecFloat leftDistance = rw::math::vpu::Dot(pos, plane[2].n) - plane[2].distance;
    const rw::math::vpu::VecFloat rightDistance = rw::math::vpu::Dot(pos, plane[3].n) - plane[3].distance;
    const rw::math::vpu::VecFloat nearDistance = rw::math::vpu::Dot(pos, plane[4].n) - plane[4].distance;
    const rw::math::vpu::VecFloat farDistance = rw::math::vpu::Dot(pos, plane[5].n) - plane[5].distance;

    return static_cast<eIntersectBitFlags>(
          (topDistance > 0.0f ? eTop : ALL_INSIDE)
        + (bottomDistance > 0.0f ? eBottom : ALL_INSIDE)
        + (leftDistance > 0.0f ? eLeft : ALL_INSIDE)
        + (rightDistance > 0.0f ? eRight : ALL_INSIDE)
        + (nearDistance > 0.0f ? eNear : ALL_INSIDE)
        + (farDistance > 0.0f ? eFar : ALL_INSIDE));
}

/**
  \brief Tests a list of points against the frustum.
  \param pointList  The points.
  \param points     The number of points.
  \return           The planes any point is outside of, plus ePointListIntersects when some points
                    are inside and some outside.
*/
// 0x82961640
eIntersectBitFlags BasicCamera::TestPointListAgainstFrustum(const rw::math::vpu::Vector3 *pointList, unsigned int points) const
{
    int outsideFlags = ALL_INSIDE;
    bool anyInside = false;

    for (unsigned int i = 0; i < points; ++i)
    {
        const eIntersectBitFlags flags = TestPointAgainstFrustum(pointList[i]);
        anyInside = anyInside || flags == ALL_INSIDE;
        outsideFlags |= flags;
    }

    if (anyInside && outsideFlags != ALL_INSIDE)
    {
        return static_cast<eIntersectBitFlags>(outsideFlags | ePointListIntersects);
    }
    return static_cast<eIntersectBitFlags>(outsideFlags);
}

} // namespace Camera
} // namespace Sk8
