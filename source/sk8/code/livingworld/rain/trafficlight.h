// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::TrafficLight: the cycle of vehicle and pedestrian light states of one intersection side.
#ifndef LIVINGWORLD_RAIN_TRAFFICLIGHT_H
#define LIVINGWORLD_RAIN_TRAFFICLIGHT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// A traffic light: a cycle of timed vehicle light states and the pedestrian light states made from them (walk, then
/// brisk walk, during green; don't walk otherwise), both advanced every frame.
class TrafficLight
{
public:
    /// A light colour.
    enum eLightState
    {
        LIGHTSTATE_RED = 0,
        LIGHTSTATE_YELLOW = 1,
        LIGHTSTATE_GREEN = 2,
    };

    /// One state of the cycle: its colour, duration, time left and the light model's visual state.
    struct tLightState
    {
        TrafficLight::eLightState lightState;
        float stateTotalTime;
        float stateRemainingTime;
        unsigned int visualLightStateIndex;
    };

    typedef eastl::fixed_vector<TrafficLight::tLightState,8,0,eastl::allocator> tLightStateVector;
private:
    // In-class value: the binary's only copy of the symbol is in ai_lib.obj, which used it (not this file's obj).
    static const unsigned int kMaxStates = 8;
    eastl::fixed_vector<TrafficLight::tLightState,8,0,eastl::allocator> mLightStates;
    eastl::fixed_vector<TrafficLight::tLightState,8,0,eastl::allocator> mPedLightStates;
    int mCurrentStateIndex;
    int mCurrentPedStateIndex;
    float mPedBriskWalkDurationPercentage;

public:
    TrafficLight();

    virtual ~TrafficLight();

    void AddState(TrafficLight::eLightState newState, float newStateDuration);

    void Update(float dT);

    // 0x82AC8108
    void SetPedBriskWalkDurationPercentage(float pedBriskWalkDurationPercentage)
    {
        mPedBriskWalkDurationPercentage = pedBriskWalkDurationPercentage;
    }

    const TrafficLight::tLightState &GetCurrentState() const;

    const TrafficLight::tLightState &GetCurrentPedState() const;

private:
    // 0x82B5CB78
    unsigned int GetNumStates() const { return mLightStates.size(); }
    // 0x82B5CB98
    unsigned int GetNumPedStates() const { return mPedLightStates.size(); }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_TRAFFICLIGHT_H
