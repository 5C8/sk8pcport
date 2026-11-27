// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneCharacter: a character placed and animated by a scene.

#ifndef SCENE_SYS_SCENECHARACTER_H
#define SCENE_SYS_SCENECHARACTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sceneientity.h"
#include "EASTL/string.h"
#include "rw/math/vpu/matrix44.h"
#include "scaffold/core/memory/eastl_allocator.h"
#include "scaffold/util/UCOM.h"
#include "ice/sk8/iceuserworldmanager.h"
namespace Sk8 {
namespace Scene {

class SceneCharacterAnim;

/// A character of a scene: its character manager slot, schema (model) name, the scene animation that
/// drives it and its transform.
class SceneCharacter : public UCOM::Object, public IEntity
{
    int mManagerIndex;
    eastl::basic_string<char,xcore::eastl_alloc<39> > mSchemaName;
    SceneCharacterAnim *mCharacterAnim;
    rw::math::vpu::Matrix44 mTransform;

public:
    SceneCharacter(int managerIndex, const char *schemaName, const char *animDBName, const char *animPlayName);

    virtual ~SceneCharacter();

    virtual void Init();

    virtual void Purge();

    virtual int GetEntityType();

    virtual void SetTime(float sceneTime);

    virtual void AddTime(float deltaTime);

    virtual rw::math::vpu::Matrix44 GetSceneTransform() const;

    virtual void SetSceneTransform(const rw::math::vpu::Matrix44 &transform);

    virtual rw::math::vpu::Matrix44 GetObjectTransform() const;

    virtual void SetObjectTransform(const rw::math::vpu::Matrix44 &transform);

    virtual void SwapAnimation(const char *animDBName, const char *animPlayName);

    // 0x82F57450
    int GetManagerIndex()
    {
        return mManagerIndex;
    }

    // 0x82F59C98
    const char *GetSchemaName()
    {
        return mSchemaName.c_str();
    }

    // 0x82F57460
    SceneCharacterAnim *GetAnim()
    {
        return mCharacterAnim;
    }

    rw::math::vpu::Matrix44 *GetInvBindPoseBuffer();
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENECHARACTER_H
