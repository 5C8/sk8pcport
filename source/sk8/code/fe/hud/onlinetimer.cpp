// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::OnlineTimer: the countdown of an online session (waiting for skaters, game locking, race
/// finishing, location change), shown on the HUD and on the sidekick.

#include "onlinetimer.h"

#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "challenge/sk8challengesystem.h"
#include "fe/apt/aptvariableintegration.h"
#include "Localizer/localizer.hpp"

#include <string.h>

namespace Sk8 {
namespace FE {

/// The simulation singleton (owner of the challenge system and its status).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;
/// The back-end state manager singleton (owner of the sidekick state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/// Update reads the time and refreshes the texts on every kOnlineTimerUpdateInterval-th call.
enum { kOnlineTimerUpdateInterval = 5 };
/// Size of the text buffers.
enum { kOnlineTimerTextLength = 256 };

// 0x83808F60
/**
  \brief Creates a stopped timer (eOnlineTimerState_None, no time left).
*/
OnlineTimer::OnlineTimer()
: mTimer(0),
  mState(eOnlineTimerState_None),
  mTimerUpdateTicks(0)
{
}

// 0x83808F90
OnlineTimer::~OnlineTimer()
{
}

// 0x83808F98
/**
  \brief The time left, in seconds.
*/
int OnlineTimer::GetTime() const
{
    return mTimer;
}

// 0x83808FA8
/**
  \brief Every kOnlineTimerUpdateInterval-th call: reads the time left for the current state and refreshes the HUD and
         sidekick texts.
*/
void OnlineTimer::Update()
{
    mTimerUpdateTicks++;
    if (mTimerUpdateTicks % kOnlineTimerUpdateInterval == 0)
    {
        Sk8::BE::OnlineBackEnd *onlineBE = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));

        switch (mState)
        {
        case eOnlineTimerState_WaitingForPlayers:
        case eOnlineTimerState_Hurry:
        case eOnlineTimerState_None:
            {
                // The challenge's own countdown.
                Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
                mTimer = static_cast<int>(cs.GetExpiringTime());

                if (mTimer < 0)
                {
                    mTimer = 0;
                }
            }
            break;

        case eOnlineTimerState_GameLocking:
            mTimer = onlineBE->GetGameLockTimeRemaining();
            break;

        case eOnlineTimerState_LocationChange:
            mTimer = onlineBE->GetLocationChangeTimeRemaining();
            break;
        }

        UpdateHUD();
        UpdateSidekick();
    }
}

// 0x838090D8
/**
  \brief Sets what the timer counts down.
  \param state  The new state.
*/
void OnlineTimer::SetState(eOnlineTimerState state)
{
    mState = state;
}

// 0x838090F0
/**
  \brief Gives the HUD the description and timer texts of the current state ("#" where there is none).
*/
void OnlineTimer::UpdateHUD()
{
    char descriptionText[kOnlineTimerTextLength] = { 0 };
    char timerText[kOnlineTimerTextLength] = { 0 };

    switch (mState)
    {
    case eOnlineTimerState_WaitingForPlayers:
        rw::core::stdc::Snprintf(descriptionText, kOnlineTimerTextLength, "ID_ONLINE_WAITING_FOR_SKATERS");
        rw::core::stdc::Snprintf(timerText, kOnlineTimerTextLength, "#");
        break;

    case eOnlineTimerState_GameLocking:
        {
            unsigned int loc_id = 0x5F955F32;
            Sk8::BE::PlayersBackEnd *playersBE = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));

            if (mTimer > 0)
            {
                EA::Localizer::LocalizerManager::FormatString(descriptionText, loc_id, playersBE->GetNumPlayers());
                EA::Localizer::LocalizerManager::FormatNumber(timerText, static_cast<float>(mTimer), true, 0);
            }
            else
            {
                rw::core::stdc::Snprintf(descriptionText, kOnlineTimerTextLength, "ID_ONLINE_GAME_LOCKED");
                rw::core::stdc::Snprintf(timerText, kOnlineTimerTextLength, "#");
            }
        }
        break;

    case eOnlineTimerState_Hurry:
        rw::core::stdc::Snprintf(descriptionText, kOnlineTimerTextLength, "ID_ONLINE_RACE_FINISHING");
        EA::Localizer::LocalizerManager::FormatNumber(timerText, static_cast<float>(mTimer), true, 0);
        break;

    case eOnlineTimerState_LocationChange:
        if (mTimer > 0)
        {
            rw::core::stdc::Snprintf(descriptionText, kOnlineTimerTextLength, "ID_ONLINE_MOVING_LOCATION");
            EA::Localizer::LocalizerManager::FormatNumber(timerText, static_cast<float>(mTimer), true, 0);
        }
        else
        {
            rw::core::stdc::Snprintf(descriptionText, kOnlineTimerTextLength, "ID_ONLINE_GAME_LOCKED");
            rw::core::stdc::Snprintf(timerText, kOnlineTimerTextLength, "#");
        }
        break;

    default:
        rw::core::stdc::Snprintf(descriptionText, kOnlineTimerTextLength, "#");
        rw::core::stdc::Snprintf(timerText, kOnlineTimerTextLength, "#");
        break;
    }

    AptVariableIntegration::UpdateOnlineTimer(descriptionText, timerText);
}

// 0x83809348
/**
  \brief Gives the sidekick the timer text of the current state ("#" where there is none).
*/
void OnlineTimer::UpdateSidekick()
{
    char buff[kOnlineTimerTextLength] = { 0 };

    switch (mState)
    {
    case eOnlineTimerState_WaitingForPlayers:
        rw::core::stdc::Snprintf(buff, kOnlineTimerTextLength, "ID_ONLINE_WAITING_FOR_SKATERS");
        break;

    case eOnlineTimerState_GameLocking:
        if (mTimer > 0)
        {
            unsigned int loc_id = 0xF6F6F778;
            EA::Localizer::LocalizerManager::FormatString(buff, loc_id, mTimer);
        }
        else
        {
            rw::core::stdc::Snprintf(buff, kOnlineTimerTextLength, "ID_ONLINE_GAME_LOCKED");
        }
        break;

    case eOnlineTimerState_Hurry:
        {
            unsigned int loc_id = 0x52F1376E;
            EA::Localizer::LocalizerManager::FormatString(buff, loc_id, mTimer);
        }
        break;

    case eOnlineTimerState_LocationChange:
        {
            unsigned int loc_id = 0x6134109D;
            EA::Localizer::LocalizerManager::FormatString(buff, loc_id, mTimer);
        }
        break;

    default:
        rw::core::stdc::Snprintf(buff, kOnlineTimerTextLength, "#");
        break;
    }

    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->UpdateTimerText(buff);
}

} // namespace FE
} // namespace Sk8
