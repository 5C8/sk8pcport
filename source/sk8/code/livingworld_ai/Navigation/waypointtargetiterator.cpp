// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::WaypointTargetIterator: navigation target iterator over the waypoints of a waypoint group.

#include "waypointtargetiterator.h"

#include "debug/debugoverlay.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld_ai/waypoint/waypointgroup.h"

namespace Sk8 {
namespace LivingWorld {

// 0x82B8F1C8
WaypointTargetIterator::WaypointTargetIterator()
    : mCurrentIdx(0)
{
}

// 0x82B7C550
WaypointTargetIterator::~WaypointTargetIterator()
{
    mCurrentIdx = 0;
}

/**
  \brief The location of the current waypoint in the group of the pedestrian's current waypoint.
  \return The waypoint's location, or the origin when there is no pedestrian, waypoint or group.
*/
// 0x82B7C570
rw::math::vpu::Vector3 WaypointTargetIterator::GetTarget() const
{
    const Pedestrian *pPed = GetPedestrian();
    if (pPed != NULL)
    {
        Waypoint *pCurrentWaypoint = pPed->GetCurrentWaypoint();
        if (pCurrentWaypoint != NULL)
        {
            WaypointGroup *pGroup = pCurrentWaypoint->GetWaypointGroup();
            if (pGroup != NULL && pGroup->GetNumWaypoints() != 0)
            {
                Waypoint *pTarget = pGroup->GetWaypoint(mCurrentIdx);
                if (pTarget != NULL)
                {
                    return pTarget->GetLocation();
                }
            }
        }
    }

    return rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief Moves on to the next waypoint of the group: unlocks the current one and locks the next unlocked
         one (wrapping around) for the pedestrian. When every waypoint is locked the index ends where it
         started and nothing is locked.
  \param currentPosition  The pedestrian's position (unused).
  \param deltaTime        The frame time (unused).
*/
// 0x82B8F268
void WaypointTargetIterator::IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime)
{
    Waypoint *pCurrentWaypoint = GetPedestrian()->GetCurrentWaypoint();
    if (pCurrentWaypoint == NULL)
    {
        return;
    }

    WaypointGroup *pGroup = pCurrentWaypoint->GetWaypointGroup();
    if (pGroup != NULL)
    {
        if (pGroup->GetWaypoint(mCurrentIdx) != NULL)
        {
            pGroup->GetWaypoint(mCurrentIdx)->UnLockWaypoint(GetPedestrian());

            for (unsigned int tries = 0; tries < pGroup->GetNumWaypoints(); ++tries)
            {
                ++mCurrentIdx;
                mCurrentIdx = (mCurrentIdx < pGroup->GetNumWaypoints()) ? mCurrentIdx : 0;

                if (!pGroup->GetWaypoint(mCurrentIdx)->IsLocked())
                {
                    pGroup->GetWaypoint(mCurrentIdx)->LockWaypoint(GetPedestrian());
                    return;
                }
            }
        }
    }
    else
    {
        mCurrentIdx = 0;
    }
}

static cVarBoolRef kShowClosestWaypoint("AI_Prop", "kShowClosestWaypoint", "Show Closest Waypoint", false, NULL);

/**
  \brief Retargets the iterator near currentPosition: finds the unlocked waypoint of the group nearest to
         it, then locks the first unlocked waypoint at or before the one preceding it (searching backwards,
         wrapping around, stopping at the current waypoint), so that the next IncrementTarget moves on to
         the nearest. kShowClosestWaypoint draws the nearest waypoint in blue and the locked one in yellow.
  \param currentPosition  The position to target from.
*/
// 0x82BB1A50
void WaypointTargetIterator::TargetClosestWaypoint(const rw::math::vpu::Vector3 &currentPosition)
{
    using namespace rw::math::vpu;

    Waypoint *pCurrentWaypoint = GetPedestrian()->GetCurrentWaypoint();
    if (pCurrentWaypoint == NULL)
    {
        return;
    }

    WaypointGroup *pGroup = pCurrentWaypoint->GetWaypointGroup();
    if (pGroup == NULL || pGroup->GetWaypoint(mCurrentIdx) == NULL)
    {
        return;
    }

    // The nearest unlocked waypoint, starting from the current one (locked or not).
    VecFloat closestDistanceSquared = MagnitudeSquared(pGroup->GetWaypoint(mCurrentIdx)->GetLocation() - currentPosition);
    unsigned int closestIdx = mCurrentIdx;
    unsigned int idx = mCurrentIdx;
    for (unsigned int count = 0; count < pGroup->GetNumWaypoints(); ++count)
    {
        if (++idx >= pGroup->GetNumWaypoints())
        {
            idx = 0;
        }

        if (!pGroup->GetWaypoint(idx)->IsLocked())
        {
            VecFloat distanceSquared = MagnitudeSquared(pGroup->GetWaypoint(idx)->GetLocation() - currentPosition);
            if (closestDistanceSquared > distanceSquared)
            {
                closestIdx = idx;
                closestDistanceSquared = distanceSquared;
            }
        }
    }

    if (kShowClosestWaypoint)
    {
        SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawSphere(
            pGroup->GetWaypoint(closestIdx)->GetLocation() + Vector3(0.0f, 1.0f, 0.0f), 0.3f, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 50);
    }

    // Walk back from the waypoint before the nearest to the first unlocked one (or the current one).
    unsigned int targetIdx = (closestIdx != 0) ? closestIdx - 1 : pGroup->GetNumWaypoints() - 1;
    while (targetIdx != mCurrentIdx && pGroup->GetWaypoint(targetIdx)->IsLocked())
    {
        targetIdx = (targetIdx != 0) ? targetIdx - 1 : pGroup->GetNumWaypoints() - 1;
    }

    if (kShowClosestWaypoint)
    {
        SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawSphere(
            pGroup->GetWaypoint(targetIdx)->GetLocation() + Vector3(0.0f, 1.0f, 0.0f), 0.3f, xcore::tRGBA::kYellow, xcore::tRGBA::kYellow, 50);
    }

    if (targetIdx != mCurrentIdx)
    {
        pGroup->GetWaypoint(mCurrentIdx)->UnLockWaypoint(GetPedestrian());
        mCurrentIdx = targetIdx;
        pGroup->GetWaypoint(mCurrentIdx)->LockWaypoint(GetPedestrian());
    }
}

// 0x82B7C680
bool WaypointTargetIterator::CanProceedToTarget() const
{
    return true;
}

} // namespace LivingWorld
} // namespace Sk8
