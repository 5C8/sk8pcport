// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::BreadcrumbManager: ring buffer of recent camera target positions.

#ifndef CAMERA_CONTROLLERS_GAME_BREADCRUMBMANAGER_H
#define CAMERA_CONTROLLERS_GAME_BREADCRUMBMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Camera {

/// Ring buffer of the most recent positions (breadcrumbs) of the camera target. SetPosition adds a
/// breadcrumb once the position is further than the minimum distance from the newest one, and
/// GetPosition(offset) reads the breadcrumb offset entries back from the newest.
class BreadcrumbManager
{
    rw::math::vpu::Vector3 *mBreadcrumbs;
    unsigned int mNumBreadcrumbs;
    unsigned int mLastBreadcrumb;
    float mMinDistSqr;

public:
    BreadcrumbManager(const unsigned int numBreadcrumbs);

    ~BreadcrumbManager();

    void SetMinimumDistance(const float dist);

    void SetPositionAll(const rw::math::vpu::Vector3 &pos);

    void SetPosition(const rw::math::vpu::Vector3 &pos);

    rw::math::vpu::Vector3 GetPosition(const unsigned int offset) const;

private:
    void PushBreadcrumb(const rw::math::vpu::Vector3 &pos);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_BREADCRUMBMANAGER_H
