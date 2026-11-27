// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::WaypointTargetIterator: navigation target iterator over the waypoints of a waypoint group.

#ifndef LIVINGWORLD_AI_NAVIGATION_WAYPOINTTARGETITERATOR_H
#define LIVINGWORLD_AI_NAVIGATION_WAYPOINTTARGETITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "itargetiterator.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {

/// Navigation target iterator that walks the waypoints of the group of the pedestrian's current waypoint; mCurrentIdx is
/// the index in the group. GetTarget is the position of that waypoint. IncrementTarget unlocks it and locks the next
/// unlocked waypoint of the group for the pedestrian, wrapping around. TargetClosestWaypoint locks the unlocked waypoint
/// before the one nearest to a position, so that the next increment reaches the nearest (the AI_Prop variable
/// kShowClosestWaypoint draws them). CanProceedToTarget is always true.
class WaypointTargetIterator : public ITargetIterator
{
    unsigned int mCurrentIdx;

public:
    WaypointTargetIterator();

    virtual ~WaypointTargetIterator();

    virtual rw::math::vpu::Vector3 GetTarget() const;

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime);

    virtual bool CanProceedToTarget() const;

    void TargetClosestWaypoint(const rw::math::vpu::Vector3 &currentPosition);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_WAYPOINTTARGETITERATOR_H
