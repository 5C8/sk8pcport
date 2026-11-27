// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_MoviePlayerNoTransition: back end state that plays a movie without a screen transition.

#ifndef BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYERNOTRANSITION_H
#define BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYERNOTRANSITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_game.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state that plays one FE::eMovie full screen: SetState picks the movie and switches the game to
/// eGameState_Movie_Playing (the previous game state comes back on leave); the movie starts when the screen is
/// loaded and the state pops itself when it stops; Previous backs out once kCLOSABLETIME updates have passed.
class BackEndState_MoviePlayerNoTransition : public BackEndState
{
    BE::GameBackEnd::eGameState mGameState;
    FE::eMovie mMovie;
    bool mbPlaying;
    static const int kCLOSABLETIME = 90;
    int mClosableTimer;

public:
    BackEndState_MoviePlayerNoTransition()
    {
    }

    virtual ~BackEndState_MoviePlayerNoTransition()
    {
    }

    virtual void SetState(int state);

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual void OnLoaded();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    bool IsMovieClosable()
    {
        return mClosableTimer <= 0;
    }

private:
    void PlayMovie();

    void StopMovie();
};

} // namespace Sk8

#endif // BE_BESTATES_MOVIEPLAYER_BESTATE_MOVIEPLAYERNOTRANSITION_H
