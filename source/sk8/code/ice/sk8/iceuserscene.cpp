// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's ICE scene manager (User_ICESceneManager) and the ICE scene bridge (gICESceneBridge) that plays the
/// game's NIS scenes through the scene manager's player for ICE.

#include "iceuserscene.h"

#include "iceuseranchor.h"
#include "iceuserconversions.h"
#include "assets/gameassetmanager.h"
#include "audio/audiosystem.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/user/plugins/iceusercontext.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/simpres/streamercontroller.h"
#include "presentation/presentation.h"
#include "scene/iscenedirectory.h"
#include "scene/isceneloader.h"
#include "scene/isceneplayer.h"
#include "scene/scenemanager.h"

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;

/// The scene ICE plays: the game's NIS scene connected to the camera.
ICESceneBridge gICESceneBridge;

/**
  \brief Number of avatars ICE can attach to: the game has none.
  \return  0.
*/
// 0x82A6A790
int User_ICESceneManager::GetAvatarCount()
{
    return 0;
}

/**
  \brief Name of an avatar: there are none.
  \param index  Avatar index.
  \return       "<NONE>".
*/
// 0x82A6A7A0
const char *User_ICESceneManager::GetAvatarName(int index)
{
    return "<NONE>";
}

/**
  \brief Orientation of an avatar: there are none.
  \param index            Avatar index.
  \param lockToRenderCar  Not used.
  \return                 A zero matrix (function-local static).
*/
// 0x82A6A7B0
ICE::Matrix4 *User_ICESceneManager::GetAvatarOrientation(int index, bool lockToRenderCar)
{
    static ICE::Matrix4 matrix;
    return &matrix;
}

/**
  \brief Position of an avatar: there are none.
  \param index            Avatar index.
  \param lockToRenderCar  Not used.
  \return                 A zero vector (function-local static).
*/
// 0x82A6A840
ICE::Vector3 *User_ICESceneManager::GetAvatarPosition(int index, bool lockToRenderCar)
{
    static ICE::Vector3 matrix;
    return &matrix;
}

/**
  \brief Marker slot of a scene: scenes have no markers.
  \param sceneHash  The scene.
  \return           -1.
*/
// 0x82A6A890
int User_ICESceneManager::GetSceneMarkerSlot(unsigned int sceneHash)
{
    return -1;
}

/**
  \brief Name of a marker: there are none.
  \param slot  Marker slot.
  \return      NULL.
*/
// 0x82A6A8A0
const char *User_ICESceneManager::GetNameOfMarker(int slot)
{
    return NULL;
}

/**
  \brief Number of scenes in the scene directory.
  \return  The scene count.
*/
// 0x82A75920
unsigned int User_ICESceneManager::GetSceneCount()
{
    return SceneManagerSingleton::Get().Directory()->GetSceneCount();
}

/**
  \brief Hash of the scene at a directory index.
  \param slot  Directory index.
  \return      The scene hash.
*/
// 0x82A759A8
unsigned int User_ICESceneManager::GetSceneHash(unsigned int slot)
{
    return SceneManagerSingleton::Get().Directory()->GetSceneHashFromIndex(slot);
}

/**
  \brief Name of a scene from its hash.
  \param hash  The scene hash.
  \param name  Receives the name (GetMaxSceneNameLength characters).
*/
// 0x82A75A40
void User_ICESceneManager::GetNameOfSceneHash(unsigned int hash, char *name)
{
    SceneManagerSingleton::Get().Directory()->GetSceneName(hash, name, 64);
}

/**
  \brief Creates the bridge, inactive and not connected to a scene.
*/
// 0x82A6A8B0
ICESceneBridge::ICESceneBridge()
: mIsICESceneActive(false),
  mSceneHandle(0)
{
}

/**
  \brief Destroys the bridge.
*/
// 0x82A6A948
ICESceneBridge::~ICESceneBridge()
{
}

/**
  \brief Hash of the connected scene.
  \return  The scene hash.
*/
// 0x82A75AC8
unsigned int ICESceneBridge::GetSceneHash()
{
    return SceneManagerSingleton::Get().Player()->GetSceneHash(mSceneHandle);
}

/**
  \brief ICE camera track of the connected scene.
  \return  The track number.
*/
// 0x82A75B60
int ICESceneBridge::GetCameraTrackNumber()
{
    return SceneManagerSingleton::Get().Player()->GetSceneCameraTrack(mSceneHandle);
}

/**
  \brief Tells the scene player that ICE's camera finished.
*/
// 0x82A75BF8
void ICESceneBridge::HandleCameraFinished()
{
    SceneManagerSingleton::Get().Player()->HandleCameraFinished(mSceneHandle);
}

/**
  \brief Whether the scene controls the camera: it does not.
  \return  false.
*/
// 0x82A6A960
bool ICESceneBridge::IsControllingCamera()
{
    return false;
}

/**
  \brief Whether the scene fixes the camera's elevation: it does not.
  \return  false.
*/
// 0x82A6A970
bool ICESceneBridge::IsCameraFixingElevation()
{
    return false;
}

/**
  \brief Moves the connected scene to a time.
  \param time  Scene time in seconds.
*/
// 0x82A75C98
void ICESceneBridge::SetTime(float time)
{
    SceneManagerSingleton::Get().Player()->SetTimeElapsed(mSceneHandle, time);
}

/**
  \brief Pauses the connected scene.
  \return  Whether the player paused it.
*/
// 0x82A75D48
bool ICESceneBridge::Pause()
{
    Sk8::Scene::SceneError sceneError = SceneManagerSingleton::Get().Player()->Pause(mSceneHandle);
    return sceneError.IsSuccess();
}

/**
  \brief Resumes the connected scene.
  \return  Whether the player resumed it.
*/
// 0x82A75DF8
bool ICESceneBridge::UnPause()
{
    Sk8::Scene::SceneError sceneError = SceneManagerSingleton::Get().Player()->UnPause(mSceneHandle);
    return sceneError.IsSuccess();
}

/**
  \brief Whether the connected scene is playing.
  \return  The player's answer.
*/
// 0x82A75EA8
bool ICESceneBridge::IsPlaying()
{
    return SceneManagerSingleton::Get().Player()->IsPlaying(mSceneHandle);
}

/**
  \brief Whether the connected scene is paused.
  \return  The player's answer.
*/
// 0x82A75F40
bool ICESceneBridge::IsPaused()
{
    return SceneManagerSingleton::Get().Player()->IsPaused(mSceneHandle);
}

/**
  \brief Whether the connected scene is queued to play.
  \return  The player's answer.
*/
// 0x82A75FD8
bool ICESceneBridge::IsQueueing()
{
    return SceneManagerSingleton::Get().Player()->IsQueuing(mSceneHandle);
}

/**
  \brief Length of the connected scene.
  \return  Its length in seconds.
*/
// 0x82A76070
float ICESceneBridge::GetTimeTotalLength()
{
    return SceneManagerSingleton::Get().Player()->GetTimeLength(mSceneHandle);
}

/**
  \brief Time played of the connected scene.
  \return  The elapsed time in seconds.
*/
// 0x82A76108
float ICESceneBridge::GetTimeElapsed()
{
    return SceneManagerSingleton::Get().Player()->GetTimeElapsed(mSceneHandle);
}

/**
  \brief Orientation of the connected scene in ICE axes, from its location and orientation (a direction).
  \return  The orientation (kept in the bridge).
*/
// 0x82A761A0
const ICE::Matrix4 &ICESceneBridge::GetOrientation()
{
    Sk8::Scene::IScenePlayer *player = SceneManagerSingleton::Get().Player();
    const rw::math::vpu::Vector3 point = player->GetLocation(mSceneHandle);
    const rw::math::vpu::Vector3 normal = player->GetOrientation(mSceneHandle);
    ICEMatrixFromSkatePointAndNormal(point, normal, mSceneOrientation);
    return mSceneOrientation;
}

/**
  \brief Location of the connected scene in ICE axes.
  \return  The position (kept in the bridge).
*/
// 0x82A76290
const ICE::Vector3 &ICESceneBridge::GetPosition()
{
    const rw::math::vpu::Vector3 point = SceneManagerSingleton::Get().Player()->GetLocation(mSceneHandle);
    ICE::User::ConvertVectorType(&mScenePosition, &point);
    ICE::User::ConvertToIceVector(&mScenePosition, &mScenePosition);
    return mScenePosition;
}

/**
  \brief Sets whether ICE plays the bridge's scene.
  \param bActive  Active.
*/
// 0x82A6A980
void ICESceneBridge::SetActive(bool bActive)
{
    mIsICESceneActive = bActive;
}

/**
  \brief Connects a scene instance to the bridge. Outside the editor ICE picks its camera playback track, and for a
         scene that controls the replay the camera take is made as long as the scene.
  \param sceneInstanceHandle  The scene instance.
*/
// 0x82A76370
void ICESceneBridge::ConnectScene(unsigned int sceneInstanceHandle)
{
    mSceneHandle = sceneInstanceHandle;
    if (!TheICEManager.IsEditorOn())
    {
        TheICEManager.ChooseCameraPlaybackTrack();
        Sk8::Scene::ISceneDirectory *directory = SceneManagerSingleton::Get().Directory();
        if (directory->IsSceneControllingReplay(SceneManagerSingleton::Get().Player()->GetSceneHash(sceneInstanceHandle)))
        {
            ICETake *cameraTake = TheICEManager.GetCameraTake();
            if (cameraTake != NULL)
                cameraTake->SetLength(GetTimeTotalLength());
        }
    }
}

/**
  \brief Disconnects the scene instance from the bridge.
  \param sceneInstanceHandle  The scene instance (not used).
*/
// 0x82A6A990
void ICESceneBridge::DisconnectScene(unsigned int sceneInstanceHandle)
{
    mSceneHandle = 0;
}

/**
  \brief Whether ICE plays the bridge's scene.
  \return  mIsICESceneActive.
*/
// 0x82A6A9A0
bool ICESceneBridge::IsICESceneActive()
{
    return mIsICESceneActive;
}

/**
  \brief Creates a scene instance of a loaded scene on its ICE camera track, paused.
  \param sceneHash  The scene.
  \return           Whether the player paused the new instance.
*/
// 0x82A764D8
bool ICESceneBridge::ActivateICEScene(unsigned int sceneHash)
{
    const int cameraTrack = SceneManagerSingleton::Get().Directory()->GetSceneCameraTrack(sceneHash);
    Sk8::Scene::IScenePlayer *player = SceneManagerSingleton::Get().Player();
    const unsigned int sceneHandle = player->Create(sceneHash, cameraTrack);
    Sk8::Scene::SceneError sceneError = player->Pause(sceneHandle);
    return sceneError.IsSuccess();
}

/**
  \brief Destroys the connected scene instance and unloads its scene (audio is told the NIS unloaded).
*/
// 0x82A765E8
void ICESceneBridge::DeactivateICEScene()
{
    if (mSceneHandle != 0)
    {
        Sk8::Scene::IScenePlayer *player = SceneManagerSingleton::Get().Player();
        const unsigned int sceneHash = player->GetSceneHash(mSceneHandle);
        Sk8::Scene::SceneError sceneError = player->Destroy(mSceneHandle);
        SceneManagerSingleton::Get().Loader()->Unload(sceneHash);
        AudioSystemSingleton::Get().NotifyNISUnloadFinish();
    }
}

/**
  \brief Builds an ICE orientation looking along the negated normal, kept upright (the point is not used).
  \param point   Scene location (not used).
  \param normal  Scene orientation (the direction it faces away from).
  \param mat     Receives the orientation in ICE axes, without translation.
*/
// 0x82A71458
void ICESceneBridge::ICEMatrixFromSkatePointAndNormal(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 &normal, ICE::Matrix4 &mat)
{
    const rw::math::vpu::Vector3 zaxis = rw::math::vpu::Normalize(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f) - normal);
    const rw::math::vpu::Vector3 xaxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), zaxis));
    const rw::math::vpu::Vector3 yaxis = rw::math::vpu::Cross(zaxis, xaxis);
    const rw::math::vpu::VecFloat zero(0.0f);

    // The axes are the columns of the game matrix.
    rw::math::vpu::Matrix44 skate(rw::math::vpu::Vector4(xaxis.GetX(), yaxis.GetX(), zaxis.GetX(), zero),
                                  rw::math::vpu::Vector4(xaxis.GetY(), yaxis.GetY(), zaxis.GetY(), zero),
                                  rw::math::vpu::Vector4(xaxis.GetZ(), yaxis.GetZ(), zaxis.GetZ(), zero),
                                  rw::math::vpu::Vector4(zero, zero, zero, rw::math::vpu::VecFloat(1.0f)));
    Sk8::Scene::MakeICEFromSkate(mat, skate);
}

/**
  \brief The scene ICE plays.
  \return  The bridge while it is active, else NULL.
*/
// 0x82A6AA10
ICEScene *User_ICESceneManager::GetActiveScene()
{
    ICEScene *scene = NULL;
    if (gICESceneBridge.IsICESceneActive())
        scene = &gICESceneBridge;
    return scene;
}

/**
  \brief Whether the scene was skipped: never.
  \return  false.
*/
// 0x82A6AA38
bool User_ICESceneManager::HasSceneSkipped()
{
    return false;
}

/**
  \brief Releases the scene ICE plays.
*/
// 0x82A76738
void User_ICESceneManager::ReleaseScene()
{
    gICESceneBridge.DeactivateICEScene();
}

/**
  \brief Sets up the scene: nothing to do.
*/
// 0x82A6AA48
void User_ICESceneManager::SetupScene()
{
}

/**
  \brief Whether a scene can be loaded.
  \param scene_hash   The scene.
  \param markerIndex  Not used.
  \return             Whether the directory knows the scene.
*/
// 0x82A76748
bool User_ICESceneManager::IsSceneLoadable(unsigned int scene_hash, int markerIndex)
{
    return SceneManagerSingleton::Get().Directory()->IsSceneHashValid(scene_hash);
}

/**
  \brief Sets where a scene plays: not used.
  \param scene_hash   The scene.
  \param markerIndex  Marker.
*/
// 0x82A6AA50
void User_ICESceneManager::SetSceneLocation(unsigned int scene_hash, int markerIndex)
{
}

/**
  \brief ICE context (camera group set) of a scene, from its scene type.
  \param scene_hash  The scene.
  \return            The ICEContextIDs value; eICE_NIS_EXTRAS for no or another type.
*/
// 0x82A767E0
int User_ICESceneManager::GetSceneContext(unsigned int scene_hash)
{
    int context = eICE_NIS_EXTRAS;
    switch (SceneManagerSingleton::Get().Directory()->GetSceneType(scene_hash))
    {
        case Sk8::Scene::SCENE_TYPE_FLYTHROUGH:
            context = eICE_NIS_FLYTHROUGH;
            break;
        case Sk8::Scene::SCENE_TYPE_CHALLENGE_WIN:
            context = eICE_NIS_CHALLENGE;
            break;
        case Sk8::Scene::SCENE_TYPE_SKATE_INTRO_OFFER:
        case Sk8::Scene::SCENE_TYPE_SKATE_INTRO_ACCEPT:
        case Sk8::Scene::SCENE_TYPE_SKATE_INTRO_DECLINE:
        case Sk8::Scene::SCENE_TYPE_SKATE_OUTRO_WIN:
        case Sk8::Scene::SCENE_TYPE_SKATE_OUTRO_LOSE:
            context = eICE_NIS_SKATE;
            break;
        case Sk8::Scene::SCENE_TYPE_SPOT_INTRO:
        case Sk8::Scene::SCENE_TYPE_SPOT_OUTRO:
            context = eICE_NIS_SPOT;
            break;
        case Sk8::Scene::SCENE_TYPE_PRO_INTRO:
            context = eICE_NIS_PRO_INTRO;
            break;
        case Sk8::Scene::SCENE_TYPE_PRO_CHALLENGE_INTRO:
        case Sk8::Scene::SCENE_TYPE_PRO_CHALLENGE_OUTRO:
            context = eICE_NIS_PRO_CHALLENGE;
            break;
        case Sk8::Scene::SCENE_TYPE_RIGHT_OF_PASSAGE:
            context = eICE_NIS_RIGHT_OF_PASSAGE;
            break;
        case Sk8::Scene::SCENE_TYPE_TUTORIAL_INTRO:
        case Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_SUCCESS:
        case Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_FAILURE:
            context = eICE_NIS_TUTORIAL;
            break;
        case Sk8::Scene::SCENE_TYPE_NONE:
        case Sk8::Scene::SCENE_TYPE_VIEW_MODE:
            context = eICE_NIS_EXTRAS;
            break;
    }
    return context;
}

/**
  \brief Scene loader callback: activates the loaded scene in the bridge.
  \param sceneHash  The loaded scene.
*/
// 0x82A76990
void CallbackFromLoad(unsigned int sceneHash)
{
    gICESceneBridge.ActivateICEScene(sceneHash);
}

/**
  \brief Per-frame update: once the streamer has loaded around the frozen focus, ICE plays the scene again.
*/
// 0x82A769A8
void User_ICESceneManager::Update()
{
    if (mWaitForStreamer && GameAssetManagerSingleton::Get().IsStreamFocusLoaded())
    {
        mWaitForStreamer = false;
        gICESceneBridge.SetActive(true);
    }
}

/**
  \brief Loads a scene (the bridge's scene is released first); CallbackFromLoad activates it once loaded.
  \param scene_hash   The scene.
  \param markerIndex  Not used.
  \return             Whether the loader accepted the request.
*/
// 0x82A76A68
bool User_ICESceneManager::LoadScene(unsigned int scene_hash, int markerIndex)
{
    gICESceneBridge.DeactivateICEScene();
    Sk8::Scene::ISceneDirectory *directory = SceneManagerSingleton::Get().Directory();
    AudioSystemSingleton::Get().NotifyNISLoadStart(directory->GetSceneType(scene_hash));
    Sk8::Scene::SceneError sceneError = SceneManagerSingleton::Get().Loader()->LoadAndCallback(scene_hash, CallbackFromLoad);
    return sceneError.IsSuccess();
}

/**
  \brief Number of marker slots: none.
  \param slot  Slot.
  \return      0.
*/
// 0x82A6AA58
int User_ICESceneManager::GetMarkerSlotCount(int slot)
{
    return 0;
}

/**
  \brief A scene instance takes the camera: ICE plays it through the bridge.
  \param sceneInstanceHandle  The scene instance.
*/
// 0x82A76BB8
void User_ICESceneManager::CameraControlConnect(unsigned int sceneInstanceHandle)
{
    gICESceneBridge.SetActive(true);
    gICESceneBridge.ConnectScene(sceneInstanceHandle);
}

/**
  \brief A scene instance releases the camera.
  \param sceneInstanceHandle  The scene instance.
*/
// 0x82A6AA68
void User_ICESceneManager::CameraControlDisconnect(unsigned int sceneInstanceHandle)
{
    gICESceneBridge.DisconnectScene(sceneInstanceHandle);
    gICESceneBridge.SetActive(false);
}

/**
  \brief A scene instance that freezes the streamer starts (in the editor): the stream focus moves to the camera and
         the streamer is frozen; ICE waits (Update) until the streamer has loaded there.
  \param sceneInstanceHandle  The scene instance.
*/
// 0x82A76BD8
void User_ICESceneManager::StreamerControlConnect(unsigned int sceneInstanceHandle)
{
    if (TheICEManager.IsEditorOn() && SceneManagerSingleton::Get().Player()->IsFreezingStreamer())
    {
        const rw::math::vpu::Vector3 focus = Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix().GetW();
        GameAssetManagerSingleton::Get().MoveStreamFocus(focus);
        Sk8::Presentation::Get()->GetDataSys().SetStreamerController(Sk8::CreateFrozenStreamerController());
        gICESceneBridge.SetActive(false);
        mWaitForStreamer = true;
    }
}

/**
  \brief A scene instance that froze the streamer ends (in the editor): the streamer follows the camera again.
  \param sceneInstanceHandle  The scene instance.
*/
// 0x82A76D40
void User_ICESceneManager::StreamerControlDisconnect(unsigned int sceneInstanceHandle)
{
    if (TheICEManager.IsEditorOn() && SceneManagerSingleton::Get().Player()->IsFreezingStreamer())
        Sk8::Presentation::Get()->GetDataSys().SetStreamerController(Sk8::CreateCameraStreamerController());
}
