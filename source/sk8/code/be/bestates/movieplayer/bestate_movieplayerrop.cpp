// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MoviePlayerRop: the rite-of-passage movie player (BackEndState_MoviePlayer on its own screen,
/// and Next or Start always skip).

#include "bestate_movieplayerrop.h"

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
// 0x838B7D90
void BackEndState_MoviePlayerRop::SetState(int state)
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    mGameState = gameBackEnd->GetGameState();
    gameBackEnd->SetGameState(BE::GameBackEnd::eGameState_Movie_Playing);

    mMovie = (FE::eMovie)state;
    mbPlaying = false;
}

/// Pauses the game audio, stops marquee pedestrians from spawning while the movie plays, turns the background
/// renderer on and opens the movie screen.
// 0x838B7DF8
void BackEndState_MoviePlayerRop::OnEnter()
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

    OpenScreen(FE::eSk8FEScreenState_MoviePlayerROP, NULL);
}

/// Pops this state once the movie has stopped playing.
// 0x838B7E98
void BackEndState_MoviePlayerRop::OnUpdate(unsigned int dT)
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
// 0x838B7F08
void BackEndState_MoviePlayerRop::OnOutroDone()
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
// 0x838B7F80
void BackEndState_MoviePlayerRop::OnLeave()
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

/// Next or Start skips the movie; Previous backs out when the movie allows it. Both pop the state at once.
/// Never consumes the input.
// 0x838B8030
bool BackEndState_MoviePlayerRop::ReceiveInput(int ScreenId, int keycode, int controller)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

    if (keycode == FE::eAptInput_AptNext || keycode == FE::eAptInput_AptStart)
    {
        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
        be.PopState();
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
// 0x838B80C8
void BackEndState_MoviePlayerRop::OnLoaded()
{
    OnScreenReady(-1);
    PlayMovie();
}

/// Starts the selected movie.
// 0x838B8100
void BackEndState_MoviePlayerRop::PlayMovie()
{
    mbPlaying = true;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.GetMoviePlayer().Play(mMovie);
}

/// Stops the movie.
// 0x838B8158
void BackEndState_MoviePlayerRop::StopMovie()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.GetMoviePlayer().Stop();
}

} // namespace Sk8
