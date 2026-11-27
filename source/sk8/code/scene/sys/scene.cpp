// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::Scene, a playing scene (NIS), and SceneReplayTimeController, a replay scene's time.

#include "scene.h"

#include "scenebindirectory.h"
#include "scenecamera.h"
#include "sceneientity.h"
#include "scenemanagerimpl.h"
#include "sceneplayer.h"
#include "assets/gameassetmanager.h"
#include "audio/audiosystem.h"
#include "fe/fe.h"
#include "fe/subtitler/subtitler.hpp"
#include "generated/eventsys/messages/cmsgnischallengenotify.h"
#include "generated/eventsys/messages/cmsgnisfeevent.h"
#include "ICE/runtime/common/icechannelmanager.h"
#include "ICE/runtime/common/icedata.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/realtimecontroller.h"
#include "main/simpres/streamercontroller.h"
#include "main/sk8appman.h"
#include "physics/phystypes.h"
#include "presentation/presentation.h"
#include "presentation/world/worldpresentity.h"
#include "scene/iscenenotify.h"
#include "scene/scenemanager.h"
#include "sim/sim.h"

static cVarBoolRef kNISSubtitlesWithinICE("NIS", "kNISSubtitlesWithinICE", "NIS subtitles within ICE", false, NULL);
static cVarBoolRef kNISReplayTimePrint("NIS", "kNISReplayTimePrint", "NIS replay time print", false, NULL);

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;

namespace Sk8 {
namespace Scene {

/// A replay scene's time controller: plays the replay recorded before the scene along with the
/// scene's time; holds while the streamer has stalled. Members are inline (as the map shows).
class SceneReplayTimeController : public Sk8::IgnoreInputTimeController
{
public:
    // 0x82F6C1B0
    SceneReplayTimeController(Scene *pScene, const Sk8::IDataSysClient &datasys, unsigned int startframe, unsigned int endframe)
        : mScene(pScene), mDataSys(datasys), mStartFrame(startframe), mEndFrame(endframe), mCurrentReplayFrame(startframe),
          mScrubPos(0.0f), mTimeDirection(kTimeControllerTimeDirection_Advancing), mStreamFocusStalled(false)
    {
        XCORE_PRINT("Scene", "[Scene] Constructed SceneReplayTimeController\n");
        mFrameUnaccounted = 0.0f;

        // The streamer may already be waiting for its focus area: hold the scene until it has
        // loaded.
        if (GameAssetManagerSingleton::Get().IsStreamFocusStalled())
        {
            mStreamFocusStalled = true;
            StopStreamTimeAdvance();
        }

        // The presentation thread hears when the streamer stalls or catches up.
        mReceiveStreamerStalledMsg = Sk8::SK8App->GetPresThreadBroadcaster().AddHandler(this, &SceneReplayTimeController::ReceiveStreamerStalledMsg, 0);
    }

private:
    Scene *mScene;
    const Sk8::IDataSysClient &mDataSys;
    unsigned int mStartFrame;
    unsigned int mEndFrame;
    unsigned int mCurrentReplayFrame;
    float mScrubPos;                // replay frame the scene time maps to (start frame + time * 60)
    float mFrameUnaccounted;        // fraction of a frame between mCurrentReplayFrame and mScrubPos
    Sk8::ITimeController::eTimeControllerTimeDirection mTimeDirection;
    Hermes::SmartHandle mReceiveStreamerStalledMsg;
    bool mStreamFocusStalled;

public:
    /**
      \brief Hands the scene time back.

      Lets the scene time run again (the stream may have stalled it, see
      StopStreamTimeAdvance); the stalled message handler goes with mReceiveStreamerStalledMsg.
      The owner (the data system, see Scene::Init and Scene::Purge) deletes the controller
      when the scene ends and the replay goes back to real time.
    */
    // 0x82F6C810
    virtual ~SceneReplayTimeController()
    {
        XCORE_PRINT("Scene", "[Scene] Destructed SceneReplayTimeController\n");
        ResumeStreamTimeAdvance();
    }

    // 0x82F6C370
    virtual Sk8::ITimeController::TimeInfo GetTickCount() const
    {
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        XCORE_ASSERT(scenePlayer);
        return ITimeController::TimeInfo(mCurrentReplayFrame, mFrameUnaccounted, scenePlayer->GetDeltaTimeMult(), mTimeDirection);
    }
    // 0x82F5E4F8
    void ResumeStreamTimeAdvance()
    {
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        XCORE_ASSERT(scenePlayer);
        scenePlayer->SetStreamTimeMult(1.0f);
    }
    // 0x82F5E608
    void StopStreamTimeAdvance()
    {
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        XCORE_ASSERT(scenePlayer);
        scenePlayer->SetStreamTimeMult(0.0f);
    }

    // 0x82F6C360
    virtual bool IsInReplay() const
    {
        return true;
    }

    /// The streamer stalled (holds the scene time) or caught up again (lets it run).
    // 0x82F5E718
    void ReceiveStreamerStalledMsg(const cMsgStreamerStalledPresToPres &msg)
    {
        if (msg.GetStreamerIsStalled())
        {
            StopStreamTimeAdvance();
        }
        else
        {
            ResumeStreamTimeAdvance();
        }
    }

    /// Moves the replay to the scene's time (start frame + scene time at 60 frames per second, at
    /// most the end frame), skipping whole frames forward or back; dT is only printed.
    // 0x82F6C488
    virtual void Update(float dT)
    {
        // The stalled streamer caught up: let the scene time run again.
        if (mStreamFocusStalled && !GameAssetManagerSingleton::Get().IsStreamFocusStalled())
        {
            mStreamFocusStalled = false;
            ResumeStreamTimeAdvance();
        }

        const float sceneTimeElapsed = mScene->GetTimeElapsed();
        mScrubPos = sceneTimeElapsed * 60.0f + (float)mStartFrame;
        if (mScrubPos > (float)mEndFrame)
        {
            mScrubPos = (float)mEndFrame;
        }

        // Whole frames to skip (rounded down) and the fraction left over for GetTickCount.
        const float frameDiff = mScrubPos - (float)mCurrentReplayFrame;
        const int frameDelta = (int)rw::math::vpu::Floor(rw::math::vpu::VecFloat(frameDiff));
        mFrameUnaccounted = frameDiff - (float)frameDelta;

        if (frameDelta > 0)
        {
            mCurrentReplayFrame = mDataSys.SkipForward(mCurrentReplayFrame, frameDelta);
            mTimeDirection = kTimeControllerTimeDirection_Advancing;
        }
        else if (frameDelta < 0)
        {
            mCurrentReplayFrame = mDataSys.SkipBackward(mCurrentReplayFrame, -frameDelta);
            mTimeDirection = kTimeControllerTimeDirection_Rewinding;
        }

        if (kNISReplayTimePrint)
        {
            XCORE_PRINT("Scene", "[Scene] dT %f\n", dT);
            XCORE_PRINT("Scene", "[Scene] sceneTimeElapsed %f\n", sceneTimeElapsed);
            XCORE_PRINT("Scene", "[Scene] mScrubPos %f\n", mScrubPos);
            XCORE_PRINT("Scene", "[Scene] frameDelta %d\n", frameDelta);
            XCORE_PRINT("Scene", "[Scene] mFrameUnaccounted %f\n", mFrameUnaccounted);
            XCORE_PRINT("Scene", "[Scene] mCurrentReplayFrame %d\n", mCurrentReplayFrame);
            XCORE_PRINT("Scene", "[Scene] end of update *****\n");
        }
    }

    // Declared by the PDB, never emitted: no bodies.
    void SetCurrentFrame(unsigned int);

    void SetStartFrame(unsigned int);

    void SetEndFrame(unsigned int);
};

typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/// Shortest replay scene, in seconds (a shorter replay range is stretched to it).
#define SCENE_MIN_REPLAY_LENGTH 1.5f

enum
{
    /// cMsgNISChallengeNotify notification ID: the challenge-win scene ended; show the photo view.
    kNISNotificationPhotoView = 2,
    /// cMsgNISFEEvent ID: no front end NIS event (clears the current one).
    kNISFEEventNone = 0
};

/**
  \brief Creates a stopped scene that controls every game system except the replay and the world
         render (Init reads the rest from the scene directory).
  \param sceneHash    Hash of the scene's name.
  \param cameraTrack  Camera track to play.
  \note               Init frees the view scene of the front end and the streamer too.
*/
// 0x82F67D68
Scene::Scene(unsigned int sceneHash, int cameraTrack)
    : mInstanceID(0)
    , mPlayState(PLAY_STATE_STOPPED)
    , mCameraFinished(false)
    , mTimeElapsed(0.0f)
    , mTimeLength(0.0f)
    , mSceneType(SCENE_TYPE_NONE)
    , mSceneHash(sceneHash)
    , mCameraTrack(cameraTrack)
    , mIsControllingSimulation(true)
    , mIsControllingFrontEnd(true)
    , mIsControllingReplay(false)
    , mIsControllingStreamer(true)
    , mIsControllingCamera(true)
    , mIsControllingPostFX(true)
    , mIsControllingAudio(true)
    , mIsControllingWorldRender(false)
    , mIsControllingSubtitler(true)
    , mEditorWaitForQueuing(false)
    , mSubtitler(NULL)
{
}

// 0x82F67E00
Scene::~Scene()
{
}

/**
  \brief Swaps the animation of one entity of the scene.
  \param entityIndex    The entity (in the order AddEntity added them); none when out of range.
  \param animDBName     Animation database of the new animation.
  \param animPlayName   The new animation.
*/
// 0x82F59870
void Scene::SwapAnimation(unsigned int entityIndex, const char *animDBName, const char *animPlayName)
{
    unsigned int index = 0;
    for (eastl::vector<IEntity *, xcore::eastl_alloc<39> >::iterator it = mSceneEntities.begin(); it != mSceneEntities.end(); ++it)
    {
        IEntity *entity = *it;
        if (index == entityIndex)
        {
            entity->SwapAnimation(animDBName, animPlayName);
            return;
        }
        ++index;
    }
}

/**
  \brief Adds an entity to the scene (the scene directory's AddEntities calls it): initializes it
         and keeps it until Purge.
  \param entity  The entity; the scene deletes it in Purge.

  Init then places it (SetSceneTransform) and sets its time.
*/
// 0x82F7DB48
void Scene::AddEntity(IEntity *entity)
{
    entity->Init();
    mSceneEntities.push_back(entity);
}

/**
  \brief The transform of a scene placed at location, facing from orientation towards the
         origin: the rows hold the transposed right, up and forward axes, then location.
  \param transform    Receives the transform.
  \param location     Position of the scene.
  \param orientation  Point the scene faces away from (forward is -orientation).
  \note               Init uses it for the scene and for the ICE camera's start.
*/
// 0x82F598D8
void Scene::ComputeTransform(rw::math::vpu::Matrix44 &transform, const rw::math::vpu::Vector3 &location, const rw::math::vpu::Vector3 &orientation)
{
    // zaxis (forward) points from orientation towards the origin; xaxis (right) is
    // perpendicular to world up (y) and zaxis; yaxis (up) completes the basis.
    const rw::math::vpu::Vector3 zaxis = rw::math::vpu::Normalize(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f) - orientation);
    const rw::math::vpu::Vector3 xaxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), zaxis));
    const rw::math::vpu::Vector3 yaxis = rw::math::vpu::Cross(zaxis, xaxis);
    const rw::math::vpu::VecFloat zero(0.0f);

    // The axes go into the columns (the rotation is transposed), the location into the last
    // row; the rotation rows' w is zero.
    transform = rw::math::vpu::Matrix44(xaxis.GetX(), yaxis.GetX(), zaxis.GetX(), zero,
                                        xaxis.GetY(), yaxis.GetY(), zaxis.GetY(), zero,
                                        xaxis.GetZ(), yaxis.GetZ(), zaxis.GetZ(), zero,
                                        location.GetX(), location.GetY(), location.GetZ(), rw::math::vpu::VecFloat(1.0f));
}

/**
  \brief Sets the scene up from its scene directory entry and takes control of the game systems
         it controls: the replay (a SceneReplayTimeController over the replay's frames), the
         camera (the ICE camera, at the scene camera's start), the streamer, post effects and
         light rig, audio, the world render and the subtitles. The scene's entities are added
         (AddEntities) and placed at the scene's transform, at time 0.
  \param instanceID  The scene player's instance of this scene (0: none, no camera connect).
  \return            Whether the scene directory knows the scene.

  Purge gives every system back.
*/
// 0x82F7E6E8
bool Scene::Init(unsigned int instanceID)
{
    mInstanceID = instanceID;
    ClearFreezeTimeControl();

    SceneBinDirectory *sceneDirectory = SceneManagerSingleton::Get().GetImpl()->Directory();
    SceneBinProperties_t *properties = sceneDirectory->GetSceneProperties(mSceneHash);

    // A scene the scene bin does not list cannot play.
    if (properties == NULL)
    {
        return false;
    }

    // The scene bin's type byte is an eSceneType.
    mSceneType = (eSceneType)properties->mType;

    // The view scene (the trickbook's character view) leaves the front end and the streamer
    // alone.
    if (sceneDirectory->ConvertStringToSceneHash("ViewScene") == mSceneHash)
    {
        mIsControllingFrontEnd = false;
        mIsControllingStreamer = false;
    }

    // The scene's place in the world; Init places the entities at mTransform below.
    mLocation = rw::math::vpu::Vector3(properties->mLocationX, properties->mLocationY, properties->mLocationZ);
    mOrientation = rw::math::vpu::Vector3(properties->mOrientationX, properties->mOrientationY, properties->mOrientationZ);
    ComputeTransform(mTransform, mLocation, mOrientation);

    // The scene starts at time 0 and lasts the scene bin's length (a replay scene: the
    // replay's, below).
    mTimeElapsed = 0.0f;
    mTimeLength = properties->mLength;
    mIsControllingReplay = properties->mIsReplayOn > 0;

    // In the ICE editor the console variable decides whether subtitles show.
    if (TheICEManager.IsEditorOn())
    {
        mIsControllingSubtitler = kNISSubtitlesWithinICE;
    }

    if (mIsControllingFrontEnd && TheICEManager.IsEditorOn())
    {
        // Nothing in this build: the editor's front end handling is compiled out, only the
        // tests remain.
    }

    // A replay scene plays the replay recorded so far (the scene player's replay range)
    // under a SceneReplayTimeController; the scene lasts as long as the replay, at least
    // SCENE_MIN_REPLAY_LENGTH seconds.
    if (mIsControllingReplay)
    {
        // The replay range the scene player recorded; a frame lasts kUpdateTime.
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        unsigned int startFrame = scenePlayer->GetReplayStartFrame();
        const unsigned int endFrame = scenePlayer->GetReplayEndFrame();
        float replayLength = (int)(endFrame - startFrame) * kUpdateTime;

        // In the ICE editor a replay longer than the scene plays only its last mTimeLength
        // seconds.
        if (TheICEManager.IsEditorOn())
        {
            if (replayLength > mTimeLength)
            {
                // Keep the end of the replay, move its start.
                startFrame = endFrame - (int)(mTimeLength * 60.0f);
                replayLength = (int)(endFrame - startFrame) * kUpdateTime;
                XCORE_PRINT("Scene", "[Scene] ICE Replay scene length is %f seconds\n", replayLength);
            }
        }

        // A very short replay is stretched to the minimum scene length.
        if (replayLength < SCENE_MIN_REPLAY_LENGTH)
        {
            mTimeLength = SCENE_MIN_REPLAY_LENGTH;
            XCORE_PRINT("Scene", "[Scene] Replay scene length is %f seconds (clamped to minimum)\n", SCENE_MIN_REPLAY_LENGTH);
        }
        else
        {
            mTimeLength = replayLength;
            XCORE_PRINT("Scene", "[Scene] Replay scene length is %f seconds\n", replayLength);
        }

        Presentation *presentation = Presentation::Get();
        presentation->GetDataSys().SetTimeController(new SceneReplayTimeController(this, presentation->GetDataSys(), startFrame, endFrame));
    }

    // The scene's entities, placed at the scene and at its start.
    sceneDirectory->AddEntities(mSceneHash, this);
    for (eastl::vector<IEntity *, xcore::eastl_alloc<39> >::iterator it = mSceneEntities.begin(); it != mSceneEntities.end(); ++it)
    {
        (*it)->SetSceneTransform(mTransform);
    }
    SetTimeElapsed(0.0f);

    if (mIsControllingCamera && mInstanceID != 0)
    {
        ISceneNotify *notify = SceneManagerSingleton::Get().GetImpl()->GetNotify();
        if (notify != NULL)
        {
            notify->CameraControlConnect(mInstanceID);
        }
    }

    // The ICE camera starts at the scene camera's start (its eye position and look
    // direction at time 0), else where the game camera is.
    if (mIsControllingCamera)
    {
        SceneCamera *sceneCamera = SceneManagerSingleton::Get().GetImpl()->Camera();
        CameraPresentation &cameraPresentation = Presentation::Get()->GetCameraPresentation();

        rw::math::vpu::Vector3 camEyepos;
        rw::math::vpu::Vector3 camLookpos;
        rw::math::vpu::Vector3 camLookdir;
        float camFOV;
        if (sceneCamera->GetCameraComponentsAtTimeZero(mSceneHash, camEyepos, camLookpos, camLookdir, camFOV))
        {
            rw::math::vpu::Matrix44 camTransform;
            ComputeTransform(camTransform, camEyepos, camLookdir);
            if (!TheICEManager.IsEditorOn())
            {
                cameraPresentation.StartICECamera();
            }
            cameraPresentation.SetICEMatrix(rw::math::vpu::Matrix44Affine(camTransform));
        }
        else
        {
            const rw::math::vpu::Matrix44Affine camTransform = cameraPresentation.GetMatrix();
            if (!TheICEManager.IsEditorOn())
            {
                cameraPresentation.StartICECamera();
            }
            cameraPresentation.SetICEMatrix(camTransform);
        }
    }

    // The streamer loads around the camera (or stays where it is while the scene player
    // freezes it); in the ICE editor the editor drives it.
    if (mIsControllingStreamer && !TheICEManager.IsEditorOn())
    {
        if (SceneManagerSingleton::Get().GetImpl()->Player()->IsFreezingStreamer())
        {
            const rw::math::vpu::Vector3 cameraPosition = Presentation::Get()->GetCameraPresentation().GetPosition();
            GameAssetManagerSingleton::Get().MoveStreamFocus(cameraPosition);
            Presentation::Get()->GetDataSys().SetStreamerController(CreateFrozenStreamerController());
        }
        else
        {
            Presentation::Get()->GetDataSys().SetStreamerController(CreateCameraStreamerController());
        }
    }
    else if (TheICEManager.IsEditorOn())
    {
        ISceneNotify *notify = SceneManagerSingleton::Get().GetImpl()->GetNotify();
        if (notify != NULL)
        {
            notify->StreamerControlConnect(mInstanceID);
        }
    }

    if (mIsControllingPostFX && !TheICEManager.IsEditorOn())
    {
        Presentation::Get()->GetPostfxPresentation().StartICEPostfx();
        Presentation::Get()->GetLightRigPresentation().StartICELightRig();
    }

    if (mIsControllingAudio && !TheICEManager.IsEditorOn())
    {
        AudioSystemSingleton::Get().NotifyNISPlaybackStart(mSceneType);
    }

    if (mIsControllingWorldRender)
    {
        WorldPresEntity::DisableWorldPresEntityRender();
    }

    if (mIsControllingSubtitler)
    {
        const char *sceneName = sceneDirectory->GetSceneNamePtr(mSceneHash);
        if (sceneName != NULL)
        {
            mSubtitler = new (kMemCategory_Scene, "SceneSubtitler", EA::Allocator::MEM_PERM) FE::SubTitler(sceneName);
            mSubtitler->Start();
        }
    }

    return true;
}

/**
  \brief Ends the scene: purges and deletes its entities (last first) and gives the systems it
         controlled back to the game (subtitles, world render, audio, post effects and light
         rig, streamer, camera, replay).

  The scene player calls it when the scene ends (after Stop).
*/
// 0x82F5E738
void Scene::Purge()
{
    for (int i = (int)mSceneEntities.size() - 1; i >= 0; --i)
    {
        mSceneEntities[i]->Purge();
        delete mSceneEntities[i];
    }
    mSceneEntities.clear();

    // Then every system Init took, in about the reverse order.

    if (mIsControllingSubtitler)
    {
        if (mSubtitler != NULL)
        {
            delete mSubtitler;
            mSubtitler = NULL;
        }
    }

    if (mIsControllingWorldRender)
    {
        WorldPresEntity::EnableWorldPresEntityRender();
    }

    if (mIsControllingAudio && !TheICEManager.IsEditorOn())
    {
        AudioSystemSingleton::Get().NotifyNISPlaybackFinish();
    }

    if (mIsControllingPostFX && !TheICEManager.IsEditorOn())
    {
        Presentation::Get()->GetLightRigPresentation().EndICELightRig();
        Presentation::Get()->GetPostfxPresentation().EndICEPostfx();
    }

    if (mIsControllingStreamer && !TheICEManager.IsEditorOn())
    {
        Presentation::Get()->GetDataSys().SetStreamerController(CreateGameStreamerController());
    }
    else if (TheICEManager.IsEditorOn())
    {
        ISceneNotify *notify = SceneManagerSingleton::Get().GetImpl()->GetNotify();
        if (notify != NULL)
        {
            notify->StreamerControlDisconnect(mInstanceID);
        }
    }

    // Unlike Init's connect, the camera disconnect does not depend on the instance ID.
    if (mIsControllingCamera)
    {
        ISceneNotify *notify = SceneManagerSingleton::Get().GetImpl()->GetNotify();
        if (notify != NULL)
        {
            notify->CameraControlDisconnect(mInstanceID);
        }
    }

    if (mIsControllingCamera && !TheICEManager.IsEditorOn())
    {
        Presentation::Get()->GetCameraPresentation().EndICECamera();
    }

    // The replay goes back to real time; in the ICE editor it stays at the last frame written.
    if (mIsControllingReplay)
    {
        if (!TheICEManager.IsEditorOn())
        {
            Presentation *presentation = Presentation::Get();
            presentation->GetDataSys().SetTimeController(new RealTimeController(presentation->GetDataSys()));
        }
        else
        {
            Presentation *presentation = Presentation::Get();
            presentation->GetDataSys().SetTimeController(new ICEEditorDummyTimeController(presentation->GetDataSys().GetLastFrameNumberWritten()));
        }
    }
}

/// Nothing to prepare (Init sets the scene up).
// 0x82F573D0
void Scene::Prepare()
{
}

/// Whether the scene plays (neither stopped nor paused).
// 0x82F573D8
bool Scene::IsPlaying()
{
    return mPlayState != PLAY_STATE_STOPPED && mPlayState != PLAY_STATE_PAUSED;
}

/// Whether the scene is paused.
// 0x82F57408
bool Scene::IsPaused()
{
    return mPlayState == PLAY_STATE_PAUSED;
}

/// Starts (binds the scene to the game) or resumes playing.
// 0x82F67E88
void Scene::Play()
{
    ChangePlayState(PLAY_STATE_PLAYING);
}

/// Pauses the scene (a playing scene unbinds).
// 0x82F67F50
void Scene::Pause()
{
    ChangePlayState(PLAY_STATE_PAUSED);
}

/// Resumes a paused scene (as Play).
// 0x82F67FF0
void Scene::UnPause()
{
    ChangePlayState(PLAY_STATE_PLAYING);
}

/// Stops the scene (a playing scene unbinds).
// 0x82F680B8
void Scene::Stop()
{
    ChangePlayState(PLAY_STATE_STOPPED);
}

/// The scene camera has finished: Update ends the scene.
// 0x82F57428
void Scene::HandleCameraFinished()
{
    mCameraFinished = true;
}

/**
  \brief Sets the scene time and moves every entity to it.
  \param time  Seconds from the start of the scene.
*/
// 0x82F59B70
void Scene::SetTimeElapsed(float time)
{
    mTimeElapsed = time;
    for (eastl::vector<IEntity *, xcore::eastl_alloc<39> >::iterator it = mSceneEntities.begin(); it != mSceneEntities.end(); ++it)
    {
        (*it)->SetTime(mTimeElapsed);
    }
}

/// Empty in this build.
// 0x82F57438
void Scene::ResetTime()
{
}

/**
  \brief Advances the scene time and every entity.
  \param deltaTime  Seconds to advance.
*/
// 0x82F59BF8
void Scene::AddTime(float deltaTime)
{
    mTimeElapsed += deltaTime;
    for (eastl::vector<IEntity *, xcore::eastl_alloc<39> >::iterator it = mSceneEntities.begin(); it != mSceneEntities.end(); ++it)
    {
        (*it)->AddTime(deltaTime);
    }
}

/// Clears the camera-finished flag and the scene player's freeze: scene time runs at normal rate.
// 0x82F5EC38
void Scene::ClearFreezeTimeControl()
{
    mCameraFinished = false;
    ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
    XCORE_ASSERT(scenePlayer);
    scenePlayer->SetSceneTimeMult(1.0f);
    scenePlayer->SetFreezeTimeMult(1.0f);
    scenePlayer->SetFreezeResetCounter(0.0f);
}
// 0x82F68158
void Scene::Update(float deltaTime)
{
    if (IsPlaying())
    {
        // The scene player scales the scene's time (freezes, slow motion).
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        XCORE_ASSERT(scenePlayer);

        if (!mEditorWaitForQueuing)
        {
            const float sceneDeltaTime = scenePlayer->GetDeltaTimeMult() * deltaTime;
            AddTime(sceneDeltaTime);
            if (mSubtitler != NULL)
            {
                // The subtitler counts milliseconds.
                mSubtitler->Update((unsigned int)(sceneDeltaTime * 1000.0f));
            }

            // Once the scene camera has finished (and time runs): a challenge-win scene freezes
            // and tells the challenge system to show the photo view; any other scene stops.
            if (scenePlayer->GetDeltaTimeMult() > 0.0f && mCameraFinished)
            {
                if (mSceneType == SCENE_TYPE_CHALLENGE_WIN)
                {
                    if (!TheICEManager.IsEditorOn())
                    {
                        scenePlayer->SetFreezeTimeMult(0.0f);

                        cMsgNISChallengeNotify msg(kNISNotificationPhotoView);
                        SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                        XCORE_PRINT("Scene", "[Scene] Sent photo view mode message\n");
                    }
                }
                else
                {
                    // Any other scene ends with its camera.
                    XCORE_PRINT("Scene", "[Scene] Stopping\n");
                    Stop();
                }
            }
        }
        else
        {
            // The ICE editor is still queuing the scene (QueuingStart).
            QueuingCheck();
        }
    }
}
// 0x82F57440
bool Scene::IsQueuing()
{
    return mEditorWaitForQueuing;
}
// 0x82F5ED98
void Scene::QueuingStart()
{
    XCORE_PRINT("Scene", "[Scene] Editor waiting for queuing %f\n", mTimeElapsed);
    ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
    XCORE_ASSERT(scenePlayer);
    mEditorWaitForQueuing = true;
    scenePlayer->AudioQueueForStart(mSceneHash);
    scenePlayer->FERequestPreload(mSceneHash);
}
// 0x82F5EEE8
void Scene::QueuingReady()
{
    XCORE_PRINT("Scene", "[Scene] Editor done queuing %f\n", mTimeElapsed);
    mEditorWaitForQueuing = false;
    if (mIsControllingAudio)
    {
        AudioSystemSingleton::Get().NotifyNISPlaybackStart(mSceneType);
    }
    TheICEManager.GetChannelManager()->OnTakeStart();
}

/// While queuing: once the scene's audio and front end are ready, QueuingReady.
// 0x82F5EFD8
void Scene::QueuingCheck()
{
    if (mEditorWaitForQueuing)
    {
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        if (scenePlayer->IsAudioReadyForStart() && scenePlayer->IsFEPreloaded())
        {
            QueuingReady();
        }
    }
}

/// Stops waiting for queuing.
// 0x82F5F0C8
void Scene::QueuingKill()
{
    if (mEditorWaitForQueuing)
    {
        // Nothing to cancel: the audio and front end requests stay, the next QueuingStart
        // asks again.
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        XCORE_ASSERT(scenePlayer);
        mEditorWaitForQueuing = false;
    }
}
// 0x82F5F190
void Scene::BindToGame()
{
    ClearFreezeTimeControl();
    // The scene starts or resumes playing.
    XCORE_PRINT("Scene", "[Scene] BindToGame\n");

    // The take's time, or the scene's while ICE has no camera take.
    if (!TheICEManager.IsEditorOn())
    {
        ICETake *cameraTake = TheICEManager.GetCameraTake();
        if (cameraTake != NULL)
        {
            if (cameraTake->GetParameter() == 0.0f)
            {
                TheICEManager.GetChannelManager()->OnTakeStart();
            }
        }
        else if (mTimeElapsed == 0.0f)
        {
            TheICEManager.GetChannelManager()->OnTakeStart();
        }
    }
    else
    {
        // The editor first waits for the scene's audio and front end (QueuingReady starts the
        // take).
        ICETake *cameraTake = TheICEManager.GetCameraTake();
        const float time = (cameraTake != NULL) ? cameraTake->GetParameter() : mTimeElapsed;
        if (time == 0.0f)
        {
            QueuingStart();
        }
    }
}

/**
  \brief The scene stops or pauses: scene time at normal rate and no queuing.

  In the ICE editor the scene's audio stops (outside the editor Purge stops it) and the
  front end clears its NIS event: the editor keeps the scene loaded while it is stopped
  or paused, so these are undone here rather than in Purge.

  BindToGame is the opposite.
*/
// 0x82F64670
void Scene::UnBindToGame()
{
    XCORE_PRINT("Scene", "[Scene] UnBindToGame\n");
    ClearFreezeTimeControl();
    QueuingKill();

    if (mIsControllingAudio && TheICEManager.IsEditorOn())
    {
        AudioSystemSingleton::Get().NotifyNISPlaybackFinish();
    }

    // In the editor the front end also clears the NIS event (an overlay of the take) the
    // scene may have shown.
    if (mIsControllingFrontEnd && TheICEManager.IsEditorOn())
    {
        // Event kNISFEEventNone clears the current event; the front end hears it on its own
        // broadcaster.
        XCORE_PRINT("Scene", "[Scene] UnBind cMsgNISFEEvent %d\n", kNISFEEventNone);
        cMsgNISFEEvent msg(kNISFEEventNone);
        FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
    }
}
// 0x82F64810
void Scene::ChangePlayState(Scene::ePlayState new_state)
{
    switch (mPlayState)
    {
    case PLAY_STATE_STOPPED:
    {
        // A stopped scene can pause (no binding) or start playing (bound first).
        switch (new_state)
        {
        case PLAY_STATE_STOPPED:
        {
            // Already stopped.
            break;
        }
        case PLAY_STATE_PAUSED:
        {
            // Paused before it ever played: nothing to bind.
            mPlayState = PLAY_STATE_PAUSED;
            break;
        }
        case PLAY_STATE_PLAYING:
        {
            // Bound to the game before the state changes.
            BindToGame();
            mPlayState = PLAY_STATE_PLAYING;
            break;
        }
        default:
        {
            // Not a play state.
            XCORE_ASSERT(false);
            break;
        }
        }
        break;
    }
    case PLAY_STATE_PAUSED:
    {
        // A paused scene is not bound: it stops as it is or binds again to play.
        switch (new_state)
        {
        case PLAY_STATE_STOPPED:
        {
            mPlayState = PLAY_STATE_STOPPED;
            break;
        }
        case PLAY_STATE_PAUSED:
        {
            // Already paused.
            break;
        }
        case PLAY_STATE_PLAYING:
        {
            // The state changes before the scene binds again.
            mPlayState = PLAY_STATE_PLAYING;
            BindToGame();
            break;
        }
        default:
        {
            // Not a play state.
            XCORE_ASSERT(false);
            break;
        }
        }
        break;
    }
    case PLAY_STATE_PLAYING:
    {
        // A playing scene is bound to the game: stopping or pausing unbinds it (after the
        // state has changed).
        switch (new_state)
        {
        case PLAY_STATE_STOPPED:
        {
            // Stopped for good (the scene player purges it).
            mPlayState = PLAY_STATE_STOPPED;
            UnBindToGame();
            break;
        }
        case PLAY_STATE_PAUSED:
        {
            // Paused: UnPause binds it again.
            mPlayState = PLAY_STATE_PAUSED;
            UnBindToGame();
            break;
        }
        case PLAY_STATE_PLAYING:
        {
            // Already playing.
            break;
        }
        default:
        {
            // Not a play state.
            XCORE_ASSERT(false);
            break;
        }
        }
        break;
    }
    default:
    {
        XCORE_ASSERT(false);
        break;
    }
    }
}

} // namespace Scene
} // namespace Sk8
