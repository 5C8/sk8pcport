// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LivingWorldDebugHarness: the LiveDev cursor for picking, placing and inspecting living world entities.

#ifndef LIVINGWORLD_LIVINGWORLDDEBUGHARNESS_H
#define LIVINGWORLD_LIVINGWORLDDEBUGHARNESS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "datatypes.h"
#include "rw/math/vpu/matrix44affine.h"

namespace Sk8 {
namespace LivingWorld {

/// LiveDev debug harness (AI_LiveDev console variables): a cursor in front of the camera that selects the nearest
/// pedestrian or vehicle, can drop it or make it seek, and can cull every other entity.
class LivingWorldDebugHarness
{
    rw::math::vpu::Matrix44Affine mCursorTransform;
    unsigned int mEntityId;
    bool mbCullAllButSelectedEntity;

public:
    LivingWorldDebugHarness();

    virtual ~LivingWorldDebugHarness()
    {
    }

    void Update();

    unsigned int GetSelectedEntityID()
    {
        return mEntityId;
    }

    rw::math::vpu::Matrix44Affine GetTransform();

    eTransformDebugMode GetTransformMode();

    void DropSelectedEntity();

    void ForceSeekForSelectedEntity();

    bool ShouldCullAllButSelectedEntity()
    {
        return mbCullAllButSelectedEntity;
    }

private:
    void UpdateCursor(rw::math::vpu::Matrix44Affine &camMat);

    void UpdateSelection();
};

void DropSelectedEntity(void *formal);

void ForceSeekSelectedEntity(void *formal);

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDDEBUGHARNESS_H
