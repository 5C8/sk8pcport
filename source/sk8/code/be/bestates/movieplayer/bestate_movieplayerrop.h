// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_MoviePlayerRop: back end state that plays a movie without a transition (ROP).

#ifndef BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYERROP_H
#define BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYERROP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_game.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state that plays a movie without a screen transition (the ROP variant of BackEndState_MoviePlayer).
class BackEndState_MoviePlayerRop : public BackEndState
{
    BE::GameBackEnd::eGameState mGameState;
    FE::eMovie mMovie;
    bool mbPlaying;

public:
    BackEndState_MoviePlayerRop()
    {
    }

    virtual ~BackEndState_MoviePlayerRop()
    {
    }

    virtual void SetState(int state);

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual void OnLoaded();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnOutroDone();

private:
    void PlayMovie();

    void StopMovie();
};

} // namespace Sk8

#endif // BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYERROP_H
