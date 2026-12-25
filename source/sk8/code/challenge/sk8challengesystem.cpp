// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::Sk8ChallengeSystem: creates the game's challenge managers, initializes and
/// updates them, and keeps the challenge state saved with the session marker.
/// Update's profile scopes pass __LINE__: they sit on the shipped lines (#line directive).

#include "sk8challengesystem.h"

#include "locationmanager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_ownthespotmission.h"
#include "be/missions/be_photomission.h"
#include "be/missions/be_promission.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/challenge_messagehandlers.h"
#include "generated/attribsys/classes/challenge_states.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgmarkerreset.h"
#include "generated/eventsys/messages/cmsgsetmarker.h"
#include "generated/eventsys/messages/cmsgusemarker.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/chasemanager.h"
#include "main/skater_attribsys.h"
#include "scaffold/profiling/Profile.h"
#include "sim/sim.h"
#if defined(SK8_PC)
#include "scaffold/attrib/attribsysutils.h"
#include "challenge/stategraph/messagehandler.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "generated/eventsys/messages/cmsgspawnplayer.h"
#include "generated/eventsys/messages/cmsgunspawnplayer.h"
#include "sim/transitionmanager.h"
#include "sk8pc/log.h"
#include <stdlib.h>
#include <string.h>
#endif

namespace Sk8 {
namespace Challenge {

/// The template of each challenge type, indexed by eChallengeTypes: its icons (no path, hero and
/// anti-hero path), title and description string IDs, the modes it can be played in and its kind
/// (.data 0x8445E770, 31 entries checked against the binary). No PDB line; defined here because its strings sit
/// between challengesignupmanager.cpp's and this file's literals in the binary's .rdata (bulk9).
sChallengeTemplates gChallengeTemplate[31] = {
    { eChallengeTypes_Tutorial, "nopath_tutorial", "regs_tutorial", "slappys_tutorial", "ID_MISSION_TEMPLATE_TUTORIAL_TITLE", "ID_MISSION_TEMPLATE_TUTORIAL_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_PointContest, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_POINT_CONTEST_TITLE", "ID_MISSION_TEMPLATE_POINT_CONTEST_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Trick },
    { eChallengeTypes_Demo, "chal_demo", NULL, NULL, "ID_MISSION_TEMPLATE_DEMO_TITLE", "ID_MISSION_TEMPLATE_DEMO_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_Risk, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_RISK_TITLE", "ID_MISSION_TEMPLATE_RISK_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_SKATE, "nopath_skate", "regs_skate", "slappys_skate", "ID_MISSION_TEMPLATE_SKATE_TITLE", "ID_MISSION_TEMPLATE_SKATE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Trick },
    { eChallengeTypes_SKATE_Multi, "chal_skate", "regs_skate", "slappys_skate", "ID_MISSION_TEMPLATE_SKATE_TITLE", "ID_MISSION_TEMPLATE_SKATE_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Trick },
    { eChallengeTypes_Photo, "nopath_photo", "regs_photo", "slappys_photo", "ID_MISSION_TEMPLATE_PHOTO_TITLE", "ID_MISSION_TEMPLATE_PHOTO_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_Film, "regs_film", "regs_film", "slappys_film", "ID_MISSION_TEMPLATE_FILM_TITLE", "ID_MISSION_TEMPLATE_FILM_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_BestTrick, "nopath_besttrick", "regs_besttrick", "slappys_besttrick", "ID_MISSION_TEMPLATE_BEST_TRICK_TITLE", "ID_MISSION_TEMPLATE_BEST_TRICK_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Trick },
    { eChallengeTypes_OwnTheSpot, "chal_spot", "chal_spot", "chal_spot", "ID_MISSION_TEMPLATE_OWN_THE_SPOT_TITLE", "ID_MISSION_TEMPLATE_OWN_THE_SPOT_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Trick },
    { eChallengeTypes_Slalom, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_SLALOM_TITLE", "ID_MISSION_TEMPLATE_SLALOM_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Race },
    { eChallengeTypes_Slide, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_SLIDE_TITLE", "ID_MISSION_TEMPLATE_SLIDE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Race },
    { eChallengeTypes_Lap, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_LAP_TITLE", "ID_MISSION_TEMPLATE_LAP_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Race },
    { eChallengeTypes_Gate, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_GATE_TITLE", "ID_MISSION_TEMPLATE_GATE_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Race },
    { eChallengeTypes_Favour, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_FAVOUR_TITLE", "ID_MISSION_TEMPLATE_FAVOUR_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_Jam, "nopath_jam", "regs_jam", "slappys_jam", "ID_MISSION_TEMPLATE_JAM_TITLE", "ID_MISSION_TEMPLATE_JAM_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Trick },
    { eChallengeTypes_Crash, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_CRASH_TITLE", "ID_MISSION_TEMPLATE_CRASH_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_Security, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_SECURITY_TITLE", "ID_MISSION_TEMPLATE_SECURITY_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_Point2PointRace, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_POINT_2_POINT_TITLE", "ID_MISSION_TEMPLATE_POINT_2_POINT_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Race },
    { eChallengeTypes_DeathRace, "nopath_deathrace", "regs_deathrace", "slappys_deathrace", "ID_MISSION_TEMPLATE_DEATH_RACE_TITLE", "ID_MISSION_TEMPLATE_DEATH_RACE_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Race },
    { eChallengeTypes_SpotRace, "nopath_spotrace", "regs_spotrace", "slappys_spotrace", "ID_MISSION_TEMPLATE_SPOT_RACE_TITLE", "ID_MISSION_TEMPLATE_SPOT_RACE_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Race },
    { eChallengeTypes_LastManStanding, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_LAST_MAN_STANDING_TITLE", "ID_MISSION_TEMPLATE_LAST_MAN_STANDING_DESCRIPTION", eChallengeInfo_SinglePlayer_Online, eChallengeInfo_Trick_Race },
    { eChallengeTypes_OnlineFreeSkate, "unknown", NULL, NULL, "ID_MISSION_TEMPLATE_ONLINE_FREESKATE_TITLE", "ID_MISSION_TEMPLATE_ONLINE_FREESKATE_DESCRIPTION", eChallengeInfo_Online, eChallengeInfo_None },
    { eChallengeTypes_Follow, "nopath_follow", "regs_follow", "slappys_follow", "ID_MISSION_TEMPLATE_FOLLOW_TITLE", "ID_MISSION_TEMPLATE_FOLLOW_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Race },
    { eChallengeTypes_TrainStation, "train", NULL, NULL, "ID_MISSION_TEMPLATE_TRAIN_STATION_TITLE", "ID_MISSION_TEMPLATE_ONLINE_FREESKATE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_SkateShop, "shop_slappys", NULL, NULL, "ID_MISSION_TEMPLATE_SKATE_SHOP_TITLE", "ID_MISSION_TEMPLATE_ONLINE_FREESKATE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_MegaRamp, "chal_xgames", NULL, NULL, "ID_MISSION_TEMPLATE_MEGARAMP_TITLE", "ID_MISSION_TEMPLATE_MEGARAMP_FREESKATE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Trick },
    { eChallengeTypes_StreetSkating, "chal_xgames", NULL, NULL, "ID_MISSION_TEMPLATE_STREETSKATING_TITLE", "ID_MISSION_TEMPLATE_STREETSKATING_FREESKATE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Trick },
    { eChallengeTypes_Pro, "nopath_pro", "regs_pro", "slappys_pro", "ID_MISSION_TEMPLATE_PRO_TITLE", "ID_MISSION_TEMPLATE_PRO_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_Trick },
    { eChallengeTypes_Teleporter, "teleporter", NULL, NULL, "ID_MISSION_TEMPLATE_TELEPORTER_TITLE", "ID_MISSION_TEMPLATE_ONLINE_FREESKATE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None },
    { eChallengeTypes_Goto, "goto", NULL, NULL, "ID_MISSION_TEMPLATE_GOTO_TITLE", "ID_MISSION_TEMPLATE_ONLINE_FREESKATE_DESCRIPTION", eChallengeInfo_SinglePlayer, eChallengeInfo_None }
};

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::AttribSys, DynamicMemorySingletonTypeTraits<Sk8::AttribSys> > AttribSysSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;

/// Size of the memory pool of the challenge runtime's Lua states.
enum { kLuaStateMemPoolSize = 0x50000 };

/**
  \brief Creates the challenge runtime and the managers, and asks to be told when the challenge
         message handler, state or challenge collections change (OnAttributeChangedNotify).
  \param luaStateUtility  The game's Lua state utility, for the challenge runtime.
*/
// 0x829E5538
Sk8ChallengeSystem::Sk8ChallengeSystem(ChallengeRuntime::ILuaStateUtility &luaStateUtility)
    : ChallengeRuntime(kLuaStateMemPoolSize, luaStateUtility),
      ActivityManager(EventBroadcaster, AssetManager)
{
    AttribSysSingleton::Get().AddKeyNotification(Attrib::Gen::challenge_messagehandlers::ClassKey(), this);
    AttribSysSingleton::Get().AddKeyNotification(Attrib::Gen::challenge_states::ClassKey(), this);
    AttribSysSingleton::Get().AddKeyNotification(Attrib::Gen::challenges::ClassKey(), this);

    ResetSessionPointData();
}

/**
  \brief Destroys the managers (the marker message handlers are released first).
*/
// 0x829DA670
Sk8ChallengeSystem::~Sk8ChallengeSystem()
{
}

/**
  \brief Removes the debug overlay block of the challenge event broadcaster.
*/
// 0x829C64D8
void Sk8ChallengeSystem::Reset()
{
    DebugOverlaySingleton::Instance().DestroyBlock(&EventBroadcaster);
}

/**
  \brief Initializes the managers for a game and starts listening to the session marker messages.
  \param locationManager  The game's location manager.
*/
// 0x829DA820
void Sk8ChallengeSystem::GameInit(Sk8::cLocationManager &locationManager)
{
    ActivityManager.AttachLocationManager(locationManager);
    ActivityManager.Init();
    ChallengeStatus.Init();
    BoundaryManager.Init();
    OnlineManager.Init();
    VisualIndicatorManager.Init();
    AIManager.Init();

    SetMarkerHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &Sk8ChallengeSystem::ReceiveSetMarkerMessage, 0);
    UseMarkerHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &Sk8ChallengeSystem::ReceiveUseMarkerMessage, 0);
}

/**
  \brief Shuts the managers down after a game and stops listening to the session marker messages.
*/
// 0x829CF4A8
void Sk8ChallengeSystem::GameDeInit()
{
    OnlineManager.DeInit();
    BoundaryManager.DeInit();
    ChallengeStatus.DeInit();
    ActivityManager.DeInit();
    ActivityManager.ClearLocationManager();
    InvisibleManager.UnloadAll();
    VisualIndicatorManager.DeInit();
    AIManager.Deinit();

    SetMarkerHandler.Release();
    UseMarkerHandler.Release();
}

/**
  \brief Updates the managers, each in its own profile scope.
  \param dT  The frame time in seconds.
*/
// 0x829E5858
#if defined(SK8_PC)
// PC test aid: SK8_TEST_CHALLENGE=<debug name> starts that challenge once, ~10 s (600 updates) into the game, the way
// the in-game debug menu's "Start New Challenge" does (ActivityManager::StartMainChallenge). Used by challenge sweeps.
static void TestStartChallenge(cActivityManager &activityManager)
{
    static int state = 0;  // 0 unread, 1 waiting, 2 done
    static int updates = 0;
    static const char *name = NULL;
    if (state == 0)
    {
        name = getenv("SK8_TEST_CHALLENGE");
        state = (name != NULL && name[0] != 0) ? 1 : 2;
    }
    if (state != 1 || ++updates < 600)
        return;
    state = 2;
    eastl::vector<unsigned __int64, eastl::allocator> keys;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), keys);
    for (unsigned int i = 0; i < keys.size(); ++i)
    {
        Attrib::Gen::challenges challenge(keys[i], 0);
        const char *debugName = challenge.Contains(0xFAA81EC4261FC04Cull) ? challenge.DebugName() : NULL;
        if (debugName != NULL && _stricmp(debugName, name) == 0)
        {
            XCORE_PRINT("Default", "[test] SK8_TEST_CHALLENGE: starting %s\n", debugName);
            activityManager.StartMainChallenge(keys[i]);
            return;
        }
    }
    XCORE_PRINT("Default", "[test] SK8_TEST_CHALLENGE: no challenge named %s\n", name);
}

// PC: respawns the player's skater when a challenge ended without it. The trick challenges' "complete" state unspawns
// every skater (`for idx = 1, vars.NumOfSkaters do ChallengeManager.SetPlayer(idx-1); ChallengeManager.SpawnPlayer(false)`),
// written for party play, where SetPlayer switches the player each call; in single player PlayerUI ignores SetPlayer, so
// each call removed player 0, and only party play loads spawn players again. The skater stayed frozen on screen with no
// player behind it (log: "Received player un-spawn message: 0", then "local player = 0x0"), also in the next challenge.
// Fires after ~1.5 s (90 updates) with no main challenge, no transition and no party play.
static void PcRespawnMissingPlayer(cActivityManager &activityManager)
{
    static int missingUpdates = 0;
    Sk8::Simulation &sim = SimulationSingleton::Get();
    // Test aid: SK8_TEST_UNSPAWN=1 unspawns the player once, ~12 s (720 updates) in, as a challenge's "complete" does.
    static int testUpdates = getenv("SK8_TEST_UNSPAWN") != NULL ? 0 : -1;
    if (testUpdates >= 0 && ++testUpdates == 720)
    {
        XCORE_PRINT("Default", "[test] SK8_TEST_UNSPAWN: unspawning player 0\n");
        cMsgUnspawnPlayer unspawnMsg;
        sim.GetBroadcaster().SendMsg(unspawnMsg);
    }
    if (sim.IsNetworkGame() || activityManager.GetMainChallenge() != NULL || activityManager.IsInPartyPlay()
        || sim.GetTransitionManager().IsInTransition() || sim.GetSkaterManager().FindByIndex(0) != NULL
        || !sim.GetLocationManager().IsSpawnerReady())
    {
        missingUpdates = 0;
        return;
    }
    if (++missingUpdates < 90)
        return;
    missingUpdates = 0;
    XCORE_PRINT("Default", "[challenge] player 0 has no skater after the challenge: respawning it\n");
    cMsgSpawnPlayer msg;
    sim.GetBroadcaster().SendMsg(msg);
}
#endif

void Sk8ChallengeSystem::Update(float dT)
#line 93
{
#if defined(SK8_PC)
    TestStartChallenge(ActivityManager);
    PcRespawnMissingPlayer(ActivityManager);

    // PC: a challenge script error (caught in cMessageHandler, which logged it) abandons the challenge, as the pause
    // menu's abandon does, instead of ending the process in Lua's panic.
    static int sScriptErrorsSeen = 0;
    if (gSk8PcChallengeScriptErrors != sScriptErrorsSeen)
    {
        sScriptErrorsSeen = gSk8PcChallengeScriptErrors;
        sk8pc::Logf("[challenge] script error: abandoning the challenge\n");
        cMsgAbandonChallenge msg(false);
        GetBroadcaster().SendMsg(msg);
        // A script that stopped before its load screen ended leaves the flow waiting in the loading screen.
        SimulationSingleton::Get().GetTransitionManager().PcReleaseLoadScreen();
    }
#endif
    // The managers are updated in this order every frame; the pause, AI and asset managers
    // are updated elsewhere.

    {
        PROFILE_SCOPE(ActivityManager);
        ActivityManager.Update();
    }

    {
        PROFILE_SCOPE(TimerManager);
        TimerManager.Update();
    }

    {
        PROFILE_SCOPE(OnlineManager);
        OnlineManager.Update();
    }

    {
        PROFILE_SCOPE(ChallengeStatus);
        ChallengeStatus.Update(dT);
    }

    {
        PROFILE_SCOPE(AudioManager);
        AudioManager.Update(dT);
    }

    {
        PROFILE_SCOPE(RealTimeStatsManager);
        RealTimeStatsManager.Update();
    }

    {
        PROFILE_SCOPE(BoundaryManager);
        BoundaryManager.Update(dT);
    }

    {
        PROFILE_SCOPE(InvisibleManager);
        InvisibleManager.Update();
    }

    {
        PROFILE_SCOPE(VisualIndicatorManager);
        VisualIndicatorManager.Update();
    }
}

/**
  \brief Tells the challenge status that a trigger volume was added.
  \param instance  The trigger volume.
*/
// 0x829BF428
void Sk8ChallengeSystem::AddTriggerVolume(const pegasus::tTriggerInstance *instance)
{
    ChallengeStatus.UpdateTriggerVolume(instance, true);
}

/**
  \brief Tells the challenge status that a trigger volume was removed.
  \param instance  The trigger volume.
*/
// 0x829BF440
void Sk8ChallengeSystem::RemoveTriggerVolume(const pegasus::tTriggerInstance *instance)
{
    ChallengeStatus.UpdateTriggerVolume(instance, false);
}

/**
  \brief A challenge collection changed: the Lua heap is reset when that is safe.
*/
// 0x829B32C0
void Sk8ChallengeSystem::OnAttributeChangedNotify(unsigned __int64)
{
    ChallengeRuntime::cChallengeSystem::GetLuaStateManager().ResetHeapWhenSafe();
}

/**
  \brief Tells the activity manager the game is quitting to the front end.
*/
// 0x829B32F0
void Sk8ChallengeSystem::QuittingToFE()
{
    ActivityManager.QuittingToFE();
}

/**
  \brief Tells the activity manager the game is loaded.
*/
// 0x829E4B70
void Sk8ChallengeSystem::GameLoad()
{
    ActivityManager.GameLoad();
}

/**
  \brief Starts unloading: removes the indicators, ends the activities, unloads the challenge
         assets and dispatches the pending challenge events.
*/
// 0x829DAA60
void Sk8ChallengeSystem::GameUnload()
{
    VisualIndicatorManager.ClearAll();
    ActivityManager.GameUnload();
    AssetManager.UnloadAll();
    EventBroadcaster.Dispatch(true);
}

/**
  \brief Says whether the unload GameUnload started is complete.
  \return  True when no activity waits to be reset and every challenge asset is unloaded.
*/
// 0x829BF458
bool Sk8ChallengeSystem::IsUnloaded()
{
    // Both are tested (no short circuit).
    return ActivityManager.IsUnloadComplete() & AssetManager.IsAllUnloadComplete();
}

/**
  \brief Updates what unloading needs: the asset manager (with a 60 Hz frame time) and the
         activity manager.
*/
// 0x829E5AF8
void Sk8ChallengeSystem::UnloadUpdate()
{
    AssetManager.Update(1.0f / 60.0f);
    ActivityManager.Update();
}

/**
  \brief A challenge was accepted: the asset manager and the activity manager start it.
  \param activity  The accepted challenge.
*/
// 0x829C6520
void Sk8ChallengeSystem::ChallengeAccepted(ChallengeRuntime::cActivity *activity)
{
    AssetManager.ChallengeAccepted(activity);
    ActivityManager.ChallengeAccepted(activity);
}

/**
  \brief Says whether a session marker can be dropped.
  \return  True unless the skater is in a no skate zone.
*/
// 0x829B3310
bool Sk8ChallengeSystem::CanDropSessionPoint()
{
    bool canDrop = true;
    if (ActivityManager.GetFilmManager().SkaterIsInNoSkateZone())
        canDrop = false;

    return canDrop;
}

/**
  \brief Says whether the session marker can be used.
  \return  True outside no skate zones, with no mission running and no chase on.
*/
// 0x829BF4A8
bool Sk8ChallengeSystem::CanUseSessionPoint()
{
    if (ActivityManager.GetFilmManager().SkaterIsInNoSkateZone())
        return false;

    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
        return false;

    return !SimulationSingleton::Get().GetLivingWorldManager().GetChaseManager().ChaseIsOn();
}

/**
  \brief A session marker was set: remembers the own the spot, pro or photo challenge running
         (the first of them that is), with its boundary state, for ResolveOTSMarkerTeleport.
  \param msg  The message (no data used).
*/
// 0x829B99E0
void Sk8ChallengeSystem::ReceiveSetMarkerMessage(const cMsgSetMarker &msg)
{
    ResetSessionPointData();

    if (Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetCurrentOTS() != 0)
    {
        const unsigned __int64 activity = Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetCurrentOTS();
        const int boundaryState = Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetBoundaryState();
        SetSessionPointData(eChallengeTypes_OwnTheSpot, activity, boundaryState);
    }
    else if (Sk8::BE::MissionBackEndManager::GetProMission()->GetCurrentPro() != 0)
    {
        const unsigned __int64 activity = Sk8::BE::MissionBackEndManager::GetProMission()->GetCurrentPro();
        const int boundaryState = Sk8::BE::MissionBackEndManager::GetProMission()->GetBoundaryState();
        SetSessionPointData(eChallengeTypes_Pro, activity, boundaryState);
    }
    else if (Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetCurrentPhoto() != 0)
    {
        const unsigned __int64 activity = Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetCurrentPhoto();
        const int boundaryState = Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetBoundaryState();
        SetSessionPointData(eChallengeTypes_Photo, activity, boundaryState);
    }
}

/**
  \brief The session marker was used: resolves the teleport for the player that used it.
  \param msg  The message, with the player's ID.
*/
// 0x829CB1B8
void Sk8ChallengeSystem::ReceiveUseMarkerMessage(const cMsgUseMarker &msg)
{
    ResolveOTSMarkerTeleport(msg.GetPlayerID());
}

/**
  \brief The type of the challenge saved with the session marker.
  \return  The challenge type, eChallengeTypes_Unknown when none.
*/
// 0x829B3340
eChallengeTypes Sk8ChallengeSystem::GetSessionPointType()
{
    return chalType;
}

/**
  \brief The key of the challenge saved with the session marker.
  \return  The challenge key, 0 when none.
*/
// 0x829B3358
unsigned __int64 Sk8ChallengeSystem::GetSessionPointActivity()
{
    return activityKey;
}

/**
  \brief The boundary state of the challenge saved with the session marker.
  \return  The boundary state.
*/
// 0x829B3370
int Sk8ChallengeSystem::GetSessionPointState()
{
    return intBoundaryState;
}

/**
  \brief Forgets the challenge saved with the session marker.
*/
// 0x829B3388
void Sk8ChallengeSystem::ResetSessionPointData()
{
    chalType = eChallengeTypes_Unknown;
    activityKey = 0;
    intBoundaryState = 0;
}

/**
  \brief Saves a challenge with the session marker.
  \param challengeType      The challenge type.
  \param activity           The challenge key.
  \param intChallengeState  Its boundary state.
*/
// 0x829B33C8
void Sk8ChallengeSystem::SetSessionPointData(eChallengeTypes challengeType, unsigned __int64 activity, int intChallengeState)
{
    chalType = challengeType;
    activityKey = activity;
    intBoundaryState = intChallengeState;
}

/**
  \brief Resolves a session marker teleport: while the saved challenge runs, tells the challenge
         (cMsgMarkerReset with its type and boundary state); otherwise, for a saved own the spot
         challenge, has the own the spot mission restore its boundary state.
  \param intActorID  The ID of the player that used the marker.
*/
// 0x829C6580
void Sk8ChallengeSystem::ResolveOTSMarkerTeleport(int intActorID)
{
    if (activityKey > 0 && GetActivityManager().IsChallengeRunning(activityKey))
    {
        cMsgMarkerReset msg(intActorID, chalType, intBoundaryState);
        SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
    }
    else if (activityKey > 0 && chalType == eChallengeTypes_OwnTheSpot)
    {
        Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetSessionMarkerOverride(true);
        Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetBoundaryState(intBoundaryState);
    }
}

/**
  \brief Says whether the session marker may be used with the main challenge: a pro or photo
         challenge only while its boundary state is not negative.
  \param mainActivity  The main challenge, or NULL.
  \return              False for a pro or photo challenge with a negative boundary state.
*/
// 0x829B3400
bool Sk8ChallengeSystem::CheckSpecialSessionMarkerCases(ChallengeRuntime::cActivity *mainActivity)
{
    if (mainActivity == NULL)
        return true;

    if (mainActivity->ChallengeType() == eChallengeTypes_Pro)
    {
        if (Sk8::BE::MissionBackEndManager::GetProMission()->GetBoundaryState() < 0)
            return false;
    }
    else if (mainActivity->ChallengeType() == eChallengeTypes_Photo)
    {
        if (Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetBoundaryState() < 0)
            return false;
    }

    return true;
}

} // namespace Challenge
} // namespace Sk8
