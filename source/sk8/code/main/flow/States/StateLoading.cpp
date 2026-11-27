// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateLoading: the flow state behind the loading screens: loads and unloads the game, replays, teleports,
/// restarts challenges, waits for NIS and transition loads and swaps the create-a-skater parts database in and
/// out, then prepares the characters and the world before the game resumes.

#include "stateloading.h"

#include "assets/gameassetmanager.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/cac/cacpartdb.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/locationmanager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "fe/cac/cacmanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "generated/eventsys/messages/cmsgrestartchallenge.h"
#include "generated/eventsys/messages/cmsgsetplayer.h"
#include "generated/eventsys/messages/cmsgsetspawnstance.h"
#include "generated/eventsys/messages/cmsgspawnplayer.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/livingworldrecipemanager.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/States/statecac.h"
#include "main/hdcacheman.h"
#include "main/loadingman.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/simpres/datasysman.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "recipes/characterrecipeloader.h"
#include "sim/nismanager.h"
#include "sim/sim.h"
#include "sim/simcontroller.h"
#include "sim/transitionmanager.h"
#include "util/random.h"

namespace Sk8 {
namespace Flow {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<LoadingMan, DynamicMemorySingletonTypeTraits<LoadingMan> > TheLoadingMan;
typedef SingletonHolder<FE::CaCManager, DynamicMemorySingletonTypeTraits<FE::CaCManager> > TheCaCManager;
typedef SingletonHolder<BE::CACPartDB, DynamicMemorySingletonTypeTraits<BE::CACPartDB> > TheCACPartDB;
typedef SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> > TheLivingWorldRecipeManager;

/// The loaded character recipes create-a-skater flushes and restores (the type of mRestoreRecipes).
typedef eastl::fixed_map<__int64, Schema::CharacterRecipeLoader *, 14, 1, eastl::less<__int64>, eastl::allocator> RecipeMap;

// Render ticks the world gets after the loads before the loading screen goes (WorldPrepareState).
enum { kWorldPrepareTicks = 15 };

// The state registers with the flow factory at static initialization. A teleport within the two limits keeps the game on
// screen (DoTeleport): the stream focus must load in at most that many ticks, or the target lie within that distance
// (metres) of the local skater.
#line 35
static StateRegObject sRegStateLoading(STATE_Loading, CreateHelper<StateLoading>);

static cVarIntRef kMaxStreamTicksWithNoLoadScreenOnTeleport("Stream", "kMaxStreamTicksWithNoLoadScreenOnTeleport", "Max Stream Ticks With No Load Screen on Teleport", 120, 0, 1000, NULL);
static cVarFloatRef kMaxDistanceWithNoLoadScreenOnTeleport("Stream", "kMaxDistanceWithNoLoadScreenOnTeleport", "Max Distance With No Load Screen on Teleport", 50.0, 0.0, 200.0, NULL);

/**
  \brief Makes the loading state, idle, with no teleport target.
  \param manager  The flow manager.
*/
// 0x82C72FF8
#line 43
StateLoading::StateLoading(Manager *manager) : State(manager)
{
    // mRestoreRecipes and mPresenceHandler start empty.
    mLoading = false;
    mTeleportLocationKey = 0xFFFFFFFF;
    mTeleportFootForward = Skater::FOOTFORWARD_RIGHT;
    mCheckWorldPrepareTick = 0;
}

/**
  \brief Loading is started through DoLoading and DoTeleport only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C20C70
#line 53
bool StateLoading::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Nothing to do: AcceptImpl takes no message. */
// 0x82C20C80
#line 60
void StateLoading::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
}

/** \brief Entering a load: the hard disk cache install pauses, the game back end reports loading, the front end
    renders its background and the online presence says the player is in the menus. */
// 0x82C52EF0
#line 66
void StateLoading::OnEnterState()
{
    xcore::ConsolePrintFunction("StateLoading: StateLoading::OnEnterState\n");

    // The install would compete with the load for the disc.
#line 71
    SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_QuickLoad, true);

    // Read by the game back end's users while the load runs.
#line 74
    static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->SetGameState(BE::GameBackEnd::eGameState_Loading);

    FE::FrontEndManager &fe = TheFrontEndManager::Instance();
    xcore::ConsolePrintFunction("StateLoading: fe.EnableRenderBackground true StateLoading::OnEnterState\n");
    fe.EnableRenderBackground(true);

    mPresenceHandler = Net::PushPresence("StateLoading");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InMainMenu);
    }
}

/** \brief Leaving a load: undoes OnEnterState (the game back end's state goes back to in game). */
// 0x82C53078
#line 89
void StateLoading::OnLeaveState()
{
    xcore::ConsolePrintFunction("StateLoading: StateLoading::OnLeaveState\n");

#line 94
    static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->SetGameState(BE::GameBackEnd::eGameState_In_Game);

    FE::FrontEndManager &fe = TheFrontEndManager::Instance();
    xcore::ConsolePrintFunction("StateLoading: fe.EnableRenderBackground false StateLoading::OnLeaveState\n");
    fe.EnableRenderBackground(false);

    // The loads are over; drop the presence pushed in OnEnterState.
#line 101
    mLoading = false;
    mPresenceHandler = NULL;

#line 104
    SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_QuickLoad, false);
}

/**
  \brief Starts a load: pushes the load's loading state on the loading manager; when no load runs, the state
         starts with PreLoadingState (a load requested during another one is run by DoNextTransition after it).
  \param type  The kind of load.
*/
// 0x82C83958
#line 109
void StateLoading::DoLoading(StateLoading::eLoadingType type)
{
    eLoadingState state = kLOADING_STATE_STREAMINGSTALLED;

    switch (type)
    {
        case eLoadingType_GameLoad:                     state = kLOADING_STATE_GAMELOAD; break;
        case eLoadingType_ReplayLoad:                   state = kLOADING_STATE_REPLAY_LOAD; break;
        case eLoadingType_GameUnload:                   state = kLOADING_STATE_GAMEUNLOAD; break;
        case eLoadingType_StreamingStalled:             state = kLOADING_STATE_STREAMINGSTALLED; break;
        case eLoadingType_RestartChallenge:             state = kLOADING_STATE_RESTARTCHALLENGE; break;
        case eLoadingType_Teleport:                     state = kLOADING_STATE_TELEPORT; break;
        case eLoadingType_NIS:                          state = kLOADING_STATE_NIS; break;
        case eLoadingType_ReplayView_Enter:             state = kLOADING_STATE_REPLAYVIEW_ENTER; break;
        case eLoadingType_ReplayView_Exit:              state = kLOADING_STATE_REPLAYVIEW_EXIT; break;
        case eLoadingType_StartNewPartyPlayChallenge:   state = kLOADING_STATE_STARTNEWPARTYPLAYCHALLENGE; break;
        case eLoadingType_TransitionManager:            state = kLOADING_STATE_TRANSITIONMANGER; break;
        case eLoadingType_CACLoad:                      state = kLOADING_STATE_CACLOAD; break;
        case eLoadingType_CACUnload:                    state = kLOADING_STATE_CACUNLOAD; break;
        default:                                        XCORE_ASSERT(0); break;
    }

    // The first load brings the loading screen up.
#line 132
    if (!mLoading)
    {
        // The type picks the loading screen (PreLoadingState) and the steps after the loads (IsLoadingToWorld,
        // IsLoadingToGame, WorldPrepareState).

        mLoadingType = type;
        TransitionTo(&StateLoading::PreLoadingState);
    }

    TheLoadingMan::Get().Push(state);
}

/**
  \brief Whether the load ends in the world: not online, not an unload, NIS, replay view or create-a-skater
         load, not the first game load of a new career profile and not a transition load during an NIS.
  \return  True when the world is prepared after the loads (PostLoadingState pauses it for the data restore).
*/
// 0x82C428F8
#line 143
bool StateLoading::IsLoadingToWorld()
{
    if (SK8App->GetIsFlowManActive() ? SK8App->GetFlowMan().IsActive(STATE_OnlineGame) : false)
    {
        return false;
    }

    // These loads leave the world as it is.




#line 156
    const StateLoading::eLoadingType type = mLoadingType;
    bool loadingToWorld = !(type == eLoadingType_GameUnload || type == eLoadingType_NIS || type == eLoadingType_ReplayView_Enter || type == eLoadingType_ReplayView_Exit || type == eLoadingType_CACLoad || type == eLoadingType_CACUnload);

    // A new career profile's first load goes to the career intro, not the world.
#line 159
    if (loadingToWorld && type == eLoadingType_GameLoad)
    {
        // (The profile is only read in the career mode.)
        if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer)
        {
            // The career intro runs first.
            if (static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->IsNewProfile())
            {
                loadingToWorld = false;
            }
        }
    }
    else if (loadingToWorld && type == eLoadingType_TransitionManager)
    {
        // A transition during an NIS goes back to the NIS.
        if (TheSimulation::Get().GetNISManager().IsInNIS())
        {
            loadingToWorld = false;
        }
    }

    return loadingToWorld;
}

/**
  \brief Whether the load ends in the game: as IsLoadingToWorld, and a replay load does not either.
  \return  True when the characters are prepared after the loads (CharacterPrepareState).
*/
// 0x82C42A68
#line 181
bool StateLoading::IsLoadingToGame()
{
    if (SK8App->GetIsFlowManActive() ? SK8App->GetFlowMan().IsActive(STATE_OnlineGame) : false)
    {
        return false;
    }

    // These loads leave the game as it is.




#line 195
    const StateLoading::eLoadingType type = mLoadingType;
    bool loadingToGame = !(type == eLoadingType_ReplayLoad || type == eLoadingType_GameUnload || type == eLoadingType_NIS || type == eLoadingType_ReplayView_Enter || type == eLoadingType_ReplayView_Exit || type == eLoadingType_CACLoad || type == eLoadingType_CACUnload);

    // A new career profile's first load goes to the career intro, not the game.
#line 198
    if (loadingToGame && type == eLoadingType_GameLoad)
    {
        // (The profile is only read in the career mode.)
        if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer)
        {
            // The career intro runs first.
            if (static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->IsNewProfile())
            {
                loadingToGame = false;
            }
        }
    }
    else if (loadingToGame && type == eLoadingType_TransitionManager)
    {
        // A transition during an NIS goes back to the NIS.
        if (TheSimulation::Get().GetNISManager().IsInNIS())
        {
            loadingToGame = false;
        }
    }

    return loadingToGame;
}

/**
  \brief Teleports the local skater. A target whose stream focus loads quickly (or that is close to the skater)
         is teleported to at once; any other is remembered and reached through a teleport load behind the
         loading screen (TeleportLoadState sends the teleport once the stream focus has loaded there).
  \param location_transform  The target transform.
  \param location_key        The target location's key (its spawn transform wins when valid), or 0xFFFFFFFF.
  \param footforward         The skater's stance there.
  \return                    True when a teleport load was started, false when the teleport was sent at once.
*/
// 0x82C83AF8
#line 223
bool StateLoading::DoTeleport(const rw::math::vpu::Matrix44Affine &location_transform, unsigned int location_key, Sk8::Skater::FootForward footforward)
{
    // A target the streamer needs long to load gets the loading screen ...

    bool needLoadScreen = TheGameAssetManager::Get().StreamFocusRequiresLoading(location_transform.GetW()) >
                          static_cast<unsigned int>(kMaxStreamTicksWithNoLoadScreenOnTeleport);

    // ... unless it is close to the local skater (whose surroundings are loaded).
    if (needLoadScreen == true && TheSimulation::IsValid())
    {
        const Actor *local = TheSimulation::Get().GetSkaterManager().GetLocal();

        if (local != NULL)
        {
            const rw::math::vpu::Vector3 currentPosition = local->GetPosition();

            const float maxDistance = kMaxDistanceWithNoLoadScreenOnTeleport;
            const float distanceSquaredOverMax =
                (rw::math::vpu::MagnitudeSquared(location_transform.GetW() - currentPosition) - maxDistance * maxDistance).GetFloat();
            if (distanceSquaredOverMax <= 0.0f)
            {
#line 244
                needLoadScreen = false;
            }
        }
    }

#line 250
    if (needLoadScreen == true)
    {
#line 252
        mTeleportLocationTransform = location_transform;

        mTeleportLocationKey = location_key;
        mTeleportFootForward = footforward;
        DoLoading(eLoadingType_Teleport);
        return true;
    }

    // Close or quick: move the stream focus there and teleport now.


#line 261
    TheGameAssetManager::Get().MoveStreamFocus(location_transform.GetW());
    SendTeleportMsg(location_transform, location_key, footforward);

    // A logbook replay restarts its challenge at the new place.


    Challenge::cActivityManager &activities = TheSimulation::Get().GetChallengeSys().GetActivityManager();
    if (BE::MissionBackEndManager::GetLogbookReplayFlag() == true && activities.CanStartMainChallenge() == true)
    {


        activities.StartMainChallenge(static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetChallengeKey());
    }


#line 274
    return false;
}

/**
  \brief Sends the teleport messages to the simulation: the spawn stance, then the teleport to the location's
         spawn transform when the key names a valid location, else to the given transform.
  \param location_transform  The target transform.
  \param location_key        The target location's key, or 0xFFFFFFFF.
  \param footforward         The skater's stance there.
*/
// 0x82C53180
#line 280
void StateLoading::SendTeleportMsg(const rw::math::vpu::Matrix44Affine &location_transform, unsigned int location_key, Sk8::Skater::FootForward footforward)
{
    cMsgSetSpawnStance stance(footforward);
    TheSimulation::Get().GetBroadcaster().SendMsg(stance);

    // A location's own spawn point wins over the transform.

    if (location_key != 0xFFFFFFFF)
    {
        const cLocationManager &locations = TheSimulation::Get().GetLocationManager();
        if (locations.IsValidLocation(location_key))
        {
#line 291
            cMsgTeleport msg(locations.GetSpawnLocation(location_key, 0));
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        }
        else
        {
#line 297
            cMsgTeleport msg(location_transform);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        }
    }
    else
    {
#line 303
        cMsgTeleport msg(location_transform);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
#line 306
}

/**
  \brief Picks the loading screen of a game load (and reports loading to the game back end): the demo shows the
         controller screen (the loading tips in party play), a new career profile the welcome screen and the
         tutorial the controller screen; everything else the loading tips.
  \return  The loading screen's back-end state.
*/
// 0x82C20C88
#line 311
Sk8::FE::eSk8HUDState StateLoading::SelectGameLoadScreen()
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    const BE::CommonBackEnd::GameInfo &gameInfo = gameBackEnd->GetGameInfo();



    gameBackEnd->SetGameState(BE::GameBackEnd::eGameState_Loading);

    FE::eSk8HUDState loadScreen;
    if (kbEnableDownloadableDEMO)
    {
        loadScreen = gameInfo.gameMode == BE::CommonBackEnd::GM_PartyPlay ? FE::eSk8HUDState_LoadingTips : FE::eSk8HUDState_LoadingController;
    }
#line 335
    else if (gameInfo.gameMode != BE::CommonBackEnd::GM_SinglePlayer)
    {
        loadScreen = gameInfo.gameMode == BE::CommonBackEnd::GM_Tutorial ? FE::eSk8HUDState_LoadingController : FE::eSk8HUDState_LoadingTips;
    }
    else
    {
        // A new career starts with the welcome screen.
        loadScreen = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->IsNewProfile() ? FE::eSk8HUDState_LoadingWelcome : FE::eSk8HUDState_LoadingTips;
    }

#line 364
    return loadScreen;
}

/** \brief Runs the next pushed load (the loading manager's top state), or, when all are done, goes on to
    PostLoadingState. */
// 0x82C7EA10
#line 368
void StateLoading::DoNextTransition()
{
    if (TheLoadingMan::Get().IsLoading())
    {
        // The top state owns the loading screen; each kind has its own step.
#line 374
        const eLoadingState owner = TheLoadingMan::Get().GetOwner();


        switch (owner)
        {
            case kLOADING_STATE_GAMELOAD:
                TransitionTo(&StateLoading::GameLoadState);
                break;
            case kLOADING_STATE_REPLAY_LOAD:
                TransitionTo(&StateLoading::ReplayLoadState);
                break;
            case kLOADING_STATE_GAMEUNLOAD:
            case kLOADING_STATE_STREAMINGSTALLED:
            case kLOADING_STATE_REPLAYVIEW_ENTER:
            case kLOADING_STATE_REPLAYVIEW_EXIT:
                TransitionTo(&StateLoading::WaitStreamFocusState);
                break;
            case kLOADING_STATE_RESTARTCHALLENGE:
                TransitionTo(&StateLoading::RestartChallengeState);
                break;
            case kLOADING_STATE_TELEPORT:
                TransitionTo(&StateLoading::TeleportLoadState);
                break;
            case kLOADING_STATE_NIS:
                TransitionTo(&StateLoading::NISLoadingState);
                break;
            case kLOADING_STATE_STARTNEWPARTYPLAYCHALLENGE:
                TransitionTo(&StateLoading::PartyPlayLoadState);
                break;
            case kLOADING_STATE_TRANSITIONMANGER:
                TransitionTo(&StateLoading::TransitionManagerLoadingState);
                break;
            case kLOADING_STATE_CACLOAD:
                TransitionTo(&StateLoading::CaCFlushMarquees);
                break;
            case kLOADING_STATE_CACUNLOAD:
                TransitionTo(&StateLoading::CaCUnloadPartsDatabase);
                break;
            default:
#line 410
                XCORE_ASSERT(0);
                break;
        }

        TheLoadingMan::Get().Pull(owner);
    }
    else
    {
        TransitionTo(&StateLoading::PostLoadingState);
    }
#line 419
}

/**
  \brief State function that brings the loading screen up: makes the game module when there is none, picks the
         screen (the quick loading screen for all but the game load, which also pauses the game), stacks it on the
         back-end screens and waits until it is ready (a replay load does not wait) before the first load runs.
  \param event  The flow event.
*/
// 0x82C7ECB0
#line 423
void StateLoading::PreLoadingState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 429
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter PreLoadingState\n");

            mLoading = true;

            // Every load runs in the game module.

            if (QueryModule<GameModule>(SK8App->GetActiveModule()) == NULL)
            {
                SK8App->SetNextModule(new GameModule());
            }

            // The game load picks its screen; the others get the quick loading screen.
#line 440
            switch (mLoadingType)
            {
                case eLoadingType_GameLoad:                    mLoadingScreen = SelectGameLoadScreen(); break;
                case eLoadingType_ReplayLoad:                  mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_GameUnload:                  mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_StreamingStalled:            mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_RestartChallenge:            mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_Teleport:                    mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_NIS:                         mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_ReplayView_Enter:            mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_ReplayView_Exit:             mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_StartNewPartyPlayChallenge:  mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_TransitionManager:           mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_CACLoad:                     mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                case eLoadingType_CACUnload:                   mLoadingScreen = FE::eSk8HUDState_LoadingQuick; break;
                default:                                       mLoadingScreen = FE::eSk8HUDState_LoadingTips; break;
            }

            // Behind the quick loading screen the game pauses (WorldPrepareState pulls it again).
#line 461
            if (mLoadingScreen == FE::eSk8HUDState_LoadingQuick)
            {
                if (mLoadingType == eLoadingType_TransitionManager)
                {
                    ThePauseMan::Get().Push(kPAUSE_STATE_TRANSITIONMANAGER);

                    xcore::ConsolePrintFunction("StateLoading: ThePauseMan::Get().Push( kPAUSE_STATE_TRANSITIONMANAGER )\n");
                }
                else
                {
                    ThePauseMan::Get().Push(kPAUSE_STATE_QUICKLOAD);
                    xcore::ConsolePrintFunction("StateLoading: ThePauseMan::Get().Push( kPAUSE_STATE_QUICKLOAD )\n");
                }
            }
            else
            {
#line 474
                xcore::ConsolePrintFunction("StateLoading: No pause man push\n");
            }

            // Stack the loading screen on the back-end screens.


            StateManagerBackEnd &be = TheBackEndStateManager::Instance();

            FE::FrontEndManager &fe = TheFrontEndManager::Instance();


            if (!be.IsStateInStack(FE::eSk8HUDState_Idle))
            {
                // No screens at all: the idle screen goes under the loading screen.
                xcore::ConsolePrintFunction("StateLoading: be.PushState(Sk8::FE::eSk8HUDState_Idle)\n");
                be.PushState(FE::eSk8HUDState_Idle);
                xcore::ConsolePrintFunction("StateLoading: be.PushState(%d)\n", mLoadingScreen);
                be.PushState(mLoadingScreen);
            }
            // A game load from a screen other than the idle one replaces it.
#line 491
            else if ((mLoadingType == eLoadingType_StartNewPartyPlayChallenge || mLoadingType == eLoadingType_GameLoad) && be.GetState() != FE::eSk8HUDState_Idle)
            {

                be.SetState(mLoadingScreen, -1);
                xcore::ConsolePrintFunction("StateLoading: be.SetState(%d)\n", mLoadingScreen);
            }
#line 496
            else if (mLoadingType == eLoadingType_TransitionManager && static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
            {
                // Party play transitions show the loading screen over the game.
                xcore::ConsolePrintFunction("StateLoading: be.PushState(%d) for party play transition manager\n", mLoadingScreen);
                be.PushState(mLoadingScreen);
                fe.EnableRenderBackground(false);
            }










#line 511
            else if (mLoadingType == eLoadingType_ReplayLoad)
            {
                xcore::ConsolePrintFunction("StateLoading: be.SetState(%d)\n", mLoadingScreen);
                be.SetState(mLoadingScreen, -1);

                // A replay is loaded from the memory card screens.
                xcore::ConsolePrintFunction("StateLoading: closing memcard popup\n");
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
            }
            else
            {
                be.PushState(mLoadingScreen);
                xcore::ConsolePrintFunction("StateLoading: be.PushState(%d)\n", mLoadingScreen);
            }
            break;
        }

        case Event_Update:
        {
#line 529
            if (QueryModule<GameModule>(SK8App->GetActiveModule()) != NULL)
            {
                if (mLoadingType == eLoadingType_ReplayLoad || TheBackEndStateManager::Instance().GetBackEndState(mLoadingScreen)->IsScreenReady())
                {
                    // The loading screen covers the world: start the first load.
#line 543
                    DoNextTransition();
                }
            }
            break;
        }

        case Event_Exit:
        {
#line 560
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit PreLoadingState\n");
            break;
        }
    }
#line 564
}

/**
  \brief State function of a replay load: leaves the front end and loads the game as a replay game (a game
         that is already loaded goes on to the next load at once).
  \param event  The flow event.
*/
// 0x82C53558
#line 569
void StateLoading::ReplayLoadState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 575
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter ReplayLoadState\n");

#line 578
            static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE))->SetFEState(BE::FEBackEnd::eFE_STATE_EXIT_FE);
            break;

        case Event_Update:
        {
#line 586
            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
            if (!gameModule->IsGameLoaded())
            {
                // The game module loads the game as a replay game.







#line 597
                static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().isReplayGame = true;
                gameModule->StartGameLoad();
                TransitionTo(&StateLoading::ReplayLoadingGameState);
            }
            else
            {
#line 603
                DoNextTransition();
            }
            break;
        }

        case Event_Exit:
#line 614
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit ReplayLoadState\n");
            break;
    }
#line 618
}

/**
  \brief State function that waits for the replay game to load (and, with world streaming, for the stream
         focus) before the next load runs.
  \param event  The flow event.
*/
// 0x82C42BE0
#line 623
void StateLoading::ReplayLoadingGameState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 629
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter ReplayLoadingGameState\n");
            break;

        case Event_Update:
        {
#line 637
            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());

            // Loaded, and streamed in around the replay's start.
#line 640
            if (gameModule != NULL && gameModule->IsGameLoaded())
            {
                if (!static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetWorldStreamingEnabled() || TheGameAssetManager::Get().IsStreamFocusLoaded())
                {
#line 645
                    DoNextTransition();
                }
            }
            break;
        }

        case Event_Exit:
#line 658
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit ReplayLoadingGameState\n");
            break;
    }
#line 662
}

/**
  \brief State function of a game load: leaves the front end; once the loading screen and the front end
         transitions are done the game module loads the game (an online challenge starts its challenge, a party
         play game loads its challenge's assets). A game that is already loaded gets its stream focus at the game's
         location (a new career profile's first load streams nothing yet), then the game load continues in
         GameLoadingState.
  \param event  The flow event.
*/
// 0x82C63748
#line 666
void StateLoading::GameLoadState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 672
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter GameLoadState\n");


            static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE))->SetFEState(BE::FEBackEnd::eFE_STATE_EXIT_FE);
            break;

        case Event_Update:
        {
#line 683
            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            FE::FrontEndManager &fe = TheFrontEndManager::Instance();
            if (!gameModule->IsGameLoaded())
            {
                if (be.GetBackEndState(mLoadingScreen)->IsScreenReady() && fe.IsMultiTransitionComplete())
                {
                    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));







                    gameModule->StartGameLoad();
                    Simulation &sim = TheSimulation::Get();
#line 699
                    if (gameBackEnd->GetGameInfo().gameMode == BE::CommonBackEnd::GM_OnlineChallenge && gameBackEnd->GetChallengeKey() != 0xFFFFFFFFFFFFFFFFull)
                    {
                        sim.GetChallengeSys().GetActivityManager().StartMainChallenge(gameBackEnd->GetChallengeKey());
                    }
#line 703
                    else if (gameBackEnd->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
                    {
                        // Party play loads the first challenge's assets with the game.
                        TheSimulation::Get().GetChallengeSys().GetAssetManager().LoadChallengeAssets(gameBackEnd->GetChallengeKey());
                    }


#line 709
                    TransitionTo(&StateLoading::GameLoadingState);
                }
            }
            else
            {
                // Loaded already: the streamer is limited to its memory budget from now on.
#line 715
                TheGameAssetManager::Get().SetMemoryLimiting(true);






#line 722
                BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
                BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
                if (gameBackEnd->GetGameInfo().gameMode != BE::CommonBackEnd::GM_SinglePlayer || !profileBackEnd->IsNewProfile())
                {
                    // Stream in around the game's location (the origin when it has none).
                    rw::math::vpu::Vector3 pos(0.0f, 0.0f, 0.0f);
                    if (rw::core::stdc::StringLength(gameBackEnd->GetGameInfo().locationName) != 0)
                    {
                        const cLocationManager &locations = TheSimulation::Get().GetLocationManager();
                        pos = locations.GetStreamerLocation(gameBackEnd->GetGameInfo().locationName).GetW();
#line 730
                        XCORE_ASSERT_MSG(!(pos.GetX() == 0.0f && pos.GetY() == 0.0f && pos.GetZ() == 0.0f), "Location name: %s", gameBackEnd->GetGameInfo().locationName);
                    }

                    TheGameAssetManager::Get().InitStreamFocus(pos, false);
                }



#line 736
                TransitionTo(&StateLoading::GameLoadingState);
            }
            break;
        }

        case Event_Exit:
#line 747
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit GameLoadState\n");
            break;
    }
#line 751
}

/**
  \brief State function that waits for the game load to finish: the game loaded and streamed in, the character
         loaded and, in party play, the challenge's assets loaded (the marquee preview does not wait). A party
         play game then spawns every player, makes the first one active and starts the challenge.
  \param event  The flow event.
*/
// 0x82C536C0
#line 755
void StateLoading::GameLoadingState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 761
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter GameLoadingState\n");
            break;

        case Event_Update:
        {
#line 771
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());

            Challenge::cChallengeAssetManager &challengeAssets = TheSimulation::Get().GetChallengeSys().GetAssetManager();

            bool worldLoaded = gameModule != NULL && gameModule->IsGameLoaded() &&
                               (!gameBackEnd->GetWorldStreamingEnabled() || TheGameAssetManager::Get().IsStreamFocusLoaded());
            bool loaded = worldLoaded && gameBackEnd->IsCharacterLoaded();

            if (gameBackEnd->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
            {
                challengeAssets.Update(kUpdateTime);




                loaded = loaded && challengeAssets.IsAssetLoadComplete(gameBackEnd->GetChallengeKey());
            }

            // The marquee preview starts without waiting.
            if (gameBackEnd->GetEnterMarqueePreviewMode())
            {


                loaded = true;
            }

            if (loaded)
            {
                if (gameBackEnd->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
                {
                    // Spawn the other players, then hand the controls to the first one.
                    const BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
                    for (int player = 1; player < players->GetNumPlayers(); ++player)
                    {

                        cMsgSetPlayer setmsg(player);
                        TheSimulation::Get().GetBroadcaster().SendMsg(setmsg);

                        cMsgSpawnPlayer spawnmsg;
                        TheSimulation::Get().GetBroadcaster().SendMsg(spawnmsg);
                    }


                    cMsgSetPlayer setmsg(0);
                    TheSimulation::Get().GetBroadcaster().SendMsg(setmsg);

                    TheSimulation::Get().GetChallengeSys().GetActivityManager().StartMainChallenge(gameBackEnd->GetChallengeKey());
                }


#line 811
                DoNextTransition();
            }
            break;
        }

        case Event_Exit:
#line 821
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit GameLoadingState\n");
            break;
    }
#line 825
}

/**
  \brief State function of a teleport load: moves the stream focus to the teleport target and, once it has
         loaded, sends the teleport before the next load runs.
  \param event  The flow event.
*/
// 0x82C53B90
#line 829
void StateLoading::TeleportLoadState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 835
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter TeleportLoadState\n");

            TheGameAssetManager::Get().MoveStreamFocus(mTeleportLocationTransform.GetW());
            break;

        case Event_Update:
#line 845
            if (TheGameAssetManager::Get().IsStreamFocusLoaded())
            {

                SendTeleportMsg(mTeleportLocationTransform, mTeleportLocationKey, mTeleportFootForward);
                mTeleportLocationKey = 0xFFFFFFFF;


                DoNextTransition();
            }
            break;

        case Event_Exit:
#line 859
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit TeleportLoadState\n");
            break;
    }
#line 863
}

/**
  \brief State function of a challenge restart: tells the challenge system to restart the challenge and waits
         for the stream focus before the next load runs.
  \param event  The flow event.
*/
// 0x82C53CF0
#line 867
void StateLoading::RestartChallengeState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 873
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter RestartChallengeState\n");

            cMsgRestartChallenge msg(0);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            break;
        }

        case Event_Update:
#line 884
            if (TheGameAssetManager::Get().IsStreamFocusLoaded())
            {


                DoNextTransition();
            }
            break;

        case Event_Exit:
#line 896
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit RestartChallengeState\n");
            break;
    }
#line 900
}

/**
  \brief State function that waits for the stream focus to load (unloads, stalled streaming, replay view)
         before the next load runs.
  \param event  The flow event.
*/
// 0x82C42D40
#line 904
void StateLoading::WaitStreamFocusState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 910
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter WaitStreamFocusState\n");
            break;

        case Event_Update:
#line 918
            if (TheGameAssetManager::Get().IsStreamFocusLoaded())
            {

                DoNextTransition();
            }
            break;

        case Event_Exit:
#line 930
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit WaitStreamFocusState\n");
            break;
    }
#line 934
}

/**
  \brief State function of a new party play challenge: loads the challenge's assets and waits for them (and the
         character) before PartyPlayLoadingState.
  \param event  The flow event.
*/
// 0x82C63B70
#line 936
void StateLoading::PartyPlayLoadState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 942
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter PartyPlayLoadState\n");


            TheSimulation::Get().GetChallengeSys().GetAssetManager().LoadChallengeAssets(static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetChallengeKey());
            break;

        case Event_Update:
        {
#line 953
            Challenge::cChallengeAssetManager &challengeAssets = TheSimulation::Get().GetChallengeSys().GetAssetManager();
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

#line 956
            const bool characterLoaded = gameBackEnd->IsCharacterLoaded();

            challengeAssets.Update(kUpdateTime);
            if (characterLoaded && challengeAssets.IsAssetLoadComplete(gameBackEnd->GetChallengeKey()))
            {

#line 963
                TransitionTo(&StateLoading::PartyPlayLoadingState);
            }
            break;
        }

        case Event_Exit:
#line 973
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit PartyPlayLoadState\n");
            break;
    }
#line 977
}

/**
  \brief State function that streams in the party play challenge's location and, once loaded, makes it the
         active location, spawns every player, makes the first one active and starts the challenge.
  \param event  The flow event.
*/
// 0x82C53E88
#line 981
void StateLoading::PartyPlayLoadingState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 987
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter PartyPlayLoadingState\n");


            const rw::math::vpu::Vector3 loc = TheSimulation::Get().GetLocationManager().GetStreamerLocation(static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().locationName).GetW();
            TheGameAssetManager::Get().MoveStreamFocus(loc);
            break;
        }

        case Event_Update:
        {
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
#line 1001
            if (!gameBackEnd->GetWorldStreamingEnabled() || TheGameAssetManager::Get().IsStreamFocusLoaded())
            {

                TheSimulation::Get().GetLocationManager().SetActiveLocation(gameBackEnd->GetGameInfo().locationName, false);

                // Spawn every player, then hand the controls to the first one.
                const BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
                for (int player = 0; player < players->GetNumPlayers(); ++player)
                {

#line 1010
                    cMsgSetPlayer setmsg(player);
                    TheSimulation::Get().GetBroadcaster().SendMsg(setmsg);

                    cMsgSpawnPlayer spawnmsg;
                    TheSimulation::Get().GetBroadcaster().SendMsg(spawnmsg);
                }

#line 1015
                cMsgSetPlayer setmsg(0);
                TheSimulation::Get().GetBroadcaster().SendMsg(setmsg);

                TheSimulation::Get().GetChallengeSys().GetActivityManager().StartMainChallenge(gameBackEnd->GetChallengeKey());

                DoNextTransition();
            }
            break;
        }

        case Event_Exit:
#line 1029
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit PartyPlayLoadingState\n");
            break;
    }
#line 1033
}

/**
  \brief State function that waits for the front end's NIS load before the next load runs.
  \param event  The flow event.
*/
// 0x82C542A8
#line 1037
void StateLoading::NISLoadingState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 1043
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter NISLoadingState\n");
            break;

        case Event_Update:
#line 1050
            if (!TheFrontEndManager::Instance().IsNISLoading())
            {

                DoNextTransition();
            }
            break;

        case Event_Exit:
#line 1063
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit NISLoadingState\n");
            break;
    }
#line 1067
}

/**
  \brief State function that waits for the transition manager's load before the next load runs.
  \param event  The flow event.
*/
// 0x82C42E28
#line 1071
void StateLoading::TransitionManagerLoadingState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 1077
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter TransitionManagerLoadingState\n");
            break;

        case Event_Update:
#line 1084
            if (TheSimulation::Get().GetTransitionManager().IsLoadingTransitionFinished() == true)
            {


                DoNextTransition();
            }
            break;

        case Event_Exit:
#line 1097
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit TransitionManagerLoadingState\n");
            break;
    }
#line 1101
}

/**
  \brief State function after the loads: a load into the world pauses the world and holds the game module's
         pre-game submit until the data system may restore its data, then the characters are prepared.
  \param event  The flow event.
*/
// 0x82C73220
#line 1105
void StateLoading::PostLoadingState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 1111
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter PostLoadingState\n");

            if (IsLoadingToWorld())
            {
                ThePauseMan::Get().Push(kPAUSE_STATE_WORLDPREPARE);
                QueryModule<GameModule>(SK8App->GetActiveModule())->SetPreGameSubmit(true);
            }
            break;

        case Event_Update:
        {
#line 1125
            if (IsLoadingToWorld())
            {
                // Wait until the data system's restore has run and the streamer may update.
                bool restored = false;
                if (ThePauseMan::Get().IsActive(kPAUSE_FLAG_DATASYSRESTORE))
                {
                    GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
                    if (gameModule->GetSimController()->IsAllowingStreamerUpdate())
                    {
                        DataSysMan &dataSys = SK8App->GetDataSysMan();

                        if (dataSys.IsRestoreAllowed())
                        {

                            gameModule->SetPreGameSubmit(false);
                            ThePauseMan::Get().Pull(kPAUSE_STATE_WORLDPREPARE);
                            restored = true;
                        }
                    }
                }



#line 1143
                if (!restored)
                    break;
            }

            TransitionTo(&StateLoading::CharacterPrepareState);
            break;
        }

        case Event_Exit:
#line 1160
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit PostLoadingState\n");
            break;
    }
#line 1164
}

/**
  \brief State function that prepares the characters of a load into the game: the census spawns the living world
         around the stream focus (as the initial spawn, with the random numbers unlocked), the challenge
         characters near it are spot tested (not after a game load), and the state waits for the living world's
         character recipes before WorldPrepareState.
  \param event  The flow event.
*/
// 0x82C6C340
#line 1168
void StateLoading::CharacterPrepareState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 1174
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CharacterPrepareState\n");

            if (IsLoadingToGame() && TheGameAssetManager::Get().IsStreamFocusValid())
            {
                rw::math::vpu::Vector3 streamFocus;











                TheGameAssetManager::Get().GetStreamFocus(streamFocus);
                Random::Unlock();
                LivingWorld::Manager &livingWorld = TheSimulation::Get().GetLivingWorldManager();
                livingWorld.GetCensusMan().SetInitialSpawn(true);

                livingWorld.ClearSpacialLookups();

                livingWorld.GetCensusMan().EvaluateCensus(streamFocus);

                livingWorld.UpdateSpacialLookups();
                livingWorld.GetCensusMan().SetInitialSpawn(false);

                if (mLoadingType != eLoadingType_GameLoad)
                {
                    TheSimulation::Get().GetChallengeSys().GetActivityManager().GetCharacterManager().SpotTestCharactersAgainstPoint(streamFocus);
                }
                Random::Lock();
            }
            break;

        case Event_Update:
#line 1209
            if (!IsLoadingToGame() || !TheLivingWorldRecipeManager::Get().IsLoadingModels())
            {


                TransitionTo(&StateLoading::WorldPrepareState);
            }
            break;

        case Event_Exit:
#line 1230
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CharacterPrepareState\n");
            break;
    }
#line 1234
}

/**
  \brief State function that gives the world kWorldPrepareTicks render ticks, then ends the load: the party play
         HUD is shown or hidden, a game load starts the in-game front end, the pause of the quick loading screen is
         pulled, the loading screen pops (a logbook replay restarts its challenge, the NIS and transition managers
         hear that the load screen is done), and the state exits (an online game first waits in
         OnlineWorldPrepareState).
  \param event  The flow event.
*/
// 0x82C63D30
#line 1238
void StateLoading::WorldPrepareState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 1244
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter WorldPrepareState\n");

            mCheckWorldPrepareTick = SK8App->GetModuleRenderTick();
            break;

        case Event_Update:
        {
#line 1253
            if (SK8App->GetModuleRenderTick() > mCheckWorldPrepareTick + kWorldPrepareTicks)
            {
                const BE::CommonBackEnd::GameMode gameMode = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode;
                if (mLoadingType == eLoadingType_GameLoad || mLoadingType == eLoadingType_StartNewPartyPlayChallenge)
                {

                    if (gameMode == BE::CommonBackEnd::GM_PartyPlay)
                    {

#line 1260
                        xcore::ConsolePrintFunction("StateLoading: HudManager Show off during party play load\n");

                        TheFrontEndManager::Instance().GetHudManager().Show(false);
                    }
                }
#line 1267
                else if (mLoadingType == eLoadingType_TransitionManager && gameMode == BE::CommonBackEnd::GM_PartyPlay)
                {
                    xcore::ConsolePrintFunction("StateLoading: HudManager Show on during party play load\n");

                    TheFrontEndManager::Instance().GetHudManager().Show(true);
                }

                // A game load starts the in-game front end; it keeps the loading screen for a new career profile (the
                // career intro follows) and for an online game (OnlineWorldPrepareState), except in the demo.
#line 1278
                if (mLoadingType == eLoadingType_GameLoad)
                {
                    if (!kbEnableDownloadableDEMO &&
                        ((static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->IsNewProfile() && gameMode == BE::CommonBackEnd::GM_SinglePlayer) ||
                         Net::IsInOnlineGame()))
                    {
                        TheFrontEndManager::Instance().StartInGame(false);
                    }
                    else
                    {
                        TheFrontEndManager::Instance().StartInGame(true);
                    }
                }

#line 1300
                if (mLoadingScreen == FE::eSk8HUDState_LoadingQuick)
                {
                    // Undo PreLoadingState's pause.
                    if (mLoadingType == eLoadingType_TransitionManager)
                        ThePauseMan::Get().Pull(kPAUSE_STATE_TRANSITIONMANAGER);
                    else
                        ThePauseMan::Get().Pull(kPAUSE_STATE_QUICKLOAD);
                }

#line 1312
                if (mLoadingType != eLoadingType_GameLoad)
                {
                    if (mLoadingType == eLoadingType_ReplayLoad)
                    {
                        // The replay keeps the screen it was loaded from.
                        xcore::ConsolePrintFunction("StateLoading: No backend pop state -- replay load\n");
                    }
                    else
                    {
                        if (mLoadingType == eLoadingType_StartNewPartyPlayChallenge)
                        {
                            xcore::ConsolePrintFunction("StateLoading: be.PopState() for start new party play challenge\n");
                            TheFrontEndManager::Instance().EnableRenderBackground(true);
                        }
                        else
                        {
                            xcore::ConsolePrintFunction("StateLoading: be.PopState()\n");
                        }

                        TheBackEndStateManager::Instance().PopState();
                    }

                    // A logbook replay restarts its challenge after the load.

#line 1336
                    Challenge::cActivityManager &activities = TheSimulation::Get().GetChallengeSys().GetActivityManager();
                    if (BE::MissionBackEndManager::GetLogbookReplayFlag() == true && activities.CanStartMainChallenge() == true)
                    {

                        activities.StartMainChallenge(static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetChallengeKey());
                    }

                    // The load screen is done: NISes waiting for it may go on.




#line 1346
                    TheSimulation::Get().GetNISManager().FEGo();


                    TheSimulation::Get().GetTransitionManager().LoadScreenComplete();


                    activities.LoadingReset();
                }
#line 1354
                else if (gameMode == BE::CommonBackEnd::GM_PartyPlay)
                {

                    xcore::ConsolePrintFunction("StateLoading: eLoadingType_GameLoad for party play\n");

                    TheFrontEndManager::Instance().EnableRenderBackground(true);
                }



#line 1365
                if (Net::IsInOnlineGame())
                {
                    // The online game shows its own screens before the HUD.
                    TransitionTo(&StateLoading::OnlineWorldPrepareState);
                    FE::FrontEndManager &fe = TheFrontEndManager::Instance();
                    fe.EnableRenderBackground(true);
                    fe.GetHudManager().Show(false);
                }
                else
                {
#line 1375
                    FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_STOP);
                    TransitionToExit();
                    mLoading = false;
                }
            }
            break;
        }

        case Event_Exit:
#line 1388
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit WorldPrepareState\n");
            break;
    }
#line 1392
}

/**
  \brief State function of the end of an online game's load: gives the world kWorldPrepareTicks more render ticks
         with the front end background off, then exits.
  \param event  The flow event.
*/
// 0x82C54358
#line 1396
void StateLoading::OnlineWorldPrepareState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 1402
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter OnlineWorldPrepareState\n");

            mCheckWorldPrepareTick = SK8App->GetModuleRenderTick();
            break;

        case Event_Update:
#line 1411
            if (SK8App->GetModuleRenderTick() > mCheckWorldPrepareTick + kWorldPrepareTicks)
            {

                TheFrontEndManager::Instance().EnableRenderBackground(false);

                FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_STOP);
#line 1421
                TransitionToExit();
                mLoading = false;
            }
            break;

        case Event_Exit:
#line 1432
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit OnlineWorldPrepareState\n");
            break;
    }
#line 1436
}

/**
  \brief State function of a create-a-skater load: loads the CaC parts database, then starts the CaC manager.
  \param event  The flow event.
*/
// 0x82C64150
#line 1440
void StateLoading::CaCLoadPartsDatabase(EventType event)
{
    BE::CACPartDB *partsDB = &TheCACPartDB::Instance();
    XCORE_ASSERT(partsDB);

    switch (event)
    {
        case Event_Enter:
#line 1449
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CaCLoadPartsDatabase\n");

            partsDB->LoadDatabase();
            break;

        case Event_Update:
#line 1458
            if (partsDB->IsLoaded())
            {
                TransitionTo(&StateLoading::CaCManagerStartup);
            }
            break;

        case Event_Exit:
#line 1470
            XCORE_ASSERT(partsDB->IsLoaded());
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CaCLoadPartsDatabase\n");
            break;
    }
#line 1475
}

/**
  \brief State function that starts the CaC manager (for the flow create-a-skater was entered from) and waits
         until it has loaded before the next load runs.
  \param event  The flow event.
*/
// 0x82C544A8
#line 1479
void StateLoading::CaCManagerStartup(EventType event)
{
    FE::CaCManager *cacManager = &TheCaCManager::Instance();
    XCORE_ASSERT(cacManager);

    switch (event)
    {
        case Event_Enter:
#line 1488
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CaCManagerStartup\n");

            if (!cacManager->IsLoaded())
            {
                StateCAC *cacstate = GetState<StateCAC>();
                XCORE_ASSERT(cacstate);

                cacManager->Startup(cacstate->GetFromFlow());
            }
            break;

        case Event_Update:
#line 1503
            if (cacManager->IsLoaded())
            {
                DoNextTransition();
            }
            break;

        case Event_Exit:
#line 1515
            XCORE_ASSERT(cacManager->IsLoaded());
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CaCManagerStartup\n");
            break;
    }
#line 1520
}

/**
  \brief State function of a create-a-skater unload: unloads the CaC parts database, then shuts the CaC
         manager down.
  \param event  The flow event.
*/
// 0x82C79BA0
#line 1524
void StateLoading::CaCUnloadPartsDatabase(EventType event)
{
    BE::CACPartDB *partsDB = &TheCACPartDB::Instance();
    XCORE_ASSERT(partsDB);

    switch (event)
    {
        case Event_Enter:
#line 1533
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CaCUnloadPartsDatabase\n");

            partsDB->UnloadDatabase();
            break;

        case Event_Update:
#line 1542
            if (partsDB->IsUnloaded())
            {
                TransitionTo(&StateLoading::CaCManagerShutdown);
            }
            break;

        case Event_Exit:
#line 1554
            XCORE_ASSERT(partsDB->IsUnloaded());
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CaCUnloadPartsDatabase\n");
            break;
    }
#line 1559
}

/**
  \brief State function that shuts the CaC manager down and waits for it, then restores the skater.
  \param event  The flow event.
*/
// 0x82C733D8
#line 1563
void StateLoading::CaCManagerShutdown(EventType event)
{
    FE::CaCManager *cacManager = &TheCaCManager::Instance();
    XCORE_ASSERT(cacManager);

    switch (event)
    {
        case Event_Enter:
#line 1572
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CaCManagerShutdown\n");

            cacManager->Shutdown();
            break;

        case Event_Update:
#line 1581
            if (!cacManager->IsShuttingDown())
            {
                TransitionTo(&StateLoading::CaCRestoreSkater);
            }
            break;

        case Event_Exit:
#line 1593
            XCORE_ASSERT(!cacManager->IsLoaded());
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CaCManagerShutdown\n");
            break;
    }
#line 1598
}

/**
  \brief State function that reloads the game's character after create-a-skater, then restores the marquee
         characters.
  \param event  The flow event.
*/
// 0x82C6C530
#line 1603
void StateLoading::CaCRestoreSkater(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 1609
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CaCRestoreSkater\n");

            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
            gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_None);
            gameBackEnd->LoadCharacter();
            break;
        }

        case Event_Update:
#line 1622
            if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->IsCharacterLoaded())
            {

                TransitionTo(&StateLoading::CaCRestoreMarquees);
            }
            break;

        case Event_Exit:
#line 1635
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CaCRestoreSkater\n");
            break;
    }
#line 1639
}

/**
  \brief State function of a create-a-skater load's first step: unloads every loaded character recipe (kept in
         mRestoreRecipes for CaCRestoreMarquees) and waits for them, then loads the CaC parts database.
  \param event  The flow event.
*/
// 0x82C64258
#line 1644
void StateLoading::CaCFlushMarquees(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 1650
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CaCFlushMarquees\n");

            XCORE_ASSERT(mRestoreRecipes.empty());
            Schema::CharacterRecipeLoader::GetLoadedRecipes(mRestoreRecipes);


            Unload(mRestoreRecipes);
            break;

        case Event_Update:
#line 1664
            if (IsUnloaded(mRestoreRecipes))
            {

                TransitionTo(&StateLoading::CaCLoadPartsDatabase);
            }
            break;

        case Event_Exit:
#line 1676
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CaCFlushMarquees\n");
            break;
    }
#line 1680
}

/**
  \brief State function that reloads the character recipes CaCFlushMarquees unloaded and waits for them before
         the next load runs.
  \param event  The flow event.
*/
// 0x82C64368
#line 1684
void StateLoading::CaCRestoreMarquees(EventType event)
{

    switch (event)
    {
        case Event_Enter:
#line 1691
            StatePrintHelper(this).Print("FLOW: StateLoading:: enter CaCRestoreMarquees\n");

            Load(mRestoreRecipes);
            break;

        case Event_Update:
#line 1701
            if (IsLoaded(mRestoreRecipes))
            {

                mRestoreRecipes.clear();
                DoNextTransition();
            }
            break;

        case Event_Exit:
#line 1715
            StatePrintHelper(this).Print("FLOW: StateLoading:: exit CaCRestoreMarquees\n");
            break;
    }
#line 1719
}

/**
  \brief Loads and registers every recipe of the map.
  \param recipes  The recipes, by key.
*/
// 0x82C42F10
#line 1723
void StateLoading::Load(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{
    for (RecipeMap::const_iterator it = recipes.begin(); it != recipes.end(); ++it)
    {

        it->second->LoadAndRegister(it->first);
    }
}

/**
  \brief Unloads every recipe of the map.
  \param recipes  The recipes, by key.
*/
// 0x82C42F88
#line 1734
void StateLoading::Unload(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{
    for (RecipeMap::const_iterator it = recipes.begin(); it != recipes.end(); ++it)
    {

        it->second->Unload(NULL);
    }
}

/**
  \brief Whether every recipe of the map has loaded.
  \param recipes  The recipes, by key.
  \return         True when all are loaded (or the map is empty).
*/
// 0x82C43000
#line 1745
bool StateLoading::IsLoaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{

    bool all = true;
    for (RecipeMap::const_iterator it = recipes.begin(); it != recipes.end(); ++it)
    {
        if (!it->second->IsLoaded())
        {
            all = false;
            break;
        }
    }

    return all;
}

/**
  \brief Whether every recipe of the map has unloaded.
  \param recipes  The recipes, by key.
  \return         True when all are unloaded (or the map is empty).
*/
// 0x82C43088
#line 1762
bool StateLoading::IsUnloaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{

    bool all = true;
    for (RecipeMap::const_iterator it = recipes.begin(); it != recipes.end(); ++it)
    {
        if (!it->second->IsUnloaded())
        {
            all = false;
            break;
        }
    }

    return all;
}

} // namespace Flow
} // namespace Sk8
