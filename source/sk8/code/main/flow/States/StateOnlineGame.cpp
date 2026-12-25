// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateOnlineGame: the flow state of an online game: joins the game, uploads and loads the players' recipes,
/// loads the world (front end, streamer, challenge hull, boundary) in step with the other peers, runs the lobby
/// free skate and the challenges with their results, and leaves or recycles the game.

#include "StateOnlineGame.h"

#include "netchallenge.h"
#include "stateloading.h"
#include "StateOnlineAchievements.h"
#include "StateOnlineRecentSkaters.h"
#include "StateOnlineRecipe.h"
#include "assets/gameassetmanager.h"
#include "be/be_players.h"
#include "be/be_tricks.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_loading.h"
#include "be/missions/be_besttrickmission.h"
#include "be/missions/be_jammission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/locationmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "generated/eventsys/messages/cmsgfinalresultsready.h"
#include "generated/eventsys/messages/cmsgpostchallengedisplayexit.h"
#include "juice/juicehookmanager.h"
#include "main/flow/FlowFactory.h"
#include "main/loadingman.h"
#include "main/modules/debugfe.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/simpres/datasysman.h"
#include "net/net.h"
#include "net/netachievements.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/netprogression.h"
#include "net/NetUtil.h"
#include "physics/physicsworld.h"
#include "recipes/characterrecipeloader.h"
#include "render/renderman.h"
#include "rw/core/filesys/directory.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sim/simcontroller.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace Sk8 {

typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

enum { kSendToGameHost = -2 };     ///< Network::SendMessage destination: the game host.

/**
  \brief The HUD of an online challenge type.
  \param type  The challenge type.
  \return      Its HUD (the online free skate HUD for the others).
*/
// 0x82C1F100
#line 75
FE::HudManager::eChallengeHud GetChallengeHud(Net::ChallengeType type)
{
    FE::HudManager::eChallengeHud hud;
    switch (type)
    {
        case Net::Challenge_SKATE:      hud = FE::HudManager::eChallengeHud_SkateChallenge; break;

        case Net::Challenge_BestTrick:  hud = FE::HudManager::eChallengeHud_BestTrickChallenge; break;

        case Net::Challenge_OwnTheSpot: hud = FE::HudManager::eChallengeHud_SpotChallenge; break;

        case Net::Challenge_Jam:        hud = FE::HudManager::eChallengeHud_JamChallenge; break;

        case Net::Challenge_SpotRace:   hud = FE::HudManager::eChallengeHud_SpotRaceChallenge; break;

        case Net::Challenge_DeathRace:  hud = FE::HudManager::eChallengeHud_DeathRaceChallenge; break;




        default:                        hud = FE::HudManager::eChallengeHud_OnlineFreeskate; break;
    } return hud;
}

/**
  \brief The game quality for a number of players: high up to 2, medium up to 4, low above.
  \param numPlayers  The number of players.
  \return            The quality.
*/
// 0x82C1F198
#line 98
BE::CommonBackEnd::GameQuality GetGameQuality(unsigned int numPlayers)
{








    BE::CommonBackEnd::GameQuality quality = BE::CommonBackEnd::GQ_High;
    if (numPlayers > 4)
    {
        quality = BE::CommonBackEnd::GQ_Low;
    }
    else if (numPlayers > 2)
    {
        quality = BE::CommonBackEnd::GQ_Med;
    }


    return quality;
}

namespace Flow {

/** \brief Tells whether a directory entry is a world texture file ("_Textures", "_Textures_def"). */
// 0x82C1F1D0
inline bool IsTextureEntry(rw::core::filesys::DirectoryEntry &entry)
{
    const char *name = entry.GetName();
    return strstr(name, "_Textures") != NULL || strstr(name, "_Textures_def") != NULL;
}

/** \brief Finds the streamed world file of a world (exact name, else a name starting with it); asserts if none. */
// 0x82C1F250
void GetWorldFile(const char *world, char *worldFile, unsigned int maxSize)
{

    worldFile[0] = 0;
    const unsigned int worldLength = strlen(world);

    rw::core::filesys::DirectoryEntry directory_entry;
    directory_entry.OpenDirectory(kWorldStreamedFolder, kWorldStreamedExt);

    for (; directory_entry.IsValid(); directory_entry.GetNextFile())
    {
        if (!IsTextureEntry(directory_entry))
        {
            char temp[256];
            strcpy(temp, directory_entry.GetName());


            char *extension = strrchr(temp, '.');
            if (extension != NULL)
            {
                *extension = 0;
            }


            if (rw::core::stdc::StringNoCaseCompare(temp, world) == 0)
            {
                rw::core::stdc::Snprintf(worldFile, maxSize, "%s\\%s", kWorldStreamedFolder, directory_entry.GetName());
                return;
            }
        }
    }
    // No exact match: the first file whose name starts with the world's.
    directory_entry.OpenDirectory(kWorldStreamedFolder, kWorldStreamedExt);
    for (; directory_entry.IsValid(); directory_entry.GetNextFile())
    {
        if (!IsTextureEntry(directory_entry))
        {

            if (rw::core::stdc::StringnNoCaseCompare(directory_entry.GetName(), world, worldLength) == 0)
            {
                rw::core::stdc::Snprintf(worldFile, maxSize, "%s\\%s", kWorldStreamedFolder, directory_entry.GetName());
                return;
            }
        }
    }

    XCORE_ASSERT_MSG(false, "Error: Failed to find world file for world %s\n", world);
}


static StateRegObject sRegStateOnlineGame(STATE_OnlineGame, CreateHelper<StateOnlineGame>);

/**
  \brief Makes the online game state; Reset clears the game when one is joined.
  \param manager  The flow manager.
*/
// 0x82C6AC50
#line 190
StateOnlineGame::StateOnlineGame(Manager *manager)
    : StateOnlineBase(manager), mStateRef(NULL), mOldLoadSequenceNumber(0), mCurrentLoadSequenceNumber(0), mBlackScreenEnabled(false)
{

}

/** \brief Forgets the game: flags, messages, challenge, the player to watch, the load state and the recipes. */
// 0x82C4D190
#line 198
void StateOnlineGame::Reset()
{
    mConnected = false;
    mLobbySkate = false;
    mFreeSkate = false;
    mChallengeSkate = false;
    mChallengeComplete = false;
    mChallengeCleanupDone = false;
    mNeedsNewGameReset = false;
    mShutdownStreamer = true;
    mLoadingState = LS_Unloaded;
    mReset = NULL;
    mGameAttribs = NULL;
    mComplete = NULL;
    mChallengeKey = ~0ull;
    mChallengeType = Net::Challenge_Invalid;
    mExitResultsDisplayMsg = NULL;
    mChangeMsg = NULL;
    mPlayerToWatch[0] = 0;
    mFilter = Net::SMF_Invalid;
    mCurrentGameRoomLeaderPeerID = -1;
    mIsRecipeUploaded = RS_UKNOWN;
    mLoadingNIS = false;
    mOldLoadSequenceNumber = 0xFFFFFFFF;
    mCurrentLoadSequenceNumber = 0xFFFFFFFF;
    mLoadingScreen = FE::eSk8HUDState_LoadingTips;
    mInReplay = false;
    mGameLeaderChanged = false;
    mRecipesToLoad.clear();

    mChallengeKeys.clear();



    BE::OnlineBackEnd::SetLoadingScreenLoaded(false);
    BE::OnlineBackEnd::SetCloseLoadingScreen(false);
    BE::OnlineBackEnd::SetIsLobbySkate(false);
}

/**
  \brief Filters the flow messages while in an online game.
  \param msg  The message.
  \return     FR_Filtered for the messages the game handles (NIS, challenge change, challenge complete/leave,
              enter game, private session, replay), FR_NotFiltered for the others.
*/
// 0x82C3E210
#line 239
FilterResult StateOnlineGame::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {


        case MESSAGE_ConvertPrivateSession:
        {
            Sk8::Net::AutoPtr<Sk8::Net::Message_GameRequest> request;
            request->mRequest = Sk8::Net::Request_OpenPrivateGameToPublic;
            request->mValue = 1;

            TheNetwork::Get().SendMessage(request, kSendToGameHost, false);

            return FR_Filtered;
        }


        case MESSAGE_ChallengeComplete:
            StatePrintHelper(this).Print("Received Challenge Complete Msg (%d)\n", mChallengeSkate);
            if (mChallengeSkate)
            {
                mChallengeComplete = true;
            }
            return FR_Filtered;


        case MESSAGE_ChallengeLeaveGame:

            mChallengeCleanupDone = true;
            return FR_Filtered;


        case MESSAGE_EnterGame:

            StatePrintHelper(this).Print("Flow::StateOnlineGame filtered message ENTERGAME\n");

            return FR_Filtered;


        case MESSAGE_NIS:

            XCORE_ASSERT(mLoadingNIS == false);
            mLoadingNIS = true;
            return FR_Filtered;


        case MESSAGE_ChangeChallenge:

            if (Sk8::Net::IsHost())
            {
                const StateMessage_ChangeChallenge *change = static_cast<const StateMessage_ChangeChallenge *>(msg.get());

                Sk8::Net::AutoPtr<Sk8::Net::Message_GameRequestChange> request;
                request->mChallengeType = change->mChallengeType;
                request->mChallengeKey = change->mChallengeKey;

                TheNetwork::Get().SendMessage(request, kSendToGameHost, false);
            }

            return FR_Filtered;


        case MESSAGE_OnlineEnterReplay:

            mInReplay = true;
            return FR_Filtered;


        case MESSAGE_OnlineExitReplay:

            mInReplay = false;
            return FR_Filtered;


        default:
            break;
    }

    return FR_NotFiltered;
}

/** \brief Entering the state: listens to the network, pushes the online game's rich presence and culls fewer
    small objects. */
// 0x82C4D4B0
#line 323
void StateOnlineGame::OnEnterState()
{
    StateOnlineBase::OnEnterState();
    mPresenceHandler = Sk8::Net::PushPresence("StateOnlineGame");
    Render::RenderMan::Get()->SetEnterOnlineGame();
    mBlackScreenRefCount = 0;
}

/** \brief Leaving the state: stops listening to the network, drops the presence, closes the online HUDs, makes
    the game offline again, abandons a running game's challenge, resumes the simulation and restores culling. */
// 0x82C5F958
#line 333
void StateOnlineGame::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    mPresenceHandler = NULL;

    TheFrontEndManager::Instance().GetHudManager().CloseOnlineHuds();

    // Back to an offline game.
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    gameBackEnd->SetIsNetworkGame(false);
    gameBackEnd->SetGhostSystemEnabled(false);
    gameBackEnd->SetChallengeKey(~0ull);
    gameBackEnd->GetGameInfo().gameMode = BE::CommonBackEnd::GM_NoProfileFreeSkate;
    gameBackEnd->SetIsOnlineRace(false);
    gameBackEnd->SetGameQuality(BE::CommonBackEnd::GQ_High);
    gameBackEnd->SetIsReplayEnabled(true);
    SK8App->GetDataSysMan().EnableCompression();

    AppModule *module = SK8App->GetActiveModule();
    if (module != NULL && module->GetType() == GameModule::MODULE_TYPE)
    {
        // A loaded game abandons its running challenge.
        GameModule *gameModule = static_cast<GameModule *>(module);
        if (gameModule->IsGameLoaded())
        {
            cMsgAbandonChallenge msg(false);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().Dispatch(false);
            gameModule->ClearGame();
        }
    }
    UnpauseSim();
    ThePauseMan::Instance().ClearIgnore(kPAUSE_FLAG_SIM);
    ThePauseMan::Instance().ClearIgnore(kPAUSE_FLAG_CHALLENGE);


    mChallengeKeys.clear();

    DisableBlackBackground(false);

    Render::RenderMan::Get()->SetLeaveOnlineGame();
}

/**
  \brief Joins an online game: keeps the join message, opens the connecting popup and checks the local
         player's recipe first.
  \param msg  The join message (MESSAGE_JoinGame, MESSAGE_JoinGameByUserId or MESSAGE_JoinGameInvite).
*/
// 0x82C9EB38
#line 380
void StateOnlineGame::DoJoinOnlineGame(const Sk8::Net::Ptr<StateMessage> &msg)
{
    StatePrintHelper(this).Print("FLOW: StateOnlineGame::DoJoinOnlineGame()\n");

    mStateMessage = msg;
    GetManager().SendMessage(new StateMessage_OpenPopup(FE::eSk8FEPopup_Online_ConnectionToRB));

    TransitionTo(&StateOnlineGame::CheckRecipeState);
}

/** \brief Posts the join request of the kept join message to the online layer (as a spectator watching a player
    when the message is not a participant's). */
// 0x82C4D5C8
#line 392
void StateOnlineGame::JoinGame()
{
    Reset();
    switch (mStateMessage->mType)
    {
        case MESSAGE_JoinGame:
        {
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::MESSAGE_JoinGame \n");
            const StateMessage_JoinGame *join = static_cast<const StateMessage_JoinGame *>(mStateMessage.get());
            if (!join->mIsParticipant)
            {
                rw::core::stdc::StringnCopy(mPlayerToWatch, join->mUserName, sizeof(mPlayerToWatch));
                mFilter = join->mFilter;
                StatePrintHelper(this).Print("INFO:: StateOnlineGame::MESSAGE_JoinGame watch user:%s \n", mPlayerToWatch);
            }
            TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_JoinGame(join->mLobbyRef, join->mGameRef, join->mIsParticipant));
            break;
        }
        case MESSAGE_JoinGameByUserId:
        {
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::MESSAGE_JoinGameByUserId \n");
            const StateMessage_JoinGameByUserId *join = static_cast<const StateMessage_JoinGameByUserId *>(mStateMessage.get());
            if (!join->mIsParticipant)
            {
                Fesl::PlasmaUserManager *userManager = Sk8::Net::GetUserManager();
                rw::core::stdc::StringnCopy(mPlayerToWatch, userManager->GetById(join->mUserId)->GetUsername(), sizeof(mPlayerToWatch));
                mFilter = Sk8::Net::SMF_FRIEND;
                StatePrintHelper(this).Print("INFO:: StateOnlineGame::MESSAGE_JoinGameByUserId watch user:%s \n", mPlayerToWatch);
            }
            TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_JoinGame_UserId(join->mUserId, join->mIsParticipant));
            break;
        }
        case MESSAGE_JoinGameInvite:
        {
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::MESSAGE_JoinGameInvite \n");
            const StateMessage_JoinGameInvite *join = static_cast<const StateMessage_JoinGameInvite *>(mStateMessage.get());
            TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_JoinGame_GameInvite(join->mGameInvite));
            break;
        }
        default:

            XCORE_ASSERT_MSG(false, "Unknown StateOnlineGame Message!");
            break;
    }

}

/**
  \brief State function: makes sure the local player's recipe is uploaded (uploads it in StateOnlineRecipe
         first when it is not), then joins the game.
  \param event  The flow event.
*/
// 0x82C9D950
#line 441
void StateOnlineGame::CheckRecipeState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateOnlineGame:: enter CheckRecipeState\n");

            mIsRecipeUploaded = RS_NOT_UPLOADED;

            break;


        case Event_Update:

            if (mIsRecipeUploaded == RS_UPLOADED)
            {
                JoinGame();
                TransitionTo(&StateOnlineGame::JoinGameState);
            }
            else if (mIsRecipeUploaded == RS_NOT_UPLOADED)
            {
                StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
                XCORE_ASSERT(recipe);

                recipe->DoUploadRecipe();
                TransitionToSubState(&StateOnlineGame::UploadRecipeState, recipe);
            }

            break;

        case Event_RequestExit:

            TransitionToExit();

            break;

        case Event_Exit:
            StatePrintHelper(this).Print("FLOW: StateOnlineGame:: exit CheckRecipeState\n");
            break;
    }

}

/**
  \brief State function: the recipe upload runs as a sub state; when it ends the game is joined.
  \param event  The flow event.
*/
// 0x82C9D160
#line 487
void StateOnlineGame::UploadRecipeState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateOnlineGame:: enter UploadRecipeState\n");

            break;

        case Event_SubstateExit:
            JoinGame();
            TransitionTo(&StateOnlineGame::JoinGameState);
            break;





        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateOnlineGame:: exit UploadRecipeState\n");
            break;
    }

}

/**
  \brief State function: waits until the online layer reports the game connected (OnEvent), then sets it up.
  \param event  The flow event.
*/
// 0x82C9C338
#line 522
void StateOnlineGame::JoinGameState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("INFO:: enter StateOnlineGame::JoinGameState \n");
            DEBUG_SetOnlineStatus("Connecting...");

            break;




        case Event_Update:

            if (mConnected)
            {

                TransitionTo(&StateOnlineGame::SetupGame);
            }

            break;

        case Event_RequestExit:
            TransitionToExit();

            break;

        case Event_Exit:
            StatePrintHelper(this).Print("INFO:: exit StateOnlineGame::JoinGameState \n");
            break;
    }

}

/**
  \brief State function: waits for the host's game attributes; a game of another version is left, otherwise the
         game info is set up and the game load starts (StateLoading as the sub state).
  \param event  The flow event.
*/
// 0x82C9B900
#line 561
void StateOnlineGame::SetupGame(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("StateOnlineGame::Setup Game\n");
            DEBUG_SetOnlineStatus("Waiting for game setup...");

            break;




        case Event_Update:

            if (mGameAttribs)
            {


                if (!Sk8::Net::IsGameSameVersion(mGameAttribs->mAttributes[0]))
                {
                    XCORE_SPAM("Error: Connecting to a game that's NOT the same version!!!\n");

                    mConnected = false;
                    Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_KICKED_UNKNOWN);

                    TransitionTo(&StateOnlineGame::LeaveGame);
                }
                else
                {

                    SetupInitalGameInfo();


                    CheckOnConnectAchievements();


                    StateLoading *loading = GetState<StateLoading>();
                    xcore::ConsolePrintFunction("DoLoading(StateLoading::eLoadingType_GameLoad)\n");
                    loading->DoLoading(StateLoading::eLoadingType_GameLoad);

                    xcore::ConsolePrintFunction("SetupGame Event_Update TransitionToSubState LoadGame\n");
                    TransitionToSubState(&StateOnlineGame::LoadGame, loading);
                }
            }

            break;

        case Event_RequestExit:
            TransitionTo(&StateOnlineGame::LeaveGame);
            break;

        case Event_Exit:

            GetManager().SendMessage(new StateMessage_ClosePopup());
            break;
    }

}

/**
  \brief State function: the game load (StateLoading sub state, simulation paused behind a black screen); then
         the local participant's recipe is loaded, or the streamer is waited for.
  \param event  The flow event.
*/
// 0x82C9AEB0
#line 624
void StateOnlineGame::LoadGame(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("StateOnlineGame::Load Game\n");
            DEBUG_SetOnlineStatus("Loading...");

            EnableBlackBackground();
            PauseSim();
            break;






        case Event_Update:

            if (GetSubState() == NULL)
            {

                if (Sk8::Net::IsLocalPlayerParticipant())
                {
                    StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
                    recipe->DoDownLoadRecipe(Sk8::Net::GetLocalPeerID());
                    TransitionToSubState(&StateOnlineGame::LoadLocalRecipe, recipe);
                }
                else
                {
                    TransitionTo(&StateOnlineGame::WaitForStreamer);
                }
            }


            break;




        case Event_Exit:

            UnpauseSim();

            break;
    }
}

/**
  \brief State function: the local participant's recipe loads (StateOnlineRecipe sub state); then the streamer
         is waited for.
  \param event  The flow event.
*/
// 0x82C9A330
#line 675
void StateOnlineGame::LoadLocalRecipe(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("LoadLocalRecipe\n");
            DEBUG_SetOnlineStatus("LoadLocalRecipe");
            EnableBlackBackground();

            PauseSim();
            break;






        case Event_Update:

            if (GetSubState() == NULL)
            {
                TransitionTo(&StateOnlineGame::WaitForStreamer);
            }

            break;




        case Event_Exit:

            UnpauseSim();

            break;
    }
}

/**
  \brief State function: loads the world (UpdateLoad: front end, streamer, challenge hull, boundary); then tells
         the host the load is done and preloads the other players' recipes (or leaves when asked to exit).
  \param event  The flow event.
*/
// 0x82C98A10
#line 715
void StateOnlineGame::WaitForStreamer(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            SK8App->MemLogLabel("OnlineStreamerLoad");

            StatePrintHelper(this).Print("Waiting for streamer\n");
            PauseSim();

            EnableBlackBackground();
            break;



        case Event_Update:

            XCORE_ASSERT(ThePauseMan::Get().IsActive(kPAUSE_FLAG_SIM)==false);

            if (UpdateLoad())
            {

                Sk8::Net::AutoPtr<Sk8::Net::Message_GameLoadDone> loadMsg;
                TheNetwork::Get().SendMessage(loadMsg, kSendToGameHost, false);

                void (StateOnlineGame::*nextState)(EventType);

                if (IsExitRequested())
                    nextState = &StateOnlineGame::LeaveGame;
                else
                    nextState = &StateOnlineGame::PreloadRecipes;
                TransitionTo(nextState);


            }

            break;





        case Event_Exit:

            UnpauseSim();

            break;
    }
}

/**
  \brief State function: loads the recipes of the players still missing (StateOnlineRecipe sub state, one at a
         time), answers the host's load requests, then waits for the game attributes (a new challenge) or the
         reset into the lobby free skate; leaves when disconnected.
  \param event  The flow event.
*/
// 0x82C976F0
#line 768
void StateOnlineGame::PreloadRecipes(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Preloading Recipes\n");
            PauseSim();

            EnableBlackBackground();
            break;





        case Event_Update:

            XCORE_ASSERT(ThePauseMan::Get().IsActive(kPAUSE_FLAG_SIM)==false);

            if (GetSubState() == NULL)
            {

                if (!mConnected)
                {
                    TransitionTo(&StateOnlineGame::LeaveGame);
                }
                else if (!mRecipesToLoad.empty())
                {
                    // The next recipe to load.
                    __int64 peerId = mRecipesToLoad.back();
                    mRecipesToLoad.pop_back();

                    StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
                    recipe->DoDownLoadRecipe(peerId);
                    TransitionToSubState(&StateOnlineGame::PreloadRecipes, recipe);
                }
                else if (mCurrentLoadSequenceNumber != mOldLoadSequenceNumber)
                {
                    SendLoadRequest();
                }
                else if (mGameAttribs)
                {
                    StatePrintHelper(this).Print("PreloadRecipes Got New Game Attributes Message\n");
                    UpdateGameAttributes();
                }
                else if (mReset)
                {
                    StatePrintHelper(this).Print("Got Reset Message, entering lobby skate\n");


                    TheFrontEndManager::Instance().GetHudManager().OpenOnlineHuds();


                    StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
                    if (stateManager.IsStateInStack(mLoadingScreen))
                    {
                        stateManager.PopState(mLoadingScreen);
                        FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_STOP);
                    }

                    HandleLobbySkateReset();
                }
                else if (mRecipesToLoad.empty()

                         && mLoadingScreen == FE::eSk8HUDState_LoadingTips)
                {
                    const BackEndState_LoadingTips *loadingTips = static_cast<const BackEndState_LoadingTips *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_LoadingTips));
                    loadingTips->ShowWaitingForSkaters();
                }
            }

            break;


        case Event_RequestExit:

            TransitionTo(&StateOnlineGame::LeaveGame);
            break;

        case Event_Exit:

            UnpauseSim();
            break;
    }

}

/**
  \brief State function: the lobby free skate between challenges: loads the recipes of joining players, answers
         load requests, follows the host's replay, reset, challenge change and game attribute messages.
  \param event  The flow event.
*/
// 0x82C96758
#line 858
void StateOnlineGame::LobbySkate(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Lobby Skate\n");
            EnterLobbySkate();


            UpdatePresence();


            Sk8::Net::LogEvent("FLOW", "GAME", "Lobby Skate");
            break;



        case Event_Update:

            if (SK8App->GetDataSysMan().GetCurrentRestoredFrame() > 3)
            {

                DisableBlackBackground(true);
            }

            if (!mConnected)
            {

                StatePrintHelper(this).Print("Lobby Skate Lost Connection\n");
                TransitionTo(&StateOnlineGame::LeaveGame);
            }
            else if (!mRecipesToLoad.empty())
            {
                // A player joined: load the next recipe.
                __int64 peerId = mRecipesToLoad.back();
                mRecipesToLoad.pop_back();

                StatePrintHelper(this).Print("Loading Started for player %d\n", peerId);
                StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
                recipe->DoDownLoadRecipe(peerId);

                TransitionToSubState(&StateOnlineGame::LobbySkateLoading, recipe);
            }
            else if (mOldLoadSequenceNumber != mCurrentLoadSequenceNumber)
            {
                StatePrintHelper(this).Print("Lobby Skate new load sequence\n");

                SendLoadRequest();
            }
            else if (mInReplay)
            {
                StatePrintHelper(this).Print("Entering Replay");
                TransitionTo(&StateOnlineGame::LobbySkateReplay);
            }
            else if (!IsFEScreenLoading())
            {
                if (mReset)
                {
                    StatePrintHelper(this).Print("Lobby Skate Got Reset Message\n");
                    HandleLobbySkateReset();
                }
                else if (mChangeMsg)
                {
                    // The host changes the challenge: now (once the attributes are in) or at mChangeTime.
                    if (mChangeMsg->mChange)
                    {
                        if (mGameAttribs)
                        {
                            StatePrintHelper(this).Print("Changing Challenge!\n");
                            mShutdownStreamer = SetupInitalGameInfo();
                            mChangeMsg = NULL;

                            TransitionTo(&StateOnlineGame::RecycleGame);


                            TheFrontEndManager::Instance().GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_None);
                        }
                    }
                    else
                    {

                        TheFrontEndManager::Instance().GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_LocationChange);
                        TheFrontEndManager::Instance().GetHudManager().GetOnlineEventLog().AddLocationChangeMessage(mChangeMsg->mChallengeKey);

                        StatePrintHelper(this).Print("Change Happening in %d seconds!\n", mChangeMsg->mChangeTime - Sk8::Net::GetServerTime());
                        mChangeMsg = NULL;
                    }
                }
                else if (mGameAttribs)
                {
                    StatePrintHelper(this).Print("Lobby Skate Got New Game Attributes Message\n");
                    UpdateGameAttributes();
                }
            }

            break;


        case Event_RequestExit:

            TransitionTo(&StateOnlineGame::LeaveGame);
            break;

        case Event_Exit:

            mLobbySkate = false;
            mFreeSkate = false;
            mChangeMsg = NULL;
            BE::OnlineBackEnd::SetIsLobbySkate(false);
            break;
    }

}

/**
  \brief State function: a joining player's recipe loads (StateOnlineRecipe sub state); then back to the lobby
         free skate, asking for the next load when no recipe is left.
  \param event  The flow event.
*/
// 0x82C776C0
#line 975
void StateOnlineGame::LobbySkateLoading(EventType event)
{
    switch (event)
    {




        case Event_SubstateExit:

            if (mRecipesToLoad.empty())
            {

                SendLoadRequest();
            }

            TransitionTo(&StateOnlineGame::LobbySkate);
            break;







        case Event_RequestExit:

            TransitionTo(&StateOnlineGame::LeaveGame);
            break;
    }




}

/**
  \brief State function: the lobby replay editor: asks the host to edit the replay and pauses the game until
         the replay is closed (MESSAGE_OnlineExitReplay), then preloads the recipes again.
  \param event  The flow event.
*/
// 0x82C77760
#line 1013
void StateOnlineGame::LobbySkateReplay(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {

            Sk8::Net::AutoPtr<Sk8::Net::Message_GameRequest> msg;
            msg->mRequest = Sk8::Net::Request_EditReplay;
            TheNetwork::Get().SendMessage(msg, kSendToGameHost, false);

            Sk8::Net::PauseGame();
        }
            break;




        case Event_Update:

            if (!mInReplay)
            {
                TransitionTo(&StateOnlineGame::PreloadRecipes);
            }
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineGame::LeaveGame);
            break;

        case Event_Exit:

            Sk8::Net::ResumeGame();
            break;
    }

}

/**
  \brief State function: a challenge: clears the challenge statistics on entry; runs NIS loads (StateLoading sub
         state); when the challenge (or the whole game) is complete adds the other human players to the recent
         skaters and waits for the game to finish.
  \param event  The flow event.
*/
// 0x82C940F8
#line 1054
void StateOnlineGame::ChallengeSkate(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Challenge Skate! %d\n", mChallengeSkate);

            if (!mChallengeSkate)
            {

                static_cast<BE::TricksBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS))->ClearChallengeStats();
                mChallengeSkate = true;
                mChallengeComplete = false;
                mStateRef.SetValue("Challenge Skate");


                DisableBlackBackground(true);
            }

            {
                StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
                if (stateManager.IsStateInStack(FE::eSk8HUDState_Replay))
                {
                    stateManager.PopState(FE::eSk8HUDState_Replay);
                }
            }
            break;
        case Event_SubstateExit:

            StatePrintHelper(this).Print("Challenge Skate Exit SubState\n", mChallengeSkate);
            mLoadingNIS = false;
            break;

        case Event_Update:

            if (!mConnected)
            {

                TransitionTo(&StateOnlineGame::LeaveGame);
            }
            else if (mComplete || mChallengeComplete)
            {

                StatePrintHelper(this).Print("Challenge Skate Complete (%d,%d)\n", mComplete.get() != NULL, mChallengeComplete);

                StateOnlineRecentSkaters *recentSkaters = GetState<StateOnlineRecentSkaters>();
                BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
                __int64 recentSkaterIds[Sk8::Net::MAX_NUM_RECENT_SKATERS]; int count = 0;
                const __int64 localPeerId = Sk8::Net::GetLocalPeerID();
                for (int i = 0; i < Sk8::Net::MAX_GAME_PLAYERS; ++i)
                {
                    if (playersBackEnd->GetPlayerType(i) == BE::PT_Human)
                    {
                        const __int64 peerId = playersBackEnd->GetPlayerPeerID(i);
                        if (peerId != -1 && peerId != localPeerId)
                        {
                            recentSkaterIds[count++] = peerId;
                        }
                    }
                }
                XCORE_PRINT("Plasma", "Adding recent Player counter=%d\n", count);
                recentSkaters->AddRecentPlayers(recentSkaterIds, count);
                TransitionToSubState(&StateOnlineGame::WaitingForGameToFinish, recentSkaters);
            }
            else if (mLoadingNIS)
            {
                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);
                XCORE_ASSERT(!state->IsActive());

                XCORE_SPAM("DoLoading(StateLoading::eLoadingType_NIS)\n");
                state->DoLoading(StateLoading::eLoadingType_NIS);

                XCORE_SPAM("ChallengeSkate Event_Update TransitionToSubState ChallengeSkate\n");
                TransitionToSubState(&StateOnlineGame::ChallengeSkate, state);
            }
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineGame::LeaveGame);
            break;

        case Event_Exit:

            if (!mLoadingNIS)
            {
                mChallengeSkate = false;
            }
            mLoadingNIS = false;
            break;
    }

}

/**
  \brief State function: tells the host the local player is done and waits for all players to complete; then the
         results are sent.
  \param event  The flow event.
*/
// 0x82C8A100
#line 1152
void StateOnlineGame::WaitingForGameToFinish(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("WaitingForGameToFinish\n");
            mStateRef.SetValue("WaitingForGameToFinish");

            Sk8::Net::AutoPtr<Sk8::Net::Message_GameComplete> msg;
            TheNetwork::Get().SendMessage(msg, kSendToGameHost, false);
        }
            break;




        case Event_Update:

            if (GetSubState() == NULL)
            {
                if (!mConnected)
                {


                    TransitionTo(&StateOnlineGame::LeaveGame);
                }
                else if (mComplete)
                {

                    mComplete = NULL;

                    TransitionTo(&StateOnlineGame::SendPlayerResults);
                }
            }

            break;

        case Event_RequestExit:
            TransitionTo(&StateOnlineGame::LeaveGame);

            break;
    }




}

/**
  \brief State function: reports the local player's results to the host and waits for the final results; then
         tells the challenge system they are ready and displays them.
  \param event  The flow event.
*/
// 0x82C88600
#line 1203
void StateOnlineGame::SendPlayerResults(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("SendingPlayerResults\n");

            ReportLocalPlayerResults();
            break;

        case Event_Update:
        case Event_SubstateExit:

            if (!mConnected)
            {


                TransitionTo(&StateOnlineGame::LeaveGame);
            }
            else if (mFinalResultsMsg)
            {

                cMsgFinalResultsReady frrMessage;
                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(frrMessage);

                mFinalResultsMsg = NULL;

                TransitionTo(&StateOnlineGame::DisplayFinalResults);
            }

            break;

        case Event_RequestExit:
            TransitionTo(&StateOnlineGame::LeaveGame);
            break;
    }





}

/**
  \brief State function: shows the final results (evaluating the race or trick progression) until the host ends
         the display; then the next challenge is chosen and the post game achievements are checked.
  \param event  The flow event.
*/
// 0x82C82428
#line 1249
void StateOnlineGame::DisplayFinalResults(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("DisplayFinalResults\n");

            switch (Sk8::Net::GetChallengeSkillType(Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType))))

            {

                case Sk8::Net::Skill_Race:

                    Sk8::Net::EvaluateProgression(Sk8::Net::PT_Race);
                    break;

                case Sk8::Net::Skill_Trick:

                    Sk8::Net::EvaluateProgression(Sk8::Net::PT_Trick);

                    break;
            }





            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->StartPostEventTimer(mPostEventDisplayTime);
            break;



        case Event_Update:

            if (!mConnected)
            {


                TransitionTo(&StateOnlineGame::LeaveGame);
            }
            else if (mExitResultsDisplayMsg)
            {
                SelectNextChallenge();

                mGameLeaderChanged = false;

                mExitResultsDisplayMsg = NULL;
                cMsgPostChallengeDisplayExit exitMsg;
                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(exitMsg);

                StateOnlineAchievements *achievements = GetState<StateOnlineAchievements>();
                achievements->DoCheckPostGameAchievements();
                TransitionToSubState(&StateOnlineGame::WaitForDisplayExitAndCheckAchievements, achievements);
            }

            break;


        case Event_RequestExit:

            TransitionTo(&StateOnlineGame::LeaveGame);
            break;


        case Event_Exit:

            TheBackEndStateManager::Instance().PopHUDState();
            break;
    }

}

/**
  \brief State function: the post game achievements are checked (StateOnlineAchievements sub state) while the
         simulation pauses; then the next challenge is set up (RecycleGame) once its attributes are in and the
         challenge has cleaned up; a new game leader selects the challenge.
  \param event  The flow event.
*/
// 0x82C7B250
#line 1324
void StateOnlineGame::WaitForDisplayExitAndCheckAchievements(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("WaitForDisplayExitAndCheckAchievements\n");
            PauseSim();
            break;


        case Event_Update:
        case Event_SubstateExit:
            if (GetSubState() == NULL)
            {
                if (!mConnected)
                {


                    TransitionTo(&StateOnlineGame::LeaveGame);
                }
                else if (mGameAttribs && mChallengeCleanupDone)
                {

                    mShutdownStreamer = SetupInitalGameInfo();
                    TransitionTo(&StateOnlineGame::RecycleGame);
                }
                else if (mGameLeaderChanged)
                {


                    StatePrintHelper(this).Print("Game Leader Changed! Checking to see if we need to select the challenge\n");
                    SelectNextChallenge();
                    mGameLeaderChanged = false;
                }
            }

            break;

        case Event_RequestExit:
            TransitionTo(&StateOnlineGame::LeaveGame);
            break;

        case Event_Exit:

            mChallengeCleanupDone = false;
            UnpauseSim();
            break;
    }

}

/**
  \brief State function: unloads the finished challenge's world behind a black screen (UpdateUnload); then loads
         the next one (WaitForStreamer), or leaves when disconnected or asked to exit.
  \param event  The flow event.
*/
// 0x82C77910
#line 1378
void StateOnlineGame::RecycleGame(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("RecycleGame\n");

            mNeedsNewGameReset = true;
            mOldLoadSequenceNumber = 0xFFFFFFFF;


            StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
            if (stateManager.GetState() == FE::eSk8HUDState_Replay)
            {
                stateManager.PopState(FE::eSk8HUDState_Options);
            }

            EnableBlackBackground();

            PauseSim();

            CloseFEScreens();
        }
            break;

        case Event_Update:
        case Event_SubstateExit:
            if (UpdateUnload())
            {
                StatePrintHelper(this).Print("UnloadStreamXMLFocus Complete!\n");
                if (!mConnected || IsExitRequested())
                {
                    TransitionTo(&StateOnlineGame::LeaveGame);
                }
                else
                {
                    TransitionTo(&StateOnlineGame::WaitForStreamer);
                }
            }

            break;





        case Event_Exit:

            UnpauseSim();
            break;
    }

}

/**
  \brief State function: leaves the online game; once disconnected the recipes are unloaded (StateOnlineRecipe
         sub state) and the game unloads.
  \param event  The flow event.
*/
// 0x82C6F000
#line 1436
void StateOnlineGame::LeaveGame(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Leave Game\n");


            Sk8::Net::InputEvent_LeaveGame leave;
            TheNetwork::Get().PostEvent(leave);

            PauseSim();
        }
            break;

        case Event_Update:
        case Event_SubstateExit:
            if (!mConnected)
            {

                StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
                recipe->DoUnloadAllRecipes();
                TransitionToSubState(&StateOnlineGame::UnloadGame, recipe);
            }

            break;





        case Event_Exit:

            UnpauseSim();
            break;
    }

}

/**
  \brief State function: unloads the game's world (UpdateUnload) behind a black screen once the recipes are
         unloaded; then the state exits.
  \param event  The flow event.
*/
// 0x82C6B270
#line 1478
void StateOnlineGame::UnloadGame(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Unload Game\n");
            EnableBlackBackground();
            mStateRef.Reset(NULL);

            PauseSim();


            mShutdownStreamer = true;
            UpdateUnload();
            break;






        case Event_Update:

            if (GetSubState() == NULL && UpdateUnload())
            {
                TransitionToExit();
            }

            break;





        case Event_Exit:

            StatePrintHelper(this).Print("Exit StateOnlineGame Unload Game\n");
            UnpauseSim();
            DisableBlackBackground(false);

            break;
    }
}

/**
  \brief Sets up the game info of a new challenge: lock and start times and attributes (when the host's game
         attributes are in), the network game flags, the local participant as the first player, the challenge key.
  \return  True when the challenge key changed (the streamer must be shut down).
*/
// 0x82C77AE8
#line 1525
bool StateOnlineGame::SetupInitalGameInfo()
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    const unsigned __int64 challengeKey = gameBackEnd->GetChallengeKey();
    if (mGameAttribs)
    {

        mLockRoomTime = mGameAttribs->mLockTime;

        mStartGameTime = mLockRoomTime + mLockedRoomTime; UpdateGameAttributes();
    }



    BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    gameBackEnd->SetIsNetworkGame(true);
    gameBackEnd->SetGhostSystemEnabled(true);
    SK8_ONLINE(if (Sk8Online::Enabled()) gameBackEnd->SetGhostSystemEnabled(false);)   // each console simulates its own skater: no ghost
    gameBackEnd->SetWorldStreamingEnabled(true);

    gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_tutorial_skater);

    // The local participant's index among the game's participants.



    int playerIndex = 0;
    Fesl::GameManagerGame *game = Sk8::Net::GetGame();
    if (game != NULL)
    {
        int participant = 0;
        for (int i = 0; i < (int)game->GetPlayerCount(); ++i)
        {
            Fesl::GameManagerPlayer *player = game->GetPlayerByIndex(i);
            if (player->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_PARTICIPANT)
            {
                if (player->IsLocalPlayer())
                {
                    playerIndex = participant;
                    break;
                }
                ++participant;
            }
        }
    }

    StatePrintHelper(this).Print("Initial player index is %d\n", playerIndex);

    playersBackEnd->ResetPlayers();

    if (Sk8::Net::IsLocalPlayerParticipant())
    {
        playersBackEnd->CreatePlayer(playerIndex, BE::PT_Human, Sk8::Net::GetLocalPeerID());
        const int port = TheFrontEndManager::Get().GetControllerManager().GetActivePlayerPort();
        const int index = playersBackEnd->GetPlayerIndexByPeerID(Sk8::Net::GetLocalPeerID());
        playersBackEnd->SetPlayerControllerIndex(index, port >= 0 ? port : 0);
    }



    gameBackEnd->GetGameInfo().syncLevel = SyncLog::SL_High;
    gameBackEnd->SetChallengeKey(mChallengeKey);
    gameBackEnd->GetGameInfo().gameMode = BE::CommonBackEnd::GM_OnlineFreeSkate;

    UpdateOnlineTimerState();


    SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Get().StartOnlineChallenge(mChallengeKey);



    return challengeKey != mChallengeKey;
}

/**
  \brief Applies the host's game attributes: copies them to the online layer, finds the world file and the
         challenge's location, reloads the challenge list when the challenge type changed, logs the game and
         updates the presence and the online timer. The attributes message is used up.
*/
// 0x82C6F150
#line 1601
void StateOnlineGame::UpdateGameAttributes()
{
    StatePrintHelper(this).Print("StateOnlineGame::UpdateGameAttributes....\n");
    XCORE_ASSERT(mGameAttribs);

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    // Every attribute of the game, as the host has set it.

    for (int attribute = Sk8::Net::Attribute_GameVersion; attribute < Sk8::Net::Attribute_Count; ++attribute) { Sk8::Net::SetAttributeValue((Sk8::Net::AttributeType)attribute, mGameAttribs->mAttributes[attribute]); StatePrintHelper(this).Print("Setting game attribute %s to %s\n", Sk8::Net::GetAttributeName((Sk8::Net::AttributeType)attribute), Sk8::Net::GetAttributeValue((Sk8::Net::AttributeType)attribute)); }

    // The version attribute ends with "#<world>".

    const char *world = Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_GameVersion);
    world = strchr(world, '#');
    XCORE_ASSERT(world);
    ++world;



    char worldFile[128]; GetWorldFile(world, worldFile, sizeof(worldFile));

    mWorldFile = worldFile;



    gameBackEnd->SetWorldFile(worldFile);


    AttribSysUtils::StringToKey(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeKey), mChallengeKey);

    Attrib::Gen::challenges challenge(mChallengeKey, 0);
    if (challenge.IsValid())
    {
        gameBackEnd->SetLocationName(challenge.Location().LocationName);
    }
    else
    {
        gameBackEnd->SetLocationName("");
    }


    const Sk8::Net::ChallengeType challengeType = mChallengeType;
    mChallengeType = Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType));

    if (challengeType != mChallengeType)
    {
        mChallengeKeys.clear();
    }

    if (mChallengeKeys.empty()) { Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(Sk8::Net::GetSk8ChallengeType(mChallengeType), mChallengeKeys); Challenge::ChallengeOnlineManager::FilterChallengesByWorldFile(mChallengeKeys, mWorldFile.c_str()); }

    mGameAttribs = NULL;

    // Telemetry: the world, the challenge type and the challenge.
    Sk8::Net::LogEventF("FLOW", "GAME", "W.%s", world);
    Sk8::Net::LogEventF("FLOW", "GAME", "T.%s", Sk8::Net::GetChallengeName(mChallengeType));
    Sk8::Net::LogEventF("FLOW", "GAME", "K.%I64d", mChallengeKey);




    gameBackEnd->GetGameInfo().gameMode = BE::CommonBackEnd::GM_OnlineFreeSkate; UpdatePresence();


    UpdateOnlineTimerState();
}

/**
  \brief Applies the host's reset message: recreates the players (with their recipes' attributes and the local
         player's controller), the ghost's attributes, the game quality for the number of players, the replay
         setting and the game mode of the reset (lobby free skate or challenge).
*/
// 0x82C5FCA0
#line 1671
void StateOnlineGame::UpdateGameInfo()
{
    XCORE_ASSERT(mReset);

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));



    StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
    BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    StatePrintHelper(this).Print("Received reset message!\n");



    playersBackEnd->ResetPlayers();


    unsigned int numPlayers = 0;
    for (int i = 0; i < Sk8::Net::MAX_GAME_PLAYERS; ++i)
    {
        if (mReset->mPlayerPeerIDs[i] != -1)
        {
            ++numPlayers; StatePrintHelper(this).Print("Adding Player %s\n", Sk8::Net::GetPeerName(mReset->mPlayerPeerIDs[i]));
            playersBackEnd->CreatePlayer(i, BE::PT_Human, mReset->mPlayerPeerIDs[i]);
            recipe->ApplyAttributes(i, mReset->mPlayerPeerIDs[i]);

            if (mReset->mPlayerPeerIDs[i] == Sk8::Net::GetLocalPeerID())
            {
                StatePrintHelper(this).Print("Reset player index is %d\n", i);
                const int port = TheFrontEndManager::Get().GetControllerManager().GetActivePlayerPort();
                const int index = playersBackEnd->GetPlayerIndexByPeerID(Sk8::Net::GetLocalPeerID());
                playersBackEnd->SetPlayerControllerIndex(index, port >= 0 ? port : 0);
            }
        }
    }

    // The ghost (the slot after the game's players) gets the local participant's recipe.
    if (gameBackEnd->GetGhostSystemEnabled() && Sk8::Net::IsLocalPlayerParticipant())
    {
        recipe->ApplyAttributes(Sk8::Net::MAX_GAME_PLAYERS, Sk8::Net::GetLocalPeerID());
    }


    const BE::CommonBackEnd::GameQuality quality = GetGameQuality(numPlayers);
    StatePrintHelper(this).Print("%d Players in game: Quality is %d\n", numPlayers, quality);
    gameBackEnd->SetGameQuality(quality);

    const bool replayEnabled = mChallengeType == Sk8::Net::Challenge_OnlineFreeSkate || Sk8::Net::IsLocalPlayerObserver();

    gameBackEnd->SetIsReplayEnabled(replayEnabled);

    if (replayEnabled)
        SK8App->GetDataSysMan().EnableCompression();
    else

        SK8App->GetDataSysMan().DisableCompression();



    switch (mReset->mResetType)
    {
        case Sk8::Net::Reset_LobbySkate:

            gameBackEnd->SetChallengeKey(mChallengeKey);
            gameBackEnd->GetGameInfo().gameMode = BE::CommonBackEnd::GM_OnlineFreeSkate;
            gameBackEnd->SetIsOnlineRace(false);
            break;




        case Sk8::Net::Reset_Challenge:

            gameBackEnd->SetChallengeKey(mChallengeKey);
            gameBackEnd->GetGameInfo().gameMode = BE::CommonBackEnd::GM_OnlineChallenge;
            gameBackEnd->SetIsOnlineRace(Sk8::Net::GetChallengeSkillType(mChallengeType) == Sk8::Net::Skill_Race);
            break;
    }



    UpdateOnlineTimerState();
}

/** \brief Applies the host's reset (UpdateGameInfo) and enters the lobby free skate or the challenge of the reset;
    leaves when the game module is gone. */
// 0x82C96C90
#line 1757
void StateOnlineGame::HandleLobbySkateReset()
{
    StatePrintHelper(this).Print("HandleLobbySkateReset\n");


    UpdateGameInfo();


    UpdatePresence();

    AppModule *activeModule = SK8App->GetActiveModule();
    GameModule *module = (activeModule != NULL && activeModule->GetType() == GameModule::MODULE_TYPE) ? static_cast<GameModule *>(activeModule) : NULL;
    XCORE_ASSERT(module);
    void (StateOnlineGame::*nextState)(EventType);
    if (module != NULL)
    {
        EnterLobbySkate();


        if (mReset->mResetType == Sk8::Net::Reset_Challenge)
        {
            CloseFEScreens();


            module->ResetGame(true);

            // Start the online challenge in the simulation.
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

            Simulation &simulation = TheSimulation::Get();

            if (gameBackEnd->GetGameInfo().gameMode == BE::CommonBackEnd::GM_OnlineChallenge && gameBackEnd->GetChallengeKey() != ~0ull)
            {
                simulation.GetChallengeSys().GetActivityManager().StartMainChallenge(gameBackEnd->GetChallengeKey());
            }

            mChallengeSkate = false;
            Sk8::Net::LogEvent("FLOW", "GAME", "Challenge Skate");
            nextState = &StateOnlineGame::ChallengeSkate;
        }
        else
        {

            module->ResetGame(mNeedsNewGameReset);
            nextState = &StateOnlineGame::LobbySkate;
        }
    }
    else
    {
        nextState = &StateOnlineGame::LeaveGame;
    } TransitionTo(nextState);


    mReset = NULL;
    mNeedsNewGameReset = false;
}

/**
  \brief A player left the game: un-spawns their skater (disconnected), drops their pending recipe load and queues
         their recipe for removal.
  \param peerId  The player's peer id.
*/
// 0x82C7B468
#line 1816
void StateOnlineGame::HandlePlayerLeave(__int64 peerId)
{
    BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));



    const int playerIndex = playersBackEnd->GetPlayerIndexByPeerID(peerId);









    if (playerIndex != -1)
    {

        PlayerUnSpawnData cmdData;
        cmdData.mPlayerIndex = playerIndex;
        cmdData.mDisconnected = true;

        Command command(CommandID_SkaterManager, cmdData);
        AppModule *activeModule = SK8App->GetActiveModule(); static_cast<GameModule *>((activeModule != NULL && activeModule->GetType() == GameModule::MODULE_TYPE) ? activeModule : NULL)->GetSimController()->DoCommand(command);


        playersBackEnd->SetPlayerIsDisconnected(playerIndex, true);


        if (mLobbySkate)
        {
            UpdateOnlineTimerState();
        }
    }


    PeerLoadingCont::iterator it = eastl::find(mRecipesToLoad.begin(), mRecipesToLoad.end(), peerId);
    if (it != mRecipesToLoad.end())
    {
        xcore::vector_eraseback(mRecipesToLoad, it);
    }


    StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
    recipe->QueueRecipeForRemoval(peerId);
}

/**
  \brief Network events: connection, the game joined (its participants' recipes to load), players joining and
         leaving (a watched player leaving, the last participant leaving, a new host).
  \param event  The event.
*/
// 0x82C7B690
#line 1866
void StateOnlineGame::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {






        case Sk8::Net::OE_GameLeft:
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnEvent OE_GameLeft \n");
        case Sk8::Net::OE_Disconnected: mConnected = false;
            break;

        case Sk8::Net::OE_GameJoined:
        {
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnEvent OE_GameJoined \n");

            const Sk8::Net::OutputEvent_GameJoined &joined = static_cast<const Sk8::Net::OutputEvent_GameJoined &>(event);

            mConnected = true; if (joined.mGame != NULL)
            {
                mRecipesToLoad.clear();
                const __int64 localPeerId = Sk8::Net::GetLocalPeerID();
                const unsigned int playerCount = joined.mGame->GetPlayerCount();
                for (unsigned int i = 0; i < playerCount; ++i)
                {
                    if (joined.mGame->GetPlayerByIndex(i)->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_PARTICIPANT)
                    {
                        __int64 peerId = joined.mGame->GetPlayerByIndex(i)->GetUserId();
                        if (peerId != localPeerId)
                        {
                            mRecipesToLoad.push_back(peerId);
                        }
                    }
                }
            }
            break;
        }

        case Sk8::Net::OE_PlayerJoin:
        {
            const Sk8::Net::OutputEvent_PlayerJoin &join = static_cast<const Sk8::Net::OutputEvent_PlayerJoin &>(event); if (eastl::find(mRecipesToLoad.begin(), mRecipesToLoad.end(), join.mPlayer.userId) == mRecipesToLoad.end())
            {
                if (Sk8::Net::IsPlayerParticipant(join.mPlayer.userId))
                {
                    mRecipesToLoad.push_back(join.mPlayer.userId);
                }
            }

            mCurrentGameRoomLeaderPeerID = Sk8::Net::GetGameHostPeerID();
            break;
        }

        case Sk8::Net::OE_PlayerLeave:
        {
            const Sk8::Net::OutputEvent_PlayerLeave &leave = static_cast<const Sk8::Net::OutputEvent_PlayerLeave &>(event); HandlePlayerLeave(leave.mPlayer.userId);
            if (Sk8::Net::IsLocalPlayerObserver())
            {
                // A spectator follows the player it watches, or the friend it watches.
                switch (mFilter)
                {
                    case Sk8::Net::SMF_TOPRANK:

                        StatePrintHelper(this).Print("INFO:: StateOnlineGame::OE_PlayerLeave Watching Player:%s, and player %s left. \n", mPlayerToWatch, leave.mPlayer.name);
                        if (rw::core::stdc::StringCompare(mPlayerToWatch, leave.mPlayer.name) == 0)
                        {




                            Flow::Manager &flowMan = SK8App->GetFlowMan();
                            Sk8::Net::Ptr<StateMessage> watchNext = new (kMemCategory_System, "FlowMessage", 1) StateMessage_FindAndWatchNextGame(mFilter);
                            flowMan.SendMessage(watchNext);
                        }
                        break;

                    case Sk8::Net::SMF_FRIEND:

                        if (Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_PARTICIPANT) != 0 && rw::core::stdc::StringCompare(mPlayerToWatch, leave.mPlayer.name) == 0)
                        {




                            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenSkateTVLeaveGameConfirmPopup(BE::eSTVE_FRIEND_LEFT_GAME);
                        }



                        break;
                }





                if (Sk8::Net::GetGame() != NULL

                    && Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_PARTICIPANT) == 0)
                {


                    static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenSkateTVLeaveGameConfirmPopup(BE::eSTVE_NO_PARTICIPANT);
                    mConnected = false;
                }
            }

            // The host may have changed.

            const __int64 oldLeader = mCurrentGameRoomLeaderPeerID;
            mCurrentGameRoomLeaderPeerID = Sk8::Net::GetGameHostPeerID();


            if (oldLeader != mCurrentGameRoomLeaderPeerID)
            {
                if (mCurrentGameRoomLeaderPeerID != -1)
                {
                    StatePrintHelper(this).Print("INFO:: StateOnlineGame::OE_PlayerLeave Host has changed %s is the new host. \n", Sk8::Net::GetPeerName(mCurrentGameRoomLeaderPeerID));
                    TheFrontEndManager::Instance().GetHudManager().GetOnlineEventLog().AddHostChangeMessage(Sk8::Net::GetPeerName(mCurrentGameRoomLeaderPeerID));
                }

                mGameLeaderChanged = true;
            }

            break;
        }
    }


}

/**
  \brief Messages of the game host: reset, game attributes (with the room lock and game start times), all players
         complete, final results (the players' progression points), timers, end of the results display, load
         requests, requests (kick) and challenge changes.
  \param msg    The message.
  \param srcId  The sender's peer id.
*/
// 0x82C4D8C0
#line 2001
void StateOnlineGame::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId)
{
    switch (msg->GetType())
    {
        case Sk8::Net::MT_GameReset:

            mReset = Sk8::Net::Message_GameReset::PtrCast(msg);
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameReset %d\n", mReset->mResetType);
            break;

        case Sk8::Net::MT_GameAttributes:
        {
            mGameAttribs = Sk8::Net::Message_GameAttributes::PtrCast(msg);
            for (int attribute = Sk8::Net::Attribute_GameVersion; attribute < Sk8::Net::Attribute_Count; ++attribute)
            {
                Sk8::Net::SetAttributeValue((Sk8::Net::AttributeType)attribute, mGameAttribs->mAttributes[attribute]);
            }

            mLockRoomTime = mGameAttribs->mLockTime;
            mStartGameTime = mLockRoomTime + mLockedRoomTime;

            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameAttributes mLockRoomTime = %I64d mStartGameTime = %I64d\n", mLockRoomTime, mStartGameTime);
            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            onlineBackEnd->SetGameLockTime(mLockRoomTime);
            onlineBackEnd->SetGameStartTime(mStartGameTime);
            break;
        }

        case Sk8::Net::MT_GameAllPlayersComplete:
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameAllPlayersComplete \n");
            mComplete = Sk8::Net::Message_GameAllPlayersComplete::PtrCast(msg);
            break;

        case Sk8::Net::MT_GameFinalResults:
        {
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameFinalResults \n");
            mFinalResultsMsg = Sk8::Net::Message_GameFinalResults::PtrCast(msg);


            BE::PlayersBackEnd *playersBE = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
            XCORE_ASSERT(playersBE);

            for (int i = 0; i < mFinalResultsMsg->mPlayerCount; ++i)
            {
                playersBE->SetPlayerProgressionPoints(mFinalResultsMsg->mPlayerStats[i].mID, mFinalResultsMsg->mPlayerStats[i].mProgressionPoints);
            }
            break;
        }
        case Sk8::Net::MT_GameTimersData:
        {
           StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameTimersData \n");
            Sk8::Net::Ptr<Sk8::Net::Message_GameTimersData> gtdMsgPtr = Sk8::Net::Message_GameTimersData::PtrCast(msg);

            mRoomOpenTime = gtdMsgPtr->mGameOpenTime;
            mLockedRoomTime = gtdMsgPtr->mGameLockTime;
            mMaxGameTime = gtdMsgPtr->mMaxGameTime;
            mHurryTime = gtdMsgPtr->mHurryTime;
            mPostEventDisplayTime = gtdMsgPtr->mResultsDisplayTime;

            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            onlineBackEnd->SetHurryInterval(mHurryTime);
            onlineBackEnd->SetPostEventDisplayInterval(mPostEventDisplayTime);
            onlineBackEnd->SetLockedRoomInterval(mLockedRoomTime);
            break;
        }
        case Sk8::Net::MT_GameExitPostChallenge:
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameExitPostChallenge \n");
            mExitResultsDisplayMsg = Sk8::Net::Message_GameExitPostChallenge::PtrCast(msg);
            break;

        case Sk8::Net::MT_GameLoadRequest:
        {
            Sk8::Net::Ptr<Sk8::Net::Message_GameLoadRequest> glrMsgPtr = Sk8::Net::Message_GameLoadRequest::PtrCast(msg);
            mCurrentLoadSequenceNumber = glrMsgPtr->mRequestNumber;
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameLoadRequest: %d \n", mCurrentLoadSequenceNumber);
            break;
        }
        case Sk8::Net::MT_GameRequest:
        {
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameRequest \n");
            Sk8::Net::Ptr<Sk8::Net::Message_GameRequest> ptr = Sk8::Net::Message_GameRequest::PtrCast(msg);

            if (ptr->mRequest == Sk8::Net::Request_KickPlayer)
            {
                mConnected = false;
            }
            break;
        }

        case Sk8::Net::MT_GameChange:
            StatePrintHelper(this).Print("INFO:: StateOnlineGame::OnMessage MT_GameChange \n");
            mChangeMsg = Sk8::Net::CastPtr<Sk8::Net::Message_GameChange>(msg);



            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetLocationChangeTime(mChangeMsg->mChangeTime);
            break;
    }



}

/**
  \brief Reports the local player's challenge results to the host: race time, finish and ranking for races;
         ranking, score and the challenge's own checks for trick challenges (a player who did nothing is
         reported inactive). Also tells the Juice hooks the challenge finished.
*/
// 0x82C3E708
#line 2106
void StateOnlineGame::ReportLocalPlayerResults()
{

    Sk8::Net::AutoPtr<Sk8::Net::Message_GameResults> resultsMsg;

    TheSimulation::Get().GetChallengeSys();
    const int playerIdx = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();


    if (Sk8::Net::GetChallengeSkillType(mChallengeType) == Sk8::Net::Skill_Race)
    {
        Challenge::SkaterInfo &info =
            TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetSkaterInfo(playerIdx);

        const bool finished = info.GetIsFinished() && !info.GetIsDQF() && !info.GetIsDNF();

        resultsMsg->mEventTime = info.GetChallengeTime();
        resultsMsg->mFinishReason = finished ? Sk8::Net::FINISH_REASON_NORMAL_COMPLETION : Sk8::Net::FINISH_REASON_NOT_FINISHED;
        resultsMsg->mRanking = info.GetRanking();
        resultsMsg->mScore = info.GetScore();


        if (info.GetLastWayPoint() < 2 && info.GetLapsCompleted() == 0)
        {
            StatePrintHelper(this).Print("Player did not complete at least 2 gates and is inactive\n");
            resultsMsg->mFinishReason = Sk8::Net::FINISH_REASON_INACTIVE;
        }

    }
    else
    {   XCORE_ASSERT(playerIdx < Sk8::Net::MAX_GAME_PLAYERS);

        const BE::PlayersBackEnd *playersBackEnd = static_cast<const BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
        const BE::TricksBackEnd *tricksBackEnd = static_cast<const BE::TricksBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS));
        resultsMsg->mRanking = playersBackEnd->GetPlayerRank(playerIdx) - 1;
        resultsMsg->mScore = playersBackEnd->GetPlayerScore(playerIdx);
        resultsMsg->mFinishReason = Sk8::Net::FINISH_REASON_NORMAL_COMPLETION;

        switch (mChallengeType)
        {

            case Sk8::Net::Challenge_SKATE:

                if (tricksBackEnd->GetChallengeAttemptCount() < 1)
                {
                    StatePrintHelper(this).Print("Player did not attempt at least one trick\n");
                    resultsMsg->mFinishReason = Sk8::Net::FINISH_REASON_INACTIVE;
                }

                break;

            case Sk8::Net::Challenge_OwnTheSpot:

                if (tricksBackEnd->GetChallengeAttemptCount() < 1)
                {
                    StatePrintHelper(this).Print("Player did not attempt at least one trick\n");
                    resultsMsg->mFinishReason = Sk8::Net::FINISH_REASON_INACTIVE;
                }
                else if (resultsMsg->mScore == 0)
                {
                    StatePrintHelper(this).Print("Player did not get any score, will not get EXP points\n");
                    resultsMsg->mFinishReason = Sk8::Net::FINISH_REASON_NOT_FINISHED;
                }

                break;

            case Sk8::Net::Challenge_BestTrick:
            {   resultsMsg->mScore = BE::MissionBackEndManager::GetBestTrickMission()->GetOverallPoints(playerIdx);
                resultsMsg->mRanking = BE::MissionBackEndManager::GetBestTrickMission()->GetOverallRank(playerIdx) - 1;

                // Players with the same points share the lowest of their ranks.


                const BE::PlayersBackEnd *players = static_cast<const BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
                int ranking = resultsMsg->mRanking; for (int i = 0; i < Sk8::Net::MAX_GAME_PLAYERS; ++i)
                {
                    const int points = BE::MissionBackEndManager::GetBestTrickMission()->GetOverallPoints(i);
                    const int rank = BE::MissionBackEndManager::GetBestTrickMission()->GetOverallRank(i) - 1;


                    if (i != playerIdx && resultsMsg->mScore == points && players->GetPlayerType(i) == BE::PT_Human

                        && ranking < rank)
                    {
                        ranking = rank;
                    }
                }

                resultsMsg->mRanking = ranking;



                if (BE::MissionBackEndManager::GetBestTrickMission()->GetOverallScore(playerIdx) < 1)
                {
                    StatePrintHelper(this).Print("Player did not get any score\n");
                    resultsMsg->mFinishReason = Sk8::Net::FINISH_REASON_INACTIVE;
                }

                break;
            }
            case Sk8::Net::Challenge_Jam:
                resultsMsg->mScore = BE::MissionBackEndManager::GetJamMission()->GetOverallPoints(playerIdx);
                resultsMsg->mRanking = BE::MissionBackEndManager::GetJamMission()->GetOverallRank(playerIdx) - 1;

                if (BE::MissionBackEndManager::GetJamMission()->GetOverallScore(playerIdx) < 1)
                {
                    StatePrintHelper(this).Print("Player did not get any score\n");
                    resultsMsg->mFinishReason = Sk8::Net::FINISH_REASON_INACTIVE;
                }

                break;

            default:
                break;
        }
    }
    StatePrintHelper(this).Print("===\nReporting results for local player %s\n", Sk8::Net::GetLocalUserName());
    StatePrintHelper(this).Print("Event Ranking =%d\n", resultsMsg->mRanking);
    StatePrintHelper(this).Print("Event score =%d\n===\n", resultsMsg->mScore);
    StatePrintHelper(this).Print("Event time =%f\n===\n", resultsMsg->mEventTime);
    StatePrintHelper(this).Print("Event result =%d\n===\n", resultsMsg->mFinishReason);


    TheNetwork::Get().SendMessage(resultsMsg, kSendToGameHost, false);


    SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Get().FinishOnlineChallenge(mChallengeKey, resultsMsg->mRanking);

}

/** \brief Sets the rich presence for the game: Skate TV for spectators, else online free skate or a (ranked or
    unranked) race or trick challenge. */
// 0x82C33F98
#line 2238
void StateOnlineGame::UpdatePresence()
{

    const Sk8::Net::ChallengeType challengeType = Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType));
    const Sk8::Net::ChallengeSkillType skillType = Sk8::Net::GetChallengeSkillType(challengeType);
    const bool ranked = Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsRanked);
    const Fesl::GamePlayerType playerType = Sk8::Net::GetLocalPlayerType();

    Sk8::Net::NetPresence presence = Sk8::Net::NP_SkateTV;

    if (playerType != Fesl::GAME_PLAYER_TYPE_OBSERVER)
    {
        switch (skillType)
        {
            case Sk8::Net::Skill_Ignore:

                presence = Sk8::Net::NP_OnlineFreeSkatingIn;
                break;

            case Sk8::Net::Skill_Race:

                presence = ranked ? Sk8::Net::NP_RankedRaceEventIn : Sk8::Net::NP_UnrankedRaceEventIn;

                break;
            case Sk8::Net::Skill_Trick:

                presence = ranked ? Sk8::Net::NP_RankedTrickChallengeIn : Sk8::Net::NP_UnrankedTrickChallengeIn;

                break;
        }
    }


    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(presence);
    }
}

/** \brief Grants the achievements of joining a game: trying online (and hosting a private game) for
    participants, watching for spectators. */
// 0x82C1F778
#line 2279
void StateOnlineGame::CheckOnConnectAchievements()
{
    if (Sk8::Net::IsLocalPlayerParticipant())
    {

        Sk8::Net::GrantAchievement(Sk8::Net::AT_TryOnline, 0);


        if (Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsPrivate) && Sk8::Net::IsLocalPlayerHost())
        {
            Sk8::Net::GrantAchievement(Sk8::Net::AT_HostwiththeMost, 0);
        }
    }
    else if (Sk8::Net::IsLocalPlayerObserver())
    {

        Sk8::Net::GrantAchievement(Sk8::Net::AT_Voyeur, 0);
    }
}

/** \brief The host picks the next challenge (randomly among the challenges left, unless the game is private) and
    sends the new game attributes to the room. */
// 0x82C3EE60
#line 2301
void StateOnlineGame::SelectNextChallenge()
{






    if (Sk8::Net::IsHost())
    {
        StatePrintHelper(this).Print("Host is setting new challenge\n");
        StatePrintHelper(this).Print("Old Challenge key was %I64d\n", mChallengeKey);

        // The challenge just played is not chosen again.
        eastl::vector<unsigned __int64>::iterator it = eastl::find(mChallengeKeys.begin(), mChallengeKeys.end(), mChallengeKey);
        if (it != mChallengeKeys.end())
        {
            xcore::vector_eraseback(mChallengeKeys, it);
        }


        SetupChallengeKeys();

        StatePrintHelper(this).Print("%d new challenge keys available\n", mChallengeKeys.size());


        if (!Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsPrivate))
        {

            srand((unsigned int)time(NULL));
            const unsigned int count = mChallengeKeys.size();
            mChallengeKey = mChallengeKeys[rand() % count];
        }

        StatePrintHelper(this).Print("Challenge key is now %I64d\n", mChallengeKey);

        char temp[64];
        AttribSysUtils::KeyToString(mChallengeKey, temp);
        Sk8::Net::SetAttributeValue(Sk8::Net::Attribute_ChallengeKey, temp);


        Sk8::Net::AutoPtr<Sk8::Net::Message_GameResetAttributes> msg;
        for (int attribute = Sk8::Net::Attribute_GameVersion; attribute < Sk8::Net::Attribute_Count; ++attribute)
        {
            strcpy(msg->mAttributes[attribute], Sk8::Net::GetAttributeValue((Sk8::Net::AttributeType)attribute));
        }
        TheNetwork::Get().SendMessage(msg, kSendToGameHost, false);

        StatePrintHelper(this).Print("Sending new attributes to RB\n");

    }
}

/** \brief Pauses the simulation for the online game (the host pauses the game). */
// 0x82C4DEE8
#line 2356
void StateOnlineGame::PauseSim()
{
    StatePrintHelper(this).Print("Pausing the sim!\n");
    ThePauseMan::Instance().Pull(kPAUSE_STATE_ONLINE);
    ThePauseMan::Instance().Push(kPAUSE_STATE_ONLINE);
    Sk8::Net::PauseGame();
}

/** \brief Resumes the simulation (and the online game). */
// 0x82C4DF50
#line 2366
void StateOnlineGame::UnpauseSim()
{
    StatePrintHelper(this).Print("Disabling pause of sim!\n");
    ThePauseMan::Instance().Pull(kPAUSE_STATE_ONLINE);
    Sk8::Net::ResumeGame();
}

/**
  \brief Advances the world load one step a tick: front end, streamer, challenge hull, boundary.
  \return  True once everything is loaded.
*/
// 0x82C60400
#line 2375
bool StateOnlineGame::UpdateLoad()
{
    switch (mLoadingState)
    {

        case LS_Unloaded:

            StatePrintHelper(this).Print("Loading Front End\n");
            SetupFrontEnd();
            mLoadingState = LS_FrontEnd;

            break;

        case LS_FrontEnd:
            if (IsFrontEndReady())
            {
                StatePrintHelper(this).Print("Loading Stream\n");
                SetupStreamer();
                mLoadingState = LS_Streamer;
            }

            break;

        case LS_Streamer:
            if (IsStreamerReady())
            {

                StatePrintHelper(this).Print("Loading Challenge Hull\n");
                SetupChallengeHull();
                mLoadingState = LS_ChallengeHull;
            }

            break;

        case LS_ChallengeHull:
            if (IsChallengeHullReady())
            {
                StatePrintHelper(this).Print("Loading Boundary\n");
                mLoadingState = LS_Boundary;
                SetupBoundary();
            }

            break;

        case LS_Boundary:
            if (IsBoundaryReady())
            {
                StatePrintHelper(this).Print("Loading Complete!\n");
                mLoadingState = LS_Loaded;
            }

            break;




        default:
            break;
    }
    return mLoadingState == LS_Loaded;
}

/**
  \brief Advances the world unload one step a tick (once the black screen is up): boundary, challenge hull,
         streamer (only when the challenge changed), front end.
  \return  True once everything is unloaded.
*/
// 0x82C605E0
#line 2439
bool StateOnlineGame::UpdateUnload()
{
    switch (mLoadingState)
    {

        case LS_Loaded:


            if (!HasBlackBackgroundBeenRendered())
            {

                // Force the black screen when it has not shown up after ten seconds.


                if (GetSecondsInState() >= 10.0f && mBlackScreenRefCount == 0)
                {
                    TheFrontEndManager::Get().EnableRenderBackground(true);
                    mBlackScreenRefCount = 1;
                }
                return false;
            }
            else
            {
                mBlackScreenRefCount = 0;

                if (mShutdownStreamer)
                {   StatePrintHelper(this).Print("GameAttributes have changed, recycling game\n");
                    mLoadingScreen = FE::eSk8HUDState_LoadingTips;
                }
                else
                {
                    StatePrintHelper(this).Print("GameAttributes have NOT changed, returning to lobby skate\n");
                    mLoadingScreen = FE::eSk8HUDState_LoadingQuick;
                }


                StatePrintHelper(this).Print("Unloading Boundary!\n");
                ShutdownBoundary();
                mLoadingState = LS_Boundary;
            }
            break;


        case LS_Boundary:

            StatePrintHelper(this).Print("Unloading Challenge Hull!\n");
            ShutdownChallengeHull();
            mLoadingState = LS_ChallengeHull;
            break;


        case LS_ChallengeHull:

            if (IsChallengeHullShutdown())
            {
                if (mShutdownStreamer)
                {
                    StatePrintHelper(this).Print("Unloading Streamer!\n");
                    ShutdownStreamer();
                    mLoadingState = LS_Streamer;
                }
                else
                {
                    StatePrintHelper(this).Print("Unloading Front End!\n");
                    ShutdownFrontEnd();
                    mLoadingState = LS_FrontEnd;
                }
            }
            break;

        case LS_Streamer:

            if (IsStreamerShutdown())
            {

                const Physics::World &world = TheSimulation::Get().GetPhysicsWorld();
                XCORE_ASSERT_MSG(world.GetGameplayVolumeCount() == 0, "The Streamer Did NOT cleanup correctly, %d volumes still there!\n", world.GetGameplayVolumeCount());

                StatePrintHelper(this).Print("Unloading Front End!\n");
                ShutdownFrontEnd();
                mLoadingState = LS_FrontEnd;
            }
            break;

        case LS_FrontEnd:

            if (IsFrontEndShutdown())
            {
                mLoadingState = LS_Unloaded;
                StatePrintHelper(this).Print("Unload Complete\n");
            }
            break;

        default:
            break;
    }



    return mLoadingState == LS_Unloaded;
}

/** \brief Unloads the front end: pushes the loading screen (when connected) and clears the loaded game. */
// 0x82C4DFA8
#line 2543
void StateOnlineGame::ShutdownFrontEnd()
{
    if (mConnected)
    {
        StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance(); stateManager.PushState(mLoadingScreen);
    }



    AppModule *module = SK8App->GetActiveModule();
    if (module != NULL && module->GetType() == GameModule::MODULE_TYPE && static_cast<GameModule *>(module)->IsGameLoaded())
    {
        static_cast<GameModule *>(module)->ClearGame();
    }
}

/** \brief Unloads the challenge's invisible boundaries. */
// 0x82C3F240
#line 2561
void StateOnlineGame::ShutdownBoundary()
{
    TheSimulation::Get().GetChallengeSys().GetInvisibleBoundaryManager().UnloadAll();

}

/** \brief Unloads the streamed world: the stream XML focus, or the stream focus. */
// 0x82C3F300
#line 2569
void StateOnlineGame::ShutdownStreamer()
{
    if (TheGameAssetManager::Get().IsStreamXMLFocusLoaded())
    {
        StatePrintHelper(this).Print("UnloadStreamXMLFocus\n");
        TheGameAssetManager::Get().UnloadStreamXMLFocus();
    }
    else if (TheGameAssetManager::Get().IsStreamFocusValid())
    {
        StatePrintHelper(this).Print("PurgeStreamFocus\n");
        TheGameAssetManager::Get().PurgeStreamFocus();
    }
}

/** \brief Unloads the challenge's assets (the challenge hull). */
// 0x82C3F468
#line 2585
void StateOnlineGame::ShutdownChallengeHull()
{
    TheSimulation::Get().GetChallengeSys().GetAssetManager().UnloadAll();

}

/** \brief Tells whether the front end is unloaded: the loading screen is not up, or it is ready. */
// 0x82C4E078
#line 2593
bool StateOnlineGame::IsFrontEndShutdown()
{
    StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();


    if (!stateManager.IsStateInStack(mLoadingScreen))
        return true;

    return stateManager.GetBackEndState(mLoadingScreen)->IsScreenReady();

}

/** \brief Tells whether the boundaries are unloaded: always (they unload at once). */
// 0x82C1F888
#line 2609
bool StateOnlineGame::IsBoundaryShutdown()
{
    return true;
}

/** \brief Tells whether the streamed world is unloaded: the stream XML focus is gone, no stream request is
    pending (the garbage is then purged) and the state has run for at least a second. */
// 0x82C3F520
#line 2615
bool StateOnlineGame::IsStreamerShutdown()
{
    if (!TheGameAssetManager::Get().IsStreamXMLFocusUnloaded() || TheGameAssetManager::Get().HasPendingRequests())
        return false;

    TheGameAssetManager::Get().PurgeGarbageCollector();

    bool shutdown = true;

    if (GetTicksInState() < 60)
        shutdown = false;

    return shutdown;
}

/** \brief Updates the challenge asset manager and tells whether the challenge's assets are unloaded. */
// 0x82C3F630
#line 2632
bool StateOnlineGame::IsChallengeHullShutdown()
{
    Challenge::cChallengeAssetManager &assetManager = TheSimulation::Get().GetChallengeSys().GetAssetManager();
    assetManager.Update(kUpdateTime);
    return assetManager.IsAllUnloadComplete();
}

/** \brief Loads the front end: the challenge's location, the loading screen over the idle HUD and the challenge's
    HUDs (the spectator HUD too for races and spectators). */
// 0x82C4E0F8
#line 2641
void StateOnlineGame::SetupFrontEnd()
{
    Attrib::Gen::challenges challenge(mChallengeKey, 0);
    if (challenge.IsValid())
    {
        TheSimulation::Get().GetLocationManager().SetActiveLocation(challenge.Location().LocationName, false);
        StatePrintHelper(this).Print("Setting location to %s\n", challenge.Location().LocationName);
    }


    StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
    if (!stateManager.IsStateInStack(mLoadingScreen))
    {

        TheFrontEndManager::Instance().GetHudManager().ClearOnlineHuds();


        if (!stateManager.IsStateInStack(FE::eSk8HUDState_Idle))
        {
            stateManager.PushState(FE::eSk8HUDState_Idle);
        }


        stateManager.PopToState(FE::eSk8HUDState_Idle);


        stateManager.PushState(mLoadingScreen);
    }

    FE::HudManager &hudManager = TheFrontEndManager::Instance().GetHudManager();

    hudManager.OpenHUD(GetChallengeHud(mChallengeType));

    if (mChallengeType == Sk8::Net::Challenge_DeathRace || mChallengeType == Sk8::Net::Challenge_SpotRace || Sk8::Net::IsLocalPlayerObserver())
    {
        hudManager.OpenHUD(FE::HudManager::eChallengeHud_OnlineSpectator);
    }
}

/** \brief Loads the challenge's assets (the challenge hull). */
// 0x82C3F700
#line 2682
void StateOnlineGame::SetupChallengeHull()
{
    TheSimulation::Get().GetChallengeSys().GetAssetManager().LoadChallengeAssets(mChallengeKey);

}

/** \brief Loads the challenge's invisible boundaries (after unloading the old ones). */
// 0x82C3F7A0
#line 2690
void StateOnlineGame::SetupBoundary()
{

    Challenge::InvisibleBoundaryManager &boundaryManager = TheSimulation::Get().GetChallengeSys().GetInvisibleBoundaryManager();
    boundaryManager.UnloadAll();
    boundaryManager.LoadBoundary(mChallengeKey);
}

/** \brief Starts streaming the challenge's world: its stream XML (file named after the challenge), unless a stream
    focus is already set. */
// 0x82C3F858
#line 2700
void StateOnlineGame::SetupStreamer()
{
    TheGameAssetManager::Get().CompleteCollectionLoads();
    TheGameAssetManager::Get().ClearStreamXMLFocusError();
    if (!TheGameAssetManager::Get().IsStreamFocusValid())
    {
        Attrib::Gen::challenges challenge(mChallengeKey, 0);
        XCORE_ASSERT(challenge.IsValid());
        StatePrintHelper(this).Print("SetupStreamer: File %s.xml\n", challenge.Name());

        TheGameAssetManager::Get().LoadStreamXMLFocus(challenge.Name());
    }
}

/** \brief Tells whether the front end is loaded: the challenge's HUDs (and the spectator HUD) are open and the
    loading screen is ready. */
// 0x82C4E2D0
#line 2716
bool StateOnlineGame::IsFrontEndReady()
{
    FE::HudManager &hudManager = TheFrontEndManager::Instance().GetHudManager();
    const int challengeHud = hudManager.GetHUD(GetChallengeHud(mChallengeType));



    int spectatorHud = 0;
    if (mChallengeType == Sk8::Net::Challenge_DeathRace || mChallengeType == Sk8::Net::Challenge_SpotRace || Sk8::Net::IsLocalPlayerObserver())
    {   spectatorHud = hudManager.GetHUD(FE::HudManager::eChallengeHud_OnlineSpectator);
    }

    StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance(); const bool screenReady = stateManager.GetBackEndState(mLoadingScreen)->IsScreenReady();
    return challengeHud >= 0 && spectatorHud >= 0 && screenReady;
}

/** \brief Tells whether the challenge's boundaries are loaded. */
// 0x82C3FA80
#line 2736
bool StateOnlineGame::IsBoundaryReady()
{
    return TheSimulation::Get().GetChallengeSys().GetInvisibleBoundaryManager().IsBoundaryLoaded(mChallengeKey);

}

/** \brief Tells whether the streamed world is loaded; a challenge without a stream file streams around its
    streamer position instead. */
// 0x82C3FB28
#line 2744
bool StateOnlineGame::IsStreamerReady()
{
    cGameAssetManager &gameAssetManager = TheGameAssetManager::Get();

    if (gameAssetManager.IsStreamFocusValid())
    {
        return gameAssetManager.IsStreamFocusLoaded();
    }
    if (gameAssetManager.IsStreamXMLFocusError())
    {   StatePrintHelper(this).Print("Error! No stream file for challenge %I64d\n", mChallengeKey);
        TheGameAssetManager::Get().ClearStreamXMLFocusError(); TheGameAssetManager::Get().InitStreamFocus(Sk8::Net::GetStreamerPosition(), true);
    }
    return false;
}

/** \brief Updates the challenge asset manager and tells whether the challenge's assets are loaded. */
// 0x82C3FC68
#line 2761
bool StateOnlineGame::IsChallengeHullReady()
{
    Challenge::cChallengeAssetManager &assetManager = TheSimulation::Get().GetChallengeSys().GetAssetManager();
    assetManager.Update(kUpdateTime);
    return assetManager.IsAssetLoadComplete(mChallengeKey);
}

/** \brief Asks the host for the loads of the current load sequence. */
// 0x82C3FD28
#line 2770
void StateOnlineGame::SendLoadRequest()
{
    StatePrintHelper(this).Print("Sending Load Request: Sequence %d\n", mCurrentLoadSequenceNumber);
    XCORE_ASSERT(mCurrentLoadSequenceNumber != mOldLoadSequenceNumber);
    Sk8::Net::AutoPtr<Sk8::Net::Message_GameLoadRequest> loadReqMsg;
    loadReqMsg->mRequestNumber = mCurrentLoadSequenceNumber; mOldLoadSequenceNumber = mCurrentLoadSequenceNumber;

    TheNetwork::Get().SendMessage(loadReqMsg, kSendToGameHost, false);
}

/** \brief Enters the lobby (or online free) skate: the free skate HUD and the debug state line. */
// 0x82C4E3A8
#line 2782
void StateOnlineGame::EnterLobbySkate()
{
    TheBackEndStateManager::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, -1);
    mLobbySkate = true;


    mFreeSkate = Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType)) == Sk8::Net::Challenge_OnlineFreeSkate;
    mStateRef.Reset("Game State: ");
    mStateRef.SetValue(mFreeSkate ? "Free Skate" : "Lobby Skate");
    BE::OnlineBackEnd::SetIsLobbySkate(true);
}

/** \brief The game room's leader is the game's host. */
// 0x82C1F908
#line 2796
void StateOnlineGame::DetermineGameLeader()
{
    mCurrentGameRoomLeaderPeerID = Sk8::Net::GetGameHostPeerID();
}

/** \brief Puts up the black screen (the front end's render background), once. */
// 0x82C3FF20
#line 2803
void StateOnlineGame::EnableBlackBackground()
{
    if (!mBlackScreenEnabled)
    {
        mBlackScreenEnabled = true;
        TheFrontEndManager::Get().EnableRenderBackground(true);
    }
}

/** \brief Tells whether the black screen has been drawn. */
// 0x82C3FFB0
#line 2814
bool StateOnlineGame::HasBlackBackgroundBeenRendered()
{
    return TheFrontEndManager::Get().GetRenderBackgoundDrawn();
}

/**
  \brief Takes the black screen down.
  \param ensureItsGone  True to release every reference to the render background, not just this one.
*/
// 0x82C40020
#line 2821
void StateOnlineGame::DisableBlackBackground(bool ensureItsGone)
{
    if (mBlackScreenEnabled)
    {
        int refCount = TheFrontEndManager::Get().EnableRenderBackground(false);
        mBlackScreenEnabled = false;

        if (ensureItsGone)
        {
            while (refCount > 0)
            {

                refCount = TheFrontEndManager::Get().EnableRenderBackground(false);
            }
        }
    }
}

/** \brief Loads the online challenges of the challenge type available in the game's world (when none are left). */
// 0x82C340E8
#line 2837
void StateOnlineGame::SetupChallengeKeys()
{
    if (mChallengeKeys.empty())
    {
        Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(Sk8::Net::GetSk8ChallengeType(mChallengeType), mChallengeKeys);
        Challenge::ChallengeOnlineManager::FilterChallengesByWorldFile(mChallengeKeys, mWorldFile.c_str());
    }
}

/** \brief Sets the online timer of a public game: none in online free skate, else waiting for players while at
    most one human player is connected, then the game lock count down. */
// 0x82C4E458
#line 2848
void StateOnlineGame::UpdateOnlineTimerState()
{
    if (!Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsPrivate))
    {



        const Challenge::eChallengeTypes challengeType = Sk8::Net::GetSk8ChallengeType(Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType)));
        FE::FrontEndManager &frontEnd = TheFrontEndManager::Instance();
        if (challengeType != Challenge::eChallengeTypes_OnlineFreeSkate)




        {

            int connectedHumans = 0;
            const BE::PlayersBackEnd *playersBackEnd = static_cast<const BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS)); for (int i = 0; i < playersBackEnd->GetNumPlayers(); ++i)
            {
                if (playersBackEnd->GetPlayerType(i) == BE::PT_Human
                    && !playersBackEnd->GetPlayerIsDisconnected(i))
                {

                    ++connectedHumans;
                }
            }



            if (connectedHumans > 1)




                frontEnd.GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_GameLocking);

            else
                frontEnd.GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_WaitingForPlayers);
        }
        else frontEnd.GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_None);   // online free skate: no timer
    }
}

/** \brief Closes the front end screens: the terms of service and the smartphone (by their flow messages), then
    every HUD state. */
// 0x82C6F658
#line 2889
void StateOnlineGame::CloseFEScreens()
{
    StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
    Flow::Manager &flowMan = SK8App->GetFlowMan();
    if (stateManager.IsStateInStack(FE::eSk8HUDState_TermsOfService))
    {

        flowMan.SendMessage(new (kMemCategory_System, "FlowMessage", 0) StateMessage_FE_TOS_Response());
    }

    if (stateManager.IsStateInStack(FE::eSk8HUDState_Sidekick))
    {

        flowMan.SendMessage(new (kMemCategory_System, "FlowMessage", 0) StateMessage_CloseSmartPhone());
    }

    stateManager.PopAllStates();
}

/** \brief Tells whether a front end screen is loading (none while idle). */
// 0x82C4E588
#line 2910
bool StateOnlineGame::IsFEScreenLoading()
{
    StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
    return stateManager.GetState() != FE::eSk8HUDState_Idle
        && stateManager.GetActiveState()->GetScreenState() == FE::eScreenState_Loading;
}

} // namespace Flow
} // namespace Sk8
