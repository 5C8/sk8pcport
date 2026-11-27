// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_FilmChallenge: back-end HUD state of the film challenge.

#ifndef BE_BESTATES_FILMCHALLENGE_BESTATE_FILMCHALLENGE_H
#define BE_BESTATES_FILMCHALLENGE_BESTATE_FILMCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back-end state of the film challenge: OnEnter sets eChallengeTypes_Film and shows the mini map,
/// SetState/OnEnterState/OnLeaveState drive the eSk8HUDFilmState HUD states, in eSk8HUDFilmState_SelectFilm
/// the input picks one of the selectable films (mFilmSelectIndex), and mActivatedReplay records that the
/// state started the replay.
class BackEndState_FilmChallenge : public BackEndState
{
    FE::eSk8HUDFilmState mFilmChallengeState;
    bool mbSelectingFilm;
    int mFilmSelectIndex;
    int mMaxSelectableFilmChallenges;
    bool mActivatedReplay;

public:
    BackEndState_FilmChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

    void FilmHUDLoaded();

    bool GetFilmActivatedReplay()
    {
        return mActivatedReplay;
    }

protected:
    void OnLeaveState(FE::eSk8HUDFilmState state);

    void OnEnterState(FE::eSk8HUDFilmState state);

private:
    void UpdateSelectedFilm();
};

} // namespace Sk8

#endif // BE_BESTATES_FILMCHALLENGE_BESTATE_FILMCHALLENGE_H
