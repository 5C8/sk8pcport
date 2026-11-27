// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::IEntity: the interface of an entity a scene animates.

#ifndef SCENE_SYS_SCENEIENTITY_H
#define SCENE_SYS_SCENEIENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44.h"

namespace Sk8 {
namespace Scene {

/// An entity of a scene (a character): its type, time, scene and object transforms and animation
/// swaps; implemented by SceneCharacter.
class IEntity
{
public:
    // 0x82F54458
    IEntity()
    {
    }

    // 0x82F54470
    virtual ~IEntity()
    {
    }

    virtual void Init() = 0;

    virtual void Purge() = 0;

    virtual int GetEntityType() = 0;

    virtual void SetTime(float) = 0;

    virtual void AddTime(float) = 0;

    virtual rw::math::vpu::Matrix44 GetSceneTransform() const = 0;

    virtual void SetSceneTransform(const rw::math::vpu::Matrix44 &) = 0;

    virtual rw::math::vpu::Matrix44 GetObjectTransform() const = 0;

    virtual void SetObjectTransform(const rw::math::vpu::Matrix44 &) = 0;

    virtual void SwapAnimation(const char *, const char *) = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENEIENTITY_H
