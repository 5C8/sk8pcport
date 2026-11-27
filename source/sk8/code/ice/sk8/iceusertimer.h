// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICETimer: the game's ICE timer.

#ifndef ICE_SK8_ICEUSERTIMER_H
#define ICE_SK8_ICEUSERTIMER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicetimer.h"
#include "ice/sk8/iceuserscene.h"
/// The game's implementation of the ICE timer: it reports the elapsed time and frame rate the game sets.
class User_ICETimer : public ICETimer
{
    float mElapsedTime;
    float mFrameRate;

public:
    User_ICETimer();

    virtual ~User_ICETimer()
    {
    }

    virtual float GetTimeElapsed();

    virtual float GetFrameRate();

    virtual void Update();

    void SetTimeElapsed(float time);

    void SetFrameRate(float frameRate);
};

#endif // ICE_SK8_ICEUSERTIMER_H
