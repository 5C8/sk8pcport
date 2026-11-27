// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::ITargetIterator, the interface of the navigation target iterators.

#ifndef LIVINGWORLD_AI_NAVIGATION_ITARGETITERATOR_H
#define LIVINGWORLD_AI_NAVIGATION_ITARGETITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {

class Pedestrian;

namespace LivingWorld {

/// Interface of a target iterator: hands a pedestrian's navigation one target after another (flee,
/// chase, road network, waypoints), with a path cost threshold for the path search.
class ITargetIterator
{
public:
    /// The targeting modes (one iterator class each).
    enum eTargetingModeType
    {
        eTargetingModeType_Flee = 0,
        eTargetingModeType_SecurityChase = 1,
        eTargetingModeType_PedestrianChase = 2,
        eTargetingModeType_RoadNetwork = 3,
        eTargetingModeType_Waypoint = 4,
        eTargetingModeType_VehicleFlee = 5,
    };

private:
    float mCostThreshold;
    Sk8::Pedestrian *mpPed;

public:
    // 0x82B5CB48
    ITargetIterator()
    : mCostThreshold(0.0),
          mpPed(NULL)
    {
    }

    // 0x82B5AC68
    virtual ~ITargetIterator()
    {
    }

    // 0x82B5AC80
    virtual void Reset()
    {
    }

    // 0x82B5AC88
    virtual bool HasTarget() const
    {
        return true;
    }

    virtual rw::math::vpu::Vector3 GetTarget() const = 0;

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &, float) = 0;

    virtual bool CanProceedToTarget() const = 0;

    // 0x82B5AC98
    virtual void DebugDraw() const
    {
    }

    // 0x82B207F8
    float GetPathCostThreshold() const
    {
        return mCostThreshold;
    }

    // 0x82B5ACA0
    virtual void SetPathCostThreshold(float costThreshold)
    {
        mCostThreshold = costThreshold;
    }

    // 0x82B5ACB0
    virtual void ResetPathCostThreshold()
    {
        mCostThreshold = 0.0;
    }

    // 0x82B20808
    void SetPedestrian(Sk8::Pedestrian *pPed)
    {
        mpPed = pPed;
    }

    // 0x82B73548
    const Sk8::Pedestrian *GetPedestrian() const
    {
        return mpPed;
    }

    // 0x82B73538
    Sk8::Pedestrian *GetPedestrian()
    {
        return mpPed;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_ITARGETITERATOR_H
