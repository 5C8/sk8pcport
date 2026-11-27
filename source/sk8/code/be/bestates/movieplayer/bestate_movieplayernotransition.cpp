// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MoviePlayerNoTransition: plays a full-screen movie over the current game state.

#include "bestate_movieplayernotransition.h"

#include "audio/audiosystem.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"

namespace Sk8 {

/// Remembers the game state to restore on leave, enters the movie-playing game state and selects the movie.
// 0x838B8190
void BackEndState_MoviePlayerNoTransition::SetState(int state)
{
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    mGameState = gameBackEnd->GetGameState();
    gameBackEnd->SetGameState(BE::GameBackEnd::eGameState_Movie_Playing);

    mMovie = (FE::eMovie)state;
    mbPlaying = false;
}

/// Pauses the game audio, turns the background renderer on and opens the movie screen; the movie cannot be
/// backed out of for the first kCLOSABLETIME updates.
// 0x838B81F8
void BackEndState_MoviePlayerNoTransition::OnEnter()
{
    mClosableTimer = kCLOSABLETIME;

    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PauseForMovie();

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    xcore::ConsolePrintFunction("fe.EnableRenderBackground true MoviePlayerNoTransition::OnEnter\n");
    fe.EnableRenderBackground(true);
    fe.GetMoviePlayer().Initialize();

    OpenScreen(FE::eSk8FEScreenState_MoviePlayerNoTransition, NULL);
}

/// Counts the closable timer down and pops this state once the movie has stopped playing.
// 0x838B8280
void BackEndState_MoviePlayerNoTransition::OnUpdate(unsigned int dT)
{
    if (mClosableTimer > 0)
        --mClosableTimer;

    if (mbPlaying == true)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        if (fe.GetMoviePlayer().GetMovieState() != FE::FEMoviePlayer::eMovieState_Playing)
        {
            mbPlaying = false;
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PopState();
        }
    }
}

/// Stops the movie, closes the screen, resumes the audio and restores the game state SetState saved.
// 0x838B8318
void BackEndState_MoviePlayerNoTransition::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.EnableBackground(true);
    StopMovie();
    CloseScreen(false);
    xcore::ConsolePrintFunction("fe.EnableRenderBackground false MoviePlayerNoTransition::OnLeave\n");
    fe.EnableRenderBackground(false);

    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().ResumeAfterMovie();

    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    gameBackEnd->SetGameState(mGameState);
}

/// Next or Start stops the movie (OnUpdate then pops the state); Previous backs out at once, when the movie
/// allows it and the closable time is over. Never consumes the input.
// 0x838B83B8
bool BackEndState_MoviePlayerNoTransition::ReceiveInput(int ScreenId, int keycode, int controller)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

    if (keycode == FE::eAptInput_AptNext || keycode == FE::eAptInput_AptStart)
        StopMovie();

    if (keycode == FE::eAptInput_AptPrevious)
    {
        if (fe.GetMoviePlayer().CanBackOut() && IsMovieClosable())
        {
            StopMovie();
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PopState();
        }
    }

    return false;
}

/// Hides the front end background once the screen is loaded and starts the movie.
// 0x838B8468
void BackEndState_MoviePlayerNoTransition::OnLoaded()
{
    OnScreenReady(-1);
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.EnableBackground(false);
    PlayMovie();
}

/// Starts the selected movie.
// 0x838B84B8
void BackEndState_MoviePlayerNoTransition::PlayMovie()
{
    mbPlaying = true;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.GetMoviePlayer().Play(mMovie);
}

/// Stops the movie.
// 0x838B8510
void BackEndState_MoviePlayerNoTransition::StopMovie()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.GetMoviePlayer().Stop();
}

} // namespace Sk8
