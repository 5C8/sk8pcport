// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::TrafficLight: building and advancing the vehicle and pedestrian light cycles.
#include "trafficlight.h"

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// An empty light (no states yet, so no current state).
// 0x82B6C0E0
TrafficLight::TrafficLight()
    : mCurrentStateIndex(-1)
    , mCurrentPedStateIndex(-1)
    , mPedBriskWalkDurationPercentage(0.0f)
#line 16
{
}

// 0x82B697F8
TrafficLight::~TrafficLight()
#line 20
{
}

/**
  \brief The current vehicle light state.
  \return  The state (the light must have states).
*/
// 0x82B5D5B8
const TrafficLight::tLightState &TrafficLight::GetCurrentState() const
#line 24
{
    XCORE_ASSERT(GetNumStates() > 0);
    XCORE_ASSERT(mCurrentStateIndex >= 0);
    return mLightStates[mCurrentStateIndex];
}

/**
  \brief The current pedestrian light state.
  \return  The state (the light must have states).
*/
// 0x82B5D6A0
const TrafficLight::tLightState &TrafficLight::GetCurrentPedState() const
#line 31
{
    XCORE_ASSERT(GetNumPedStates() > 0);
    XCORE_ASSERT(mCurrentPedStateIndex >= 0);
    return mPedLightStates[mCurrentPedStateIndex];
}

/**
  \brief Appends a state to the vehicle cycle and the matching states to the pedestrian cycle: during green,
         walk and then brisk walk (shown yellow, the last mPedBriskWalkDurationPercentage of the green); otherwise
         don't walk.
  \param newState          The vehicle light colour.
  \param newStateDuration  How long it lasts.
*/
// 0x82B6F978
void TrafficLight::AddState(TrafficLight::eLightState newState, float newStateDuration)
#line 39
{
    tLightState newLightState;
    newLightState.lightState = newState;
    newLightState.stateTotalTime = newStateDuration;
    newLightState.stateRemainingTime = newStateDuration;
    newLightState.visualLightStateIndex = newState;
    mLightStates.push_back(newLightState);

    if (mCurrentStateIndex < 0)
    {
        mCurrentStateIndex = 0;
    }

    if (newState == LIGHTSTATE_GREEN)
    {
        newLightState.lightState = LIGHTSTATE_GREEN;
        newLightState.stateTotalTime = (1.0f - mPedBriskWalkDurationPercentage) * newStateDuration;
        newLightState.stateRemainingTime = newLightState.stateTotalTime;
        newLightState.visualLightStateIndex = 1;
        mPedLightStates.push_back(newLightState);

        newLightState.lightState = LIGHTSTATE_YELLOW;
        newLightState.stateTotalTime = newStateDuration * mPedBriskWalkDurationPercentage;
        newLightState.stateRemainingTime = newLightState.stateTotalTime;
        newLightState.visualLightStateIndex = 1;
        mPedLightStates.push_back(newLightState);
    }
    else
    {
        newLightState.lightState = LIGHTSTATE_RED;
        newLightState.stateTotalTime = newStateDuration;
        newLightState.stateRemainingTime = newStateDuration;
        newLightState.visualLightStateIndex = 0;
        mPedLightStates.push_back(newLightState);
    }

    if (mCurrentPedStateIndex < 0)
    {
        mCurrentPedStateIndex = 0;
    }
}

/**
  \brief Advances both cycles. A state that runs out passes its overrun on to the next one; when the vehicle cycle
         wraps around, the overrun is dropped and the pedestrian cycle restarts with it.
  \param dT  Frame time.
*/
// 0x82B5D788
void TrafficLight::Update(float dT)
#line 94
{
    bool cycleRestarted = false;

    if (GetNumStates() > 0 && mCurrentStateIndex >= 0)
    {
        tLightState &currentState = mLightStates[mCurrentStateIndex];
        currentState.stateRemainingTime -= dT;

        if (currentState.stateRemainingTime < 0.0f)
        {
            mCurrentStateIndex = (mCurrentStateIndex + 1) % GetNumStates();
            if (mCurrentStateIndex == 0)
            {
                currentState.stateRemainingTime = 0.0f;
                cycleRestarted = true;
            }

            tLightState &nextState = mLightStates[mCurrentStateIndex];
            nextState.stateRemainingTime = currentState.stateRemainingTime + nextState.stateRemainingTime;
            currentState.stateRemainingTime = currentState.stateTotalTime;
        }
    }

    if (GetNumPedStates() > 0 && mCurrentPedStateIndex >= 0)
    {
        tLightState &currentPedState = mPedLightStates[mCurrentPedStateIndex];
        currentPedState.stateRemainingTime -= dT;

        if (currentPedState.stateRemainingTime < 0.0f || cycleRestarted)
        {
            if (cycleRestarted)
            {
                mCurrentPedStateIndex = 0;
                currentPedState.stateRemainingTime = 0.0f;
            }
            else
            {
                mCurrentPedStateIndex = (mCurrentPedStateIndex + 1) % GetNumPedStates();
            }

            tLightState &nextPedState = mPedLightStates[mCurrentPedStateIndex];
            nextPedState.stateRemainingTime += currentPedState.stateRemainingTime;
            currentPedState.stateRemainingTime = currentPedState.stateTotalTime;
        }
    }
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
