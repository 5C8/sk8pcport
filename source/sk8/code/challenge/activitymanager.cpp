// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cActivityManager: creates an activity for every challenges collection, sorts them
/// into the global, progression launched, sign-up, living world, film and unlock lists, starts global
/// activities as the local skater enters their bounding boxes, and runs the main challenge.
/// Asserts and prints pass __LINE__: functions and those statements sit on their shipped lines (a #line
/// directive where the shipped file had no room for the comments; laid out by Rewrite\_tests\game89_layout.py).

#include "activitymanager.h"

#include "activitymanagerdebugdumper.h"
#include "challengeassetmanager.h"
#include "locationmanager.h"
#include "progressiondata.h"
#include "progressionmanager.h"
#include "sk8challengesystem.h"
#include "ai/skater/aiskatermanager.h"
#include "assets/gameassetmanager.h"
#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"
#include "be/map/be_mapmanager.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "debug/debugoverlay.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgclearsessionmarker.h"
#include "generated/eventsys/messages/cmsgreevaluateprereqactivities.h"
#include "juice/juicehookmanager.h"
#include "livingworld/livingworldmanager.h"
#include "main/pauseman.h"
#include "presentation/presentation.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"
#include "trigger/triggervolumemanager.h"
#include "trigger/triggervolumeutils.h"
#include "util/hashname.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> > AISkaterManagerSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerSingleton;

/// A list of activities (the type of ClassifcationLists and the prerequisite results).
typedef eastl::fixed_vector<ChallengeRuntime::cActivity *, 128, true> tActivityList;




static cVarBoolRef kShowMainActivityInfo("Challenge_ActivityManager", "kShowMainActivityInfo", "Show Main Activity Info", false, NULL);
static cVarBoolRef kShowGlobalActivityInfo("Challenge_ActivityManager", "kShowGlobalActivityInfo", "Show Global Activity Info", false, NULL);

static cVarBoolRef kShowUnlockableChallenges("Challenge_ActivityManager", "kShowUnlockableChallenges", "Show Unlockable Challenges", false, NULL);

static cVarBoolRef kShowGlobalActivityBBoxes("Challenge_ActivityManager", "kShowGlobalActivityBBoxes", "Show Global Activity BBoxes", false, NULL);
static cVarBoolRef kShowLockedStreamerPosition("Challenge_ActivityManager", "kShowLockedStreamerPosition", "Show Locked Streamer Position", false, NULL);
static cVarFloatRef kDefaultWorldBBOXSideLength("Challenge_ActivityManager_OctTree", "kDefaultWorldBBOXSideLength", "Default World Bounding Box Side Length", 1000.0, 300.0, 2000.0, NULL);

static cVarBoolRef kEnableGlobalTriggers("Challenge_ActivityManager", "kEnableGlobalTriggers", "Enable Global Triggers", true, NULL);
static cVarBoolRef kEndableProgressionLaunchedChallenges("Challenge_ActivityManager", "kEndableProgressionLaunchedChallenges", "Enable Progression Launched Challenges", true, NULL);

static cVarBoolRef kAllowDebugOnlyActivities("Challenge_ActivityManager", "kAllowDebugOnlyActivities", "Allow DebugOnly Challenges", false, NULL);

static cVarCallbackRef __UnitTesta("Challenge_Progression", "UnitTesta", "UnitTest", UnitTesta, NULL);

// 0x829BEE00
#line 77
void UnitTesta(void *ptr)
{
    eastl::vector<cImportedChallengeWrapper *> challenges;
    ProgressionManagerSingleton::Get().GetOpenChallenges(eChallengeTypes_Tutorial, Sk8::BE::eMapProgCategory_Hero, &challenges);
    for (unsigned int i = 0; i < challenges.size(); ++i)
    {

        XCORE_PRINT("ChallengePrereq", "UNITTEST: open %s \n", challenges[i]->mName);
    }
    XCORE_PRINT("ChallengePrereq", "UNITTEST: a %d \n", challenges.size());

    ProgressionManagerSingleton::Get().GetAllChallenges(Sk8::BE::eMapProgCategory_Hero, &challenges);
    for (unsigned int i = 0; i < challenges.size(); ++i)
    {
        XCORE_PRINT("ChallengePrereq", "UNITTEST: all %s \n", challenges[i]->mName);
    }
    XCORE_PRINT("ChallengePrereq", "UNITTEST: b %d \n", challenges.size());
}



/**
  \brief Creates the manager and its character, sign-up and film managers.
  \param challengeEventBroadcaster  Port the sign-up manager posts its messages to.
  \param assetManager               Loads and unloads the assets of the challenges.
*/
// 0x829E4F30
cActivityManager::cActivityManager(cChallengeEventBroadcaster &challengeEventBroadcaster, cChallengeAssetManager &assetManager)
: IsQuittingToFE(false), MainActivity(NULL),
  CharacterManager(*this), SignUpManager(*this, challengeEventBroadcaster), FilmManager(*this),
  AssetManager(assetManager), ReleaseAICharacterState(eReleaseAICharacterState_Complete), WaitingForUnspawnNumFramesRemaining(0),
  LocationManager(NULL), Initialized(false), GameLoaded(false)
{
}

// 0x829D24A8
#line 112
cActivityManager::~cActivityManager()
{
    XCORE_ASSERT(this->Initialized == false);
    XCORE_ASSERT(this->GameLoaded == false);
}

// 0x829B2E38
void cActivityManager::AttachLocationManager(Sk8::cLocationManager &locationManager)
{
    XCORE_ASSERT(this->LocationManager == 0);
    LocationManager = &locationManager;

    CharacterManager.AttachLocationManager(locationManager);
    SignUpManager.AttachLocationManager(locationManager);
}
// 0x829B2F18
#line 127
void cActivityManager::ClearLocationManager()
{
    LocationManager = NULL;
    CharacterManager.ClearLocationManager();
    SignUpManager.ClearLocationManager();
}

/**
  \brief Creates the activities of all challenges collections and sorts them into the classification
         lists, sets up the global activity octree over the world's bounding box and initializes the
         character, sign-up and film managers.
*/
// 0x829D9530
#line 135
void cActivityManager::Init()
{
    XCORE_ASSERT(this->LocationManager != 0);
    XCORE_ASSERT(this->ActivityMapping.empty() == true);

    XCORE_ASSERT(this->Initialized == false);
    XCORE_ASSERT(this->GameLoaded == false);
    Initialized = true;

    // A world without streamed bounds gets a 1000 x 1000 x 1000 box around the origin.
    WorldBBox = GameAssetManagerSingleton::Get().GetWorldBBox();
    if (WorldBBox.m_min == rw::math::vpu::GetVector3_Zero() && WorldBBox.m_max == rw::math::vpu::GetVector3_Zero())
    {
        WorldBBox.m_min = rw::math::vpu::Vector3(-1.0f, -1.0f, -1.0f);
        WorldBBox.m_max = rw::math::vpu::Vector3(1.0f, 1.0f, 1.0f);
        WorldBBox = WorldBBox.Scale(1000.0f);
    }

    GlobalActivityTree.Init(WorldBBox, TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge));

    eastl::vector<unsigned __int64> activityKeyList;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), activityKeyList);

    for (unsigned int i = 0; i < activityKeyList.size(); ++i)
    {
        const unsigned __int64 activityKey = activityKeyList[i];
        ChallengeRuntime::cActivity *activity = ChallengeRuntime::cChallengeSystem::CreateActivity(activityKey);
        ActivityMapping[activityKey] = activity;

        // Debug-only challenges stay out of the lists unless they are allowed.
        if (activity->DebugOnly() == true && !kAllowDebugOnlyActivities)
            continue;

        tActivityList *globalList = NULL;
        switch (activity->Global())
        {
            case eGlobalType_Location:
            case eGlobalType_Full:
                globalList = &ClassifcationLists[eActivityManagerClassifications_Global];
                break;

            case eGlobalType_SignUp:
                globalList = &ClassifcationLists[eActivityManagerClassifications_SignUp];
                break;

            case eGlobalType_ProgressionLaunch:
                globalList = &ClassifcationLists[eActivityManagerClassifications_ProgressionLaunched];
                break;
        }
        if (globalList != NULL)
            globalList->push_back(activity);

        if (activity->ChallengeType() == eChallengeTypes_Film)
        {
            ClassifcationLists[eActivityManagerClassifications_Film].push_back(activity);
        }

        // Unlock challenges are the collections whose parent is "unlock".
        static const unsigned __int64 kUnlockableChallengeParent = Attrib::StringToKey("unlock");
        if (activity->GetBase().GetParent() == kUnlockableChallengeParent)
        {
            ClassifcationLists[eActivityManagerClassifications_Unlock].push_back(activity);
        }

        // Challenges that spawn living world characters.
        if (activity->Num_GlobalLivingWorldEntity() != 0 || activity->Num_GlobalPathedLivingWorldEntity() != 0)
        {
            ClassifcationLists[eActivityManagerClassifications_LivingWorldCharacters].push_back(activity);
        }
    }
























    CharacterManager.Init(ClassifcationLists[eActivityManagerClassifications_LivingWorldCharacters], WorldBBox);
    SignUpManager.Init(ClassifcationLists[eActivityManagerClassifications_SignUp], WorldBBox);
    FilmManager.Init(ClassifcationLists[eActivityManagerClassifications_Film]);

    Reset();
}

/**
  \brief Shuts down the sub-managers and the octree and destroys every activity.
*/
// 0x829CAC48
#line 237
void cActivityManager::DeInit()
{
    XCORE_ASSERT(this->Initialized == true);
    XCORE_ASSERT(this->GameLoaded == false);
    Initialized = false;

    CharacterManager.DeInit();
    SignUpManager.DeInit();
    FilmManager.DeInit();


    GlobalActivityTree.DeInit(TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge));

    for (unsigned int i = 0; i < eActivityManagerClassifications_Count; ++i)
    {
        ClassifcationLists[i].clear();
    }



    for (tActivityMapping::iterator iter = ActivityMapping.begin(); iter != ActivityMapping.end(); ++iter)
    {
        ChallengeRuntime::cActivity *activity = iter->second;
        XCORE_ASSERT(activity->IsRunning() == false);
        ChallengeRuntime::cChallengeSystem::DestroyActivity(activity);
    }

    ActivityMapping.clear();
}

/**
  \brief Starts a game session: the living world and sign-up managers load (not in network games or
         party play) and, unless a replay is playing, the prerequisites are evaluated.
*/
// 0x829E4368
#line 268
void cActivityManager::GameLoad()
{
    XCORE_ASSERT(this->Initialized == true);
    XCORE_ASSERT(this->GameLoaded == false);
    GameLoaded = true;
    IsQuittingToFE = false;

    if (!SimulationSingleton::Get().IsNetworkGame() && !IsInPartyPlay())
    {
        CharacterManager.GameLoad();
        SignUpManager.GameLoad();
    }

    if (!SimulationSingleton::Get().IsReplayGame())
        ReevaluatePrereqActivities();
}

/**
  \brief Ends a game session: the main challenge's assets and AI are released, running activities are
         terminated and queued for reset, and the sub-managers unload.
*/
// 0x829D9CE0
#line 289
void cActivityManager::GameUnload()
{
    XCORE_ASSERT(this->Initialized == true);
    XCORE_ASSERT(this->GameLoaded == true);
    GameLoaded = false;

    for (tActivityMapping::iterator iter = ActivityMapping.begin(); iter != ActivityMapping.end(); ++iter)
    {
        ChallengeRuntime::cActivity *activity = iter->second;

        if (activity == MainActivity)
        {
            AssetManager.UnloadChallengeAssets(MainActivity);
            MainActivity = NULL;
            AISkaterManagerSingleton::Get().ExitAiBasedChallenge(true);
        }

        if (activity->IsRunning() == true)
        {
            activity->TerminateMission();
            if (eastl::find(PendingResetList.begin(), PendingResetList.end(), activity) == PendingResetList.end())
                PendingResetList.push_back(activity);
        }
    }

    CharacterManager.GameUnload();
    SignUpManager.GameUnload();

    SimulationSingleton::Get().GetChallengeSys().GetPauseManager().UnpauseSimulation();
    Reset();
    BE::MissionBackEndManager::SetLogbookReplayFlag(false);
}














// 0x829B9890
bool cActivityManager::IsUnloadComplete()
{
    // The activities terminated by GameUnload are reset by the next Update.
    return PendingResetList.size() == 0;
}

// 0x829C6210
void cActivityManager::Reset()
{
    GameLoaded = false;
    IsQuittingToFE = false;
    ReleaseAICharacterState = eReleaseAICharacterState_Complete;
    WaitingForUnspawnNumFramesRemaining = 0;
    LockedStreamerInfo.IsLocked = false;

    GlobalActivityTree.Reset();
    PreviousCollisionIndicies.clear();
    SuspendedGlobalActivities.clear();
    GlobalActivitiesPassedPrereq.clear();
}


// 0x829BF090
void cActivityManager::LoadingReset()
{
    SignUpManager.ResetSignUpActivties();
}

// 0x829B2F48
bool cActivityManager::IsInPartyPlay()
{
    return static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay;
}


// 0x829B2F68
bool cActivityManager::CanStartMainChallenge() const
{
    if (MainActivity != NULL)
        return false;

    // The AI characters of the last main challenge must be gone.
    return ReleaseAICharacterState == eReleaseAICharacterState_Complete;
}


/**
  \brief Makes the challenges collection mainChallenge the main challenge and runs it; a main challenge
         still running is killed first. Global challenges are suspended for its duration.
  \param mainChallenge  Key of the challenge's collection.
*/
// 0x829DF100
void cActivityManager::StartMainChallenge(const unsigned __int64 &mainChallenge)
{
    if (MainActivity != NULL)
    {
        MainActivity->DebugKillActivity();
        PendingResetList.push_back(MainActivity);
        MainActivity = NULL;
    }




    XCORE_ASSERT(this->MainActivity == 0);

    tActivityMapping::iterator iterActivity = ActivityMapping.find(mainChallenge);

    XCORE_ASSERT(iterActivity != this->ActivityMapping.end());

    MainActivity = iterActivity->second;
    XCORE_ASSERT(this->MainActivity != 0);

    // Only challenges that are not started by the world itself can be main challenges.
    const eGlobalType type = MainActivity->Global();


    XCORE_ASSERT(( type == eGlobalType_None ) || ( type == eGlobalType_SignUp ) || ( type == eGlobalType_ProgressionLaunch ));


    MainActivity->Run();
    AssetManager.LoadChallengeAssets(MainActivity);

    FilterMiniMapIcons();

    SuspendAllGlobalChallenges();




    cVisualIndicatorManager &visualIndicatorManager = SimulationSingleton::Get().GetChallengeSys().GetVisualIndicatorManager();
    visualIndicatorManager.ClearAllSignups();
    visualIndicatorManager.DisableByType(eSk8ChallengeIndicators_Teleporter);

    if (IsInPartyPlay())
    {
        ChallengeAccepted(MainActivity);
    }


    JuiceHookManagerSingleton::Get().StartOfflineChallenge(MainActivity);
}

/**
  \brief The player accepted activity: for the main challenge, the replay buffer is cut back, the
         ambient living world is culled if the challenge asks for it and the streamer is locked to
         its first lock volume.
  \param activity  The accepted activity.
*/
// 0x829C62B0
#line 441
void cActivityManager::ChallengeAccepted(ChallengeRuntime::cActivity *activity)
{
    if (activity == MainActivity)
    {
        ResetReplaySystemToOneFrame();

        bool bAmbientLivingWorldDisabled = false;
        if (MainActivity->DisableAmbientLivingWorld(bAmbientLivingWorldDisabled) && bAmbientLivingWorldDisabled)
        {
            LivingWorld::Manager &livingWorldManager = SimulationSingleton::Get().GetLivingWorldManager();
            livingWorldManager.RequestCensusManagedCull();
            livingWorldManager.GetCensusMan().EnableCensusSpawner(false);
        }

        ChangeStreamerLockPosition(activity, 0);
    }
}

/**
  \brief Where the main challenge holds the world streamer.
  \param position  Receives the locked position.
  \return          Whether the streamer is locked.
*/
// 0x829B2FA8
#line 464
bool cActivityManager::RequiresStreamerLockPosition(rw::math::vpu::Vector3 &position) const
{
    if (MainActivity != NULL)
    {
        if (LockedStreamerInfo.IsLocked == true)
        {
            position = LockedStreamerInfo.Position;
            return true;
        }
    }

    return false;
}

/**
  \brief Locks the streamer to the center of the main challenge's lock volume volumeIndex
         (StreamBoundaryLockVolume), when that trigger volume exists.
  \param activity     The activity asking; only the main challenge may lock the streamer.
  \param volumeIndex  Index into its StreamBoundaryLockVolume array.
*/
// 0x829BF0B0
#line 479
void cActivityManager::ChangeStreamerLockPosition(const ChallengeRuntime::cActivity *activity, unsigned int volumeIndex)
{
    if (activity == MainActivity)
    {
        tTriggerVolumeInstanceID triggerID;
        if (volumeIndex < activity->Num_StreamBoundaryLockVolume() && MainActivity->StreamBoundaryLockVolume(triggerID, volumeIndex) == true)
        {
            const cTriggerVolumeManager &triggerVolumeManager = SimulationSingleton::Get().GetTriggerVolumeManager();
            const pegasus::tTriggerInstance *triggerInstance = triggerVolumeManager.GetTriggerInstance(triggerID.VolumeID);

            if (triggerInstance != NULL)
            {
                LockedStreamerInfo.IsLocked = true;
                LockedStreamerInfo.Position = TriggerVolumeUtils::ComputeTriggerVolumeCenter(*triggerInstance);
            }
        }
    }
}

/**
  \brief The activity of a challenges collection.
  \param challengeKey  Key of the collection.
  \return              Its activity, or NULL.
*/
// 0x829C6388
#line 503
ChallengeRuntime::cActivity *cActivityManager::GetChallenge(const unsigned __int64 &challengeKey) const
{
    tActivityMapping::const_iterator iter = ActivityMapping.find(challengeKey);
    if (iter != ActivityMapping.end())
    {
        return iter->second;
    }

    return NULL;
}


/**
  \brief Whether the activity of a challenges collection runs.
*/
// 0x829B2FF0
bool cActivityManager::IsChallengeRunning(const unsigned __int64 &challengeKey) const
{
    const ChallengeRuntime::cActivity *activity = GetChallenge(challengeKey);

    if (activity != NULL)
    {
        return activity->IsRunning();
    }

    return false;
}

/**
  \brief Per frame: resets the activities terminated last frame, starts and stops global activities,
         updates the sub-managers and steps the release of the challenge AI characters.
*/
// 0x829E5228
void cActivityManager::Update()
{
    PROFILE_FUNCTION();

    if (MainActivity == NULL)
        LockedStreamerInfo.IsLocked = false;

    for (tActivityList::iterator iter = PendingResetList.begin(); iter != PendingResetList.end(); ++iter)
    {
        (*iter)->Reset();
    }
    PendingResetList.clear();

    if (GameLoaded == true)
        PerformBBoxTests();

    SignUpManager.Update();
    CharacterManager.Update();
    FilmManager.Update();

    // After a main challenge, its AI characters are released over several frames: the release waits
    // for the prerequisite reevaluation and a load request, then the skaters are removed and given
    // six frames to unspawn, with the replay buffer cut back each time.
    switch (ReleaseAICharacterState)
    {
        case eReleaseAICharacterState_WaitingForLoadRequest:
            ReleaseAICharacterState = eReleaseAICharacterState_ClearAICharacters;
            break;

        case eReleaseAICharacterState_ClearAICharacters:
            AISkaterManagerSingleton::Get().ExitAiBasedChallenge(false);
            ReleaseAICharacterState = eReleaseAICharacterState_ClearAICharactersWaitingForUnspawn;
            ResetReplaySystemToOneFrame();
            WaitingForUnspawnNumFramesRemaining = 6;
            break;

        case eReleaseAICharacterState_ClearAICharactersWaitingForUnspawn:
            if (WaitingForUnspawnNumFramesRemaining != 0)
            {
                --WaitingForUnspawnNumFramesRemaining;
            }
            else
            {
                SignUpManager.ResetSignUpActivties();
                ReleaseAICharacterState = eReleaseAICharacterState_Complete;
            }
            ResetReplaySystemToOneFrame();
            break;
    }

    DebugDrawActivityInfo();
    DebugDrawUnlockableInfo();
    DebugDrawBBoxes();

    if (kShowLockedStreamerPosition && LockedStreamerInfo.IsLocked == true)
    {
        DebugOverlaySingleton::Get().DrawSphere(LockedStreamerInfo.Position, 0.2f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 1);
    }
}


























/**
  \brief Tests the local skater's bounding box against the global activity octree: running activities
         the skater left are terminated, the ones the skater is in are run (unless global challenges
         are suspended or global triggers are off).
*/
// 0x829DA080
void cActivityManager::PerformBBoxTests()
{
    PROFILE_FUNCTION();

    SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
    const Actor *localSkater = skaterManager.GetLocal();

    if (localSkater != NULL && (localSkater->GetFlags() & FLAG_Simulation) != 0)
    {
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        TriggerVolumeUtils::GenerateActorBBox(localSkater, bbox);

        cActivityOctTree::tManagedOctTreeCollisionInfo collidingData;
        cActivityOctTree::tManagedOctTreeCollisionInfo enteredData;
        cActivityOctTree::tManagedOctTreeCollisionInfo exitedData;
        GlobalActivityTree.GetCollisions(bbox, PreviousCollisionIndicies, collidingData, enteredData, exitedData);

        for (cActivityOctTree::tManagedOctTreeDataVector::iterator iter = exitedData.Data.begin(); iter != exitedData.Data.end(); ++iter)
        {
            ChallengeRuntime::cActivity *activity = *iter;










            XCORE_ASSERT(activity != 0);

            if (activity->IsRunning())
            {

                XCORE_PRINT("Challenge", "Terminating Global Mission: %s\n", activity->Name());
                activity->TerminateMission();
                PendingResetList.push_back(activity);
            }
        }




        for (cActivityOctTree::tManagedOctTreeDataVector::iterator iter = collidingData.Data.begin(); iter != collidingData.Data.end(); ++iter)
        {
            ChallengeRuntime::cActivity *activity = *iter;
            XCORE_ASSERT(activity != 0);

            if (!AreGlobalChallengesSuspended() && !activity->IsRunning() && kEnableGlobalTriggers == true)
            {
                activity->Run();
                JuiceHookManagerSingleton::Get().StartOfflineChallenge(activity);
            }
        }





        PreviousCollisionIndicies.resize(collidingData.Indices.size());
        eastl::copy(collidingData.Indices.begin(), collidingData.Indices.end(), PreviousCollisionIndicies.begin());
    }
}

/**
  \brief Reevaluates the prerequisites of all activity lists (outside network games and party play
         only the global ones) and tells the world about it.
*/
// 0x829E3588
#line 693
void cActivityManager::ReevaluatePrereqActivities()
{
    if (!IsQuittingToFE)
    {
        if (!SimulationSingleton::Get().IsNetworkGame() && !IsInPartyPlay())
        {
            EvaluateProgressedLaunchedActivities();
            CharacterManager.ReevaluateLivingWorldBBoxes();
            SignUpManager.ReevaluateSignUpActivties();
            FilmManager.ReevaluateFilmActivties();
        }

        SimulationSingleton::Get().GetLivingWorldManager().GetCensusMan().EnableCensusSpawner(true);
        ReevaluateGlobalActivtyBBoxes();

        cMsgReevaluatePrereqActivities msg;
        SimulationSingleton::Get().GetBroadcaster().SendMsg(msg);

        // The challenge that just ended waits for this reevaluation before its AI characters go.
        if (ReleaseAICharacterState == eReleaseAICharacterState_WaitingForReeval)
        {
            CharacterManager.SpotTestCharactersAgainstLocalPlayer();
            ReleaseAICharacterState = eReleaseAICharacterState_WaitingForLoadRequest;
        }
    }
}






/**
  \brief With no main challenge running, starts the first progression launched activity whose
         prerequisites have passed (when the new progression and progression launched challenges are on).
*/
// 0x829D54D8
void cActivityManager::EvaluateProgressedLaunchedActivities()
{
    if (MainActivity == NULL)
    {
        tActivityList passedPrereqs;
        tActivityList failedPrereqs;
        ActivityUtils::EvaluateActivitiesForPrereqs(ClassifcationLists[eActivityManagerClassifications_ProgressionLaunched], passedPrereqs, failedPrereqs, "IgnorePrereqForGlobalStart");

        for (tActivityList::iterator iter = passedPrereqs.begin(); iter != passedPrereqs.end(); ++iter)
        {











            XCORE_PRINT("Challenge", "Passed Progression Launched: %s\n", (*iter)->Name());
        }

        for (tActivityList::iterator iter = failedPrereqs.begin(); iter != failedPrereqs.end(); ++iter)
        {

            XCORE_PRINT("Challenge", "Failed Progression Launched: %s\n", (*iter)->Name());
        }

        const bool launchEnabled = ActivityUtils::UseNewProgression() && kEndableProgressionLaunchedChallenges;
        if (passedPrereqs.size() != 0 && launchEnabled == true)
        {
            const unsigned __int64 challengeKey = passedPrereqs[0]->GetBase().GetCollection();
            StartMainChallenge(challengeKey);
        }
    }
}







// 0x829B3050
void cActivityManager::QuittingToFE()
{
    IsQuittingToFE = true;
}

/**
  \brief Reevaluates the global activities' prerequisites: activities that newly fail them are taken
         out of the octree (location) or terminated (full); newly passed ones are put in the octree
         (location) or run, or suspended while a main challenge runs (full). In party play and in network
         games (unless AvailableOnline) newly passed activities are not added and do not count as passed.
*/
// 0x829DF430
#line 784
void cActivityManager::ReevaluateGlobalActivtyBBoxes()
{
    XCORE_ASSERT(this->LocationManager != 0);

    tActivityList passedPrereqs;
    tActivityList newlyFailedPrereqs;
    tActivityList newlyPassedPrereqs;









    ActivityUtils::EvaluateActivitiesForPrereqs(ClassifcationLists[eActivityManagerClassifications_Global], GlobalActivitiesPassedPrereq, passedPrereqs, newlyPassedPrereqs, newlyFailedPrereqs, "IgnorePrereqForGlobalStart");

    ProgressionManagerSingleton::Get().UpdateMiniMapIcons();
    for (tActivityList::iterator iter = newlyFailedPrereqs.begin(); iter != newlyFailedPrereqs.end(); ++iter)
    {
        ChallengeRuntime::cActivity *activity = *iter;
        XCORE_PRINT("Challenge", "Removing Global Mission %s\n", activity->Name());

        const eGlobalType globalType = activity->Global();
        if (globalType == eGlobalType_Location)
        {
            GlobalActivityTree.Remove(activity, &PreviousCollisionIndicies, 1, NULL);
        }
        else if (globalType == eGlobalType_Full)
        {
            activity->TerminateMission();

            const eChallengeTypes type = activity->ChallengeType();
            if (type >= eChallengeTypes_Teleporter && type <= eChallengeTypes_Goto)
                AssetManager.UnloadChallengeAssets(activity);

            PendingResetList.push_back(activity);
        }
    }

    for (tActivityList::iterator iter = newlyPassedPrereqs.begin(); iter != newlyPassedPrereqs.end(); ++iter)
    {
        ChallengeRuntime::cActivity *activity = *iter;

        if (IsInPartyPlay() || (SimulationSingleton::Get().IsNetworkGame() && activity->AvailableOnline() == false))
        {
            tActivityList::iterator passedIt = eastl::find(passedPrereqs.begin(), passedPrereqs.end(), activity);


























            XCORE_ASSERT(passedIt != passedPrereqs.end());
            passedPrereqs.erase(passedIt);
        }
        else
        {
            XCORE_PRINT("Challenge", "Adding Global Mission %s\n", activity->Name());

            const eGlobalType globalType = activity->Global();
            if (globalType == eGlobalType_Location)
            {

                XCORE_ASSERT(this->GlobalActivityTree.HasEntry( activity ) == false);

                // The activity's bounding box is built around its streamer location.
                const tLocationID &locationID = activity->Location();
                if (locationID.LocationName != NULL)
                {
                    if (LocationManager->IsValidStreamerLocation(locationID.LocationName))
                    {
                        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> globalBBox;
                        ActivityUtils::GenerateLocationActivityBBox(activity, locationID, globalBBox, *LocationManager, true);
                        GlobalActivityTree.Insert(activity, globalBBox);
                    }
                }
            }
            else if (globalType == eGlobalType_Full)
            {
                if (AreGlobalChallengesSuspended() == true)
                {


                    XCORE_ASSERT(eastl::find( this->SuspendedGlobalActivities.begin(), this->SuspendedGlobalActivities.end(), activity ) == this->SuspendedGlobalActivities.end());
                    SuspendedGlobalActivities.push_back(activity);
                }
                else
                {
                    XCORE_ASSERT(activity->IsRunning() == false);
                    activity->Run();

                    const eChallengeTypes type = activity->ChallengeType();
                    if (type >= eChallengeTypes_Teleporter && type <= eChallengeTypes_Goto)
                        AssetManager.LoadChallengeAssets(activity);
                }
            }
        }
    }






















    GlobalActivitiesPassedPrereq.resize(passedPrereqs.size());
    eastl::copy(passedPrereqs.begin(), passedPrereqs.end(), GlobalActivitiesPassedPrereq.begin());
}

// 0x829BF1B0
void cActivityManager::DebugDrawBBoxes()
{
    if (kShowGlobalActivityBBoxes)
    {
        xcore::tRGBA colour = xcore::tRGBA::kBlue;
        colour.Alpha() = 0.5f;

        GlobalActivityTree.DebugDraw(DebugOverlaySingleton::Get(), colour);
    }
}

/**
  \brief Suspends the running full global activities for a main challenge; running location ones are
         terminated.
*/
// 0x829D57F0
#line 945
void cActivityManager::SuspendAllGlobalChallenges()
{
    tActivityList &globalActivities = ClassifcationLists[eActivityManagerClassifications_Global];
    for (tActivityList::iterator iter = globalActivities.begin(); iter != globalActivities.end(); ++iter)
    {
        ChallengeRuntime::cActivity *activity = *iter;

        if (activity->IsRunning())
        {
            if (activity->Global() == eGlobalType_Location)
            {


                XCORE_PRINT("Challenge", "Terminating Global Mission: %s\n", activity->Name());
                activity->TerminateMission();
                PendingResetList.push_back(activity);
            }
            else
            {


                XCORE_PRINT("Challenge", "Suspending Global Mission: %s\n", activity->Name());
                activity->Suspend();
                SuspendedGlobalActivities.push_back(activity);
            }
        }
    }
}

// 0x829DFDF0
void cActivityManager::ResumeSuspendedGlobalChallenges()
{
    for (tActivityList::iterator iter = SuspendedGlobalActivities.begin(); iter != SuspendedGlobalActivities.end(); ++iter)
    {
        ChallengeRuntime::cActivity *activity = *iter;
        XCORE_ASSERT(activity->IsRunning() == false);

        activity->Run();

        if (activity->ChallengeType() == eChallengeTypes_Goto)
        {
            SimulationSingleton::Get().GetChallengeSys().GetVisualIndicatorManager().AddChallengeIndicators(activity);
        }
    }

    SuspendedGlobalActivities.clear();
}


// 0x829B3060
void cActivityManager::RestartMainChallenge(int playerID)
{
    if (MainActivity != NULL)
        MainActivity->RestartMission(playerID);
}

/**
  \brief An activity finished. Non-global activities are reset; for the main challenge, the
         streamer lock, the suspended global challenges and the AI characters are released. The
         pause, session marker, replay buffer, indicators and back end flags are restored.
  \param activity  The completed activity.
*/
// 0x829DFF70
#line 1004
void cActivityManager::CompleteChallenge(ChallengeRuntime::cActivity *activity)
{
    const eGlobalType globalType = activity->Global();
    if (globalType == eGlobalType_None || (globalType > eGlobalType_Full && globalType <= eGlobalType_ProgressionLaunch))
        activity->Reset();

    if (activity == MainActivity)
    {
        CharacterManager.ResetAlternateLocationCharacters(MainActivity);
        AssetManager.UnloadChallengeAssets(MainActivity);
        MainActivity = NULL;
        LockedStreamerInfo.IsLocked = false;

        ResumeSuspendedGlobalChallenges();
        ReleaseAICharacterState = eReleaseAICharacterState_WaitingForReeval;
    }

    PauseManSingleton::Get().Pull(kPAUSE_STATE_CHALLENGE);

    cMsgClearSessionMarker msg;
    SimulationSingleton::Get().GetBroadcaster().SendMsg(msg);

    ResetReplaySystemToOneFrame();
    SignUpManager.ResetSignUpActivties();
    SimulationSingleton::Get().GetChallengeSys().GetVisualIndicatorManager().EnableByType(eSk8ChallengeIndicators_Teleporter);
    BE::MissionBackEndManager::SetLogbookReplayFlag(false);
    StateManagerSingleton::Instance().SetDisableBackpackAndPauseMenu(false);
    BE::MissionBackEndManager::ResetTimers();
    SimulationSingleton::Get().GetChallengeSys().GetAIManager().IgnoreFilter();
}










































// 0x829B3080
void cActivityManager::ResetReplaySystemToOneFrame()
{
    Presentation::Get()->GetDataSys().EraseAllButLastNFrames(2);
}


// 0x829B30A8
bool cActivityManager::AreGlobalChallengesSuspended()
{
    return MainActivity != NULL || BE::MissionBackEndManager::GetLogbookReplayFlag() == true;
}

// 0x829B3100
void cActivityManager::DebugWinMainChallenge(int playerID)
{
    if (MainActivity != NULL)
        MainActivity->DebugWinAcitivity(playerID);
}

// 0x829B3120
void cActivityManager::DebugLoseMainChallenge(int playerID)
{
    if (MainActivity != NULL)
        MainActivity->DebugLoseAcitivity(playerID);
}

/**
  \brief Clears the minimap icons for main challenges that are races or follow challenges.
*/
// 0x829B3140
#line 1106
void cActivityManager::FilterMiniMapIcons()
{
    if (MainActivity != NULL)
    {
        const bool isRace = MainActivity->ChallengeType() == eChallengeTypes_DeathRace || MainActivity->ChallengeType() == eChallengeTypes_Point2PointRace || MainActivity->ChallengeType() == eChallengeTypes_SpotRace;
        const eChallengeTypes &challengeType = MainActivity->ChallengeType();

        if (isRace || challengeType == eChallengeTypes_Follow)
        {
            static_cast<BE::MapBackEndManager *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_MAP))->RemoveAllIcons();
        }
    }
}

/**
  \brief Debug display (kShowUnlockableChallenges): the unlock activities by name, split into those
         whose prerequisites pass and fail.
*/
// 0x829E0278
#line 1124
void cActivityManager::DebugDrawUnlockableInfo()
{
    if (kShowUnlockableChallenges)
    {
        tActivityList alphabeticalUnlockActivityList(ClassifcationLists[eActivityManagerClassifications_Unlock]);
        eastl::quick_sort(alphabeticalUnlockActivityList.begin(), alphabeticalUnlockActivityList.end(), ActivityUtils::SortByChallengeName());

        cActivityManagerDebugDumper dumper(350, 280, 0.8f);

        tActivityList passedPrereqs;
        tActivityList failedPrereqs;
        ActivityUtils::EvaluateActivitiesForPrereqs(alphabeticalUnlockActivityList, passedPrereqs, failedPrereqs, NULL);

        dumper.DrawText(0, "Unlock Activities: %d", alphabeticalUnlockActivityList.size());

        dumper.DrawText(1, "Passed: %d", passedPrereqs.size());
        for (tActivityList::const_iterator iter = passedPrereqs.begin(); iter != passedPrereqs.end(); ++iter)
            (*iter)->DebugDump(3, dumper);

        dumper.DrawText(1, "Failed: %d", failedPrereqs.size());
        for (tActivityList::const_iterator iter = failedPrereqs.begin(); iter != failedPrereqs.end(); ++iter)
            (*iter)->DebugDump(3, dumper);
    }
}
















































static cVarEnumRef kGlobalChallengeFilterMode("Challenge_ActivityManager", "kGlobalChallengeFilterMode", "Global Challenge Filter", 1, "All,PassedPrereq,", NULL);

/**
  \brief Debug display (kShowMainActivityInfo, kShowGlobalActivityInfo): the main activity, and the
         global activities (all, or those whose prerequisites passed) by type, running and inactive.
*/
// 0x829E0570
#line 1202
void cActivityManager::DebugDrawActivityInfo()
{
    PROFILE_FUNCTION();

    if (kShowMainActivityInfo || kShowGlobalActivityInfo)
    {
        cActivityManagerDebugDumper dumper(700, 50, 0.8f);

        if (kShowMainActivityInfo)
        {
            if (MainActivity != NULL)
            {
                dumper.DrawText(0, "Main Activity:");
                MainActivity->DebugDump(1, dumper);
            }
            else
            {
                dumper.DrawText(0, "No Main Activity");
            }
        }

        dumper.DrawText(0, "");

        if (kShowGlobalActivityInfo)
        {
            /// Names of the kGlobalChallengeFilterMode values.
            static const char *kGlobalChallengeFilter[] = { "All", "PassedPrereq", "Count" };
            /// Names of the typed global activity lists.
            static const char *kTypedGlobalListName[] = { "Goto", "Teleporter", "TrainStation", "SkateShop", "OwnTheSpot", "Other" };
            enum { kTypedGlobalListCount = 6 };

            tActivityList alphabeticalGlobalActivityList;
            switch (kGlobalChallengeFilterMode)
            {
                case 0:
                    alphabeticalGlobalActivityList = ClassifcationLists[eActivityManagerClassifications_Global];
                    break;

                case 1:
                    alphabeticalGlobalActivityList = GlobalActivitiesPassedPrereq;
                    break;
            }

            eastl::quick_sort(alphabeticalGlobalActivityList.begin(), alphabeticalGlobalActivityList.end(), ActivityUtils::SortByChallengeName());
            dumper.DrawText(0, "Global Activities (%s): %d", kGlobalChallengeFilter[kGlobalChallengeFilterMode], alphabeticalGlobalActivityList.size());

            // Sorted by type in the order of kTypedGlobalListName.
            tActivityList typedGlobalActivityLists[kTypedGlobalListCount];
            for (tActivityList::iterator iter = alphabeticalGlobalActivityList.begin(); iter != alphabeticalGlobalActivityList.end(); ++iter)
            {
                ChallengeRuntime::cActivity *activity = *iter;
                switch (activity->ChallengeType())
                {
                    case eChallengeTypes_Goto:
                        typedGlobalActivityLists[0].push_back(activity);
                        break;

                    case eChallengeTypes_Teleporter:
                        typedGlobalActivityLists[1].push_back(activity);
                        break;

                    case eChallengeTypes_TrainStation:
                        typedGlobalActivityLists[2].push_back(activity);
                        break;

                    case eChallengeTypes_SkateShop:
                        typedGlobalActivityLists[3].push_back(activity);
                        break;

                    case eChallengeTypes_OwnTheSpot:
                        typedGlobalActivityLists[4].push_back(activity);
                        break;

                    default:
                        typedGlobalActivityLists[5].push_back(activity);
                        break;
                }
            }

            for (unsigned int i = 0; i < kTypedGlobalListCount; ++i)
            {
                const tActivityList &typedList = typedGlobalActivityLists[i];
                if (typedList.size() != 0)
                {
                    dumper.DrawText(1, "%s: %d", kTypedGlobalListName[i], typedList.size());

                    tActivityList runningList;
                    tActivityList inactiveList;
                    for (tActivityList::const_iterator iter = typedList.begin(); iter != typedList.end(); ++iter)
                    {
                        ChallengeRuntime::cActivity *activity = *iter;
                        if (activity->IsRunning())
                            runningList.push_back(activity);
                        else
                            inactiveList.push_back(activity);
                    }

                    dumper.DrawText(2, "Running: %d", runningList.size());
                    for (tActivityList::const_iterator iter = runningList.begin(); iter != runningList.end(); ++iter)
                        (*iter)->DebugDump(3, dumper);

                    dumper.DrawText(2, "Inactive: %d", inactiveList.size());
                    for (tActivityList::const_iterator iter = inactiveList.begin(); iter != inactiveList.end(); ++iter)
                        (*iter)->DebugDump(3, dumper);
                }
            }
        }
    }
}

} // namespace Challenge
} // namespace Sk8
