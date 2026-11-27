// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMainGameFlow: the flow state of the game itself: loads the game (with the career intro for a new
/// profile), runs single player, online and replay play as sub states, routes the in-game loading requests
/// (teleports, challenge restarts, NIS, streaming stalls) to StateLoading, and unloads the game on exit.

#include "statemaingame.h"

#include "stategameunload.h"
#include "stategodintro.h"
#include "stateloading.h"
#include "StateOnlineGame.h"
#include "StateReplay.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/be_profile.h"
#include "be/be_tricks.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/loadingman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "util/hashname.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 29
static StateRegObject sRegStateMainGameFlow(STATE_MainGameFlow, CreateHelper<StateMainGameFlow>);

static cVarIntRef kPresenceUpdateTime("Net", "kPresenceUpdateTime", "Presence Update Rate", 480, 1, 100000, NULL);
static cVarFloatRef kDemoTimeoutSeconds("Demo", "kDemoTimeoutSeconds", "Demo Timeout", 1800.0, 1.0, 100000.0, NULL);

/**
  \brief Makes the main game state: no game, no replay, no held message.
  \param manager  The flow manager.
*/
// 0x82C35B00
#line 40
StateMainGameFlow::StateMainGameFlow(Manager *manager)
    : State(manager), mIsInSinglePlayerGame(false), mWaitingForTransitionManager(false), mIsInOnlineGame(false), mIsInReplay(false), mIsLoadingReplay(false), mReplayMode(RM_None)
{
}

/**
  \brief The game is started through the DoStart* functions only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C20E08
#line 48
bool StateMainGameFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Routes the in-game loading requests to StateLoading: teleports (to a named location or a
         position), streaming stalls, challenge restarts, transition manager loads, NIS and new party play
         challenges; each one that starts a load (no load already running) waits in LoadingTransition.
  \param msg  The message.
  \return     FR_Filtered for those messages (also when not in a game), else FR_NotFiltered.
*/
// 0x82C83E78
#line 54
FilterResult StateMainGameFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_TeleportLocation:
        {
#line 66
            if (mIsInSinglePlayerGame || mIsInOnlineGame)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);
                const StateMessage_TeleportToLocation *teleport = static_cast<const StateMessage_TeleportToLocation *>(msg.get());

                // A load already running keeps its own transition.
#line 73
                bool isLoading = state->IsLoading();
                unsigned int locationKey = GetHashValue32(teleport->mLocation);

                // The skater arrives in his own stance.
                BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
                Sk8::Skater::FootForward footForward = players->IsPlayerStanceRegular(0) ? Sk8::Skater::FOOTFORWARD_LEFT : Sk8::Skater::FOOTFORWARD_RIGHT;

#line 81
                xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_TeleportLocation DoTeleport\n");
                bool teleported = state->DoTeleport(teleport->GetTransform(), locationKey, footForward);

                if (!isLoading && teleported)
                {
                    xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_TeleportLocation TransitionToSubState LoadingTransition\n");
                    TransitionToSubState(&StateMainGameFlow::LoadingTransition, state);
                }
            }

#line 92
            return FR_Filtered;
        }

        case MESSAGE_TeleportPosition:
        {
#line 97
            if (mIsInSinglePlayerGame || mIsInOnlineGame)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);

                const StateMessage_TeleportToPosition *teleport = static_cast<const StateMessage_TeleportToPosition *>(msg.get());
                bool isLoading = state->IsLoading();
#line 105
                xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_TeleportPosition DoTeleport\n");
                bool teleported = state->DoTeleport(teleport->GetTransform(), 0xFFFFFFFF, teleport->GetFootForward());   // no location key

                if (!isLoading && teleported)
                {
                    xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_TeleportPosition TransitionToSubState LoadingTransition\n");
                    TransitionToSubState(&StateMainGameFlow::LoadingTransition, state);
                }
            }
#line 114
            return FR_Filtered;
        }

        case MESSAGE_StreamingStalled:
        {
#line 119
            if (mIsInSinglePlayerGame)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);

                bool isLoading = state->IsLoading();
                xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_StreamingStalled DoLoading(StateLoading::eLoadingType_StreamingStalled)\n");
                state->DoLoading(StateLoading::eLoadingType_StreamingStalled);

                if (!isLoading)
                {
                    xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_StreamingStalled TransitionToSubState LoadingTransition\n");
                    TransitionToSubState(&StateMainGameFlow::LoadingTransition, state);
                }
            }
#line 135
            return FR_Filtered;
        }

        case MESSAGE_RestartChallenge:
        {
#line 140
            if (mIsInSinglePlayerGame)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);

                bool isLoading = state->IsLoading();
#line 147
                xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_RestartChallenge DoLoading(StateLoading::eLoadingType_RestartChallenge)\n");
                state->DoLoading(StateLoading::eLoadingType_RestartChallenge);

                if (!isLoading)
                {
                    xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_RestartChallenge TransitionToSubState LoadingTransition\n");
                    TransitionToSubState(&StateMainGameFlow::LoadingTransition, state);
                }
            }
#line 156
            return FR_Filtered;
        }

        case MESSAGE_TransitionManagerLoading:
        {
#line 161
            if (mIsInSinglePlayerGame || mWaitingForTransitionManager)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);

                bool isLoading = state->IsLoading();
#line 168
                xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_TransitionManagerLoading DoLoading(StateLoading::eLoadingType_TransitionManager)\n");
                state->DoLoading(StateLoading::eLoadingType_TransitionManager);

                if (!isLoading)
                {
                    xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_TransitionManagerLoading TransitionToSubState LoadingTransition\n");
                    TransitionToSubState(&StateMainGameFlow::LoadingTransition, state);
                }
            }
#line 179
            return FR_Filtered;
        }

        case MESSAGE_NIS:
        {
#line 184
            if (mIsInSinglePlayerGame || mWaitingForTransitionManager)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);

                bool isLoading = state->IsLoading();
#line 191
                xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_NIS DoLoading(StateLoading::eLoadingType_NIS)\n");
                state->DoLoading(StateLoading::eLoadingType_NIS);

                if (!isLoading)
                {
                    xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_NIS TransitionToSubState LoadingTransition\n");
                    TransitionToSubState(&StateMainGameFlow::LoadingTransition, state);
                }
            }
#line 200
            return FR_Filtered;
        }

        case MESSAGE_StartNewPartyPlayChallenge:
        {
#line 205
            if (mIsInSinglePlayerGame)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);

                bool isLoading = state->IsLoading();
#line 212
                xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_StartNewPartyPlayChallenge DoLoading(StateLoading::eLoadingType_StartNewPartyPlayChallenge)\n");
                state->DoLoading(StateLoading::eLoadingType_StartNewPartyPlayChallenge);

                if (!isLoading)
                {
                    xcore::ConsolePrintFunction("StateMainGameFlow: MESSAGE_StartNewPartyPlayChallenge TransitionToSubState LoadingTransition\n");
                    TransitionToSubState(&StateMainGameFlow::LoadingTransition, state);
                }
            }
#line 221
            return FR_Filtered;
        }

        case MESSAGE_EnterReplay:
            // Not filtered here (the switch in the binary covers it: its jump table runs to this case).
            return FR_NotFiltered;
    }

#line 227
    return FR_NotFiltered;
}

/** \brief Leaving the state: drops the replay mode and the held replay message. */
// 0x82C548E8
#line 233
void StateMainGameFlow::OnLeaveState()
{
    mReplayMode = RM_None;
    mStateMessage = NULL;
}

/** \brief The game is never entered by a message (AcceptImpl takes none): fails. */
// 0x82C54990
#line 241
void StateMainGameFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/**
  \brief Starts a replay from the main menu: one human player on the active controller, the replay game
         loads (msg is kept for StateReplay) and LoadReplayState waits for it.
  \param msg  The message that asked for the replay.
*/
// 0x82C965A0
#line 249
void StateMainGameFlow::DoStartReplay(const Sk8::Net::Ptr<StateMessage> &msg)
{
    StatePrintHelper(this).Print("FLOW: StateMainGameFlow::DoStartReplay()\n");

    int controllerPort = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().GetActivePlayerPort();
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    players->ResetPlayers();
    players->CreatePlayer(0, BE::PT_Human, -1);

    if (controllerPort < 0) controllerPort = 0;
    players->SetPlayerControllerIndex(0, controllerPort);

    StateLoading *state = GetState<StateLoading>();
    mStateMessage = msg;
    mReplayMode = RM_MainMenu;

    // The game module loads the game as a replay game.

#line 268
    static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().isReplayGame = true;
    xcore::ConsolePrintFunction("StateMainGameFlow: DoStartReplay DoLoading(StateLoading::eLoadingType_ReplayLoad)\n");
    state->DoLoading(StateLoading::eLoadingType_ReplayLoad);

    xcore::ConsolePrintFunction("StateMainGameFlow: DoStartReplay TransitionToSubState LoadReplayState\n");
    TransitionToSubState(&StateMainGameFlow::LoadReplayState, state);
}

/**
  \brief Starts a single player game: one human player on the active controller (party play sets up its
         own players), the game loads and LoadGameState waits for it.
*/
// 0x82C993A0
#line 279
void StateMainGameFlow::DoStartSinglePlayerGame()
{
    StatePrintHelper(this).Print("FLOW: StateMainGameFlow::DoStartSinglePlayerGame()\n");

    //
    StateLoading *load = GetState<StateLoading>();
    XCORE_ASSERT(load);

    // Party play has set up its players already.
    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode != BE::CommonBackEnd::GM_PartyPlay)
    {
        int controllerPort = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().GetActivePlayerPort();
        BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

        players->ResetPlayers();
        players->CreatePlayer(0, BE::PT_Human, -1);

        if (controllerPort < 0) controllerPort = 0;
        players->SetPlayerControllerIndex(0, controllerPort);
    }

    xcore::ConsolePrintFunction("StateMainGameFlow: DoStartSinglePlayerGame DoLoading(StateLoading::eLoadingType_GameLoad)\n");
    load->DoLoading(StateLoading::eLoadingType_GameLoad);

    xcore::ConsolePrintFunction("StateMainGameFlow: DoStartSinglePlayerGame TransitionToSubState LoadGameState\n");
    TransitionToSubState(&StateMainGameFlow::LoadGameState, load);
}

/**
  \brief Starts an online game: StateOnlineGame joins the game msg names and runs as the sub state.
  \param msg  The message that asked for the game.
*/
// 0x82C9ECF0
#line 309
void StateMainGameFlow::DoStartOnlineGame(const Sk8::Net::Ptr<StateMessage> &msg)
{
    StatePrintHelper(this).Print("FLOW: StateMainGameFlow::DoStartOnlineGame()\n");

    StateOnlineGame *game = GetState<StateOnlineGame>();
    XCORE_ASSERT(game);

    xcore::ConsolePrintFunction("StateMainGameFlow: DoStartOnlineGame DoJoinOnlineGame\n");
    game->DoJoinOnlineGame(msg);

    xcore::ConsolePrintFunction("StateMainGameFlow: DoStartOnlineGame TransitionToSubState OnlineSubState\n");
    TransitionToSubState(&StateMainGameFlow::OnlineSubState, game);
}

/**
  \brief State function after an exit request: unloads a loaded game (StateGameUnload as the sub state)
         and ends the state once no game is loaded.
  \param event  The flow event.
*/
// 0x82C6C650
#line 325
void StateMainGameFlow::HandleRequestExit(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 331
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter HandleRequestExit\n");
            break;

        case Event_Update:
        {
#line 338
            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
            if (gameModule != NULL && gameModule->IsGameLoaded())
            {
                StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: game is loaded, start unloading game!\n");

                StateGameUnload *unload = GetState<StateGameUnload>();
                XCORE_ASSERT(unload);

                xcore::ConsolePrintFunction("StateMainGameFlow: HandleRequestExit DoUnloadGame\n");
                unload->DoUnloadGame();

                xcore::ConsolePrintFunction("StateMainGameFlow: HandleRequestExit TransitionToSubState UnloadGameState\n");
                TransitionToSubState(&StateMainGameFlow::UnloadGameState, unload);
            }
            else if (gameModule != NULL && gameModule->IsGameUnloaded())
            {
                StatePrintHelper(this).Print("FLOW: StateMainGameFlow::ExitGame, game is Unloaded, exit!\n");
                TransitionToExit();
            }
            else if (gameModule == NULL)   // nothing to unload
            {
                StatePrintHelper(this).Print("FLOW: StateMainGameFlow::ExitGame, no game module found, exit!\n");
                TransitionToExit();
            }
            break;
        }

        case Event_Exit:
#line 371
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit HandleRequestExit\n");
            break;
    }
#line 375
}

/**
  \brief State function while party play waits for the transition manager to load the next challenge
         (MESSAGE_TransitionManagerLoading is accepted meanwhile).
  \param event  The flow event.
*/
// 0x82C6C868
#line 379
void StateMainGameFlow::WaitTransitionManagerSubstate(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 385
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter WaitTransitionManagerSubstate\n");
            mWaitingForTransitionManager = true;
            break;

        case Event_RequestExit:
#line 397
            TransitionTo(&StateMainGameFlow::HandleRequestExit);
            break;

        case Event_Exit:
#line 402
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit WaitTransitionManagerSubstate\n");
            mWaitingForTransitionManager = false;
            break;
    }
#line 407
}

/**
  \brief State function while the single player game runs: sets the rich presence on entering and resets
         the tricks back end on leaving (a replay watched in game keeps the game running: RM_InGame).
  \param event  The flow event.
*/
// 0x82C6C930
#line 411
void StateMainGameFlow::SinglePlayerSubstate(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 417
            if (mReplayMode == RM_InGame)
            {
                mReplayMode = RM_None;
            }
            else
            {
                StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter SinglePlayerSubstate\n");
                mIsInSinglePlayerGame = true;

                mPresenceHandler = Sk8::Net::PushPresence("StateMainGame");
                if (mPresenceHandler)
                {
                    mPresenceHandler->SetPresence(Sk8::Net::NP_SkatingIn);
                }
            }
            break;

        case Event_RequestExit:
#line 449
            TransitionTo(&StateMainGameFlow::HandleRequestExit);
            break;

        case Event_Exit:
#line 454
            if (mReplayMode != RM_InGame)
            {
                StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit SinglePlayerSubstate\n");
                mIsInSinglePlayerGame = false;
                mPresenceHandler = NULL;
            }

#line 461
            static_cast<BE::TricksBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS))->Reset();
            break;
    }
#line 465
}

/**
  \brief State function while the online game runs (StateOnlineGame is the sub state).
  \param event  The flow event.
*/
// 0x82C6CAB8
#line 469
void StateMainGameFlow::OnlineSubState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 475
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: Substate to %s\n", GetSubState()->GetName());
            mIsInOnlineGame = true;
            break;

        case Event_RequestExit:
#line 492
            TransitionTo(&StateMainGameFlow::HandleRequestExit);
            break;

        case Event_Exit:
#line 497
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit OnlineSubState\n");
            mIsInOnlineGame = false;
            break;
    }
#line 502
}

/**
  \brief State function while the replay game loads; once it is loaded (StateLoading done) StateReplay
         starts with the held replay message and runs as the sub state in ReplayState.
  \param event  The flow event.
*/
// 0x82C95AE0
#line 507
void StateMainGameFlow::LoadReplayState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 513
            StatePrintHelper(this).Print("FLOW: enter LoadReplayState\n");
            mIsLoadingReplay = true;
            break;

        case Event_Update:
#line 523
            if (GetSubState() == NULL)
            {
                StateReplay *replay = GetState<StateReplay>();
                XCORE_ASSERT(replay);
                replay->DoStartReplay(mStateMessage);
                TransitionToSubState(&StateMainGameFlow::ReplayState, replay);
            }
#line 531
            break;

        case Event_Exit:
#line 538
            mIsLoadingReplay = false;
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit LoadReplayState\n");
            break;
    }
#line 543
}

/**
  \brief State function while the replay plays (StateReplay is the sub state); when it ends: back to the
         single player game for a replay watched in game, the exit handling after an exit request, or the
         main front end with the smart phone open.
  \param event  The flow event.
*/
// 0x82C734E8
#line 547
void StateMainGameFlow::ReplayState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 553
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter ReplayState\n");
            mIsInReplay = true;
            break;

        case Event_Update:
#line 563
            if (GetSubState() == NULL)
            {
                if (mReplayMode == RM_InGame)
                {
                    TransitionTo(&StateMainGameFlow::SinglePlayerSubstate);
                }
                else if (IsExitRequested())
                {
                    TransitionTo(&StateMainGameFlow::HandleRequestExit);
                }
                else
                {
                    // Back to the main menu, where the replay was started from.

#line 579
                    static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().isReplayGame = false;
                    SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flowmsg", 0) StateMessage_EnterMainFE_OpenSmartPhone());
                }
            }
            break;

        case Event_Exit:
#line 592
            mIsInReplay = false;
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit ReplayState\n");
            break;
    }
#line 597
}

/**
  \brief State function while the game loads (StateLoading is the sub state); once loaded: the career
         intro for a new single player profile (not in the downloadable demo), the transition manager
         wait for party play, else the single player game.
  \param event  The flow event.
*/
// 0x82C980C8
#line 602
void StateMainGameFlow::LoadGameState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 608
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter LoadGameState\n");
            break;

        case Event_SubstateExit:
#line 613
            if (kbEnableDownloadableDEMO)
            {
                TransitionTo(&StateMainGameFlow::SinglePlayerSubstate);
                break;
            }

            // A new profile starts its career with the intro movie.

#line 621
            if (static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->IsNewProfile() && static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer)
            {
                StateGodIntro *state = GetState<StateGodIntro>();
                XCORE_ASSERT(state);
                state->DoGodIntro();

                TransitionToSubState(&StateMainGameFlow::GodIntro, state);
            }
#line 631
            else if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
            {
                TransitionTo(&StateMainGameFlow::WaitTransitionManagerSubstate);
            }
            else
            {
                TransitionTo(&StateMainGameFlow::SinglePlayerSubstate);
            }
#line 642
            break;

        case Event_RequestExit:
#line 650
            TransitionTo(&StateMainGameFlow::HandleRequestExit);
            break;

        case Event_Exit:
#line 655
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit LoadGameState\n");
            break;
    }
#line 659
}

/**
  \brief State function while the game unloads (StateGameUnload is the sub state); ends the state when
         it is done.
  \param event  The flow event.
*/
// 0x82C43178
#line 663
void StateMainGameFlow::UnloadGameState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 669
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter UnloadGameState\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
#line 674
            TransitionToExit();
            break;

        case Event_Exit:
#line 688
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit UnloadGameState\n");
            break;
    }
#line 692
}

/**
  \brief State function while an in-game load runs (StateLoading is the sub state); back to the single
         player game when it is done.
  \param event  The flow event.
*/
// 0x82C6CBA0
#line 696
void StateMainGameFlow::LoadingTransition(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 702
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter LoadingTransition\n");
            break;

        case Event_SubstateExit:
#line 707
            TransitionTo(&StateMainGameFlow::SinglePlayerSubstate);
            break;

        case Event_RequestExit:
#line 716
            TransitionToExit();
            break;

        case Event_Exit:
#line 721
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit LoadingTransition\n");
            break;
    }
#line 725
}

/**
  \brief State function while the career intro plays (StateGodIntro is the sub state); then the game
         loads (again) and LoadGameState waits for it.
  \param event  The flow event.
*/
// 0x82C98298
#line 729
void StateMainGameFlow::GodIntro(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 735
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter GodIntroMovie1\n");
            break;

        case Event_SubstateExit:
        {
#line 741
            StateLoading *load = GetState<StateLoading>();
            XCORE_ASSERT(load);

            xcore::ConsolePrintFunction("StateMainGameFlow: GodIntro DoLoading(StateLoading::eLoadingType_GameLoad)\n");
            load->DoLoading(StateLoading::eLoadingType_GameLoad);

            xcore::ConsolePrintFunction("StateMainGameFlow: GodIntro Event_SubstateExit TransitionToSubState LoadGameState\n");
            TransitionToSubState(&StateMainGameFlow::LoadGameState, load);
            break;
        }

        case Event_RequestExit:
#line 757
            TransitionTo(&StateMainGameFlow::HandleRequestExit);
            break;

        case Event_Exit:
#line 762
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit GodIntroMovie1\n");
            break;
    }
#line 766
}

/**
  \brief State function while a memory card flow runs as the sub state.
  \param event  The flow event.
*/
// 0x82C35CA8
#line 769
void StateMainGameFlow::MemcardFlow(EventType event)
{
    switch (event)
    {
        case Event_Update:
#line 783
            EA::Thread::ThreadSleep(1);
            break;

        case Event_RequestExit:
#line 789
            TransitionToExit();
            break;
    }
#line 797
}

} // namespace Flow
} // namespace Sk8
