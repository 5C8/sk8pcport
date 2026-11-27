// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::ISceneCamera: the interface of the scene camera.

#ifndef SCENE_ISCENECAMERA_H
#define SCENE_ISCENECAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8extern/scene/scenefetypes.h"

namespace Sk8 {
namespace Challenge {

struct tCameraPanInfo;

} // namespace Challenge

namespace Scene {

struct SceneOverlayUsage_t;

/// The camera of the scenes: the ICE camera at a scene's time zero (eye, look-at, direction, field
/// of view or pan info), photo shot times and overlays; implemented by SceneCamera.
class ISceneCamera
{
public:
    // 0x82F54528
    ISceneCamera()
    {
    }

    // 0x82F54540
    virtual ~ISceneCamera()
    {
    }

    virtual void Init() = 0;

    virtual void Purge() = 0;

    virtual bool GetCameraComponentsAtTimeZero(unsigned int, rw::math::vpu::Vector3 &, rw::math::vpu::Vector3 &, rw::math::vpu::Vector3 &, float &) = 0;

    virtual void GetCameraAtTimeZero(unsigned int, Sk8::Challenge::tCameraPanInfo *) = 0;

    virtual float GetTimeAtPhotoShot(unsigned int, unsigned int) = 0;

    virtual bool GetListOfOverlays(unsigned int, SceneOverlayUsage_t &) = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_ISCENECAMERA_H
