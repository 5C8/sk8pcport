// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLivingWorldPresEntity: the presentation entity of a living world object (pedestrian, vehicle, prop).

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTITY_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/livingworld_models.h"
#include "livingworld/entity/livingworldentitytypes.h"
#include "presentation/PresentationEntity.h"
#include "scaffold/core/confman/consolevar.h"

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldReplayData;

} // namespace LivingWorld
} // namespace Sk8

/// Debug menu switch: draw the living world entities.
static cVarBoolRef kRenderLivingWorld("Render_Settings", "kRenderLivingWorld", "Render Livingworld Entities", true, NULL);

namespace Sk8 {

/// Presentation entity of a living world object: its model attributes and living world ID, its
/// transparency (x: opacity; ghosted below 1) and the transparency it fades in with when spawned.
class cLivingWorldPresEntity : public PresentationEntity
{
    Attrib::Gen::livingworld_models mModelAttribs;
    LivingWorld::tEntityLivingWorldID mEntityID;
    rw::math::vpu::Vector4 mTransparency;
    bool mIsGhosted;
    rw::math::vpu::VecFloat mSpawnTransparency;

public:
    cLivingWorldPresEntity(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, eEntityType entType);

    virtual ~cLivingWorldPresEntity();

    // 0x82E8D7A0
    virtual unsigned int GetEntityID() const
    {
        return (unsigned int)mEntityID;
    }

    // 0x82E8C950
    const Attrib::Gen::livingworld_models &GetModelAttribs() const
    {
        return mModelAttribs;
    }

    // 0x82E8D7B0
    virtual void DebugDraw()
    {
    }

    virtual void Update();

    // 0x82E8D7B8
    virtual bool IsEnabled()
    {
        return kRenderLivingWorld;
    }

    // 0x82E8C960
    void SetOpacity(float level)
    {
        mIsGhosted = level < 1.0f;
        mTransparency.SetX(level);
    }

    // 0x82E8D7D8
    virtual void UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent)
    {
    }

    virtual void BindConstants();

protected:
    // 0x82E8C9B0
    const rw::math::vpu::VecFloat &GetSpawnTransparency() const
    {
        return mSpawnTransparency;
    }

    // 0x82E8C9C0
    void SetSpawnTransparency(const rw::math::vpu::VecFloat &spawnTransparency)
    {
        mSpawnTransparency = spawnTransparency;
    }
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTITY_H
