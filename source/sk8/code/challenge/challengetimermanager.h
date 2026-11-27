// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The challenge timers: countdown and count-up timers counted in simulation ticks (60 a second), owned by the
/// challenge system's timer manager.

#ifndef CHALLENGE_CHALLENGETIMERMANAGER_H
#define CHALLENGE_CHALLENGETIMERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challengestatus.h"

namespace Sk8 {
namespace Challenge {

/// A challenge timer (16 bytes): its ticks, ID, removal and pause flags and type (normal, or shown on the HUD).
class ChallengeTimer
{
    int timerTicks;
    int timerId;
    bool isToBeRemoved;
    bool isPaused;
    eChallengeTimerType timerType;

public:
    // 0x829B1990
    ChallengeTimer()
        : timerTicks(0),
          timerId(0),
          isToBeRemoved(false),
          isPaused(false),
          timerType(NORMAL)
    {
    }

    /// Sets the timer to a time in seconds, as ticks (60 a second, truncated).
    // 0x829B19B8
    void SetTimer(float time)
    {
        timerTicks = static_cast<int>(time * 60.0f);
    }

    // 0x829B19D8
    void SetTimerId(int id)
    {
        timerId = id;
    }

    // 0x829B19E8
    int GetTimerTicks() const
    {
        return timerTicks;
    }

    // 0x829B19F8
    int GetTimerId() const
    {
        return timerId;
    }

    // 0x829B1A08
    void DecrementTimerTicks()
    {
        if (!isPaused)
            --timerTicks;
    }

    // 0x829B1A30
    void IncrementTimerTicks()
    {
        if (!isPaused)
            ++timerTicks;
    }

    // 0x829B1A58
    void FlagForRemoval()
    {
        isToBeRemoved = true;
    }

    // 0x829B1A68
    bool GetRemovalFlag() const
    {
        return isToBeRemoved;
    }

    // 0x829B1A78
    void SetRemovalFlag(bool remove)
    {
        isToBeRemoved = remove;
    }

    // 0x829B1A88
    void SetTimerType(eChallengeTimerType type)
    {
        timerType = type;
    }

    // 0x829B1A98
    eChallengeTimerType GetTimerType() const
    {
        return timerType;
    }

    // 0x829B1AA8
    void SetPaused(bool paused)
    {
        isPaused = paused;
    }

    int GetPaused() const;
};

/// The challenge system's timers (TimerManager): countdown timers (also shown on the HUD) and count-up timers,
/// identified by the IDs the Add functions return; Update advances them each simulation tick.
class cChallengeTimerManager
{
    typedef eastl::vector<ChallengeTimer,eastl::allocator> tTimerVector;
    eastl::vector<ChallengeTimer,eastl::allocator> countdownTimerVector;
    eastl::vector<ChallengeTimer,eastl::allocator> countupTimerVector;
    int mTimerIdCounter;

public:
    cChallengeTimerManager();

    virtual ~cChallengeTimerManager();

    void Update();

    int AddCountdownTimer(float time);

    int AddCountupTimer();

    int AddHUDCountdownTimer(float time);

    float GetCountupTime(int timerId);

    float GetCountdownTime(int timerId);

    void RemoveCountupTimer(int timerId);

    void RemoveCountdownTimer(int timerId);

    void ResetCountdownTimer(int timerId, float time);

    void ResetCountupTimer(int timerId, float time);

    void PauseCountupTimer(int timerId);

    void UnPauseCountupTimer(int timerId);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_CHALLENGETIMERMANAGER_H
