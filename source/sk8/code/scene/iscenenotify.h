// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::ISceneNotify: the notifications a playing scene sends.

#ifndef SCENE_ISCENENOTIFY_H
#define SCENE_ISCENENOTIFY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Scene {

/// Told when a scene takes or gives back control of the camera and of the streamer.
class ISceneNotify
{
public:
    // 0x82F547A0
    ISceneNotify()
    {
    }

    // 0x82F547B8
    virtual ~ISceneNotify()
    {
    }

    virtual void CameraControlConnect(unsigned int) = 0;

    virtual void CameraControlDisconnect(unsigned int) = 0;

    virtual void StreamerControlConnect(unsigned int) = 0;

    virtual void StreamerControlDisconnect(unsigned int) = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_ISCENENOTIFY_H
