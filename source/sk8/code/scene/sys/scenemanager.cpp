// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneManager: the game's interface to the scene system, forwarding to SceneManagerImpl.

#include "characteranimsaver.h"
#include "scenebindirectory.h"
#include "scenecamera.h"
#include "scenechooser.h"
#include "scenemanagerimpl.h"
#include "sceneplayer.h"
#include "scene/icharacteranimsaver.h"
#include "scene/iscenechooser.h"
#include "scene/iscenedirectory.h"
#include "scene/iscenenotify.h"
#include "scene/isceneplayer.h"
#include "scene/scenemanager.h"

namespace Sk8 {
namespace Scene {

/// Creates the implementation (scene memory).
// 0x82F5C948
SceneManager::SceneManager()
{
    mSceneManagerImpl = new (kMemCategory_Scene, "SceneManagerImpl", EA::Allocator::MEM_PERM) SceneManagerImpl();
}

// 0x82F54C60
SceneManager::~SceneManager()
{
    delete mSceneManagerImpl;
}

// 0x82F59020
bool SceneManager::IsInNIS()
{
    return mSceneManagerImpl->IsInNIS();
}

// 0x82F59030
bool SceneManager::IsInOnlineNIS()
{
    return mSceneManagerImpl->IsInOnlineNIS();
}

// 0x82F59058
bool SceneManager::IsInFlythroughNIS()
{
    return mSceneManagerImpl->IsInFlythroughNIS();
}

// 0x82F59068
bool SceneManager::IsInCharacterNIS()
{
    return mSceneManagerImpl->IsInCharacterNIS();
}

// 0x82F59078
bool SceneManager::IsInReplayNIS()
{
    return mSceneManagerImpl->IsInReplayNIS();
}

// 0x82F59088
bool SceneManager::IsInNonVisIndicatorNIS()
{
    return mSceneManagerImpl->IsInNonVisIndicatorNIS();
}

// 0x82F59098
bool SceneManager::IsInPhotoChallengeNIS()
{
    return mSceneManagerImpl->IsInPhotoChallengeNIS();
}

// 0x82F590A8
bool SceneManager::IsInTrickbookView()
{
    return mSceneManagerImpl->IsInTrickbookView();
}

// 0x82F590D0
bool SceneManager::IsTrickbookCharacterEnabled()
{
    return mSceneManagerImpl->IsTrickbookCharacterEnabled();
}

// 0x82F7E598
void SceneManager::Init()
{
    mSceneManagerImpl->Init();
}

// 0x82F59110
void SceneManager::Purge()
{
    mSceneManagerImpl->Purge();
}

// 0x82F7DE78
void SceneManager::UpdateInput()
{
    mSceneManagerImpl->UpdateInput();
}

// 0x82F7DE88
void SceneManager::UpdateFrameBegin(float dt)
{
    mSceneManagerImpl->UpdateFrameBegin(dt);
}

// 0x82F6A368
void SceneManager::UpdateFrameEnd()
{
    mSceneManagerImpl->UpdateFrameEnd();
}

// 0x82F54CA8
ISceneDirectory *SceneManager::Directory()
{
    return mSceneManagerImpl->Directory();
}

// 0x82F54D28
ISceneChooser *SceneManager::Chooser()
{
    return mSceneManagerImpl->Chooser();
}

// 0x82F54DA8
ISceneLoader *SceneManager::Loader()
{
    return mSceneManagerImpl->Loader();
}

// 0x82F54E28
IScenePlayer *SceneManager::Player()
{
    return mSceneManagerImpl->Player();
}

// 0x82F54EA8
ISceneCamera *SceneManager::Camera()
{
    return mSceneManagerImpl->Camera();
}

// 0x82F54F28
ICharacterAnimSaver *SceneManager::AnimSaver()
{
    return mSceneManagerImpl->AnimSaver();
}

/// Makes notify the scene notify (one at a time: it replaces the current one).
// 0x82F54FA8
void SceneManager::RegisterNotify(ISceneNotify *notify)
{
    mSceneManagerImpl->SetNotify(notify);
}

/// Clears the scene notify (whichever is registered).
// 0x82F54FB8
void SceneManager::UnregisterNotify(ISceneNotify *notify)
{
    mSceneManagerImpl->ClearNotify();
}

// 0x82F7DE98
void SceneManager::AddEventHandlers()
{
    mSceneManagerImpl->AddEventHandlers();
}

// 0x82F59120
void SceneManager::ReleaseEventHandlers()
{
    mSceneManagerImpl->ReleaseEventHandlers();
}

// 0x82F6CE48
void SceneManager::DisplayNISState()
{
    mSceneManagerImpl->DisplayNISState();
}

} // namespace Scene
} // namespace Sk8
