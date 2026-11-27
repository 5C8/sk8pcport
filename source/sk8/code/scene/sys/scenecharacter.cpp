// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneCharacter: a character of a scene, played by a SceneCharacterAnim.
#include "scenecharacter.h"
#include "scenecharacteranim.h"
#include "scenecharactermanager.h"
#include "scenemanagerimpl.h"
#include "scene/scenemanager.h"
typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
namespace Sk8 {
namespace Scene {

// 0x82F7DBE8
SceneCharacter::SceneCharacter(int managerIndex, const char *schemaName, const char *animDBName, const char *animPlayName) : UCOM::Object(0), mManagerIndex(managerIndex), mSchemaName(schemaName), mCharacterAnim(NULL), mTransform(rw::math::vpu::GetMatrix44_Identity())
{
    mCharacterAnim = new (kMemCategory_Scene, "SceneCharacterAnim", EA::Allocator::MEM_PERM) SceneCharacterAnim(this, animDBName, animPlayName);
}

// 0x82F68428
SceneCharacter::~SceneCharacter()
{
    SceneManagerSingleton::Get().GetImpl()->CharacterManager()->RemoveCharacter(this);
    if (mCharacterAnim != NULL)
    {
        delete mCharacterAnim;
        mCharacterAnim = NULL;
    }
}

/// Replaces the animation with animPlayName of animDBName (Scene::SwapAnimation).
// 0x82F7DD20
void SceneCharacter::SwapAnimation(const char *animDBName, const char *animPlayName)
{
    XCORE_PRINT("Scene", "[Scene] SwapAnimation %s %s\n", animDBName, animPlayName);
    if (mCharacterAnim != NULL)
    {
        delete mCharacterAnim;
        mCharacterAnim = NULL;
    }
    mCharacterAnim = new (kMemCategory_Scene, "SceneCharacterAnim", EA::Allocator::MEM_PERM) SceneCharacterAnim(this, animDBName, animPlayName);
}

// 0x82F57500
void SceneCharacter::Init()
{
}

// 0x82F57508
void SceneCharacter::Purge()
{
}

// 0x82F57510
int SceneCharacter::GetEntityType()
{
    return 0;
}

/// Moves the animation to the scene time and evaluates the pose.
// 0x82F7CD98
void SceneCharacter::SetTime(float sceneTime)
{
    mCharacterAnim->SetAnimToTime(sceneTime);
    mCharacterAnim->EvalCurrAnim();
}

/// Advances the animation by deltaTime and evaluates the pose.
// 0x82F57520
void SceneCharacter::AddTime(float deltaTime)
{
    mCharacterAnim->AddTime(deltaTime);
    mCharacterAnim->EvalCurrAnim();
}

// 0x82F57588
rw::math::vpu::Matrix44 SceneCharacter::GetSceneTransform() const
{
    return mTransform;
}

// 0x82F575D0
void SceneCharacter::SetSceneTransform(const rw::math::vpu::Matrix44 &transform)
{
    mTransform = transform;
}

/// The local-to-world matrix of the character's render model.
// 0x82F5F660
rw::math::vpu::Matrix44 SceneCharacter::GetObjectTransform() const
{
    return SceneManagerSingleton::Get().GetImpl()->CharacterManager()->GetLocalToWorldMatrix(mManagerIndex);
}

/// Places the character's render model.
// 0x82F5F770
void SceneCharacter::SetObjectTransform(const rw::math::vpu::Matrix44 &transform)
{
    SceneManagerSingleton::Get().GetImpl()->CharacterManager()->SetLocalToWorldMatrix(mManagerIndex, transform);
}

/// The inverse bind pose of the character's render model.
// 0x82F5F848
rw::math::vpu::Matrix44 *SceneCharacter::GetInvBindPoseBuffer()
{
    return SceneManagerSingleton::Get().GetImpl()->CharacterManager()->GetInvBindPoseBuffer(mManagerIndex);
}

} // namespace Scene
} // namespace Sk8
