// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_DeathRaceChallenge: back-end state of the death race challenge HUD.

#ifndef BE_BESTATES_DEATHRACECHALLENGE_BESTATE_DEATHRACECHALLENGE_H
#define BE_BESTATES_DEATHRACECHALLENGE_BESTATE_DEATHRACECHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back-end state of the death race challenge HUD: steps through the FE::eSk8HUDDeathRaceState
/// states (race info overlay intro/outro, count down, race) of a death race.
class BackEndState_DeathRaceChallenge : public BackEndState
{
    FE::eSk8HUDDeathRaceState mDeathRaceChallengeState;
    int mDeathRaceIntroInfoOverlayId;
    int mDeathRaceCountDownId;
    bool mRaceInfoAccept;
    static bool mRaceInfoIntroDone;
    static bool mRaceInfoOutroDone;

public:
    BackEndState_DeathRaceChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

    // 0x838EA308
    FE::eSk8HUDDeathRaceState GetDeathRaceState() const
    {
        return mDeathRaceChallengeState;
    }

    static void RaceInfoIntroDone(int screenId, void *pObject);

    static void RaceInfoOutroDone(int screenId, void *pObject);

protected:
    void OnLeaveState(FE::eSk8HUDDeathRaceState state);

    void OnEnterState(FE::eSk8HUDDeathRaceState state);
};

} // namespace Sk8

#endif // BE_BESTATES_DEATHRACECHALLENGE_BESTATE_DEATHRACECHALLENGE_H
