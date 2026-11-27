// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneManagerImpl: creates the scene subsystems, runs the NIS scenes (load states,
/// play, skip and kill) and the trickbook's scene character view.

#include "scenemanagerimpl.h"

#include "characteranimsaver.h"
#include "scenebindirectory.h"
#include "scenecamera.h"
#include "scenecharactermanager.h"
#include "scenechooser.h"
#include "sceneplayer.h"
#include "assets/gameassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "generated/eventsys/messages/cmsgnischallengecamerainfo.h"
#include "generated/eventsys/messages/cmsgnisenterbasic.h"
#include "generated/eventsys/messages/cmsgnisenterreplay.h"
#include "generated/eventsys/messages/cmsgnisfego.h"
#include "generated/eventsys/messages/cmsgnisfepreloaded.h"
#include "generated/eventsys/messages/cmsgnisfepushstate.h"
#include "generated/eventsys/messages/cmsgniskill.h"
#include "generated/eventsys/messages/cmsgnisloadfinish.h"
#include "generated/eventsys/messages/cmsgnismgrcomplete.h"
#include "generated/eventsys/messages/cmsgnisphotoselect.h"
#include "generated/eventsys/messages/cmsgnissetup.h"
#include "generated/eventsys/messages/cmsgnisskip.h"
#include "generated/eventsys/messages/cmsgnistimeselect.h"
#include "generated/eventsys/messages/cmsgpausesim.h"
#include "generated/eventsys/messages/cmsgscenecharacterassetloaded.h"
#include "generated/eventsys/messages/cmsgsetscenecharacterviewanim.h"
#include "generated/eventsys/messages/cmsgsetscenecharacterviewmode.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "juice/juicehookmanager.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/pauseman.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/simpres/streamercontroller.h"
#include "main/sk8appman.h"
#include "presentation/world/worldpresentity.h"
#include "render/font/font.h"
#include "scene/scenemanager.h"

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<Sk8::Audio::AudioCore, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

// The compiler lays these out in the reverse order of their declarations (the binary has
// gViewSceneHash first).
/// Set by ViewSceneCallbackFromLoad when the view scene has loaded.
static bool gViewSceneIsLoaded;
/// Set by NISSceneCallbackFromLoad when the NIS scene has loaded.
static bool gNISSceneIsLoaded;
/// Delta time of the current frame (UpdateFrameBegin), for UpdateFrameEnd.
static float gFrameBeginDelta;
/// Hash of the NIS scene being started (StartNIS).
static unsigned int gNISSceneHash;
/// Hash of the trickbook's view scene, set when its load completes (ViewSceneCallbackFromLoad).
static unsigned int gViewSceneHash;
static cVarBoolRef kNISUsesTheAudioClock("NIS", "kNISUsesTheAudioClock", "NIS uses the Audio Clock", true, NULL);

namespace Sk8 {
namespace Scene {













// 0x82F59130
SceneManagerImpl::SceneManagerImpl()
: mSceneDirectory(NULL), mSceneChooser(NULL), mSceneLoader(NULL), mScenePlayer(NULL), mSceneCamera(NULL),
  mSceneCharacterManager(NULL), mCharacterAnimSaver(NULL), mNotify(NULL), mNISLoadState(NIS_LOAD_STATE_NONE),
  mNISHandle(0), mViewSceneHandle(0), mIsInOnlineGame(false), mNISNeedsLoadingScreen(false),
  mNISNeedsToWaitForStreamer(false), mDoKillNIS(false), mKillNISType(NIS_KILL_TYPE_NONE),
  mDoNISCompletionMessages(false), mSendCameraPanInfo(false), mTrickbookChracterEnabled(false)
{
    mLastViewAnimPlayName[0] = '\0';
}

// 0x82F591F0
SceneManagerImpl::~SceneManagerImpl()
{
}

/// Creates the scene subsystems (each one only once).
#line 100
// 0x82F7DEA8
void SceneManagerImpl::Init()
{
    XCORE_PRINT("Scene", "[Scene] SceneManagerImpl::Init\n");

    XCORE_ASSERT_MSG(mSceneDirectory == NULL, "The SceneDirectory is already initialized");
    mSceneDirectory = new (kMemCategory_Scene, "SceneBinDirectory", EA::Allocator::MEM_PERM) SceneBinDirectory();

    XCORE_ASSERT_MSG(mSceneChooser == NULL, "The SceneChooser is already initialized");
    mSceneChooser = new (kMemCategory_Scene, "SceneChooser", EA::Allocator::MEM_PERM) SceneChooser();

    XCORE_ASSERT_MSG(mSceneLoader == NULL, "The SceneLoader is already initialized");
    mSceneLoader = new (kMemCategory_Scene, "SceneLoader", EA::Allocator::MEM_PERM) SceneLoader();

    XCORE_ASSERT_MSG(mScenePlayer == NULL, "The ScenePlayer is already initialized");
    mScenePlayer = new (kMemCategory_Scene, "ScenePlayer", EA::Allocator::MEM_PERM) ScenePlayer();

    XCORE_ASSERT_MSG(mSceneCamera == NULL, "The SceneCamera is already initialized");
    mSceneCamera = new (kMemCategory_Scene, "SceneCamera", EA::Allocator::MEM_PERM) SceneCamera();

    XCORE_ASSERT_MSG(mSceneCharacterManager == NULL, "The SceneCharacterManager is already initialized");
    mSceneCharacterManager = new (kMemCategory_Scene, "SceneCharacterManager", EA::Allocator::MEM_PERM) SceneCharacterManager();

    XCORE_ASSERT_MSG(mCharacterAnimSaver == NULL, "The CharacterAnimSaver is already initialized");
    mCharacterAnimSaver = new (kMemCategory_Scene, "CharacterAnimSaver", EA::Allocator::MEM_PERM) CharacterAnimSaver();
}

/// Deletes the scene subsystems, in the reverse order of Init. The binary prints Init's name here
/// (copied from Init; kept).
#line 126
// 0x82F55158
void SceneManagerImpl::Purge()
{
    XCORE_PRINT("Scene", "SceneManagerImpl::Init\n");
    if (mCharacterAnimSaver != NULL)
    {
        delete mCharacterAnimSaver;
        mCharacterAnimSaver = NULL;
    }
    if (mSceneCharacterManager != NULL)
    {
        delete mSceneCharacterManager;
        mSceneCharacterManager = NULL;
    }
    if (mSceneCamera != NULL)
    {
        delete mSceneCamera;
        mSceneCamera = NULL;
    }
    if (mScenePlayer != NULL)
    {
        delete mScenePlayer;
        mScenePlayer = NULL;
    }
    if (mSceneLoader != NULL)
    {
        delete mSceneLoader;
        mSceneLoader = NULL;
    }
    if (mSceneChooser != NULL)
    {
        delete mSceneChooser;
        mSceneChooser = NULL;
    }
    if (mSceneDirectory != NULL)
    {
        delete mSceneDirectory;
        mSceneDirectory = NULL;
    }
}







// 0x82F7D130
void SceneManagerImpl::UpdateInput()
{
    mSceneCamera->UpdateInput();
}

/// Updates the scenes by the frame's delta time, or (kNISUsesTheAudioClock) by the audio clock's.
// 0x82F7D140
void SceneManagerImpl::UpdateFrameBegin(float dt)
{
    static double gLastAudioTime = 0.0;
    static bool gInitialUpdate = true;

    if (kNISUsesTheAudioClock)
    {
        if (gInitialUpdate)
        {
            // The first update only starts the clock; the binary rounds that start time to a float
            // (kept).
            gInitialUpdate = false;
            gLastAudioTime = (float)(AudioCoreSingleton::Get().GetSystemTime() - gLastAudioTime);
        }
        else
        {
            const double audioTime = AudioCoreSingleton::Get().GetSystemTime();
            const float deltaTime = (float)(audioTime - gLastAudioTime);
            gLastAudioTime = audioTime;
            gFrameBeginDelta = deltaTime;
            UpdateDeltaFrameBegin(deltaTime);
        }
    }
    else
    {
        gFrameBeginDelta = dt;
        UpdateNIS();
        UpdateSceneCharacterViewMode();
        mSceneLoader->Update();
        mScenePlayer->Update(dt);
        mSceneCamera->UpdateFrameBegin(dt);
    }
}

// 0x82F66660
void SceneManagerImpl::UpdateFrameEnd()
{
    mSceneCamera->UpdateFrameEnd(gFrameBeginDelta);
}

// 0x82F7C2F8
void SceneManagerImpl::UpdateDeltaFrameBegin(float deltaTime)
{
    UpdateNIS();
    UpdateSceneCharacterViewMode();
    mSceneLoader->Update();
    mScenePlayer->Update(deltaTime);
    mSceneCamera->UpdateFrameBegin(deltaTime);
}

// 0x82F61E10
void SceneManagerImpl::UpdateDeltaFrameEnd(float deltaTime)
{
    mSceneCamera->UpdateFrameEnd(deltaTime);
}













/// SceneLoader::LoadAndCallback callback of the view scene.
// 0x82F55308
void ViewSceneCallbackFromLoad(unsigned int sceneHash)
{
    gViewSceneIsLoaded = true;
    gViewSceneHash = sceneHash;
}

/// SceneLoader::LoadAndCallback callback of the NIS scene.
// 0x82F55328
void NISSceneCallbackFromLoad(unsigned int sceneHash)
{
    gNISSceneIsLoaded = true;
}

/// Starts an NIS: notes how it plays (online, loading screen, streamer wait), asks the front end
/// for the NIS state and starts the load states (UpdateLoadState).
#line 261
// 0x82F6A388
void SceneManagerImpl::StartNIS(unsigned int sceneHash)
{
    XCORE_PRINT("Scene", "[Scene] StartNIS 0x%08x %s\n", sceneHash, Directory()->GetSceneNamePtr(sceneHash));
    Directory()->DumpScene(sceneHash);

    XCORE_ASSERT_MSG(mNISHandle == 0, "StartNIS called when NIS already running. Use the Scene print channel to debug the issue.");
    mIsInOnlineGame = Sk8::SK8App->GetIsFlowManActive() ? Sk8::SK8App->GetFlowMan().IsActive(Sk8::Flow::STATE_OnlineGame) : false;
    // Replay scenes play over the replay itself: no loading screen and no streamer wait.
    mNISNeedsLoadingScreen = !Directory()->IsSceneControllingReplay(sceneHash);
    mNISNeedsToWaitForStreamer = !Directory()->IsSceneControllingReplay(sceneHash);
    if (mNISLoadState == NIS_LOAD_STATE_NONE && !TheICEManager.IsEditorOn() && mNISHandle == 0)
    {



        XCORE_PRINT("Scene", "[Scene] LoadNIS 0x%08x %s\n", sceneHash, Directory()->GetSceneNamePtr(sceneHash));





        XCORE_PRINT("Scene", "[Scene] Sending cMsgNISFEPushState with loading screen = %s\n", mNISNeedsLoadingScreen ? "true" : "false");
        cMsgNISFEPushState msgpush(mNISNeedsLoadingScreen);
        Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(msgpush);
        mNISLoadState = NIS_LOAD_STATE_WAIT_FOR_SIM_STOP;

        XCORE_PRINT("Scene", "[Scene] Load State %d\n", NIS_LOAD_STATE_WAIT_FOR_SIM_STOP);
        if (Directory()->IsSceneNonVisIndicator(sceneHash))
        {
            // These scenes hide the ribbons (the challenge indicators).
            Sk8::Presentation::Get()->GetRibbonPresentation().SetRenderTypes(RibbonPresentation::kRenderType_None);
        }
        gNISSceneHash = sceneHash;
    }
}

/// Steps the NIS load: waits for the simulation to stop, loads the scene (with its audio and the
/// front end's preload), creates it, waits for the streamer and the front end, then plays it.
// 0x82F6CE58
void SceneManagerImpl::UpdateLoadState()
{
    if (mNISLoadState == NIS_LOAD_STATE_NONE)
    {
        return;
    }

    switch (mNISLoadState)
    {
        case NIS_LOAD_STATE_WAIT_FOR_SIM_STOP:
        {
            // An online game never pauses the simulation.
            bool simRunning = true;
            if (mIsInOnlineGame || PauseManSingleton::Get().IsPaused(kPAUSE_FLAG_SIM))
            {
                simRunning = false;
            }
            if (!simRunning)
            {
                const eSceneType sceneType = Directory()->GetSceneType(gNISSceneHash);
                AudioSystemSingleton::Get().NotifyNISLoadStart(sceneType);
                Player()->AudioQueueForStart(gNISSceneHash);
                Player()->FERequestPreload(gNISSceneHash);
                Loader()->LoadAndCallback(gNISSceneHash, NISSceneCallbackFromLoad);
                mNISLoadState = NIS_LOAD_STATE_LOADING;









                XCORE_PRINT("Scene", "[Scene] Load State %d\n", NIS_LOAD_STATE_LOADING);
            }
            break;
        }

        case NIS_LOAD_STATE_LOADING:
            if (gNISSceneIsLoaded && Player()->IsAudioReadyForStart() && Player()->IsFEPreloaded())
            {
                gNISSceneIsLoaded = false;
                const int cameraTrack = Directory()->GetSceneCameraTrack(gNISSceneHash);
                mNISHandle = Player()->Create(gNISSceneHash, cameraTrack);
                mNISLoadState = NIS_LOAD_STATE_WAIT_FOR_STREAMER;






                XCORE_PRINT("Scene", "[Scene] Load State %d\n", NIS_LOAD_STATE_WAIT_FOR_STREAMER);
            }
            break;

        case NIS_LOAD_STATE_WAIT_FOR_STREAMER:
        {
            bool waitForStreamer = false;
            if (mNISNeedsToWaitForStreamer)
            {
                waitForStreamer = !GameAssetManagerSingleton::Get().IsStreamFocusLoaded();
            }
            if (!waitForStreamer)
            {
                if (Player()->IsFreezingStreamer())
                {
                    Sk8::Presentation::Get()->GetDataSys().SetStreamerController(Sk8::CreateFrozenStreamerController());
                }
                if (mNISNeedsLoadingScreen)
                {
                    cMsgNISLoadFinish msgLoadFinish;
                    SimulationSingleton::Get().GetBroadcaster().SendMsg(msgLoadFinish);
                    Player()->FEWaitForGo();
                }
                mNISLoadState = NIS_LOAD_STATE_WAIT_FOR_FE_GO;







                XCORE_PRINT("Scene", "[Scene] Load State %d\n", NIS_LOAD_STATE_WAIT_FOR_FE_GO);
            }
            break;
        }

        case NIS_LOAD_STATE_WAIT_FOR_FE_GO:
        {
            bool feGo = true;
            if (mNISNeedsLoadingScreen)
            {
                feGo = Player()->IsFEGo();
            }
            if (feGo)
            {




                XCORE_PRINT("Scene", "[Scene] PlayNIS 0x%08x %s\n", gNISSceneHash, Directory()->GetSceneNamePtr(gNISSceneHash));
                SceneError sceneError = Player()->Play(mNISHandle);
                if (!sceneError.IsSuccess())
                {

                    XCORE_PRINT("Scene", "[Scene] Play error, stopping NIS.\n");
                    StopDestroyUnloadNIS(mNISHandle, NIS_KILL_TYPE_ERROR);
                    mNISHandle = 0;
                }
                mNISLoadState = NIS_LOAD_STATE_NONE;

                XCORE_PRINT("Scene", "[Scene] Load State %d\n", NIS_LOAD_STATE_NONE);
            }
            break;
        }

        default:
            break;
    }
}

/// Sends the queued completion and camera messages, steps the load, carries out a queued kill and
/// stops an NIS that has finished playing.
#line 420
// 0x82F6D428
void SceneManagerImpl::UpdateNIS()
{
    if (mDoNISCompletionMessages)
    {
        mDoNISCompletionMessages = false;
        SendCompletionMessages();
    }

    if (mSendCameraPanInfo)
    {
        mSendCameraPanInfo = false;
        cMsgNISChallengeCameraInfo cameraInfoNIS(mCameraPanInfo.Position.X, mCameraPanInfo.Position.Y, mCameraPanInfo.Position.Z,
            mCameraPanInfo.Direction.X, mCameraPanInfo.Direction.Y, mCameraPanInfo.Direction.Z, mCameraPanInfo.FOV);
        SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(cameraInfoNIS);
    }

    UpdateLoadState();

    if (mDoKillNIS)
    {
        mDoKillNIS = false;
        StopNIS(mKillNISType);
    }

    if (mNISLoadState == NIS_LOAD_STATE_NONE && !TheICEManager.IsEditorOn() && mNISHandle != 0 && !Player()->IsPlaying(mNISHandle))
    {


        XCORE_PRINT("Scene", "[Scene] NIS finished.\n");
        StopNIS(NIS_KILL_TYPE_COMPLETED);
    }
}

/// Ends an NIS: logs it, stops, destroys and unloads its scene, shows the ribbons again and sends
/// the completion message.
#line 454
// 0x82F6A7C0
void SceneManagerImpl::StopDestroyUnloadNIS(unsigned int sceneInstanceHandle, eNISKillType nisKillType)
{
    ScenePlayer *player = Player();
    const unsigned int sceneHash = player->GetSceneHash(sceneInstanceHandle);
    XCORE_PRINT("Scene", "[Scene] StopNIS 0x%08x %s with killtype = %d\n", sceneHash, Directory()->GetSceneNamePtr(sceneHash), nisKillType);
    NotifyNISEnd(sceneHash, nisKillType == NIS_KILL_TYPE_INPUT);
    player->Stop(sceneInstanceHandle);
    player->Destroy(sceneInstanceHandle);
    Loader()->Unload(sceneHash);
    if (Directory()->IsSceneNonVisIndicator(sceneHash))
    {
        Sk8::Presentation::Get()->GetRibbonPresentation().SetRenderTypes(RibbonPresentation::kRenderType_All);
    }
    AudioSystemSingleton::Get().NotifyNISUnloadFinish();
    SendCompletionMessages();
}











// 0x82F61E20
void SceneManagerImpl::SendCompletionMessages()
{
    cMsgNISMgrComplete msgComplete;
    SimulationSingleton::Get().GetBroadcaster().SendMsg(msgComplete);
}

/// Whether the playing NIS may be skipped: its scene allows it, and not in an online game.
// 0x82F55340
bool SceneManagerImpl::IsNISSkippable()
{
    bool skippable = false;
    if (mNISLoadState == NIS_LOAD_STATE_NONE && mNISHandle != 0)
    {
        const unsigned int sceneHash = Player()->GetSceneHash(mNISHandle);
        skippable = Directory()->IsSceneSkippable(sceneHash);
    }
    if (!skippable)
    {
        return false;
    }

    const bool isOnline = Sk8::SK8App->GetIsFlowManActive() ? Sk8::SK8App->GetFlowMan().IsActive(Sk8::Flow::STATE_OnlineGame) : false;
    return !isOnline;
}

/// Whether an NIS plays (or, in the ICE editor, a scene is active).
// 0x82F55450
bool SceneManagerImpl::IsInNIS()
{
    bool inNIS = false;
    if (mNISHandle != 0)
    {
        inNIS = true;
    }
    else if (TheICEManager.IsEditorOn() && TheICESceneManager->GetActiveScene() != NULL)
    {
        inNIS = true;
    }
    return inNIS;
}

// 0x82F55500
bool SceneManagerImpl::IsInOnlineNIS()
{
    bool result = false;
    if (mNISHandle != 0)
    {
        result = mIsInOnlineGame;
    }
    return result;
}

/// Whether the playing NIS (or the ICE editor's active scene) is a flythrough.
// 0x82F55528
bool SceneManagerImpl::IsInFlythroughNIS()
{
    bool result = false;
    if (mNISHandle != 0)
    {
        const unsigned int sceneHash = Player()->GetSceneHash(mNISHandle);
        result = Directory()->GetSceneType(sceneHash) == SCENE_TYPE_FLYTHROUGH;
    }
    else if (TheICEManager.IsEditorOn())
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
        {
            const unsigned int sceneHash = scene->GetSceneHash();
            result = Directory()->GetSceneType(sceneHash) == SCENE_TYPE_FLYTHROUGH;
        }
    }
    return result;
}

/// Whether the playing NIS (or the ICE editor's active scene) has characters; the trickbook view
/// always has one.
// 0x82F55670
bool SceneManagerImpl::IsInCharacterNIS()
{
    bool result = false;
    if (mNISHandle != 0)
    {
        const unsigned int sceneHash = Player()->GetSceneHash(mNISHandle);
        result = Directory()->IsSceneWithCharacters(sceneHash);
    }
    else if (TheICEManager.IsEditorOn())
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
        {
            const unsigned int sceneHash = scene->GetSceneHash();
            result = Directory()->IsSceneWithCharacters(sceneHash);
        }
    }
    else if (mViewSceneHandle != 0)
    {
        result = true;
    }
    return result;
}

/// Whether the playing NIS (or the ICE editor's active scene) controls the replay.
// 0x82F557B0
bool SceneManagerImpl::IsInReplayNIS()
{
    bool result = false;
    if (mNISHandle != 0)
    {
        const unsigned int sceneHash = Player()->GetSceneHash(mNISHandle);
        result = Directory()->IsSceneControllingReplay(sceneHash);
    }
    else if (TheICEManager.IsEditorOn())
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
        {
            const unsigned int sceneHash = scene->GetSceneHash();
            result = Directory()->IsSceneControllingReplay(sceneHash);
        }
    }
    return result;
}

/// Whether the playing NIS (or the ICE editor's active scene) is a challenge win (photo) scene.
// 0x82F558D8
bool SceneManagerImpl::IsInPhotoChallengeNIS()
{
    bool result = false;
    if (mNISHandle != 0)
    {
        const unsigned int sceneHash = Player()->GetSceneHash(mNISHandle);
        result = Directory()->GetSceneType(sceneHash) == SCENE_TYPE_CHALLENGE_WIN;
    }
    else if (TheICEManager.IsEditorOn())
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
        {
            const unsigned int sceneHash = scene->GetSceneHash();
            result = Directory()->GetSceneType(sceneHash) == SCENE_TYPE_CHALLENGE_WIN;
        }
    }
    return result;
}

/// Whether the playing NIS (or the ICE editor's active scene) hides the challenge indicators.
/// Without an NIS the binary answers true (kept).
// 0x82F55A20
bool SceneManagerImpl::IsInNonVisIndicatorNIS()
{
    bool result = true;
    if (mNISHandle != 0)
    {
        const unsigned int sceneHash = Player()->GetSceneHash(mNISHandle);
        result = Directory()->IsSceneNonVisIndicator(sceneHash);
    }
    else if (TheICEManager.IsEditorOn())
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
        {
            const unsigned int sceneHash = scene->GetSceneHash();
            result = Directory()->IsSceneNonVisIndicator(sceneHash);
        }
    }
    return result;
}

// 0x82F55B48
bool SceneManagerImpl::IsInTrickbookView()
{
    bool result = false;
    if (mViewSceneHandle != 0)
    {
        result = true;
    }
    return result;
}

// 0x82F55B68
bool SceneManagerImpl::IsTrickbookCharacterEnabled()
{
    bool result = false;
    if (IsInTrickbookView())
    {
        result = mTrickbookChracterEnabled;
    }
    return result;
}

/// Stops the playing NIS (not while the ICE editor runs).
// 0x82F6AA98
void SceneManagerImpl::StopNIS(eNISKillType nisKillType)
{
    if (!TheICEManager.IsEditorOn() && mNISHandle != 0)
    {
        StopDestroyUnloadNIS(mNISHandle, nisKillType);
        mNISHandle = 0;
    }
}

/// Starts the trickbook's character view: pauses the simulation, hides the world and loads the
/// view scene (UpdateSceneCharacterViewMode plays it once loaded).
#line 670
// 0x82F61EF8
void SceneManagerImpl::StartSceneCharacterViewMode()
{
    XCORE_PRINT("Scene", "[Scene] SceneCharacterViewMode started\n");

    XCORE_ASSERT_MSG(mViewSceneHandle == 0, "ViewMode called when ViewMode already running. Use the Scene print channel to debug the issue.");
    if (!TheICEManager.IsEditorOn() && mViewSceneHandle == 0)
    {
        const unsigned int sceneHash = Directory()->ConvertStringToSceneHash("ViewScene");
        cMsgPauseSim msgPauseSim(1, kPAUSE_STATE_NIS);
        Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(msgPauseSim);
        mLastViewAnimPlayName[0] = '\0';
        mTrickbookChracterEnabled = false;
        CharacterManager()->SetSceneRenderMode(SCENE_RENDER_MODE_TRICKBOOK);
        WorldPresEntity::DisableWorldPresEntityRender();
        Loader()->LoadAndCallback(sceneHash, ViewSceneCallbackFromLoad);
    }
}












/// Plays the view scene once it has loaded, then swaps in each newly viewed trickbook animation.
// 0x82F66678
void SceneManagerImpl::UpdateSceneCharacterViewMode()
{
    if (!TheICEManager.IsEditorOn())
    {
        if (gViewSceneIsLoaded)
        {
            const int cameraTrack = Directory()->GetSceneCameraTrack(gViewSceneHash);
            ScenePlayer *player = Player();
            const unsigned int sceneInstanceHandle = player->Create(gViewSceneHash, cameraTrack);
            SceneError sceneError = player->Play(sceneInstanceHandle);
            if (sceneError.IsSuccess())
            {
                mViewSceneHandle = sceneInstanceHandle;
                Loader()->GetAnimPoolLoader()->Init();
            }
            else
            {
                // mViewSceneHandle is still 0 here, so this only prints that the view mode stopped.
                StopSceneCharacterViewMode();
            }
            gViewSceneIsLoaded = false;
        }

        if (mViewSceneHandle != 0)
        {
            char viewAnimPlayName[64];
            char viewAnimDBName[64];
            if (Loader()->GetAnimPoolLoader()->GetViewingAnimName(viewAnimDBName, viewAnimPlayName, sizeof(viewAnimPlayName) - 1)
                && rw::core::stdc::StringCompare(mLastViewAnimPlayName, viewAnimPlayName) != 0)
            {





                XCORE_PRINT("Scene", "[Scene] Swap anim last %s cur %s\n", mLastViewAnimPlayName, viewAnimPlayName);
                Player()->SwapAnimation(mViewSceneHandle, SCENE_ENTITY_0, viewAnimDBName, viewAnimPlayName);
                Player()->SetTimeElapsed(mViewSceneHandle, 0.0f);
                rw::core::stdc::StringnCopy(mLastViewAnimPlayName, viewAnimPlayName, sizeof(mLastViewAnimPlayName) - 1);
                mTrickbookChracterEnabled = true;
            }
        }
    }
}

/// Stops, destroys and unloads the view scene, unpauses the simulation and shows the world again.
// 0x82F620A8
void SceneManagerImpl::StopDestroyUnloadViewMode(unsigned int sceneInstanceHandle)
{
    ScenePlayer *player = Player();
    const unsigned int sceneHash = player->GetSceneHash(sceneInstanceHandle);
    player->Stop(sceneInstanceHandle);
    player->Destroy(sceneInstanceHandle);
    Loader()->Unload(sceneHash);
    cMsgPauseSim msg(0, kPAUSE_STATE_NIS);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(msg);
    WorldPresEntity::EnableWorldPresEntityRender();
}


/// Ends the trickbook's character view.
// 0x82F62250
void SceneManagerImpl::StopSceneCharacterViewMode()
{
    XCORE_PRINT("Scene", "[Scene] SceneCharacterViewMode stopped\n");
    if (!TheICEManager.IsEditorOn() && mViewSceneHandle != 0)
    {
        StopDestroyUnloadViewMode(mViewSceneHandle);
        mViewSceneHandle = 0;
        Loader()->GetAnimPoolLoader()->Purge();
        CharacterManager()->SetSceneRenderMode(SCENE_RENDER_MODE_GAME_NIS);
    }
}






/// Requests the trickbook animation of a trick name for the character view.
// 0x82F7C370
void SceneManagerImpl::RequestSceneCharacterViewAnim(const char *animName)
{
    if (!TheICEManager.IsEditorOn())
    {
        if (mViewSceneHandle != 0)
        {
            if (animName != NULL)
            {
                const char *trickAnimName = Chooser()->ChooseTrick(animName);
                Loader()->GetAnimPoolLoader()->RequestAnim(trickAnimName);
            }
            else
            {

                XCORE_PRINT("Scene", "[Scene] RequestSceneCharacterViewAnim was passed a NULL string!\n");
            }
        }
        else
        {
            XCORE_PRINT("Scene", "[Scene] RequestSceneCharacterViewAnim was called when the ViewMode is not running!\n");
        }
    }
}

/// Logs the end of an NIS (scene name, skipped or not) to Juice.
// 0x82F5CA40
void SceneManagerImpl::NotifyNISEnd(unsigned int sceneHash, bool wasSkipped)
{
    char sceneName[64];
    SceneManagerSingleton::Get().GetImpl()->Directory()->GetSceneName(sceneHash, sceneName, sizeof(sceneName));
    JuiceHookManagerSingleton::Get().NisLogging(sceneName, wasSkipped);
}



/// Registers the message handlers on the presentation broadcaster.
// 0x82F7D2D8
void SceneManagerImpl::AddEventHandlers()
{
    mHandleNISEnterBasic = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISEnterBasicMsg, 0);
    mHandleNISEnterReplay = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISEnterReplayMsg, 0);
    mHandleNISFEPreloaded = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISFEPreloadedMsg, 0);
    mHandleNISFEGo = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISFEGoMsg, 0);
    mHandleNISSkip = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISSkipMsg, 0);
    mHandleNISKill = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISKillMsg, 0);
    mHandleNISPhotoSelect = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISPhotoSelectMsg, 0);
    mHandleNISTimeSelect = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISTimeSelectMsg, 0);
    mHandleNISSetup = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveNISSetupMsg, 0);
    mHandleSceneCharacterAsset = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveSceneCharacterAssetLoaded, 0);
    mHandleSceneCharacterViewMode = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveSetSceneCharacterViewMode, 0);
    mHandleSceneCharacterViewAnim = Sk8::Presentation::Get()->GetBroadcaster().AddHandler(this, &SceneManagerImpl::ReceiveSetSceneCharacterViewAnim, 0);
}

// 0x82F55BA8
void SceneManagerImpl::ReleaseEventHandlers()
{
    mHandleNISEnterBasic.Release();
    mHandleNISEnterReplay.Release();
    mHandleNISFEPreloaded.Release();
    mHandleNISFEGo.Release();
    mHandleNISSkip.Release();
    mHandleNISKill.Release();
    mHandleNISPhotoSelect.Release();
    mHandleNISTimeSelect.Release();
    mHandleNISSetup.Release();
    mHandleSceneCharacterAsset.Release();
    mHandleSceneCharacterViewMode.Release();
    mHandleSceneCharacterViewAnim.Release();
}

#line 851
// 0x82F6AB20
void SceneManagerImpl::ReceiveNISEnterBasicMsg(const cMsgNISEnterBasic &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISEnterBasic sceneType %d sceneName %s\n", msg.GetSceneType(), msg.GetSceneName());
    StartNIS(Chooser()->VerifyScene(msg.GetSceneType(), msg.GetSceneName()));
}


// 0x82F6ABF0
void SceneManagerImpl::ReceiveNISEnterReplayMsg(const cMsgNISEnterReplay &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISEnterReplay sceneType %d sceneName %s startFrame %d endFrame %d\n", msg.GetSceneType(), msg.GetSceneName(), msg.GetStartFrameNumber(), msg.GetEndFrameNumber());
    Player()->SetReplayStartFrame(msg.GetStartFrameNumber());
    Player()->SetReplayEndFrame(msg.GetEndFrameNumber());
    StartNIS(Chooser()->VerifyScene(msg.GetSceneType(), msg.GetSceneName()));
}


// 0x82F55D18
void SceneManagerImpl::ReceiveNISFEPreloadedMsg(const cMsgNISFEPreloaded &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISFEPreloaded\n");
    Player()->SetFEPreloaded();
}

#line 875
// 0x82F59370
void SceneManagerImpl::ReceiveNISFEGoMsg(const cMsgNISFEGo &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISFEGo\n");
    Player()->SetFEGo();
}

/// Queues a skip (UpdateNIS kills the NIS) when the NIS may be skipped.
#line 881
// 0x82F55DE0
void SceneManagerImpl::ReceiveNISSkipMsg(const cMsgNISSkip &msg)
{
    if (!TheICEManager.IsEditorOn())
    {
        XCORE_PRINT("Scene", "[Scene] Received cMsgNISSkip\n");
        if (!mDoKillNIS && IsNISSkippable())
        {
            XCORE_PRINT("Scene", "[Scene] Skipping NIS\n");
            mKillNISType = NIS_KILL_TYPE_INPUT;
            mDoKillNIS = true;
        }
        else
        {
            XCORE_PRINT("Scene", "[Scene] Skip NIS request ignored due to NIS state.\n");
        }
    }
}

/// Queues a kill (UpdateNIS kills the NIS).
#line 899
// 0x82F55F10
void SceneManagerImpl::ReceiveNISKillMsg(const cMsgNISKill &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISKill\n");
    if (!mDoKillNIS)
    {
        XCORE_PRINT("Scene", "[Scene] Killing NIS\n");
        mKillNISType = NIS_KILL_TYPE_MESSAGE;
        mDoKillNIS = true;
    }
}

/// Moves the active scene to the time of a photo shot.
#line 910
// 0x82F55FD8
void SceneManagerImpl::ReceiveNISPhotoSelectMsg(const cMsgNISPhotoSelect &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISPhotoSelect photoIndex %d\n", msg.GetPhotoIndex());
    SceneCamera *camera = Camera();
    ScenePlayer *player = Player();
    const float time = camera->GetTimeAtPhotoShot(player->GetSceneHash(player->GetActiveSceneHandle(0)), msg.GetPhotoIndex());
    player->SetTimeElapsed(player->GetActiveSceneHandle(0), time);
}

/// Moves the active scene to a time.
#line 920
// 0x82F56150
void SceneManagerImpl::ReceiveNISTimeSelectMsg(const cMsgNISTimeSelect &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISTimeSelect seconds %f\n", msg.GetSeconds());
    ScenePlayer *player = Player();
    player->SetTimeElapsed(player->GetActiveSceneHandle(0), msg.GetSeconds());
}

/// Takes the scene's camera at time zero; UpdateNIS sends it to the challenge system.
#line 927
// 0x82F56240
void SceneManagerImpl::ReceiveNISSetupMsg(const cMsgNISSetup &msg)
{
    XCORE_PRINT("Scene", "[Scene] Received cMsgNISSetup sceneType %d sceneName %s\n", msg.GetSceneType(), msg.GetSceneName());
    const unsigned int sceneHash = Chooser()->VerifyScene(msg.GetSceneType(), msg.GetSceneName());
    Camera()->GetCameraAtTimeZero(sceneHash, &mCameraPanInfo);
    mSendCameraPanInfo = true;
}



// 0x82F5CB58
void SceneManagerImpl::ReceiveSceneCharacterAssetLoaded(const cMsgSceneCharacterAssetLoaded &msg)
{
    Schema::CharacterSchema *schema = GameAssetManagerSingleton::Get().GetRegistryObject<Schema::CharacterSchema>(msg.GetRecipeID());
    if (schema != NULL)
    {
        XCORE_PRINT("Scene", "[Scene] Received cMsgSceneCharacterAssetLoaded recipeName %s recipeCategory %s\n", schema->GetSchemaName(), schema->GetCategoryString());
    }
}

// 0x82F62340
void SceneManagerImpl::ReceiveSetSceneCharacterViewMode(const cMsgSetSceneCharacterViewMode &msg)
{
    if (msg.GetViewMode())
    {
        StartSceneCharacterViewMode();
    }
    else
    {
        StopSceneCharacterViewMode();
    }
}

#line 959
// 0x82F7C4A8
void SceneManagerImpl::ReceiveSetSceneCharacterViewAnim(const cMsgSetSceneCharacterViewAnim &msg)
{
    const char *animName = msg.GetAnimName();
    XCORE_PRINT("Scene", "[Scene] SceneCharacterViewAnim %s\n", animName);
    RequestSceneCharacterViewAnim(animName);
}

/// Debug display: the NIS being loaded (with its load state) or played.
// 0x82F6AD68
void SceneManagerImpl::DisplayNISState()
{
    if (!TheICEManager.IsEditorOn())
    {
        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);
        Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
        font->SetColor(xcore::tRGBA::kOrange);
        font->SetDrawShadow(true);
        const int loadState = mNISLoadState;
        const int x = Sk8::Render::GfxMan->GetScreenWidth() / 3;
        if (loadState == NIS_LOAD_STATE_NONE && mNISHandle != 0)
        {
            const unsigned int sceneHash = Player()->GetSceneHash(mNISHandle);
            font->Printf((float)x, 40.0f, "NIS Playing: %s", Directory()->GetSceneNamePtr(sceneHash));
        }
        else if (loadState != NIS_LOAD_STATE_NONE)
        {
            font->Printf((float)x, 40.0f, "NIS Loading: %s LoadState: %d", Directory()->GetSceneNamePtr(gNISSceneHash), loadState);
        }
        font->SetDrawShadow(false);
    }
}

} // namespace Scene
} // namespace Sk8
