// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGameUnload: the flow state that unloads the game module behind the quick loading screen (the
/// downloadable demo plays the sizzle video and the coming soon screen first).

#include "stategameunload.h"

#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace {

// Seconds the quick loading screen stays up before the unload starts, and the coming soon screen's timeout (not
// read in this file; its default lies above its maximum, as in the binary).
#line 24
cVarFloatRef kbGameUnloadingScreenTimeout("FE", "kbGameUnloadingScreenTimeout", "Game unloading screen timeout", 1.0, 0.0, 10.0, NULL);
cVarFloatRef kbComingSoonScreenTimeout("FE", "kbComingSoonScreenTimeout", "Coming Soon screen timeout", 22.0, 0.0, 10.0, NULL);

} // namespace

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 32
static StateRegObject sRegStateGameUnload(STATE_GameUnload, CreateHelper<StateGameUnload>);

/**
  \brief Makes the game unload state.
  \param manager  The flow manager.
*/
// 0x82C20A80
#line 37
StateGameUnload::StateGameUnload(Manager *manager) : State(manager)
{
    // mMovieInitialized is set when the sizzle video starts.
}

/** \brief Starts unloading the game: the downloadable demo plays the sizzle video first, the full game goes
    straight to the loading screen. */
// 0x82C6C1A0
#line 44
void StateGameUnload::DoUnloadGame()
{
    if (kbEnableDownloadableDEMO)
    {
        TransitionTo(&StateGameUnload::SizzleVideoScreenState);
    }
    else
    {
        // No movie: unload behind the quick loading screen.
        TransitionTo(&StateGameUnload::LoadingScreenState);
    }
}

/** \brief The unload screens draw over the front end background. */
// 0x82C42430
#line 58
void StateGameUnload::OnEnterState()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().EnableRenderBackground(true);
}

/** \brief Turns the front end background off again. */
// 0x82C424A8
#line 65
void StateGameUnload::OnLeaveState()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().EnableRenderBackground(false);
}

/**
  \brief State function of the demo's sizzle video: plays it, and once it has started and finished goes to the
         coming soon screen.
  \param event  The flow event.
*/
// 0x82C632E8
#line 72
void StateGameUnload::SizzleVideoScreenState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 79
            mMovieInitialized = false;
            TheBackEndStateManager::Instance().SetState(FE::eSk8HUDState_MoviePlayer, FE::eMovie_Demo_Sizzle);
            break;
        }

        case Event_Update:
        {
#line 91
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Initialized)
            {
                mMovieInitialized = true;
            }
            if (mMovieInitialized && fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Done)
            {
                // The movie counts as finished only once it was seen to start.
                TransitionTo(&StateGameUnload::ComingSoonScreenState);
            }
            break;
        }
    }
#line 113
}

/**
  \brief State function of the demo's coming soon screen: shown until the flow asks the state to exit.
  \param event  The flow event.
*/
// 0x82C52A00
#line 117
void StateGameUnload::ComingSoonScreenState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 123
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_ComingSoon);
            break;

        case Event_RequestExit:
#line 136
            TransitionToExit();
            break;
    }
#line 145
}

/**
  \brief State function of the quick loading screen: brings it up (over the loading tips screen when that is
         stacked) and starts the unload once it was up for kbGameUnloadingScreenTimeout seconds.
  \param event  The flow event.
*/
// 0x82C633D8
#line 149
void StateGameUnload::LoadingScreenState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 155
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.SetDisablePushAndSet(false);
            be.PopAllStates();
            if (be.IsStateInStack(FE::eSk8HUDState_LoadingTips))
            {
#line 160
                be.SetState(FE::eSk8HUDState_LoadingQuick, -1);
            }
            else
            {
#line 164
                be.PushState(FE::eSk8HUDState_LoadingQuick);
            }
            break;
        }

        case Event_Update:
#line 173
            if (GetSecondsInState() >= kbGameUnloadingScreenTimeout)
            {
                TransitionTo(&StateGameUnload::UnloadGameState);
            }
            break;
    }
#line 189
}

/**
  \brief State function of the unload: closes the HUDs, restores the music mode and tells the game module to
         unload; exits once the game module is gone (or unloaded) and the quick loading screen is ready.
  \param event  The flow event.
*/
// 0x82C52A60
#line 193
void StateGameUnload::UnloadGameState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 199
            StatePrintHelper(this).Print("Entering UnloadGameState\n");

            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
            if (gameModule != NULL)
            {
#line 204
                SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetHudManager().CloseHUDs();

                SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetMusicPlayerManager().RevertMusicMode();

                // The game module unloads in its own update.
#line 209
                gameModule->StartGameUnload();
            }
            break;
        }

        case Event_Update:
        {
#line 217
            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());

            if (gameModule == NULL || gameModule->IsGameUnloaded())
            {
                // Leave only once the loading screen covers the world.
#line 226
                BackEndState *loadingScreen = TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_LoadingQuick);
                if (loadingScreen->IsScreenReady() == true)
                {
                    TransitionToExit();
                }
            }
            break;
        }

        case Event_Exit:
        {
#line 240
            StatePrintHelper(this).Print("Exiting UnloadGameState\n");
            break;
        }
    }
#line 244
}

} // namespace Flow
} // namespace Sk8
