// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneCamera, the ICE camera of the scenes, and the game's ICE hooks (Sk8::ICE: the
/// ICE runtime's game objects and channels, the ICE editor switch, the camera data file).

#include "scenecamera.h"

#include "scenebindirectory.h"
#include "scenechooser.h"
#include "scenemanagerimpl.h"
#include "sceneplayer.h"
#include "generated/eventsys/messages/cmsgnisfepopstate.h"
#include "generated/eventsys/messages/cmsgnisfepushstate.h"
#include "generated/eventsys/messages/cmsgnismgricemode.h"
#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icechannelmanager.h"
#include "ICE/runtime/common/icecontextmanager.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/interfaces/iicegenericmanager.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/interfaces/iiceworldmanager.h"
#include "ice/sk8/channels/iceuserchannelaudioeffect.h"
#include "ice/sk8/channels/iceuserchannelaudiomusic.h"
#include "ice/sk8/channels/iceuserchannelaudiopost.h"
#include "ice/sk8/channels/iceuserchannelaudiospeech.h"
#include "ice/sk8/channels/iceuserchannelbloom.h"
#include "ice/sk8/channels/iceuserchannelbrightness.h"
#include "ice/sk8/channels/iceuserchannelcharactereffectmask.h"
#include "ice/sk8/channels/iceuserchannelcontrast.h"
#include "ice/sk8/channels/iceuserchannelfade.h"
#include "ice/sk8/channels/iceuserchannelfisheye.h"
#include "ice/sk8/channels/iceuserchannelfocus.h"
#include "ice/sk8/channels/iceuserchannelfog.h"
#include "ice/sk8/channels/iceuserchannelfreeze.h"
#include "ice/sk8/channels/iceuserchannelgreyscale.h"
#include "ice/sk8/channels/iceuserchannellens.h"
#include "ice/sk8/channels/iceuserchannelletterbox.h"
#include "ice/sk8/channels/iceuserchannellightrig.h"
#include "ice/sk8/channels/iceuserchannelmotionblur.h"
#include "ice/sk8/channels/iceuserchannelnearfar.h"
#include "ice/sk8/channels/iceuserchannelnoise.h"
#include "ice/sk8/channels/iceuserchanneloverlays.h"
#include "ice/sk8/channels/iceuserchannelpostbrightness.h"
#include "ice/sk8/channels/iceuserchannelpostmodulate.h"
#include "ice/sk8/channels/iceuserchannelpostquantise.h"
#include "ice/sk8/channels/iceuserchannelrawfocus.h"
#include "ice/sk8/channels/iceuserchannelsaturate.h"
#include "ice/sk8/channels/iceuserchanneltint.h"
#include "ice/sk8/channels/iceuserchanneltonemap.h"
#include "ice/sk8/iceuseranchor.h"
#include "ice/sk8/iceusercamera.h"
#include "ice/sk8/iceusergeneric.h"
#include "ice/sk8/iceuserinput.h"
#include "ice/sk8/iceuserrender.h"
#include "ice/sk8/iceuserscene.h"
#include "ice/sk8/iceusertimer.h"
#include "ice/sk8/iceuserworldmanager.h"
#include "input/inputsk8.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/simpres/realtimecontroller.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/simpres/streamercontroller.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"
#include "scaffold/core/input/inputpad.h"
#include "scaffold/singletons/thexallocator.h"
#include "sk8extern/scene/scenefetypes.h"
#include "scene/scenemanager.h"
#include "sim/sim.h"
#include "xcore/impl/fileloader.h"

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;

/// The loaded ICE camera data file (data\scene\ice.bin), owned by ICE::Load and ICE::Unload.
static void *gIceData;

/// The ICE timer (ICE::Init registers it; SceneCamera::UpdateFrameBegin sets its frame time).
static User_ICETimer *gIceTimer;

/// The game's ICE scene manager (ICE::Init registers it; it is also the scene manager's ISceneNotify).
static User_ICESceneManager *gIceSceneManager;

namespace Sk8 {

/**
  \brief Allocates ICE memory: the operator new of every ICE class (each passes its class name),
         permanent memory of the ICE memory category.
  \param size        Bytes to allocate.
  \param debug_name  Allocation name.
  \return            The memory.
*/
// 0x82F5D610
void *UserICEAlloc(unsigned int size, const char *debug_name)
{
    return TheXAllocator::Get().GetCoreAllocator(kMemCategory_ICE).Alloc(size, debug_name, EA::Allocator::MEM_PERM);
}

/**
  \brief Frees memory UserICEAlloc allocated.
  \param ptr  The memory.
*/
// 0x82F5D6A8
void UserICEFree(void *ptr)
{
    TheXAllocator::Get().GetCoreAllocator(kMemCategory_ICE).Free(ptr, 0);
}

namespace ICE {

/**
  \brief Switches the ICE editor on: the NIS manager enters ICE mode, the scene directory, chooser and
         loader are reloaded, the front end pushes its NIS state, and the scenes play the whole replay
         buffer with the editor's time controller and the camera streamer.

  SceneCamera::UpdateInput calls it on the ICE editor button; EditorOff undoes it.
*/
// 0x82F7C7A8
void EditorOn()
{
    // The NIS manager enters ICE mode (it pauses the simulation).
    cMsgNISMgrICEMode msgICEMode(true);
    TheSimulation::Get().GetBroadcaster().SendMsg(msgICEMode);

    // Reload the scene data the editor may have changed: the scene directory, the trick mappings
    // and the scene loader.
    SceneManagerSingleton::Get().GetImpl()->Directory()->Init();
    SceneManagerSingleton::Get().GetImpl()->Chooser()->Init();
    SceneManagerSingleton::Get().GetImpl()->Loader()->Init();
    TheICEManager.EditorOn();

    // The front end pushes its NIS state (no loading screen).
    cMsgNISFEPushState msgNISFEPushState(false);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(msgNISFEPushState);

    // Scenes play over everything the replay buffer holds, on the editor's time controller (which
    // starts at the newest frame), with the camera streamer.
    Presentation *presentation = Presentation::Get();
    SceneManagerSingleton::Get().GetImpl()->Player()->SetReplayStartFrame(
        presentation->GetDataSys().GetOldestFrameNumberWritten());
    SceneManagerSingleton::Get().GetImpl()->Player()->SetReplayEndFrame(
        presentation->GetDataSys().GetLastFrameNumberWritten());
    presentation->GetDataSys().SetTimeController(
        new Sk8::Scene::ICEEditorDummyTimeController(presentation->GetDataSys().GetLastFrameNumberWritten()));
    presentation->GetDataSys().SetStreamerController(CreateCameraStreamerController());

    // ICE drives the camera, the post effects and the light rig.
    Presentation::Get()->GetCameraPresentation().StartICECamera();
    Presentation::Get()->GetPostfxPresentation().StartICEPostfx();
    Presentation::Get()->GetLightRigPresentation().StartICELightRig();
}

/**
  \brief Switches the ICE editor off: releases the ICE scene, gives the presentation back the game's
         camera, post effects, light rig, streamer and real-time controller, pops the front end's NIS
         state and leaves ICE mode.

  SceneCamera::UpdateInput calls it on the ICE editor button while the editor is on.
*/
// 0x82F63A60
void EditorOff()
{
    // Stop the scene ICE is playing.
    if (gIceSceneManager != NULL)
    {
        gIceSceneManager->ReleaseScene();
    }

    // The game drives the light rig, the post effects and the camera again.
    Presentation::Get()->GetLightRigPresentation().EndICELightRig();
    Presentation::Get()->GetPostfxPresentation().EndICEPostfx();
    Presentation::Get()->GetCameraPresentation().EndICECamera();

    // Back to the game streamer and real time.
    Presentation *presentation = Presentation::Get();
    presentation->GetDataSys().SetStreamerController(CreateGameStreamerController());
    presentation->GetDataSys().SetTimeController(new RealTimeController(presentation->GetDataSys()));

    // The front end pops the NIS state EditorOn pushed.
    cMsgNISFEPopState msgNISFEPopState;
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(msgNISFEPopState);

    // ICE's own editor state.
    TheICEManager.EditorOff();

    // The NIS manager leaves ICE mode (the simulation resumes).
    cMsgNISMgrICEMode msgICEMode(false);
    TheSimulation::Get().GetBroadcaster().SendMsg(msgICEMode);
}

/**
  \brief Loads the ICE camera data (data\scene/ice.bin) and hands it to the ICE manager.

  The file stays loaded (gIceData, ICE memory) until Unload: the ICE manager keeps pointers into it.
*/
// 0x82F5D750
void Load()
{
    gIceData = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad("data\\scene/ice.bin", NULL, EA::Allocator::MEM_PERM, 0, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_ICE));

    if (gIceData != NULL)
    {
        TheICEManager.LoadICECameras((ICEChunk *)gIceData);
    }
}

/**
  \brief Hands the ICE camera data back from the ICE manager and frees it.

  Nothing happens when Load found no file.
*/
// 0x82F5D848
void Unload()
{
    if (gIceData != NULL)
    {
        TheICEManager.UnloadICECameras((ICEChunk *)gIceData);
        TheXAllocator::Get().GetCoreAllocator(kMemCategory_ICE).Free(gIceData, 0);
        gIceData = NULL;
    }
}

/**
  \brief Registers the game's ICE channels (lens, focus, post effects, audio, overlays, freeze) with
         the ICE channel manager.
*/
// 0x82F63C58
void RegisterChannels()
{
    // Camera lens.
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelLens);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelFocus);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelRawFocus);

    // Fades, the light rig and the letterbox.
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelFade);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelLightRig);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelLetterBox);

    // Post effects.
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelTonemap);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelMotionBlur);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelBloom);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelNoise);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelFishEye);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelFog);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelNearFar);

    // Colour grading.
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelBrightness);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelContrast);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelGreyscale);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelSaturate);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelTint);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelPostModulate);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelPostQuantise);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelPostBrightness);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelCharacterEffectMask);

    // Audio cues: effects, music, post processing, speech.
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelAudioEffect);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelAudioMusic);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelAudioPost);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelAudioSpeech);

    // HUD overlays, and freeze frames (photo shots).
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelOverlays);
    TheICEManager.GetChannelManager()->RegisterChannel(new ICEUserChannelFreeze);
}

/**
  \brief Starts the ICE runtime: registers the game's ICE objects (scene manager, renderer, timer,
         generic and world managers, input handler, camera mover with its camera and anchor) and
         channels, resolves them, and makes the ICE scene manager the scene manager's notify.
*/
// 0x82F64320
void Init()
{
    TheICEManager.Init();

    // The game's implementations of the ICE runtime's objects.
    gIceSceneManager = new User_ICESceneManager;
    TheICEManager.Register(new User_ICERenderer);
    gIceTimer = new User_ICETimer;
    TheICEManager.Register(gIceTimer);
    TheICEManager.Register(gIceSceneManager);
    TheICEManager.Register(new User_ICEGenericManager);
    TheICEManager.Register(new User_ICEInputHandler);
    TheICEManager.Register(new User_ICEWorldManager);

    // The camera mover plays the camera take on the game's camera, relative to the anchor.
    TheICEManager.Register(new ICECameraMover(0, new User_ICECameraAnchor, TheICEManager.GetCameraTake(),
                                              new User_ICECamera));

    RegisterChannels();
    TheICEManager.Resolve();
    // The ICE scene manager hears when scenes take the camera or the streamer.
    Sk8::Scene::SceneManager &sceneManager = SceneManagerSingleton::Get();
    sceneManager.RegisterNotify(gIceSceneManager);
}

/**
  \brief Shuts the ICE runtime down.
*/
// 0x82F571D0
void Purge()
{
    TheICEManager.Purge();
}

} // namespace ICE

namespace Scene {

/// Uninitialised until Init.
// 0x82F571E0
SceneCamera::SceneCamera()
: mSceneCameraInitialized(false)
{
}

/// Purge shuts ICE down; nothing to free here.
// 0x82F57200
SceneCamera::~SceneCamera()
{
}

/**
  \brief Starts ICE, loads the camera data and reports every scene of the directory whose camera
         group has neither an assembly nor a take for the scene's camera track.

  Called by the scene manager after the scene directory is loaded.
*/
// 0x82F67AC0
void SceneCamera::Init()
{
    Sk8::ICE::Init();
    Sk8::ICE::Load();

    SceneManager &sceneManager = SceneManagerSingleton::Get();
    const unsigned int sceneCount = sceneManager.GetImpl()->Directory()->GetSceneCount();
    for (unsigned int sceneIndex = 0; sceneIndex < sceneCount; ++sceneIndex)
    {
        const unsigned int sceneHash = sceneManager.GetImpl()->Directory()->GetSceneHashFromIndex(sceneIndex);
        const int cameraTrack = sceneManager.GetImpl()->Directory()->GetSceneCameraTrack(sceneHash);

        // The scene's camera group in its ICE context: an assembly or a take for the camera track.
        ICEGroup *cameraGroup = TheICEContextManager.GetCameraGroup(TheICESceneManager->GetSceneContext(sceneHash), sceneHash);

        if (cameraGroup != NULL
            && cameraGroup->GetAssembly(cameraTrack) == NULL
            && cameraGroup->GetTake(cameraTrack) == NULL)
        {
            XCORE_PRINT("Scene", "[Scene] No camera found for scene 0x%08x %s camera track %d\n", sceneHash, sceneManager.GetImpl()->Directory()->GetSceneNamePtr(sceneHash), cameraTrack);
        }
    }

    mSceneCameraInitialized = true;
}

/// Unloads the camera data and shuts ICE down.
// 0x82F5D918
void SceneCamera::Purge()
{
    mSceneCameraInitialized = false;
    Sk8::ICE::Unload();
    Sk8::ICE::Purge();
}

/// Toggles the ICE editor on the presentation input's ICE editor button and passes input to the
/// editor while it is on.
// 0x82F7CC80
void SceneCamera::UpdateInput()
{
    if (mSceneCameraInitialized)
    {
        Sk8::Input::InputSK8 *input = Sk8::SK8App->GetPresInput(1);
        if (input->IsActive() && input->getICEEditorOnValue() != 0.0f)
        {
            if (TheICEManager.IsEditorOn())
            {
                Sk8::ICE::EditorOff();
            }
            else
            {
                Sk8::ICE::EditorOn();
            }
        }

        if (TheICEManager.IsEditorOn())
        {
            TheICEManager.UpdateInput();
        }
    }
}

/**
  \brief Advances ICE; the camera mover too while the ICE camera drives the presentation.
*/
// 0x82F5D960
void SceneCamera::UpdateFrameBegin(float dt)
{
    if (mSceneCameraInitialized)
    {
        gIceTimer->SetTimeElapsed(dt);
        TheICEManager.Update();
        if (gIceSceneManager != NULL)
            gIceSceneManager->Update();

        if (Presentation::Get()->GetCameraPresentation().IsICECamera())
        {
            ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
            XCORE_ASSERT(scenePlayer);
            const float deltaTime = scenePlayer->GetDeltaTimeMult() * dt;
            TheICEManager.GetCameraMover()->UpdateFrameBegin(deltaTime);
        }
    }
}

/// The camera mover's frame end while the ICE camera drives the presentation (dt scaled as in
/// UpdateFrameBegin).
// 0x82F5DAA8
void SceneCamera::UpdateFrameEnd(float dt)
{
    if (mSceneCameraInitialized && Presentation::Get()->GetCameraPresentation().IsICECamera())
    {
        ScenePlayer *scenePlayer = SceneManagerSingleton::Get().GetImpl()->Player();
        XCORE_ASSERT(scenePlayer);
        const float deltaTime = scenePlayer->GetDeltaTimeMult() * dt;
        TheICEManager.GetCameraMover()->UpdateFrameEnd(deltaTime);
    }
}

/**
  \brief The camera of a scene at time zero: the first key of its camera track's assembly (or take).
  \param sceneHash   The scene.
  \param camEyepos   Receives the eye position (world, game axes).
  \param camLookpos  Receives the look-at position.
  \param camLookdir  Receives the unit direction from the eye to the look-at position.
  \param camFOV      Receives the field of view in radians (lens length clamped to the lens range).
  \return            Whether the scene has a camera (ICE running, camera group and take found).
*/
// 0x82F5DBB8
bool SceneCamera::GetCameraComponentsAtTimeZero(unsigned int sceneHash, rw::math::vpu::Vector3 &camEyepos, rw::math::vpu::Vector3 &camLookpos, rw::math::vpu::Vector3 &camLookdir, float &camFOV)
{
    bool found = false;

    ICECameraMover *cameraMover = TheICEManager.GetCameraMover();
    if (cameraMover != NULL)
    {
        SceneBinDirectory *sceneDirectory = SceneManagerSingleton::Get().GetImpl()->Directory();
        const int cameraTrack = sceneDirectory->GetSceneCameraTrack(sceneHash);
        ICEGroup *cameraGroup = TheICEContextManager.GetCameraGroup(TheICESceneManager->GetSceneContext(sceneHash), sceneHash);
        if (cameraGroup != NULL)
        {
            ICETakeData *takeData = cameraGroup->GetAssembly(cameraTrack);
            if (takeData == NULL)
                takeData = cameraGroup->GetTake(cameraTrack);

            if (takeData != NULL)
            {
                ICETake playbackTake;
                playbackTake.SetData(takeData, 0.0f);

                // ICE axes (x, y, z) are the game's (z, x, y).
                ::ICE::Vector3 v_eye;
                v_eye.x = playbackTake.GetValueFloat(eICE_KEY_EYE_X);
                v_eye.y = playbackTake.GetValueFloat(eICE_KEY_EYE_Y);
                v_eye.z = playbackTake.GetValueFloat(eICE_KEY_EYE_Z);
                cameraMover->TransformToWorld(&v_eye, (unsigned char)playbackTake.GetValueInt(eICE_INTERVAL_SPACE_EYE));
                rw::math::vpu::Vector3 eyePos(v_eye.y, v_eye.z, v_eye.x);

                ::ICE::Vector3 v_look;
                v_look.x = playbackTake.GetValueFloat(eICE_KEY_LOOK_X);
                v_look.y = playbackTake.GetValueFloat(eICE_KEY_LOOK_Y);
                v_look.z = playbackTake.GetValueFloat(eICE_KEY_LOOK_Z);
                cameraMover->TransformToWorld(&v_look, (unsigned char)playbackTake.GetValueInt(eICE_INTERVAL_SPACE_LOOK));
                rw::math::vpu::Vector3 lookPos(v_look.y, v_look.z, v_look.x);

                // The field of view of the lens length (the auxiliary length in a lens override interval).
                float lens = playbackTake.GetValueFloat(eICE_KEY_LENS_LENGTH);
                if (playbackTake.GetValueInt(eICE_INTERVAL_LENS_OVERRIDE) != 0)
                    lens = playbackTake.GetValueFloat(eICE_KEY_LENS_LENGTH_AUX);
                ICEElementDesc *lensDesc = TheICEElementManager.GetElementDescByID(eICE_KEY_LENS_LENGTH);
                lens = ::ICE::Clamp(lens, lensDesc->GetMinFloat(), lensDesc->GetMaxFloat());
                const unsigned short fieldOfView = ::ICE::ConvertLensLengthToFovAngle(lens);

                // The look direction is the unit vector from the eye to the look-at position.
                camEyepos = eyePos;
                camLookpos = lookPos;
                camLookdir = rw::math::vpu::Normalize(lookPos - eyePos);
                camFOV = ::ICE::AngToRad(fieldOfView);
                found = true;
            }
        }
    }

    return found;
}

/**
  \brief A scene's camera at time zero as a challenge camera pan (position (0, 0, 0), direction
         (0, 0, -1) and field of view 0 when the scene has no camera).
  \param sceneHash       The scene.
  \param pCameraPanInfo  Receives the camera; NULL does nothing.
  \note The direction receives the look-at position, not the look direction (as the binary does).
*/
// 0x82F59780
void SceneCamera::GetCameraAtTimeZero(unsigned int sceneHash, Sk8::Challenge::tCameraPanInfo *pCameraPanInfo)
{
    if (pCameraPanInfo != NULL)
    {
        // The defaults: a scene without a camera.
        pCameraPanInfo->Position.X = 0.0f;
        pCameraPanInfo->Position.Y = 0.0f;
        pCameraPanInfo->Position.Z = 0.0f;
        pCameraPanInfo->Direction.X = 0.0f;
        pCameraPanInfo->Direction.Y = 0.0f;
        pCameraPanInfo->Direction.Z = -1.0f;
        pCameraPanInfo->FOV = 0.0f;

        rw::math::vpu::Vector3 camEyepos;
        rw::math::vpu::Vector3 camLookpos;
        rw::math::vpu::Vector3 camLookdir;
        float camFOV;

        // The camera at time zero, when the scene has one.
        if (GetCameraComponentsAtTimeZero(sceneHash, camEyepos, camLookpos, camLookdir, camFOV))
        {
            pCameraPanInfo->Position.X = camEyepos.GetX();
            pCameraPanInfo->Position.Y = camEyepos.GetY();
            pCameraPanInfo->Position.Z = camEyepos.GetZ();
            // The binary stores the look-at position as the direction (camLookdir is unused).
            pCameraPanInfo->Direction.X = camLookpos.GetX();
            pCameraPanInfo->Direction.Y = camLookpos.GetY();
            pCameraPanInfo->Direction.Z = camLookpos.GetZ();
            pCameraPanInfo->FOV = camFOV;
        }
    }
}

/**
  \brief The scene time of a photo shot: the start of the index-th photo shot interval of the
         freeze channel, scaled by the take length.
  \param sceneHash  The scene.
  \param index      Photo shot number (0 is the first).
  \return           The time in seconds, 0 when there is no such shot.

  The prints trace the shot's interval start, the take length and the result (channel Scene).
*/
// 0x82F5E000
float SceneCamera::GetTimeAtPhotoShot(unsigned int sceneHash, unsigned int index)
{
    unsigned int photoShot = 0;
    float time = 0.0f;

    if (TheICEManager.GetCameraMover() != NULL)
    {
        SceneBinDirectory *sceneDirectory = SceneManagerSingleton::Get().GetImpl()->Directory();
        const int cameraTrack = sceneDirectory->GetSceneCameraTrack(sceneHash);
        ICEGroup *cameraGroup = TheICEContextManager.GetCameraGroup(TheICESceneManager->GetSceneContext(sceneHash), sceneHash);
        if (cameraGroup != NULL)
        {
            ICETakeData *takeData = cameraGroup->GetAssembly(cameraTrack);
            if (takeData == NULL)
                takeData = cameraGroup->GetTake(cameraTrack);

            if (takeData != NULL)
            {
                ICETake playbackTake;
                playbackTake.SetData(takeData, 0.0f);

                // Photo shots are the freeze channel's intervals with the photo shot command.
                const unsigned int numIntervals = playbackTake.GetNumIntervals(eICE_CHANNEL_FREEZE);
                if (index < numIntervals)
                {
                    for (unsigned short interval = 0; interval < numIntervals; ++interval)
                    {
                        if ((unsigned char)playbackTake.GetValueInt(eICE_INTERVAL_FREEZE_CMD, interval) == eICE_FREEZE_CMD_PHOTO_SHOT)
                        {
                            if (photoShot == index)
                            {
                                const float start = playbackTake.GetIntervalStart(eICE_CHANNEL_FREEZE, interval);
                                XCORE_PRINT("Scene", "[Scene] Shot %d at time %f\n", index, start);
                                const float length = playbackTake.GetLength();
                                time = length * start;
                                XCORE_PRINT("Scene", "[Scene] Scene length %f\n", length);
                                XCORE_PRINT("Scene", "[Scene] Adjuted time %f\n", time);
                                break;
                            }
                            ++photoShot;
                        }
                    }
                }
            }
        }
    }

    return time;
}

/// Adds the overlays of a take's (NULL: none) overlay channel that sceneOverlayUsage does not list
/// yet (at most 15); returns whether it added one.
// 0x82F57218
bool SceneCamera::GetOverlaysFromTake(ICETakeData *takeData, SceneOverlayUsage_t &sceneOverlayUsage)
{
    bool added = false;
    if (takeData != NULL)
    {
        ICETake playbackTake;
        playbackTake.SetData(takeData, 0.0f);
        const unsigned int numIntervals = playbackTake.GetNumIntervals(eICE_CHANNEL_OVERLAY);
        for (unsigned short interval = 0; interval < numIntervals; ++interval)
        {
            bool listed = false;
            const unsigned char overlayID = (unsigned char)playbackTake.GetValueInt(eICE_INTERVAL_OVERLAY, interval);
            for (int i = 0; i < sceneOverlayUsage.numOverlays; ++i)
            {
                if (sceneOverlayUsage.overlayIDs[i] == overlayID)
                    listed = true;
            }

            if (!listed)
            {
                if (sceneOverlayUsage.numOverlays < sizeof(sceneOverlayUsage.overlayIDs))
                {
                    sceneOverlayUsage.overlayIDs[sceneOverlayUsage.numOverlays] = overlayID;
                    ++sceneOverlayUsage.numOverlays;
                    XCORE_PRINT("Scene", "[Scene] Overlay found %d currentTotal %d\n", overlayID, sceneOverlayUsage.numOverlays);
                    added = true;
                }
                else
                {
                    XCORE_PRINT("Scene", "[Scene] Max overlays exceeded\n");
                }
            }
        }
    }

    return added;
}

/**
  \brief Lists the overlays a scene's camera uses: those of every take of the camera group when the
         camera track has an assembly, else those of the camera track's playbackTake.
  \param sceneHash          The scene.
  \param sceneOverlayUsage  Cleared, then receives the overlays.
  \return                   Whether any overlay was found.
*/
// 0x82F5E2F0
bool SceneCamera::GetListOfOverlays(unsigned int sceneHash, SceneOverlayUsage_t &sceneOverlayUsage)
{
    bool found = false;
    ICECameraMover *cameraMover = TheICEManager.GetCameraMover();

    sceneOverlayUsage.numOverlays = 0;
    for (int i = 0; i < sizeof(sceneOverlayUsage.overlayIDs); ++i)
        sceneOverlayUsage.overlayIDs[i] = 0;

    if (cameraMover != NULL)
    {
        const int cameraTrack = SceneManagerSingleton::Get().GetImpl()->Directory()->GetSceneCameraTrack(sceneHash);
        ICEGroup *cameraGroup = TheICEContextManager.GetCameraGroup(TheICESceneManager->GetSceneContext(sceneHash), sceneHash);
        if (cameraGroup != NULL)
        {
            if (cameraGroup->GetAssembly(cameraTrack) != NULL)
            {
                // An assembly is cut from the group's takes: collect the overlays of all of them.
                const int numTakes = cameraGroup->GetNumTakes();
                for (int takeIndex = 0; takeIndex < numTakes; ++takeIndex)
                {
                    if (GetOverlaysFromTake(cameraGroup->GetTake(takeIndex), sceneOverlayUsage))
                        found = true;
                }
            }
            else
            {
                found = GetOverlaysFromTake(cameraGroup->GetTake(cameraTrack), sceneOverlayUsage);
            }
        }
    }

    return found;
}

} // namespace Scene
} // namespace Sk8
