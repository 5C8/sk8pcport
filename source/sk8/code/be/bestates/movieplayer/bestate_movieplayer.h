// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_MoviePlayer: back end state that plays a full screen movie (with a screen transition).

#ifndef BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYER_H
#define BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_game.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state that plays a full screen movie (FE::eMovie mMovie), remembering the game state it came from.
class BackEndState_MoviePlayer : public BackEndState
{
    BE::GameBackEnd::eGameState mGameState;
    FE::eMovie mMovie;
    bool mbPlaying;

public:
    BackEndState_MoviePlayer()
    {
    }

    virtual ~BackEndState_MoviePlayer()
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

#endif // BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYER_H
