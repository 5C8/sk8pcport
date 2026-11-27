// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICETimer: the game's ICE timer, whose elapsed time and frame rate the game sets.

#include "iceusertimer.h"

/**
  \brief Creates the timer at time 0, frame rate 0.
*/
// 0x82A6ACE8
User_ICETimer::User_ICETimer()
: mElapsedTime(0.0),
  mFrameRate(0.0)
{
}

/**
  \brief Elapsed time.
  \return  The time set by SetTimeElapsed.
*/
// 0x82A6AD88
float User_ICETimer::GetTimeElapsed()
{
    return mElapsedTime;
}

/**
  \brief Frame rate.
  \return  The rate set by SetFrameRate.
*/
// 0x82A6AD98
float User_ICETimer::GetFrameRate()
{
    return mFrameRate;
}

/**
  \brief Per-frame update: nothing to do (the game sets the time).
*/
// 0x82A6ADA8
void User_ICETimer::Update()
{
}

/**
  \brief Sets the elapsed time.
  \param time  Elapsed time in seconds.
*/
// 0x82A6ADB0
void User_ICETimer::SetTimeElapsed(float time)
{
    mElapsedTime = time;
}

/**
  \brief Sets the frame rate.
  \param frameRate  Frames per second.
*/
// 0x82A6ADC0
void User_ICETimer::SetFrameRate(float frameRate)
{
    mFrameRate = frameRate;
}
