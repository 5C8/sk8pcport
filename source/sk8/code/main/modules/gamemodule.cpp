// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameModule: the in-game application module. Loads and purges the game's systems, resets and clears a game,
/// runs the simulation (Update) and presentation (Render) frames, the debug and sync error menus and the profilers.

#include "gamemodule.h"

#if defined(SK8_PC)
namespace re_pc { void PerfMark(const char *name); }  // RE_PC_PASS_TIMING (docs/perf_profile.md)
#define SK8_PERF_MARK(name) re_pc::PerfMark(name)
#else
#define SK8_PERF_MARK(name) ((void)0)
#endif

#include "ai/aipaths/aipathmanager.h"
#include "ai/aipaths/debugmenus/aipathmainmenu.h"
#include "anim/databasemanager.h"
#include "assets/gameassetmanager.h"
#include "audio/audiosystem.h"
#include "be/be.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "challenge/locationmanager.h"
#include "challenge/progressionmanager.h"
#include "EASTL/algorithm.h"
#include "debug/debuggraph.h"
#include "debug/manager.h"
#include "fe/cac/cacmanager.h"
#include "fe/fe.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgflushskaterpres.h"
#include "generated/eventsys/messages/cmsgsetmanualcamstate.h"
#include "generated/eventsys/messages/cmsgstreamerstalledprestofe.h"
#include "generated/eventsys/messages/cmsgstreamerstalledprestopres.h"
#include "ghost/ghost.h"
#include "ghost/ghostproxy.h"
#include "input/inputman.h"
#include "input/inputsk8.h"
#include "juice/skatejuiceextension.h"
#include "main/autoprofiler.h"
#include "main/bigfileman.h"
#include "main/debugmenus/gamedebugmenu.h"
#include "main/flow/flowman.h"
#include "main/ingameprofiler.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "main/sk8units.h"
#include "main/simpres/datasysman.h"
#include "main/simpres/presthreadmsgs.h"
#include "main/simpres/simthreadmsgs.h"
#include "main/simpres/streamercontroller.h"
#include "net/NetUtil.h"
#include "physics/phystypes.h"
#include "presentation/presentation.h"
#include "recipes/schemamanager.h"
#include "render/renderman.h"
#include "render/texturepackmanager.h"
#include "scene/scenemanager.h"
#include "script/luamanager.h"
#include "sim/recordedgameproxy.h"
#include "sim/sim.h"
#include "sim/simcontroller.h"
#include "ui/partyplayui.h"
#include "ui/playerui.h"
#include "ui/SessionMarker.h"
#include "ui/spectatorui.h"

#include <string.h>

namespace Sk8 {

// The singletons the game module uses.
typedef SingletonHolder<Debug::Manager, DynamicMemorySingletonTypeTraits<Debug::Manager> > TheDebugManager;
typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> > TheTexturePackManager;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > TheSchemaManager;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<FE::CaCManager, DynamicMemorySingletonTypeTraits<FE::CaCManager> > TheCaCManager;
typedef SingletonHolder<Debug::Graph, DynamicMemorySingletonTypeTraits<Debug::Graph> > TheDebugGraph;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
typedef SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> > TheSkateJuiceExtension;
typedef SingletonHolder<AttribSys, DynamicMemorySingletonTypeTraits<AttribSys> > TheAttribSys;
typedef SingletonHolder<Scene::SceneManager, DynamicMemorySingletonTypeTraits<Scene::SceneManager> > TheSceneManager;
typedef SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> > TheProcessTextureManager;
typedef SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> > TheAudioSystem;

} // namespace Sk8

namespace {

/// Controllers the debug menu takes input from when it is opened for every pad.
enum { kNumMenuControllers = 4 };

#line 87
cVarBoolRef kbEnableAutoSimProfiling("Debug", "kbEnableAutoSimProfiling", "Enable Auto Sim Profiling", false, NULL);
cVarBoolRef kbEnableAutoForcedSimProfiling("Debug", "kbEnableAutoForcedSimProfiling", "Enable Forced Auto Sim Profiling", false, NULL);
cVarBoolRef kbEnableAutoRenderProfiling("Debug", "kbEnableAutoRenderProfiling", "Enable Auto Render Profiling", false, NULL);
cVarBoolRef kbEnableAutoForcedRenderProfiling("Debug", "kbEnableAutoForcedRenderProfiling", "Enable Forced Auto Render Profiling", false, NULL);
cVarFloatRef kbAutoProfilingSimThreshold("Debug", "kbAutoProfilingSimThreshold", "Sim Auto Profiling Threshold", 0.033333335f, 0.01f, 10.0f, NULL);
cVarFloatRef kbAutoProfilingRenderThreshold("Debug", "kbAutoProfilingRenderThreshold", "Render Auto Profiling Threshold", 0.06666667f, 0.01f, 10.0f, NULL);
cVarBoolRef kbEnableXMLProfiling("Debug", "kbEnableXMLProfiling", "Enable XML Profiling", true, NULL);
cVarBoolRef kbEnableMT("Debug", "kbEnableMT", "Enable Multithreading", true, NULL);
cVarBoolRef kbProfileLoading("Debug", "kbProfileLoading", "Profile Loading", false, NULL);
cVarBoolRef kbVideoCaptureMode("Debug", "kbVideoCaptureMode", "Use Video Capture Timing", false, NULL);
cVarBoolRef kEnableReplayShortcut("Debug", "kEnableReplayShortcut", "Enable Replay Shortcut", false, NULL);
cVarIntRef kSimSampleMask("Debug", "kSimSampleMask", "Sim Sampling Mask", 3, 0, 3, NULL);

Sk8::Debug::GraphHandle gRenderHandle;     // render frame time graph channel (Render submits to it)
Sk8::Debug::GraphHandle gIdealHandle;

/**
  \brief Makes the profiler the profile toggle buttons switch on.
  \param name  The thread the profiler watches ("MainThread", "RenderThread").
  \return      An XML profiler (kbEnableXMLProfiling) or an on-screen in-game profiler.
*/
// 0x82C0F160
#line 104
Sk8::BaseProfiler *CreateProfiler(const char *name)
{
    if (kbEnableXMLProfiling)
    {
        return new (kMemCategory_Debug, "XmlProfiler", 1) Sk8::XmlProfiler(name, true, false);
    }
    return new (kMemCategory_Debug, "InGameProfiler", 1) Sk8::InGameProfiler(name);
}

/**
  \brief Makes the session marker of a new game.
  \return  None for a party play game and for the online challenges that are played on one spot (S.K.A.T.E., Own
           the Spot, Spot Race, Death Race); a SessionMarker otherwise.
*/
// 0x82BF3FF8
#line 115
Sk8::ISessionMarker *CreateSessionMarker()
{
    const Sk8::BE::CommonBackEnd::GameInfo &gameInfo = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameInfo();
    if (gameInfo.gameMode == Sk8::BE::CommonBackEnd::GM_PartyPlay)
    {


        return NULL;
    }

    if (gameInfo.gameMode == Sk8::BE::CommonBackEnd::GM_OnlineChallenge)
    {
        Attrib::Gen::challenges challenge(gameInfo.challengeKey, 0);
        XCORE_ASSERT(challenge.IsValid());


        switch (Sk8::Net::GetNetChallengeType(challenge.ChallengeType()))
        {
            case Sk8::Net::Challenge_SKATE:
            case Sk8::Net::Challenge_OwnTheSpot:
            case Sk8::Net::Challenge_SpotRace:
            case Sk8::Net::Challenge_DeathRace:
            {
                return NULL;
            }
            default:
                break;
        }
    }





    return new (kMemCategory_System, "SessionMarker", 1) Sk8::SessionMarker();
}

}
static cVarBoolRef kLoadProxyHulls("Stream", "kLoadProxyHulls", "Load Proxy HULLS", true, NULL);

namespace Sk8 {

/**
  \brief Makes the sync error menu: a title and an Ok command that resets the game.
  \param module  The game module the menu resets.
*/
// 0x82BEC5C0
#line 159
inline GameModule::SyncErrorMenu::SyncErrorMenu(GameModule *module)
    : mModule(module),
      mTitleItem("Sync Error Detected!"),
      mCommandItem(CMD_Ok, "OK", 0)
{
    addItem(&mTitleItem, -1);
    addItem(&mCommandItem, -1);
}

/**
  \brief Handles menu input; the menu cannot be closed (a pop is ignored).
  \param inputIndex  The input to read.
  \return            The menu's result, MIR_Null instead of MIR_PopMenu.
*/
// 0x82BEC668
#line 168
tMIR GameModule::SyncErrorMenu::input(int inputIndex)
{
    tMIR result = cMenu::input(inputIndex);
    if (result == MIR_PopMenu)
    {
        return MIR_Null;
    }
    return result;
}

/**
  \brief Ok resets the game for the game UI's player.
  \param item  The chosen item.
  \param arg   The item's argument (unused).
  \return      MIR_Null.
*/
// 0x82BEC6A0
#line 178
tMIR GameModule::SyncErrorMenu::onCommand(cMenuItem *item, int arg)
{
    if (item->getID() == CMD_Ok)
    {


        mModule->mGameUI->OnReset(false, mModule->mGameUI->GetPlayerIndex());
    }



    return MIR_Null;
}

/**
  \brief Makes the game module: no game, no menus; the loading and automatic profilers the console variables ask
         for.
*/
// 0x82C0B338
#line 203
GameModule::GameModule()
    : mMenuMutex(NULL, true),
      mProfiler(),
      mRenderProfiler(),
      mLoadProfiler(),
      mSimController(NULL),
      mGhostProxy(NULL),
      mRecordedGameProxy(NULL),
      mGameUI(NULL),
      mSessionMarker(NULL),
      mInputUpdate(false),
      mSentSyncCommand(true),
      mInSync(true),
      mLoadProxyWorld(false),
      mIsExiting(false),
      mAllowPreGameSubmit(false),
      mStreamerWasStalled(false),
      mLastStreamerFocusTickInfo(0),
      mLastKnownStreamerPos(0.0f, 0.0f, 0.0f),
      mDebugStringReplayBandwidth(NULL)
{
    mGameLoadState = eGameLoadState_None;
    mGameControllerIndex = 0;

    mMenuSys = NULL;
    mDebugMenu = NULL;
    mSyncMenu = NULL;


    if (kbProfileLoading)
    {
        mLoadProfiler.reset(new (kMemCategory_Debug, "XmlProfiler", 1) XmlProfiler("Loading", false, true));
    }

    if (kbEnableAutoSimProfiling)
    {
        mProfiler.reset(new (kMemCategory_Debug, "AutoProfiler", 1) AutoProfiler("AutoMainThread", kbAutoProfilingSimThreshold));
    }

    if (kbEnableAutoRenderProfiling)
    {
        mRenderProfiler.reset(new (kMemCategory_Debug, "AutoProfiler", 1) AutoProfiler("AutoRenderThread", kbAutoProfilingRenderThreshold));
    }


}

/// Destroys the game module and its profilers.
// 0x82BF9388
#line 251
GameModule::~GameModule()
{
}

/**
  \brief Loads the game's systems: mounts the load big files, makes the pause, debug, animation database and
         simulation singletons and launches autoexec.lua, makes the presentation, the menus, loads the texture packs
         and, with world streaming, the world's stream file (and for the BAM and DEMO worlds the proxy hulls).
*/
// 0x82C18898
#line 256
void GameModule::Load()
{
    // tmp: the world file's name without extension or directory.

    char tmp[256];




    mGameLoadState = eGameLoadState_None;

    SK8App->GetBigFileMan().MountBigFileGroup(BigFileMan::kMount_Group_Load);


    ThePauseMan::Instance();



    TheDebugManager::Instance();
    TheDebugManager::Get().Init();



    TheDataBaseManager::CreateInstance();


    TheSimulation::CreateInstance();


    TheSimulation::Get().Init();


    Simulation &simulation = TheSimulation::Get();
    simulation.GetChallengeSys().GameInit(TheSimulation::Get().GetLocationManager());



    simulation.GetLuaManager().Launch("autoexec.lua", 2);



    Presentation::CreateInstance(SK8App->GetDataSysMan(), &TheSimulation::Get());




    mMenuSys = new (kMemCategory_Debug, "cMenuSys", 1) cMenuSys();
    mMenuSys->setFont(Render::GfxMan->fontMan->GetDebugFont());
    mMenuSys->setBoxTexture(-1);
    mMenuSys->SetDisplayWidthHeight(Render::GfxMan->GetScreenWidth(), Render::GfxMan->GetScreenHeight());


    mDebugMenu = new (kMemCategory_Debug, "GameDebugMenu", 1) GameDebugMenu();


    mSyncMenu = new (kMemCategory_Debug, "SyncErrorMenu", 1) GameModule::SyncErrorMenu(this);



    TheTexturePackManager::Get().LoadTextures();



    TheSchemaManager::Get().DEBUG_LoadMissingModel();




    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetWorldStreamingEnabled())
    {
        // The stream file is named after the world file: drop its extension and directory.
        strcpy(tmp, static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().worldFile);

        char *extension = strrchr(tmp, '.');
        if (extension != NULL)
            *extension = 0;

        char *slash = strrchr(tmp, '\\');
        char *worldName = tmp;
        if (slash != NULL)
        {
            worldName = slash + 1;
        }
        TheGameAssetManager::Get().LoadWorldStreamFile(worldName);

        if (kLoadProxyHulls)
        {
            if (strcmp(worldName, "BAM") == 0 || strcmp(worldName, "DEMO") == 0)
            {
                mLoadProxyWorld = true;
                TheGameAssetManager::Get().LoadProxyWorldStreamFile("DIST_ProxyHulls");
            }
        }
    }
}

/**
  \brief Purges what Load made: the profilers, the menus, the world stream files, the missing model and texture
         packs (waiting until their requests are done, dispatching the presentation thread's messages), the front
         end's states, the presentation and the singletons.
*/
// 0x82C0F260
#line 352
void GameModule::Purge()
{

    mProfiler.reset();
    mRenderProfiler.reset();



    delete mSyncMenu; mSyncMenu = NULL;
    delete mDebugMenu; mDebugMenu = NULL;
    delete mMenuSys; mMenuSys = NULL;





    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetWorldStreamingEnabled())
    {
        TheGameAssetManager::Get().CompleteCollectionLoads();
        TheGameAssetManager::Get().UnloadProxyWorldStreamFile();
        TheGameAssetManager::Get().UnloadWorldStreamFile();
    }



    TheSchemaManager::Get().DEBUG_UnloadMissingModel();
    while (TheSchemaManager::Get().IsPendingRequests())
    {
        TheSchemaManager::Get().Update();
        SK8App->GetPresThreadBroadcaster().Dispatch();
    }



    TheFrontEndManager::Get().ClearStates();
    TheFrontEndManager::Instance().Shutdown();




    TheTexturePackManager::Get().UnloadTextures();
    while (TheTexturePackManager::Get().IsPendingRequests())
    {
        TheTexturePackManager::Get().Update();
        SK8App->GetPresThreadBroadcaster().Dispatch();
    }

    SK8App->GetPresThreadBroadcaster().Dispatch();


    Presentation::DestroyInstance();


    Simulation &simulation = TheSimulation::Get();
    simulation.GetChallengeSys().GameDeInit();


    TheSimulation::Get().Purge();

    TheSimulation::DestroyInstance();

    TheDataBaseManager::DestroyInstance();



    TheDebugManager::Get().Purge();


    ThePauseMan::DestroyInstance();






    mLoadProxyWorld = false;
}

/// The module got the focus: nothing to do.
// 0x82BEC790
#line 430
void GameModule::GainFocus()
{
}

/**
  \brief Starts a game: sets the game's location, finds the local player (in a network game the human player whose
         peer is the local user, otherwise player 0; -1 for a spectator), makes the session marker (newGame), the
         ghost and recorded game proxies and the game UI (spectator, party play or player UI), resets it and the
         simulation controller and flushes the skater presentation.
  \param newGame  A new game rather than a restart of the current one.
*/
// 0x82BFE628
#line 439
void GameModule::ResetGame(bool newGame)
{
    XCORE_SPAM("ResetGame: newgame = %s\n", newGame ? "true" : "false");

    mSentSyncCommand = true;
    mInSync = true;

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    const BE::CommonBackEnd::GameInfo &gameInfo = gameBackEnd->GetGameInfo();

    Simulation &simulation = TheSimulation::Get();


    cLocationManager &locationManager = simulation.GetLocationManager();
    locationManager.SetActiveLocation(gameInfo.locationName, false);

    int localPlayerIndex = 0;

    if (gameInfo.isNetworkGame && !gameInfo.playbackGame)
    {
        localPlayerIndex = -1;
        for (int i = 0; i < 6; ++i)
        {
            if (playersBackEnd->GetPlayerType(i) == BE::PT_Human && playersBackEnd->GetPlayerPeerID(i) == Net::GetLocalPeerID())
            {
                localPlayerIndex = i;
                break;
            }
        }
    }

    if (newGame)
    {
        delete mSessionMarker; mSessionMarker = NULL;


        mSessionMarker = CreateSessionMarker();
    }

    ICommandProxy *commandProxy = mSimController;

    delete mGhostProxy; mGhostProxy = NULL;
    if (localPlayerIndex >= 0 && gameBackEnd->GetGhostSystemEnabled())
    {
        mGhostProxy = new GhostProxy(mSimController, localPlayerIndex);
        commandProxy = mGhostProxy;

        TheSimulation::Get().GetSkaterManager().SetLocalIndex(kGhostPlayerIndex);
    }
    else
    {
        TheSimulation::Get().GetSkaterManager().SetLocalIndex(localPlayerIndex);
    }

    delete mRecordedGameProxy; mRecordedGameProxy = NULL;
    if (gameInfo.recordedGameFile[0] != '\0')
    {
        const RecordedGameProxy::Mode mode = gameInfo.playbackGame ? RecordedGameProxy::Mode_Play : RecordedGameProxy::Mode_Record;
        mRecordedGameProxy = new (kMemCategory_System, "RecordedGameProxy", 1) RecordedGameProxy(gameInfo.recordedGameFile, mode, commandProxy);
        commandProxy = mRecordedGameProxy;
    }

    const int playerIndex = (mGameUI != NULL && !newGame) ? mGameUI->GetPlayerIndex() : 0;


    delete mGameUI; mGameUI = NULL;
    if (localPlayerIndex >= 0)
    {
        if (gameInfo.gameMode == BE::CommonBackEnd::GM_PartyPlay)
        {
            mGameUI = new (kMemCategory_System, "PartyPlayUI", 1) PartyPlayUI(commandProxy, &TheSimulation::Get().GetLocationManager());
        }
        else
        {
            const int controllerIndex = playersBackEnd->GetPlayerControllerIndex(localPlayerIndex);
            mGameUI = new (kMemCategory_System, "PlayerUI", 1) PlayerUI(localPlayerIndex, controllerIndex, commandProxy, &TheSimulation::Get().GetLocationManager(), mSessionMarker);
        }
    }
    else
    {
        const int controllerIndex = eastl::max_alt(TheFrontEndManager::Get().GetControllerManager().GetLockedControllerPort(), 0);
        mGameUI = new (kMemCategory_System, "PlayerUI", 1) SpectatorUI(controllerIndex, -1);


        delete mSessionMarker; mSessionMarker = NULL;
    }

    mGameUI->OnReset(newGame, playerIndex);

    mSimController->Reset();


    TheFrontEndManager::Instance();


    cMsgFlushSkaterPres smsg(false);

    SK8App->GetPresThreadBroadcaster().SendMsg(smsg);


    if (newGame)
    {
        Presentation::Get()->GetDataSys().ResetSystem();
    }

    mGameLoadState = eGameLoadState_In_Game;
}

/**
  \brief Turns the local player of an online game into a spectator: the game UI becomes a spectator UI on the same
         controller, watching the same player, and the session marker goes.
*/
// 0x82BEC798
#line 550
void GameModule::EnterSpectatorMode()
{
    XCORE_ASSERT(mGameUI != NULL);
    if (mGameUI != NULL && Net::IsLocalPlayerParticipant())
    {
        const int playerIndex = mGameUI->GetPlayerIndex();
        const int controllerIndex = mGameUI->GetControllerIndex();
        delete mGameUI; mGameUI = NULL;
        mGameUI = new (kMemCategory_System, "PlayerUI", 1) SpectatorUI(controllerIndex, playerIndex);


        delete mSessionMarker; mSessionMarker = NULL;
    }
}

/**
  \brief Ends the game: drops the ghost proxy, the game UI and the session marker, resets the simulation controller,
         flushes the skater presentation and resets the data system.
*/
// 0x82BFEE38
#line 567
void GameModule::ClearGame()
{
    delete mGhostProxy; mGhostProxy = NULL;
    delete mGameUI; mGameUI = NULL;
    delete mSessionMarker; mSessionMarker = NULL;

    mSimController->Reset();

    cMsgFlushSkaterPres smsg(false);
    SK8App->GetPresThreadBroadcaster().SendMsg(smsg);


    Presentation::Get()->GetDataSys().ResetSystem();


    mGameLoadState = eGameLoadState_Cleared;
}

/**
  \brief Asks the module to let go of the focus: the first call starts the exit and refuses.
  \return  True once the module is exiting.
*/
// 0x82BEC8F8
#line 587
bool GameModule::LoseFocus()
{



    if (!mIsExiting)
    {
        mIsExiting = true;
        return false;
    }

    return true;
}

/**
  \brief Opens a menu in the menu system (unless one is open already) and activates it.
  \param menu     The menu to open.
  \param inputID  The controller the menu reads, -1 for every controller.
*/
// 0x82BEC930
#line 602
void GameModule::ActivateMenu(cMenu *menu, int inputID)
{
    EA::Thread::AutoMutex lock(mMenuMutex);

    if (inputID == -1)
    {
        mMenuSys->clearInputs();
        for (int i = 0; i < kNumMenuControllers; ++i)
        {
            mMenuSys->addInput(SK8App->GetSimInput(i));
        }
    }
    else
    {
        mMenuSys->setInput(SK8App->GetSimInput(inputID));
    }

    if (mMenuSys->getActiveMenu() == NULL)
    {
        mMenuSys->pushMenu(menu);
    }
    mMenuSys->activate(1);

}

/// Draws the menu system when a menu is active.
// 0x82BECAB0
#line 627
void GameModule::RenderMenuSys()
{
    EA::Thread::AutoMutex lock(mMenuMutex);

    if (mMenuSys != NULL && mMenuSys->isActive())
    {
        mMenuSys->render();
    }
}

/**
  \brief Decides whether the module updates this frame.
  \param bAppUpdate  The application updates this frame (there is new input).
  \return            The application update, or a simulation controller of a running game that needs one.
*/
// 0x82BECB40
#line 640
bool GameModule::PreUpdate(bool bAppUpdate)
{
    mInputUpdate = bAppUpdate;
    if (mSimController != NULL && mGameLoadState == eGameLoadState_In_Game)
    {
        return bAppUpdate || mSimController->NeedsUpdate();
    }


    return bAppUpdate;

}

/**
  \brief Lets the simulation be submitted before the game is loaded (Update submits the game UI's frames).
  \param bAllowPreGameSubmit  Allow the submit.
*/
// 0x82BECBD8
#line 653
void GameModule::SetPreGameSubmit(bool bAllowPreGameSubmit)
{
    mAllowPreGameSubmit = bAllowPreGameSubmit;
}

/**
  \brief The simulation frame: enters the marquee preview's manual camera, dispatches the simulation thread's
         messages, updates the debug graph, progression, game load and input (with new input), the game, then
         updates the simulation as the front end state asks (submitting the frame to the data system), the
         attribute system and the profiler's sampling.
*/
// 0x82C17688
#line 672
void GameModule::Update()
{
    PROFILE_FUNCTION();

    SimulationFlags updateFlags = FLAG_Invalid;
#line 724
    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetEnterMarqueePreviewMode() && !ThePauseMan::Get().IsPaused(kPAUSE_FLAG_ALL))
    {
        ThePauseMan::Get().Push(kPAUSE_STATE_MANUALCAM);

        const rw::math::vpu::Vector3 position(0.0f, 3.0f, 4.0f);
        Presentation::Get()->GetCameraPresentation().SetManualCameraData(position, rw::math::vpu::Vector3(0.0f, -0.4f, -0.9f), 66.67f);
    }



    SK8App->GetSimThreadBroadcaster().Dispatch();



    TheDebugGraph::Get().Update();






    if (mInputUpdate)
    {

        TheProgressionManager::Get().Update();



        TheSkateJuiceExtension::Get().IncrInGameCount();




        UpdateGameLoad();


        DoInputUpdate();


        if (!mMenuSys->isActive())
        {
            // The front end runs at 16 ms a frame.
            TheFrontEndManager::Instance()
                .Update(16);
        }
    }


    DoGameUpdate();

    if (mAllowPreGameSubmit)
    {
        XCORE_ASSERT(mGameUI != NULL);
        const SimulationFlags submitFlags = mGameUI->GetSubmitFlags();
        updateFlags = mSimController->Update(submitFlags);
        if ((submitFlags & updateFlags) != 0)
        {

            SK8App->GetDataSysMan().SubmitFrame();
        }

    }
    else
    {

        const BE::FEBackEnd::eFE_STATE feState = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE))->GetFEState();
        switch (feState)
        {
            case BE::FEBackEnd::eFE_STATE_IN_GAME:
                if (TheCaCManager::Get().IsActive())
                {
                    XCORE_ASSERT(TheSimulation::Get().IsInitialized());

                    TheSimulation::Get().PreUpdate();

                    if (mInputUpdate)
                    {
                        SK8App->GetDataSysMan().SubmitFrame();
                    }

                }

                else if (mGameLoadState == eGameLoadState_In_Game && mInSync)
                {
                    XCORE_ASSERT(mGameUI != NULL);
                    const SimulationFlags submitFlags = mGameUI->GetSubmitFlags();

                    updateFlags = mSimController->Update(submitFlags);

                    if ((submitFlags & updateFlags) != 0)
                    {

                        // Submit the frame and show the replay bandwidth it costs (bytes a frame at kUpdateHz).

                        SK8App->GetDataSysMan().SubmitFrame();



                        const int bytesPerSecond = SK8App->GetDataSysMan().GetDataMan().GetLastFrameSize() * kUpdateHz;
                        mDebugStringReplayBandwidth.SetValue(bytesPerSecond / 1024.0f, 1, "KB/s");
                    }

                }
                else if (mGameLoadState == eGameLoadState_Cleared)
                {
                    TheSimulation::Get().PostUpdate(FLAG_Invalid);
                }
                break;

            case BE::FEBackEnd::eFE_STATE_IN_FE:
                break;

            default:
                XCORE_ASSERT(TheSimulation::Get().IsInitialized());

                TheSimulation::Get().PreUpdate();
                break;
        }
    }









    {
        PROFILE_SCOPE(AttribSys);
        TheAttribSys::Get().Update();
    }

    // The profiler samples the frames whose updated parts are the ones kSimSampleMask asks for.

    if (mProfiler)
    {
        mProfiler->SetSampling(updateFlags == kSimSampleMask);
    }


}

/**
  \brief The game's input and sync step: the network takes the controller's input, the session marker and game UI
         update (the game UI may pause), and the simulation controller generates the sync command when the
         simulation runs, or (without new input) when the network has to catch up or the last command was not sent.
*/
// 0x82C035B8
#line 867
void GameModule::DoGameUpdate()
{
    PROFILE_FUNCTION();

    Input::InputSK8 *input = SK8App->GetSimInput(mGameControllerIndex);


    if (IsGameLoaded() && mSimController != NULL && mSimController->GetNetwork() != NULL)
    {
        INetwork *network = mSimController->GetNetwork();
        if (mInputUpdate)
        {
            network->Input(input);


            if (mSessionMarker != NULL)
            {
                mSessionMarker->Update();
            }

            StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
            const bool canPause = !IsDebugMenuActive() && stateManager.CheckForPauseState() && !stateManager.IsPopupActive();


            const bool simPaused = ThePauseMan::Get().IsPaused(kPAUSE_FLAG_SIM);
            if (mGameUI != NULL)
            {
                mGameUI->Update(!simPaused && mSentSyncCommand, canPause);
                mGameControllerIndex = mGameUI->GetControllerIndex();
            }


            if (!simPaused)
            {
                mSentSyncCommand = mSimController->GenerateSyncCommand();
            }
        }
        else if (!mSentSyncCommand || network->ShouldCatchup())
        {

            mSentSyncCommand = mSimController->GenerateSyncCommand();
        }
    }

}

/// Opens the debug menu for every controller.
// 0x82BECBE8
#line 916
void GameModule::LoadDebugMenu()
{
    ActivateMenu(mDebugMenu, -1);
}

/**
  \brief The input step: opens or closes the sync error menu when the network's sync state changes, feeds an open
         menu, or reads the shortcuts: the replay shortcut (left shoulder + B) toggles the manual camera (and in game
         opens the replay HUD), the menu button opens the debug menu (or the AI path menu), the profile toggle
         switches the profiler, which then takes the input. The second controller's input is used when it is
         connected.
*/
// 0x82C0F8D8
#line 924
void GameModule::DoInputUpdate()
{
    PROFILE_FUNCTION();



    mMenuMutex.Lock();

    Input::InputSK8 *input = SK8App->GetSimInput(mGameControllerIndex);



    if (mSimController != NULL && mSimController->GetNetwork() != NULL)
    {
        const bool inSync = mSimController->GetNetwork()->IsInSync();
        if (inSync != mInSync)
        {

            if (!inSync)
            {
                ActivateMenu(mSyncMenu, 0);
            }
            else
            {
                mMenuSys->popAll();
                mMenuSys->activate(0);
            }
        }








        mInSync = inSync;
    }



    if (mMenuSys->isActive())
    {
        mMenuSys->input();
    }
    else
    {




        Input::InputSK8 *secondInput = SK8App->GetSimInput(1);


        if (kEnableReplayShortcut && mMenuSys->getActiveMenu() == NULL && ((input->getTopLeftShoulderHeldValue() > 0.5f && input->getRightFaceButtonPressedValue() != 0.0f) || (secondInput != NULL && secondInput->getTopLeftShoulderHeldValue() > 0.5f && secondInput->getRightFaceButtonPressedValue() != 0.0f)))
        {

            Presentation *presentation = Presentation::Get();
            XCORE_ASSERT(presentation);

            const ManualCamState camState = presentation->GetManualCamState();

            if (camState == MCS_On)
            {
                cMsgSetManualCamState msg(MCS_Off);




                presentation->GetBroadcaster().SendMsg(msg);
            }
            else if (camState == MCS_Off)
            {
                cMsgSetManualCamState msg(MCS_On);






                presentation->GetBroadcaster().SendMsg(msg);






                // In game the replay HUD comes up on the replay buffer.
                if (static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE))->GetFEState() == BE::FEBackEnd::eFE_STATE_IN_GAME)
                {
                    TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_Replay);
                    static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay))
                        ->SetReplayBar(BackEndState_Replay::eReplayType_REPLAY_BUFFER);
                }
            }
        }






        if (input->getMenuDisplayState())
        {
            if (!TheFrontEndManager::Instance().IsFERendering())
            {
                ActivateMenu(mDebugMenu, -1);
            }
            else
            {
                if (mMenuSys->getActiveMenu() != NULL)
                {
                    // Over the front end the last menu comes back where it was left.

                    mMenuSys->reactivateUnpoppedMenu();
                }




                if (mMenuSys->getActiveMenu() == NULL && AIPath::PathManager::IsAiPathMenuShortcutSequenceSet(input))
                {
                    mMenuSys->popAll();

                    ActivateMenu(AIPath::AIPathMainMenu::GetNewestInstance(), 0);
                }
            }
        }


        // The profiler reads the second controller when one is connected.
        Input::InputSK8 *debugInput = SK8App->GetSimInput(1);
        if (debugInput->IsActive()) input = debugInput;

        if (input->getProfileToggleState())
        {
            if (mProfiler)
            {
                mProfiler.reset();
            }
            else
            {
                mProfiler.reset(CreateProfiler("MainThread"));
            }
        }

        if (mProfiler)
        {
            mProfiler->Input(input);
        }
    }


    mMenuMutex.Unlock();
}

/**
  \brief The presentation frame: stops the post effects while exiting; otherwise dispatches the presentation
         thread's messages, feeds the presentation the input, steps and restores the data system's frame, updates
         the streamer, textures, arenas, stall screen, presentation, render profiler, scene, audio and renders.
  \param dT  The frame time (1/30 s in video capture mode).
  \return    True.
*/
// 0x82C0FF88
#line 1080
bool GameModule::Render(float dT)
{
    PROFILE_FUNCTION();
    SK8_PERF_MARK("pres: messages, input, scene begin");

    if (mIsExiting)
    {
        Render::RenderMan::Get()->GetPostFX().StopAllPostEffects();
        return true;
    }



    if (kbVideoCaptureMode)
    {
        // Video capture records at 30 frames a second whatever the frame took.












        dT = 1.0f / 30.0f;
    }



    SK8App->GetPresThreadBroadcaster().Dispatch();

    const bool debugMenuActive = IsDebugMenuActive();

    // The presentation takes input only on a frame with new input, and not while the debug menu has it.


    const bool presInput = SK8App->LastInput(Input::kINPUT_PRES) && !debugMenuActive;
    if (presInput)
    {


        Input::InputSK8 *input = SK8App->GetPresInput(mGameControllerIndex);


        Input::InputSK8 *secondInput = SK8App->GetPresInput(1);
        Presentation::Get()->Input(input, secondInput->IsActive() ? secondInput : NULL);
    }






    TheSceneManager::Get().UpdateFrameBegin(dT);



    SK8_PERF_MARK("pres: data system restore");
    if (mGameLoadState == eGameLoadState_In_Game && SK8App->GetDataSysMan().IsRestoreAllowed())
    {
        // The data system restores the frame unless the restore is paused (it always does in create a character).

        bool restoreFrame = false;

        if ((TheCaCManager::IsValid() && TheCaCManager::Get().IsActive()) || !ThePauseMan::Get().IsPaused(kPAUSE_FLAG_DATASYSRESTORE))



        {
            restoreFrame = true;
        }

        if (restoreFrame)
        {

            SK8App->GetDataSysMan().StepTime(dT);


            SK8App->GetDataSysMan().RestoreFrame();
        }
    }


    SK8_PERF_MARK("pres: streamer, textures, arenas");
    Presentation::Get()->GetDataSys().GetStreamerController()->UpdateStreamer();

    TheProcessTextureManager::Get().Update();
    TheGameAssetManager::Get().UpdateArenaRelease();

    DoLoadScreenOnStreamerStalled();


    SK8_PERF_MARK("pres: presentation update");
    Presentation::Get()->Update(dT);



    if (presInput)
    {
        Input::InputSK8 *input = SK8App->GetPresInput(mGameControllerIndex);
        Input::InputSK8 *debugInput = SK8App->GetPresInput(1);
        if (debugInput->IsActive()) input = debugInput;
        if (input->getProfileRenderToggleState())
        {
            if (mRenderProfiler)
            {
                mRenderProfiler.reset();
            }
            else
            {
                mRenderProfiler.reset(CreateProfiler("RenderThread"));
            }
        }

        if (mRenderProfiler)
            mRenderProfiler->Input(input);
    }
    if (mRenderProfiler)
        mRenderProfiler->SetSampling(presInput);



    SK8_PERF_MARK("pres: scene end");
    TheSceneManager::Get().UpdateFrameEnd();


    SK8_PERF_MARK("pres: audio update");
    TheAudioSystem::Get().Update(dT);



    Render::RenderMan::Get()->Render(dT);

    // The render time graph: the average frame time (ms) over the frames of each update tick.
    static float sTime = 0.0f;
    static float sFrames = 0.0f;


    sTime += dT; sFrames += 1.0f;
    if (sTime > kUpdateTime)
    {
        gRenderHandle.Submit(sTime / sFrames * 1000.0f);
        sFrames = 0.0f; sTime = 0.0f;
    }


    return true;
}

/// The main thread's profiler (the profile toggle's or the automatic one).
// 0x82BF4208
#line 1229
Profile::Analyzer *GameModule::GetAnalyzer()
{
    return mProfiler.get();
}

/// The render thread's profiler.
// 0x82BF4218
#line 1240
Profile::Analyzer *GameModule::GetRenderAnalyzer()
{
    return mRenderProfiler.get();
}

/// The loading profiler (kbProfileLoading).
// 0x82BF4228
#line 1251
Profile::Analyzer *GameModule::GetLoadingAnalyzer()
{
    return mLoadProfiler.get();
}

/// Makes the automatic main thread profiler write a profile now (kbEnableAutoForcedSimProfiling).
// 0x82BECBF8
#line 1260
void GameModule::ForceAnalyze()
{

    if (kbEnableAutoForcedSimProfiling)
    {
        Profile::Analyzer *analyzer = GetAnalyzer();

        if (analyzer != NULL)
        {
            static_cast<AutoProfiler *>(analyzer)->RequestProfile();
        }
    }

}

/// Makes the automatic render thread profiler write a profile now (kbEnableAutoForcedRenderProfiling).
// 0x82BECC68
#line 1275
void GameModule::ForceRenderAnalyze()
{

    if (kbEnableAutoForcedRenderProfiling)
    {
        Profile::Analyzer *analyzer = GetRenderAnalyzer();

        if (analyzer != NULL)
        {
            static_cast<AutoProfiler *>(analyzer)->RequestProfile();
        }
    }

}

/// Whether the module runs on its own thread (kbEnableMT).
// 0x82BECCD8
#line 1293
bool GameModule::IsThreadSafe() const
{
    return kbEnableMT;
}
} // namespace Sk8
static cVarIntRef kHighLoadTicksBeforeStall("Systems_GameModule", "kHighLoadTicksBeforeStall", "High Load Ticks Before Stall", 1, 0, 100, NULL);
static cVarFloatRef kDeltaStreamerPosForALLHighLODs("Systems_GameModule", "kDeltaStreamerPosForALLHighLODs", "Delta Streamer Pos For ALL High LODs", 30.0f, 0.0f, 1000.0f, NULL);

namespace Sk8 {

/**
  \brief Hides the game behind the load screen while the world streamer falls behind. In a replay, unless the
         loading state runs: after a jump of the streamer focus further than kDeltaStreamerPosForALLHighLODs (or
         while stalled already) the streamer stalls while the high LOD loads take more than
         kHighLoadTicksBeforeStall ticks; it also stalls while its focus has not been updated since the jump. A
         change of the stall is sent to the front end and the presentation thread; rendering stops while stalled.
*/
// 0x82BFEFB8
#line 1301
void GameModule::DoLoadScreenOnStreamerStalled()
{
    cGameAssetManager &assetManager = TheGameAssetManager::Get();
    rw::math::vpu::Vector3 deststreamerpos(0.0f, 0.0f, 0.0f);
    if (assetManager.IsStreamFocusValid())
    {
        assetManager.GetStreamFocus(deststreamerpos);
    }
    bool renderingEnabled = true;

    if (Presentation::Get()->IsInReplay())
    {

        if (!SK8App->GetFlowMan().IsActive(Flow::STATE_Loading))
        {


            const tStreamFocusInfo::tFocusStatus::tFocusTickInfo focusinfo = assetManager.GetStreamFocusLoadInfo();

            // A focus jump: remember the update tick the focus has to get past.
            const bool focusJumped = mStreamerWasStalled || (rw::math::vpu::MagnitudeSquared(deststreamerpos - mLastKnownStreamerPos) - kDeltaStreamerPosForALLHighLODs * kDeltaStreamerPosForALLHighLODs).GetFloat() > 0.0f;

            if (focusJumped && !mStreamerWasStalled)
            {
                mLastStreamerFocusTickInfo = focusinfo.mLastUpdateTick;
            }





            const bool stalled = (focusJumped && focusinfo.mLoadAllHighTicks > static_cast<unsigned int>(static_cast<int>(kHighLoadTicksBeforeStall))) || focusinfo.mLastUpdateTick == mLastStreamerFocusTickInfo;
            if (stalled)
                renderingEnabled = false;

            if (stalled != mStreamerWasStalled)
            {






















                mStreamerWasStalled = stalled; cMsgStreamerStalledPresToFE msg(stalled);
                TheFrontEndManager::Instance().GetBroadcaster().SendMsg(msg);




                cMsgStreamerStalledPresToPres presMsg(stalled); SK8App->GetPresThreadBroadcaster().SendMsg(presMsg);
            }



        }
        else if (mStreamerWasStalled)
        {
            // While loading the stall is over.



            mStreamerWasStalled = false; cMsgStreamerStalledPresToFE msg(false);
            TheFrontEndManager::Instance().GetBroadcaster().SendMsg(msg);



            cMsgStreamerStalledPresToPres presMsg(false); SK8App->GetPresThreadBroadcaster().SendMsg(presMsg);
        }



    }
    else if (mStreamerWasStalled)
    {
        // Outside replays the streamer is never stalled.


        mStreamerWasStalled = false; cMsgStreamerStalledPresToFE msg(false);
        TheFrontEndManager::Instance().GetBroadcaster().SendMsg(msg);



        cMsgStreamerStalledPresToPres presMsg(false); SK8App->GetPresThreadBroadcaster().SendMsg(presMsg);
    }




    mLastKnownStreamerPos = deststreamerpos;





    Render::RenderMan::Get()->SetRenderingEnabled(renderingEnabled);

}

/// Whether a debug menu is open and active.
// 0x82BECCF8
#line 1417
bool GameModule::IsDebugMenuActive() const
{

    EA::Thread::AutoMutex lock(const_cast<EA::Thread::Mutex &>(mMenuMutex));    // a const query of the mutex-guarded menus
    return mMenuSys->getActiveMenu() != NULL && mMenuSys->isActive();



}

} // namespace Sk8
