// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeTimerManager: the challenge system's countdown and count-up timers,
/// counted in simulation ticks.

#include "challengetimermanager.h"

#include "sk8challengesystem.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "generated/eventsys/messages/cmsgtimerexpired.h"
#include "physics/phystypes.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/// The largest tick count of a count-up timer: it is removed when it gets there.
enum { kMaxCountupTimerTicks = 0x7FFFFFFF };

/**
  \brief Constructs the manager with no timers.
*/
// 0x829BFF38
cChallengeTimerManager::cChallengeTimerManager()
    : mTimerIdCounter(0)
{
}

/**
  \brief Destroys the timers.
*/
// 0x829BFF90
cChallengeTimerManager::~cChallengeTimerManager()
{
}

/**
  \brief Advances the timers one simulation tick and removes those flagged for removal. A
         countdown timer that has run out posts cMsgTimerExpired to the challenge port and is
         flagged for removal; a HUD countdown timer also shows its time on the active mission. A
         count-up timer is flagged for removal when its ticks reach kMaxCountupTimerTicks.
*/
// 0x829CFC40
void cChallengeTimerManager::Update()
{
    SK8_ONLINE(Sk8Online::ScriptTimersUpdate();)   // online: how far the game's timers go this tick
    for (tTimerVector::iterator iter = countdownTimerVector.begin(); iter != countdownTimerVector.end(); ++iter)
    {
        if (iter->GetRemovalFlag())
        {
            iter = countdownTimerVector.erase(iter);
            if (iter == countdownTimerVector.end())
                break;
            --iter;
        }
        else if (iter->GetTimerTicks() < 0)
        {
            cMsgTimerExpired timerExpired(iter->GetTimerId());
            SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(timerExpired);
            iter->FlagForRemoval();
        }
        else
        {
            int steps = 1;
            SK8_ONLINE(steps = Sk8Online::ScriptTimerSteps(iter->GetTimerId());)   // online: a watcher's copy goes on the turn player's clock
            for (int step = 0; step < steps; ++step)
                iter->DecrementTimerTicks();

            if (iter->GetTimerType() == HUD_COUNTDOWN && BE::MissionBackEndManager::GetActiveMissionType() != eChallengeTypes_Unknown)
            {
                BE::BaseMissionBackEnd *activeMission = BE::MissionBackEndManager::GetActiveMission();
                if (activeMission != NULL)
                    activeMission->SetCurrentTime(iter->GetTimerTicks() * kUpdateTime);
            }
        }
    }

    for (tTimerVector::iterator iter = countupTimerVector.begin(); iter != countupTimerVector.end(); ++iter)
    {
        if (iter->GetRemovalFlag())
        {
            iter = countupTimerVector.erase(iter);
            if (iter == countupTimerVector.end())
                return;
            --iter;
        }
        else if (iter->GetTimerTicks() >= kMaxCountupTimerTicks)
        {
            iter->FlagForRemoval();
        }
        else
        {
            int steps = 1;
            SK8_ONLINE(steps = Sk8Online::ScriptTimerSteps(iter->GetTimerId());)   // online: a watcher's copy goes on the turn player's clock
            for (int step = 0; step < steps; ++step)
                iter->IncrementTimerTicks();
        }
    }
}

/**
  \brief Adds a countdown timer.
  \param time  Its time, in seconds.
  \return      The new timer's ID.
*/
// 0x829D2760
int cChallengeTimerManager::AddCountdownTimer(float time)
{
    ChallengeTimer timer;
    int timerId = ++mTimerIdCounter;
    SK8_ONLINE(timerId = Sk8Online::ScriptTimerId(timerId);)
    timer.SetTimerId(timerId);
    timer.SetTimer(time);
    SK8_ONLINE(Sk8Online::ScriptTimerStarts(timerId, timer.GetTimerTicks());)
    countdownTimerVector.push_back(timer);
    return timerId;
}

/**
  \brief Adds a countdown timer whose time is shown on the HUD (the active mission's time).
  \param time  Its time, in seconds.
  \return      The new timer's ID.
*/
// 0x829D2848
int cChallengeTimerManager::AddHUDCountdownTimer(float time)
{
    ChallengeTimer timer;
    timer.SetTimerType(HUD_COUNTDOWN);
    int timerId = ++mTimerIdCounter;
    SK8_ONLINE(timerId = Sk8Online::ScriptTimerId(timerId);)
    timer.SetTimerId(timerId);
    timer.SetTimer(time);
    SK8_ONLINE(Sk8Online::ScriptTimerStarts(timerId, timer.GetTimerTicks());)
    countdownTimerVector.push_back(timer);
    return timerId;
}

/**
  \brief Adds a count-up timer, starting at zero.
  \return  The new timer's ID.
*/
// 0x829D2938
int cChallengeTimerManager::AddCountupTimer()
{
    ChallengeTimer timer;
    int timerId = ++mTimerIdCounter;
    SK8_ONLINE(timerId = Sk8Online::ScriptTimerId(timerId);)
    timer.SetTimerId(timerId);
    countupTimerVector.push_back(timer);
    return timerId;
}

/**
  \brief Flags a countdown timer for removal (Update removes it).
  \param timerId  The timer's ID.
*/
// 0x829B9CF8
void cChallengeTimerManager::RemoveCountdownTimer(int timerId)
{
    SK8_ONLINE(Sk8Online::ScriptTimerRemoved(timerId);)
    for (tTimerVector::iterator iter = countdownTimerVector.begin(); iter != countdownTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
        {
            iter->FlagForRemoval();
            return;
        }
    }
}

/**
  \brief Flags a count-up timer for removal (Update removes it).
  \param timerId  The timer's ID.
*/
// 0x829B9D40
void cChallengeTimerManager::RemoveCountupTimer(int timerId)
{
    for (tTimerVector::iterator iter = countupTimerVector.begin(); iter != countupTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
        {
            iter->FlagForRemoval();
            return;
        }
    }
}

/**
  \brief Restarts a countdown timer with a new time, keeping it when it was flagged for removal.
  \param timerId  The timer's ID.
  \param time     The new time, in seconds.
*/
// 0x829B9D88
void cChallengeTimerManager::ResetCountdownTimer(int timerId, float time)
{
    for (tTimerVector::iterator iter = countdownTimerVector.begin(); iter != countdownTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
        {
            iter->SetRemovalFlag(false);
            iter->SetTimer(time);
            SK8_ONLINE(Sk8Online::ScriptTimerStarts(timerId, iter->GetTimerTicks());)
            return;
        }
    }
}

/**
  \brief Sets a count-up timer to a time.
  \param timerId  The timer's ID.
  \param time     The time, in seconds.
*/
// 0x829B9DE8
void cChallengeTimerManager::ResetCountupTimer(int timerId, float time)
{
    for (tTimerVector::iterator iter = countupTimerVector.begin(); iter != countupTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
        {
            iter->SetTimer(time);
            return;
        }
    }
}

/**
  \brief Pauses a count-up timer.
  \param timerId  The timer's ID.
*/
// 0x829B9E40
void cChallengeTimerManager::PauseCountupTimer(int timerId)
{
    for (tTimerVector::iterator iter = countupTimerVector.begin(); iter != countupTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
            iter->SetPaused(true);
    }
}

/**
  \brief Resumes a paused count-up timer.
  \param timerId  The timer's ID.
*/
// 0x829B9E88
void cChallengeTimerManager::UnPauseCountupTimer(int timerId)
{
    for (tTimerVector::iterator iter = countupTimerVector.begin(); iter != countupTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
            iter->SetPaused(false);
    }
}

/**
  \brief The time of a count-up timer.
  \param timerId  The timer's ID.
  \return         Its time in seconds, or -1 when there is no such timer.
*/
// 0x829B9ED0
float cChallengeTimerManager::GetCountupTime(int timerId)
{
    for (tTimerVector::iterator iter = countupTimerVector.begin(); iter != countupTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
            return iter->GetTimerTicks() * kUpdateTime;
    }

    return -1.0f;
}

/**
  \brief The time left on a countdown timer.
  \param timerId  The timer's ID.
  \return         Its time in seconds, or -1 when there is no such timer.
*/
// 0x829B9F48
float cChallengeTimerManager::GetCountdownTime(int timerId)
{
    for (tTimerVector::iterator iter = countdownTimerVector.begin(); iter != countdownTimerVector.end(); ++iter)
    {
        if (iter->GetTimerId() == timerId)
            return iter->GetTimerTicks() * kUpdateTime;
    }

    return -1.0f;
}

} // namespace Challenge
} // namespace Sk8
