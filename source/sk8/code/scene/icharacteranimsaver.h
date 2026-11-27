// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::ICharacterAnimSaver: the interface that records a character's animation for a scene.

#ifndef SCENE_ICHARACTERANIMSAVER_H
#define SCENE_ICHARACTERANIMSAVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44.h"
#include "singletons/theglobalattributecollection.h"
namespace Sk8 {
namespace Scene {

/// Saves a replay skater's animation frame by frame (pose buffers between SaveFrameBegin and
/// SaveFrameEnd); implemented by CharacterAnimSaver.
class ICharacterAnimSaver
{
public:
    // 0x82F54710
    ICharacterAnimSaver()
    {
    }

    // 0x82F54728
    virtual ~ICharacterAnimSaver()
    {
    }

    virtual void SaveReplaySkaterAnim(int, int) = 0;

    virtual bool IsSaving() = 0;

    virtual void SaveFrameBegin(unsigned int) = 0;

    virtual void SavePoseBuffer(const rw::math::vpu::Matrix44 *, const rw::math::vpu::Matrix44 *) = 0;

    virtual void SaveFrameEnd() = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_ICHARACTERANIMSAVER_H
