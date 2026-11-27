// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::OnlineTimer: the countdown of an online session on the HUD.

#ifndef FE_HUD_ONLINETIMER_H
#define FE_HUD_ONLINETIMER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"

namespace Sk8 {
namespace FE {

/// Countdown of an online session, shown on the HUD and the sidekick: SetState says what is counted (eOnlineTimerState);
/// every fifth Update reads the remaining time (the challenge's expiring time while waiting for players or hurrying, the
/// online back end's game lock or location change time) and refreshes the HUD text (ID_ONLINE_WAITING_FOR_SKATERS,
/// ID_ONLINE_GAME_LOCKED, ID_ONLINE_RACE_FINISHING and the like) and the sidekick; GetTime returns the seconds left.
class OnlineTimer
{
    int mTimer;
    eOnlineTimerState mState;
    int mTimerUpdateTicks;

public:
    OnlineTimer();

    ~OnlineTimer();

    int GetTime() const;

    void SetState(eOnlineTimerState state);

    void Update();

private:
    void UpdateHUD();

    void UpdateSidekick();
};

} // namespace FE
} // namespace Sk8

#endif // FE_HUD_ONLINETIMER_H
