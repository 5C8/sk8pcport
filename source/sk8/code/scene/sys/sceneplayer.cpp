// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::ScenePlayer: creates and plays the scene instances, queues an NIS's audio and front
/// end overlays before it starts, and scales the scenes' time.

#include "sceneplayer.h"

#include "scene.h"
#include "scenebindirectory.h"
#include "sceneientity.h"
#include "scenemanagerimpl.h"
#include "audio/audiosystem.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgnisferequestpreload.h"
#include "ICE/runtime/common/icecontextmanager.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "scene/iscenecamera.h"
#include "scene/scenemanager.h"

#include <string.h>

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;

static cVarBoolRef kNISQueuesTheAudio("NIS", "kNISQueuesTheAudio", "NIS queues the audio", true, NULL);
static cVarBoolRef kNISQueuesTheFE("NIS", "kNISQueuesTheFE", "NIS queues the FE", true, NULL);
static cVarBoolRef kNISFreezesStreamer("NIS", "kNISFreezesStreamer", "NIS freezes Streamer", true, NULL);
static cVarBoolRef kNISCharacterClothOn("NIS", "kNISCharacterClothOn", "NIS CharacterClothOn", true, NULL);
static cVarBoolRef kNISCharacterCloneOn("NIS", "kNISCharacterCloneOn", "NIS CharacterCloneOn", true, NULL);

namespace Sk8 {
namespace Scene {

enum
{
    /// Commands of the ICE audio speech and audio post intervals (eICE_AUDIO_SPEECH_CMD_* and
    /// eICE_AUDIO_POST_CMD_* of ice/sk8/channels): the scene queues or plays a speech or post.
    kAudioCmdQueue = 1,
    kAudioCmdPlay = 2
};

// 0x82F623E8
ScenePlayer::ScenePlayer()
: mStartFrame(0), mEndFrame(0), mSceneTimeMult(1.0f), mFreezeTimeMult(1.0f), mFreezeCount(0.0f), mStreamTimeMult(1.0f),
  mAudioSpeechCharacter(0), mAudioSpeechID(0), mAudioSpeechWait(false), mAudioPostWait(false), mIsFEWaitForPreload(false),
  mIsFEWaitForGo(false)
{
}

// 0x82F624A8
ScenePlayer::~ScenePlayer()
{
}

// 0x82F56E88
bool ScenePlayer::IsFreezingStreamer()
{
    return kNISFreezesStreamer;
}

// 0x82F56EA8
bool ScenePlayer::IsCharacterClothOn()
{
    return kNISCharacterClothOn;
}

// 0x82F56EC8
bool ScenePlayer::IsCharacterCloneOn()
{
    return kNISCharacterCloneOn;
}

/// Queues the speech and the post (audio) that the scene's camera take starts with, so they are
/// loaded before the NIS plays (IsAudioReadyForStart).
#line 54
// 0x82F5D1A0
void ScenePlayer::AudioQueueForStart(unsigned int sceneHash)
{
    if (kNISQueuesTheAudio)
    {
        mAudioSpeechWait = false;
        mAudioPostWait = false;
        const int cameraTrack = SceneManagerSingleton::Get().GetImpl()->Directory()->GetSceneCameraTrack(sceneHash);
        ICEGroup *cameraGroup = TheICEContextManager.GetCameraGroup(TheICESceneManager->GetSceneContext(sceneHash), sceneHash);
        if (cameraGroup != NULL)
        {
            ICETakeData *takeData = cameraGroup->GetAssembly(cameraTrack);
            if (takeData != NULL || (takeData = cameraGroup->GetTake(cameraTrack)) != NULL)
            {
                ICETake playbackTake;
                playbackTake.SetData(takeData, 0.0f);
                const int speechCmd = playbackTake.GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CMD);
                const int speechID = playbackTake.GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_ID);
                const Sk8::Audio::eSk8Characters speechCharacter = (Sk8::Audio::eSk8Characters)playbackTake.GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CHARACTER);
                if (speechCmd == kAudioCmdQueue || speechCmd == kAudioCmdPlay)
                {
                    AudioSystemSingleton::Get().QueueNISSpeech(speechCharacter, speechID);
                    mAudioSpeechCharacter = speechCharacter;
                    mAudioSpeechID = speechID;
                    mAudioSpeechWait = true;










                    XCORE_PRINT("Scene", "[Scene] AudioSystem::QueueNISSpeech %d %d\n", speechCharacter, speechID);
                }

                const int postCmd = playbackTake.GetValueInt(eICE_INTERVAL_AUDIO_POST_CMD);
                const int postID = playbackTake.GetValueInt(eICE_INTERVAL_AUDIO_POST_ID);
                if (postCmd == kAudioCmdQueue || postCmd == kAudioCmdPlay)
                {
                    AudioSystemSingleton::Get().QueueNISPost(postID);
                    mAudioPostWait = true;
                    XCORE_PRINT("Scene", "[Scene] AudioSystem::QueueNISPost %d\n", postID);
                }
            }
        }
    }
}

/// Whether the queued speech and post have loaded.
// 0x82F5D458
bool ScenePlayer::IsAudioReadyForStart()
{
    if (!kNISQueuesTheAudio)
    {
        mAudioSpeechWait = false;
        mAudioPostWait = false;
        return true;
    }

    if (mAudioSpeechWait && AudioSystemSingleton::Get().IsSpeechQueued((Sk8::Audio::eSk8Characters)mAudioSpeechCharacter, mAudioSpeechID))
    {
        mAudioSpeechWait = false;
    }
    if (mAudioPostWait && AudioSystemSingleton::Get().IsPostQueued())
    {
        mAudioPostWait = false;
    }
    return !mAudioSpeechWait && !mAudioPostWait;
}









/// Asks the front end to preload the scene's overlays (IsFEPreloaded waits for its answer).
// 0x82F62530
void ScenePlayer::FERequestPreload(unsigned int sceneHash)
{
    SceneOverlayUsage_t sceneOverlayUsage;
    if (kNISQueuesTheFE && SceneManagerSingleton::Get().Camera()->GetListOfOverlays(sceneHash, sceneOverlayUsage))
    {







        XCORE_PRINT("Scene", "[Scene] Sent cMsgNISFERequestPreload of %d overlays\n", sceneOverlayUsage.numOverlays);
        cMsgNISFERequestPreload msg(sceneOverlayUsage);
        FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
        mIsFEWaitForPreload = true;
    }
    else
    {
        mIsFEWaitForPreload = false;
    }
}

// 0x82F56EE8
bool ScenePlayer::IsFEPreloaded()
{
    if (!kNISQueuesTheFE)
    {
        return true;
    }
    return !mIsFEWaitForPreload;
}

// 0x82F56F28
void ScenePlayer::SetFEPreloaded()
{
    mIsFEWaitForPreload = false;
}

// 0x82F56F38
void ScenePlayer::FEWaitForGo()
{
    mIsFEWaitForGo = true;
}

// 0x82F56F48
bool ScenePlayer::IsFEGo()
{
    return !mIsFEWaitForGo;
}

// 0x82F56F60
void ScenePlayer::SetFEGo()
{
    mIsFEWaitForGo = false;
}

/// Creates an instance of a loaded scene.
/// \return Its handle, or 0 (scene not loaded, or its Init failed).
// 0x82F7F248
unsigned int ScenePlayer::Create(unsigned int sceneHash, int cameraTrack)
{
    unsigned int sceneInstanceHandle = 0;
    if (SceneManagerSingleton::Get().GetImpl()->Loader()->IsLoaded(sceneHash))
    {
        Scene *scene = new (kMemCategory_Scene, "Scene Instance", EA::Allocator::MEM_PERM) Scene(sceneHash, cameraTrack);
        sceneInstanceHandle = CreateInstance(scene);
        if (!scene->Init(sceneInstanceHandle))
        {
            DestroyInstance(sceneInstanceHandle);
            sceneInstanceHandle = 0;
        }
    }
    return sceneInstanceHandle;
}

/// Purges and deletes a scene instance.
// 0x82F6F378
SceneError ScenePlayer::Destroy(unsigned int sceneInstanceHandle)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_HANDLE;
    Scene *pScene = NULL;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->Purge();
        error = DestroyInstance(sceneInstanceHandle) ? SceneError::SCENE_ERROR_NONE : SceneError::SCENE_ERROR_INVALID_HANDLE;
    }
    return error;
}

// 0x82F626B0
SceneError ScenePlayer::Prepare(unsigned int sceneInstanceHandle)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_HANDLE;
    XCORE_PRINT("Scene", "\nScenePlayer::Prepare handle = 0x%08x\n", sceneInstanceHandle);
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        // Scene::Prepare is empty in the binary.
        pScene->Prepare();
        XCORE_PRINT("Scene", "preparing handle = 0x%08x 0x%08x\n", sceneInstanceHandle, pScene);
        error = SceneError::SCENE_ERROR_NONE;
    }
    else
    {

        XCORE_PRINT("Scene", "Prepare handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return error;
}

// 0x82F62820
bool ScenePlayer::IsPlaying(unsigned int sceneInstanceHandle)
{
    bool result = false;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        result = pScene->IsPlaying();
    }
    else
    {

        XCORE_PRINT("Scene", "IsPlaying handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return result;
}

// 0x82F62960
bool ScenePlayer::IsPaused(unsigned int sceneInstanceHandle)
{
    bool result = false;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        result = pScene->IsPaused();
    }
    else
    {
        XCORE_PRINT("Scene", "IsPaused handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return result;
}

// 0x82F62A88
bool ScenePlayer::IsQueuing(unsigned int sceneInstanceHandle)
{
    bool result = false;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        result = pScene->IsQueuing();
    }
    else
    {
        XCORE_PRINT("Scene", "IsQueuing handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return result;
}

// 0x82F6BC98
SceneError ScenePlayer::Play(unsigned int sceneInstanceHandle)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_HANDLE;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->Play();
        error = SceneError::SCENE_ERROR_NONE;
    }
    else
    {






        XCORE_PRINT("Scene", "Play handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return error;
}

// 0x82F6BDA8
SceneError ScenePlayer::Pause(unsigned int sceneInstanceHandle)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_HANDLE;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->Pause();
        error = SceneError::SCENE_ERROR_NONE;
    }
    else
    {







        XCORE_PRINT("Scene", "Pause handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return error;
}

// 0x82F6BEB8
SceneError ScenePlayer::UnPause(unsigned int sceneInstanceHandle)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_HANDLE;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->UnPause();
        error = SceneError::SCENE_ERROR_NONE;
    }
    else
    {







        XCORE_PRINT("Scene", "Unpause handle invalid = %x\n", sceneInstanceHandle);
    }
    return error;
}

// 0x82F6BFC8
SceneError ScenePlayer::Stop(unsigned int sceneInstanceHandle)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_HANDLE;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->Stop();
        error = SceneError::SCENE_ERROR_NONE;
    }
    else
    {







        XCORE_PRINT("Scene", "Stop handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return error;
}

// 0x82F62BA0
SceneError ScenePlayer::HandleCameraFinished(unsigned int sceneInstanceHandle)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_HANDLE;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->HandleCameraFinished();
        error = SceneError::SCENE_ERROR_NONE;
    }
    else
    {







        XCORE_PRINT("Scene", "HandleCameraFinished handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return error;
}

// 0x82F62CB8
void ScenePlayer::SetTimeElapsed(unsigned int sceneInstanceHandle, float time)
{
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->SetTimeElapsed(time);
    }
    else
    {

        XCORE_PRINT("Scene", "SetTimeElapsed handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
}

// 0x82F62DB8
float ScenePlayer::GetTimeElapsed(unsigned int sceneInstanceHandle)
{
    float result = 0.0f;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        result = pScene->GetTimeElapsed();
    }
    else
    {
        XCORE_PRINT("Scene", "GetTimeElapsed handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return result;
}

// 0x82F62ED8
float ScenePlayer::GetTimeLength(unsigned int sceneInstanceHandle)
{
    float result = 0.0f;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        result = pScene->GetTimeLength();
    }
    else
    {
        XCORE_PRINT("Scene", "GetTimeLength handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return result;
}

/// The handle in a slot (0 past the last slot or for a free one).
// 0x82F5D5B0
unsigned int ScenePlayer::GetActiveSceneHandle(unsigned int index)
{
    unsigned int sceneInstanceHandle = 0;
    if (index < GetInstanceCount())
    {
        sceneInstanceHandle = GetHandleByIndex(index);
    }
    return sceneInstanceHandle;
}

// 0x82F5D5F0
unsigned int ScenePlayer::GetNumActiveScenes()
{
    return GetInstanceCount();
}

#line 478
// 0x82F62FF8
unsigned int ScenePlayer::GetSceneHash(unsigned int sceneInstanceHandle)
{
    unsigned int result = 0;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        result = pScene->GetSceneHash();
    }
    else
    {

        XCORE_PRINT("Scene", "GetSceneHash handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return result;
}

#line 494
// 0x82F63110
int ScenePlayer::GetSceneCameraTrack(unsigned int sceneInstanceHandle)
{
    int result = 0;
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        result = pScene->GetCameraTrack();
    }
    else
    {

        XCORE_PRINT("Scene", "GetSceneCameraTrack handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return result;
}

/// The scene's location (the origin for an invalid handle).
#line 510
// 0x82F63228
rw::math::vpu::Vector3 ScenePlayer::GetLocation(unsigned int sceneInstanceHandle)
{
    rw::math::vpu::Vector3 location(0.0f, 0.0f, 0.0f);
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        location = pScene->GetLocation();
    }
    else
    {

        XCORE_PRINT("Scene", "GetLocation handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return location;
}

/// The scene's orientation (down the negative z axis for an invalid handle).
#line 526
// 0x82F63360
rw::math::vpu::Vector3 ScenePlayer::GetOrientation(unsigned int sceneInstanceHandle)
{
    rw::math::vpu::Vector3 orientation(0.0f, 0.0f, -1.0f);
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        orientation = pScene->GetOrientation();
    }
    else
    {

        XCORE_PRINT("Scene", "Get Orientation handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
    return orientation;
}

// 0x82F56F70
void ScenePlayer::SetReplayStartFrame(unsigned int startFrame)
{
    mStartFrame = startFrame;
}

// 0x82F56F80
void ScenePlayer::SetReplayEndFrame(unsigned int endFrame)
{
    mEndFrame = endFrame;
}

// 0x82F56F90
unsigned int ScenePlayer::GetReplayStartFrame()
{
    return mStartFrame;
}

// 0x82F56FA0
unsigned int ScenePlayer::GetReplayEndFrame()
{
    return mEndFrame;
}

// 0x82F56FB0
void ScenePlayer::SetSceneTimeMult(float timeMult)
{
    mSceneTimeMult = timeMult;
}

// 0x82F56FC0
void ScenePlayer::SetFreezeTimeMult(float timeMult)
{
    mFreezeTimeMult = timeMult;
}

// 0x82F56FD0
void ScenePlayer::SetFreezeResetCounter(float timeout)
{
    mFreezeCount = timeout;
}

// 0x82F56FE0
void ScenePlayer::SetStreamTimeMult(float timeMult)
{
    mStreamTimeMult = timeMult;
}

/// The scenes' time scale: the stream, freeze and scene multipliers.
// 0x82F56FF0
float ScenePlayer::GetDeltaTimeMult()
{
    return mStreamTimeMult * mFreezeTimeMult * mSceneTimeMult;
}

/// Counts the freeze down; when it runs out the freeze time multiplier returns to 1.
// 0x82F57010
void ScenePlayer::UpdateFreezeTimeControl(float deltaTime)
{
    if (mFreezeCount > 0.0f)
    {
        mFreezeCount -= deltaTime;
        if (mFreezeCount <= 0.0f)
        {
            SetFreezeTimeMult(1.0f);
            mFreezeCount = 0.0f;
        }
    }
}

/// Updates the freeze and every scene instance.
// 0x82F6C0D8
void ScenePlayer::Update(float deltaTime)
{
    UpdateFreezeTimeControl(deltaTime);
    const unsigned int instanceCount = GetInstanceCount();
    for (unsigned int index = 0; index < instanceCount; ++index)
    {
        GetInstanceByIndex(index)->Update(deltaTime);
    }
}

/// Swaps the animation of one entity of a scene instance.
#line 616
// 0x82F634A0
void ScenePlayer::SwapAnimation(unsigned int sceneInstanceHandle, unsigned int entityIndex, const char *animDBName, const char *animPlayName)
{
    Scene *pScene;
    if (FindInstance(sceneInstanceHandle, &pScene))
    {
        pScene->SwapAnimation(entityIndex, animDBName, animPlayName);
    }
    else
    {

        XCORE_PRINT("Scene", "SwapAnimation handle invalid = 0x%08x\n", sceneInstanceHandle);
    }
}

} // namespace Scene
} // namespace Sk8
