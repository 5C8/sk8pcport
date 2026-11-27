// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::ISceneChooser: the interface that picks the scene to play.

#ifndef SCENE_ISCENECHOOSER_H
#define SCENE_ISCENECHOOSER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Scene {

/// Turns a scene request (a type and a name) into the hash of the scene to play; implemented by
/// SceneChooser.
class ISceneChooser
{
public:
    // 0x82F540F0
    ISceneChooser()
    {
    }

    // 0x82F54108
    virtual ~ISceneChooser()
    {
    }

    virtual unsigned int VerifyScene(int, const char *) = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_ISCENECHOOSER_H
