// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MoviePlayer: plays a full-screen movie, with the game audio paused and marquee pedestrians held back.

#include "bestate_movieplayer.h"

#include "audio/audiosystem.h"
#include "be/be_fe.h"
#include "be/bestates/bestate_manager.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "livingworld/livingworldrecipemanager.h"
#include "sim/sim.h"

namespace Sk8 {

/// Remembers the game state to restore on leave, enters the movie-playing game state and selects the movie.
// 0x838B7930
void BackEndState_MoviePlayer::SetState(int state)
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    mGameState = gameBackEnd->GetGameState();
    gameBackEnd->SetGameState(BE::GameBackEnd::eGameState_Movie_Playing);

    mMovie = (FE::eMovie)state;
    mbPlaying = false;
}

/// Pauses the game audio, stops marquee pedestrians from spawning while the movie plays, turns the background
/// renderer on and opens the movie screen.
// 0x838B7998
void BackEndState_MoviePlayer::OnEnter()
{
    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PauseForMovie();

    // No marquee pedestrian recipes during the movie (OnLeave resets the limit).
    if (SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> >::IsValid())
    {
        SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> >::Get()
            .LimitModelCategoryRecipes(LivingWorld::eLivingWorldModelCategory_MarqueePedestrian, 0);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.GetMoviePlayer().Initialize();
    xcore::ConsolePrintFunction("fe.EnableRenderBackground true MoviePlayer::OnEnter\n");
    fe.EnableRenderBackground(true);

    OpenScreen(FE::eSk8FEScreenState_MoviePlayer, NULL);
}

/// Pops this state once the movie has stopped playing.
// 0x838B7A38
void BackEndState_MoviePlayer::OnUpdate(unsigned int dT)
{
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

/// Once the boot flow has run, tells the progression that the rite-of-passage movie action is done.
// 0x838B7AA8
void BackEndState_MoviePlayer::OnOutroDone()
{
    BE::FEBackEnd *feBackEnd = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE));
    if (feBackEnd->IsBootFlowExecuted())
    {
        cMsgProgressActionDone msgActionDone(cProgressionManager::eActionType_ROP);
        TheSimulation::Get().GetBroadcaster().SendMsg(msgActionDone);
    }
}

/// Closes the screen and stops the movie, resumes the audio, lifts the marquee pedestrian limit and restores the
/// game state SetState saved.
// 0x838B7B20
void BackEndState_MoviePlayer::OnLeave()
{
    CloseScreen(false);
    StopMovie();

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    xcore::ConsolePrintFunction("fe.EnableRenderBackground false MoviePlayer::OnLeave\n");
    fe.EnableRenderBackground(false);

    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().ResumeAfterMovie();

    if (SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> >::IsValid())
    {
        SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> >::Get()
            .ResetModelCategoryRecipeLimits(LivingWorld::eLivingWorldModelCategory_MarqueePedestrian);
    }

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    gameBackEnd->SetGameState(mGameState);
}

/**
  \brief Next or Start skips the movie when skipping is allowed; Previous backs out when the movie allows it.
         Both pop the state at once. Never consumes the input.
*/
// 0x838B7BD0
bool BackEndState_MoviePlayer::ReceiveInput(int ScreenId, int keycode, int controller)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

    if (keycode == FE::eAptInput_AptNext || keycode == FE::eAptInput_AptStart)
    {
        // Shipped as is: when the front end always allows skipping, a movie that is not interruptible is still
        // skipped only if it cannot be backed out of.
        if ((fe.IsAlwaysAllowMovieSkip() || fe.GetMoviePlayer().IsInterruptible()) && (fe.GetMoviePlayer().IsInterruptible() || !fe.GetMoviePlayer().CanBackOut()))
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PopState();
        }
    }

    if (keycode == FE::eAptInput_AptPrevious)
    {
        if (fe.GetMoviePlayer().CanBackOut())
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PopState();
        }
    }

    return false;
}

/// Starts the movie once the screen is loaded.
// 0x838B7CC8
void BackEndState_MoviePlayer::OnLoaded()
{
    OnScreenReady(-1);
    PlayMovie();
}

/// Starts the selected movie.
// 0x838B7D00
void BackEndState_MoviePlayer::PlayMovie()
{
    mbPlaying = true;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.GetMoviePlayer().Play(mMovie);
}

/// Stops the movie.
// 0x838B7D58
void BackEndState_MoviePlayer::StopMovie()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.GetMoviePlayer().Stop();
}

} // namespace Sk8
