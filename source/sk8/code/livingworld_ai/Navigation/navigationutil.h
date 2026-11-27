// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::NavigationUtil: static helpers of the pedestrian navigation.

#ifndef LIVINGWORLD_AI_NAVIGATION_NAVIGATIONUTIL_H
#define LIVINGWORLD_AI_NAVIGATION_NAVIGATIONUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {

/// Static helpers of the pedestrian navigation: the player position, the center of a quad, extending a quad
/// outwards, and whether a pedestrian at a position with a velocity has to wait for vehicles.
class NavigationUtil
{
public:
    static rw::math::vpu::Vector3 GetPlayerPosition();

    static rw::math::vpu::Vector3 GetCenterFromQuad(const rw::math::vpu::Vector3 corner[4]);

    static void ExtendQuad(rw::math::vpu::Vector3 extended[4], const rw::math::vpu::Vector3 corner[4], float distance);

    static bool ShouldWaitForVehicles(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &vel);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_NAVIGATIONUTIL_H
