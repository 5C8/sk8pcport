// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera manager: creates the game and debug cameras and the game camera controllers, updates the controllers
/// (in jobs or inline) and copies their frames into the camera channels (the game camera and the replay cameras).

#include "cameramanager.h"

#include "basiccamera.h"
#include "cameraattribmanager.h"
#include "be/be.h"
#include "be/be_game.h"
#include "camera/controllers/game/framecomposer.h"
#include "camera/controllers/game/gamecameracontroller.h"
#include "debug/debugoverlay.h"
#include "EASTL/algorithm.h"
#include "entity/actor.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "physics/physicsisland.h"
#include "physics/phystypes.h"
#include "presentation/presentation.h"
#include "presentation/PresentationObjects.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"

#include <stdio.h>
#include <string.h>
#include <xboxmath.h>

// Attribute collection keys (StringToKey of the names; the same defines as CameraAttribManager.cpp).
#define CAMERA_EDITOR_KEY           0x844B635FFF81B46Aull   // "editor"
#define CAMERA_DYNAMICS_KEY         0x31734B9D0805149Bull   // "dynamics"
#define CAMERA_DEFAULT_KEY          0xD7EDBD362D7D2152ull   // "default"

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > TheJobManager;

/// The names of the cameras (eCameraID), shown for two seconds after a switch.
static const char kModeText[2][32] = { "Game Camera", "Debug Camera" };
static cVarEnumRef kCameraID("Camera", "kCameraID", "Camera Mode", 0, "Game Camera,Debug Camera,", NULL);
namespace Sk8 {
namespace Camera {

static cVarBoolRef kbDebugChannels("Camera_Debug", "kbDebugChannels", "Show channel debug", false, NULL);
static cVarBoolRef kbDisableReplayGameCameras("Camera", "kbDisableReplayGameCameras", "Disable replay cameras", false, NULL);
static cVarBoolRef kbEnableMultithreadedCamera("Camera", "kbEnableMultithreadedCamera", "Enable multithreaded camera", true, NULL);
static cVarBoolRef kbPickValidReplayCameraOnly("Camera", "kbPickValidReplayCameraOnly", "Pick from valid replay cameras only", true, NULL);

/// Channel debug text: left edge, top line and line spacing (pixels).
enum
{
    kChannelDebugX = 100,
    kChannelDebugY = 300,
    kChannelDebugLineHeight = 20,
};

/// Frames a replay channel keeps a camera it switched to before it may switch again.
static const int kReplayCameraMinFrames = 90;

/// How long the camera name stays on screen after a switch (seconds).
static const float kModeTextTime = 2.0f;

/**
  \brief Creates the game camera and the debug camera, the five debug cameras, and the jobs that update the game
         camera controllers; the controllers themselves come with the local skater (OnLocalSkaterChanged).
*/
// 0x829AABC0
CameraManager::CameraManager()
: mAttribsPresentationManager(CAMERA_DEFAULT_KEY, 0)
, mCameraAttribManager(NULL)
, mCurrentCameraID(eCameraID_Game)
, mTimeSinceModeSwitch(2000.0f)
, mAttribsDynamics(CAMERA_DYNAMICS_KEY, 0)
, mAttribsEditor(CAMERA_EDITOR_KEY, 0)
, mInFrontEnd(false)
, mJobsInProgress(false)
{
    for (int i = 0; i < eCameraID_Count; ++i)
        mCameraList.push_back(new (kMemCategory_Camera, "BasicCamera", EA::Allocator::MEM_PERM) BasicCamera());

    for (int i = 0; i < eDebugCameraID_Count; ++i)
        mDebugCameras.push_back(new (kMemCategory_Camera, "BasicCamera", EA::Allocator::MEM_PERM) BasicCamera());

    mCurrentCameraID = eCameraID_Game;
    mChannels[0].mCameraIndex = 0;
    mCameraIndexOverride = -1;
}

/**
  \brief Destroys the game camera controllers and the cameras.
*/
// 0x829ADF40
CameraManager::~CameraManager()
{
    DestroyGameCameraControllers();
#line 89
    XCORE_ASSERT(mGameCameraControllerList.empty());

    eastl::for_each(mCameraList.begin(), mCameraList.end(), xcore::DeleteItem());
    mCameraList.clear();

    eastl::for_each(mDebugCameras.begin(), mDebugCameras.end(), xcore::DeleteItem());
    mDebugCameras.clear();
}

/**
  \brief Creates the camera attribute manager and starts watching the skater manager.
*/
// 0x829ACB18
void CameraManager::Init()
{
    mCameraAttribManager = new (kMemCategory_Camera, "CameraAttribManager", EA::Allocator::MEM_PERM) CameraAttribManager();

    TheSimulation::Get().GetSkaterManager().AddObserver(this);
}

/**
  \brief Stops watching the skater manager and destroys the game camera controllers and the attribute manager.
*/
// 0x829AE0C8
void CameraManager::Purge()
{
    TheSimulation::Get().GetSkaterManager().RmvObserver(this);

    DestroyGameCameraControllers();

    delete mCameraAttribManager;
    mCameraAttribManager = NULL;
}

/**
  \brief Per-frame update: rereads changed attributes, updates the global condition data, follows the kCameraID
         console variable, updates the game camera controllers and points the game camera at the primary
         controller's frame.
  \param dT  The frame time (seconds).
*/
// 0x829B02E8
void CameraManager::Update(float dT)
{
    mCameraAttribManager->Update();
    mGlobalConditionData.Update();

    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);

    const CameraManager::eCameraID cameraID = static_cast<CameraManager::eCameraID>(static_cast<int>(kCameraID));
    if (mCurrentCameraID != cameraID)
        SwitchCameraMode(cameraID);

    UpdateGameCameraControllers(dT);

    if (mTimeSinceModeSwitch < kModeTextTime)
    {
        const CameraManager::eCameraID currentCameraID = mCurrentCameraID;
        TheDebugOverlay::Get().DrawText2D(570, 600, xcore::tRGBA::kWhite, true, kModeText[currentCameraID]);
    }

    const GameCameraController *controller = GetPrimaryGameCameraController();
    if (controller != NULL)
    {
        const CameraFrame &frame = controller->GetFrame();
        mCameraList[eCameraID_Game]->SetMatrix(frame.GetMatrix());
        mCameraList[eCameraID_Game]->SetFOVY(frame.GetFOV());
        mCameraList[eCameraID_Game]->SetNearPlane(frame.GetNearPlane());
    }

    mTimeSinceModeSwitch += dT;
}

/**
  \brief The vertical field of view of a lens.
  \param lensSize     The lens (focal) length.
  \param mediumSize   The size of the film (the diagonal the lens covers).
  \param aspectRatio  Width over height.
  \return             The vertical field of view (degrees).
*/
// 0x82966450
float CameraManager::GetVerticalFOVFromLensSize(float lensSize, float mediumSize, float aspectRatio)
{
    // The diagonal field of view of the lens, in degrees.
    const float halfAngle = rw::math::vpu::ATan(rw::math::vpu::VecFloat(mediumSize / (lensSize * 2.0f)));
    const float diagonalFOV = halfAngle * (2.0f * rw::math::fpu::RADIANS_TO_DEGREES);
    // Splits the diagonal by aspectRatio + 1 (not aspectRatio squared + 1: GetLensSizeFromVerticalFOV inverts it).
    const float fovY = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(diagonalFOV * diagonalFOV / (aspectRatio + 1.0f)));
    return fovY;
}

/**
  \brief The lens length that gives a vertical field of view (the inverse of GetVerticalFOVFromLensSize).
  \param fovY         The vertical field of view (degrees).
  \param mediumSize   The size of the film.
  \param aspectRatio  Width over height.
  \return             The lens length.
*/
// 0x82966560
float CameraManager::GetLensSizeFromVerticalFOV(float fovY, float mediumSize, float aspectRatio)
{
    const float fovRadians = fovY * rw::math::fpu::DEGREES_TO_RADIANS;
    const float diagonalFOV = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat((aspectRatio + 1.0f) * fovRadians * fovRadians));
    const float lensSize = rw::math::vpu::VecFloat(mediumSize) / (rw::math::vpu::VecFloat(2.0f) * rw::math::vpu::Tan(rw::math::vpu::VecFloat(diagonalFOV * 0.5f)));
    return lensSize;
}

/**
  \brief Switches between the game and the debug camera; the debug camera starts where the game camera is.
  \param id  The camera to use.
*/
// 0x82975A70
void CameraManager::SwitchCameraMode(CameraManager::eCameraID id)
{
    if (mCurrentCameraID != id)
    {
        mCurrentCameraID = id;
        mTimeSinceModeSwitch = 0.0f;

        if (id == eCameraID_Debug)
            mCameraList[eCameraID_Debug]->SetMatrix(mCameraList[eCameraID_Game]->GetMatrix());
    }
}

/**
  \brief Prints a skater observer notification with the actor and the primary controller's skater.
  \param name   The notification (not printed: the format's "&s" is a typo the original has).
  \param actor  The skater the notification is about.
*/
// 0x82975B48
void CameraManager::SkaterObserverDebug(const char *name, const Sk8::Actor *actor)
{
    const GameCameraController *controller = mGameCameraControllerList.empty() ? NULL : mGameCameraControllerList.front();
    const Sk8::Actor *localPlayer = (controller != NULL) ? controller->GetActor() : NULL;
#line 224
    XCORE_SPAM("&s( 0x%0x ), local player = 0x%0x\n", actor, localPlayer);
}

/**
  \brief ISkaterObserver: a skater was created.
  \param actor  The skater.
*/
// 0x82975C20
void CameraManager::OnSkaterCreated(const Sk8::Actor *actor)
{
    SkaterObserverDebug("CameraManager::OnSkaterCreated", actor);
    SK8_ONLINE(if (GetCameraSkater() == NULL && actor != NULL && Sk8Online::CameraSkater(NULL) == actor) OnLocalSkaterChanged(actor);)
}

/**
  \brief ISkaterObserver: a skater is being destroyed; when the cameras follow it, the controllers go and the
         cameras follow no skater.
  \param actor  The skater.
*/
// 0x829AE1A8
void CameraManager::OnSkaterDestroyed(const Sk8::Actor *actor)
{
    SkaterObserverDebug("CameraManager::OnSkaterDestroyed", actor);

    const GameCameraController *controller = GetPrimaryGameCameraController();
    if (controller != NULL && controller->GetActor() == actor)
    {
        if (mGameCameraControllerList.size() != 0)
            DestroyGameCameraControllers();

        SetLocalSkater(NULL);
    }
}

/**
  \brief ISkaterObserver: the local skater changed; creates the controllers (when there are none) for it.
  \param actor  The new local skater.
*/
// 0x829AE258
void CameraManager::OnLocalSkaterChanged(const Sk8::Actor *actor)
{
    SkaterObserverDebug("CameraManager::OnLocalSkaterChanged", actor);

    CreateGameCameraControllers();

    SK8_ONLINE(actor = Sk8Online::CameraSkater(actor);)
    SetLocalSkater(actor);
}

/**
  \brief The frame of a camera channel (the front end camera frame while in the front end).
  \param index  The channel.
  \return       Its frame.
*/
// 0x829888A0
const CameraFrame &CameraManager::GetCameraFrame(const int index) const
{
    if (mInFrontEnd)
        return mFrontEndCameraFrame;

#line 268
    XCORE_ASSERT(index < int(GetNumActiveCameras()));

    return mChannels[index].mFrame;
}

/**
  \brief Creates the game camera controllers, unless there are some: the gameplay controller on the back end's
         camera set and, unless that set is a replay set, the four replay controllers on the sets replay01-04.
*/
// 0x829ACC00
void CameraManager::CreateGameCameraControllers()
{
#line 276
    XCORE_ASSERT(mCameraAttribManager != 0);

    if (mGameCameraControllerList.empty())
    {
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        const int numControllers = (xcore::strnicmp(gameBackEnd->GetCameraSet(), "replay", 6) == 0) ? 1 : 1 + NUM_REPLAY_CAMERAS;

        for (int i = 0; i < numControllers; ++i)
        {
            char cameraSetName[32];
            bool grindDetectorEnabled;
            Rig::AvoidanceType avoidanceType;

            if (i == 0)
            {
                // The gameplay camera.
                strcpy(cameraSetName, gameBackEnd->GetCameraSet());
                grindDetectorEnabled = true;
                avoidanceType = Rig::eAvoidanceType_SubjectPath;
            }
            else
            {
                sprintf(cameraSetName, "replay%02d", i);
                grindDetectorEnabled = false;
                avoidanceType = Rig::eAvoidanceType_None;
            }

            GameCameraController *controller = new (kMemCategory_Camera, "GameCameraController", EA::Allocator::MEM_PERM) GameCameraController(mCameraAttribManager->GetGameCameraParameters(), NULL, grindDetectorEnabled, avoidanceType, cameraSetName);
            mGameCameraControllerList.push_back(controller);
        }

#line 320
        XCORE_ASSERT(!mGameCameraControllerList.empty());
    }
}

/**
  \brief Destroys the game camera controllers.
*/
// 0x829ACDE0
void CameraManager::DestroyGameCameraControllers()
{
    for (GameCameraControllerList::iterator it = mGameCameraControllerList.begin(); it < mGameCameraControllerList.end(); ++it)
        delete *it;

    mGameCameraControllerList.clear();
}

/**
  \brief Enters the front end: GetCameraFrame returns the front end camera frame.
*/
// 0x829666F0
void CameraManager::StartFrontEnd()
{
    mInFrontEnd = true;
}

/**
  \brief Leaves the front end.
*/
// 0x82966700
void CameraManager::EndFrontEnd()
{
    mInFrontEnd = false;
}

/**
  \brief Sets the camera frame of the front end and hands its matrix to the presentation as the manual camera.
  \param frame  The frame.
*/
// 0x82975C38
void CameraManager::SetFrontEndCameraFrame(const CameraFrame &frame)
{
#line 347
    XCORE_ASSERT_MSG(mInFrontEnd, "Must be in front end to call this function.");

    mFrontEndCameraFrame = frame;
    Presentation::Get()->GetCameraPresentation().SetManualCameraData(frame.GetMatrix());
}

/**
  \brief Makes the global condition data and every game camera controller follow a skater.
  \param actor  The skater, or NULL.
*/
// 0x82988940
void CameraManager::SetLocalSkater(const Sk8::Actor *actor)
{
    mGlobalConditionData.SetActor(actor);

    for (GameCameraControllerList::iterator it = mGameCameraControllerList.begin(); it < mGameCameraControllerList.end(); ++it)
        (*it)->SetActor(actor);
}

/**
  \brief Makes every channel show one camera (Lua Camera.SetGameplayCamera).
  \param index  The camera.
*/
// 0x82988A18
void CameraManager::StartCameraIndexOverride(int index)
{
#line 368
    XCORE_ASSERT(index < (int) GetNumActiveCameras());

    mCameraIndexOverride = index;
}

/**
  \brief Ends StartCameraIndexOverride.
*/
// 0x829667D0
void CameraManager::EndCameraIndexOverride()
{
    mCameraIndexOverride = -1;
}

/**
  \brief Updates the game camera controllers: as one job tree (a job per controller under the root job) when the
         camera is multithreaded, else one after another; then (or once the jobs are done, WaitForJobs) the
         channels.
  \param dT  The frame time (seconds); the jobs use the fixed update time.
*/
// 0x829AFEE8
void CameraManager::UpdateGameCameraControllers(const float dT)
{
#line 380
    XCORE_ASSERT(mCameraAttribManager != 0);

    // Presentation data the controllers submit while updating is dropped until the cameras are ready
    // (GameCameraControllerUpdateFinished).
    Presentation::Get()->GetDataSys().IgnoreSubmissions();

    if (!mGameCameraControllerList.empty())
    {
        const Sk8::Actor *actor = mGameCameraControllerList[0]->GetActor();
        if (actor != NULL)
        {
            Physics::Island &island = actor->GetPhysicsIsland();
            // The camera's collision queries need the skater's collision parts where they are now.
            island.ReinstanceCollisionParts(actor);
        }
    }

    if (kbEnableMultithreadedCamera)
    {
        EA::Jobs::JobScheduler &scheduler = TheJobManager::Get().GetJobScheduler();

        mGameCameraRootJob.Clear();
        mGameCameraRootJob.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
        mGameCameraRootJob.SetPriority(EA::Jobs::JOB_PRIORITY_HIGH);

        const unsigned int numControllers = eastl::min_alt(GetReplayCameraCount() + 1, mGameCameraControllerList.size());

        EA::Jobs::EntryPoint entryPoint(GameCameraJobCallback);
        entryPoint.SetName("GameCamera");
        entryPoint.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
        entryPoint.SetPriority(EA::Jobs::JOB_PRIORITY_HIGH);

        GameCameraControllerList::iterator controller = mGameCameraControllerList.begin();
        for (unsigned int i = 0; i < numControllers; ++i, ++controller)
        {
            EA::Jobs::Job &job = mGameCameraJobs[i];
            job.Clear();
            job.SetEntryPoint(entryPoint);
            // GameCameraJobCallback's param0 and param1: the controller and its index.
            job.SetParam(0, reinterpret_cast<unsigned int>(*controller));
            job.SetParam(1, i);
            mGameCameraRootJob.DependsOn(&job, EA::Jobs::Event::EVENT_WHEN_JOB_END);
        }

        mJobsInProgress = true;
        scheduler.AddTree(mGameCameraRootJob);
    }
    else
    {
        const unsigned int numControllers = eastl::min_alt(GetReplayCameraCount() + 1, mGameCameraControllerList.size());
        for (unsigned int i = 0; i < numControllers; ++i)
            mGameCameraControllerList[i]->Update(dT, i, false);

        GameCameraControllerUpdateFinished();
    }
}

/**
  \brief Job entry point: updates one game camera controller by the fixed update time.
  \param param0  The controller.
  \param param1  Its index.
  \param param2  Unused.
  \param param3  Unused.
*/
// 0x829AFEC8
void CameraManager::GameCameraJobCallback(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3)
{
    reinterpret_cast<GameCameraController *>(param0)->Update(kUpdateTime, param1, false);
}

/**
  \brief Whether the game camera controllers update in jobs (kbEnableMultithreadedCamera).
  \return  The console variable.
*/
// 0x829667E0
bool CameraManager::IsGameCameraMultithreaded()
{
    return kbEnableMultithreadedCamera;
}

/**
  \brief The skater the primary game camera controller follows.
  \return  The skater, or NULL when there are no controllers.
*/
// 0x82975DB8
const Sk8::Actor *CameraManager::GetCameraSkater()
{
    if (mGameCameraControllerList.empty())
        return NULL;
    else
        return (*mGameCameraControllerList.begin())->GetActor();
}

/**
  \brief The opacity the primary game camera controller gives its skater.
  \return  The opacity, or 0 when there are no controllers.
*/
// 0x82975DF0
float CameraManager::GetCameraSkaterOpacity() const
{
    if (mGameCameraControllerList.empty())
        return 0.0f;
    else
        return (*mGameCameraControllerList.begin())->GetOpacity();
}

/**
  \brief The radius of a sphere around the camera that holds the near clipping plane's corners.
  \param aspectRatio         Width over height.
  \param verticalFOVRadians  The vertical field of view (radians).
  \param nearClippingDist    The distance of the near plane.
  \return                    The distance from the camera to a corner of the near plane.
*/
// 0x82975E28
float CameraManager::CalculateCameraCollisionSphereRadius(float aspectRatio, float verticalFOVRadians, float nearClippingDist)
{
    const rw::math::vpu::VecFloat halfHeight = rw::math::vpu::Tan(rw::math::vpu::VecFloat(verticalFOVRadians * 0.5f)) * nearClippingDist;
    const rw::math::vpu::VecFloat halfWidth = halfHeight * aspectRatio;
    const rw::math::vpu::Vector3 corner(halfWidth, halfHeight, rw::math::vpu::VecFloat(nearClippingDist));
    return rw::math::vpu::Magnitude(corner);
}

/**
  \brief Copies each channel's camera frame from its game camera controller (the replay channels first pick a
         valid replay camera), when kbPickValidReplayCameraOnly is on; kbDebugChannels prints the channels.
*/
// 0x82988A90
void CameraManager::UpdateChannels()
{
    if (kbPickValidReplayCameraOnly && !mGameCameraControllerList.empty())
    {
        int textY = kChannelDebugY;
        for (int channelIndex = 0; channelIndex < NUM_GAME_CONTROLLERS; ++channelIndex)
        {
            CameraManager::Channel &channel = mChannels[channelIndex];
            if (channelIndex > 0)
                UpdateReplayChannel(channel, channelIndex);

            const GameCameraController *controller = mGameCameraControllerList[channel.mCameraIndex];
            channel.mFrame = controller->GetFrame();
            if (channel.mJustChangedCamera)
                channel.mFrame.SetHardCut(true);

            if (kbDebugChannels)
            {
                Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                const char *hardCut = channel.mFrame.GetHardCut() ? "HARDCUT" : "";
                const char *cameraValid = mGameCameraControllerList[channelIndex]->GetIsCameraPositionInvalid() ? "N" : "Y";
                overlay.DrawText2D(kChannelDebugX, textY, xcore::tRGBA::kOrange, true, "C%02d: Camera = %d, Timer = %d, JustChanged = %s.  Cam %d valid = %s.  %s",
                                   channelIndex, channel.mCameraIndex, channel.mMinFramesUntilChange, channel.mJustChangedCamera ? "Y" : "N",
                                   channelIndex, cameraValid, hardCut);
            }

            textY += kChannelDebugLineHeight;
        }
    }
}

/**
  \brief Picks the camera of a replay channel: when its timer runs out or its camera position is invalid, the
         next replay camera (from the channel's own, wrapping over 1-4) whose position is valid, else the gameplay
         camera; a change restarts the timer and makes a hard cut.
  \param channel       The channel.
  \param channelIndex  Its index (1-4), where the search starts.
*/
// 0x82975F98
void CameraManager::UpdateReplayChannel(CameraManager::Channel &channel, const int channelIndex)
{
    channel.mJustChangedCamera = false;
    if (channel.mMinFramesUntilChange > 0)
        --channel.mMinFramesUntilChange;

    const bool timerExpired = channel.mMinFramesUntilChange == 0;
    if (mGameCameraControllerList[channel.mCameraIndex]->GetIsCameraPositionInvalid() | timerExpired)
    {
        const int previousCameraIndex = channel.mCameraIndex;
        int cameraIndex = channelIndex;
        int attempt;
        for (attempt = 0; attempt < NUM_REPLAY_CAMERAS; ++attempt)
        {
            if (!mGameCameraControllerList[cameraIndex]->GetIsCameraPositionInvalid())
            {
                channel.mCameraIndex = cameraIndex;
                break;
            }

            // The next replay camera (controllers 1 to 4).
            ++cameraIndex;
            if (cameraIndex >= NUM_GAME_CONTROLLERS)
                cameraIndex = 1;
        }

        // No valid replay camera: show the gameplay camera.
        if (attempt == NUM_REPLAY_CAMERAS)
            channel.mCameraIndex = 0;

        if (channel.mCameraIndex != previousCameraIndex)
        {
            channel.mMinFramesUntilChange = kReplayCameraMinFrames;
            channel.mJustChangedCamera = true;
        }
    }
}

/**
  \brief The number of replay cameras: four when the back end has replays on and kbDisableReplayGameCameras is off.
  \return  The count.
*/
// 0x82966800
unsigned int CameraManager::GetReplayCameraCount() const
{
    if (kbDisableReplayGameCameras)
        return 0;

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    return gameBackEnd->GetIsReplayEnabled() ? NUM_REPLAY_CAMERAS : 0;
}

/**
  \brief The number of camera channels in use: the gameplay camera and the replay cameras that have controllers
         (one in the front end).
  \return  The count.
*/
// 0x82976118
unsigned int CameraManager::GetNumActiveCameras() const
{
    return mInFrontEnd ? 1 : eastl::min_alt(mGameCameraControllerList.size(), GetReplayCameraCount() + 1);
}

/**
  \brief The controllers are updated: updates the channels and, once the primary camera is ready and the
         presentation shows no replay, lets the presentation take submissions again.
*/
// 0x82988E38
void CameraManager::GameCameraControllerUpdateFinished()
{
    if (!mGameCameraControllerList.empty())
    {
        UpdateChannels();

        if (mGameCameraControllerList[0]->GetIsCameraReady() SK8_ONLINE(|| Sk8Online::CameraFollowsRemote()))
        {
            if (!TheSimulation::Get().IsPresInReplay())
                Presentation::Get()->GetDataSys().AllowSubmissions();
        }
    }
}

/**
  \brief Waits for the game camera jobs of this frame (working on the local job queue meanwhile), then finishes
         the update.
*/
// 0x82988F20
void CameraManager::WaitForJobs()
{
    if (kbEnableMultithreadedCamera)
    {
        if (mJobsInProgress)
        {
            while (!mGameCameraRootJob.IsDone())
            {
                EA::Jobs::JobScheduler &scheduler = TheJobManager::Get().GetJobScheduler();
                scheduler.JoinLocalQueueForOneJob(EA::Jobs::JOB_AFFINITY_0);
            }

            mJobsInProgress = false;
            GameCameraControllerUpdateFinished();
        }
    }
}

} // namespace Camera
} // namespace Sk8
