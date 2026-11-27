// (c) Electronic Arts. All Rights Reserved.
/// \file livingworldpresentity.cpp
/// Sk8::cLivingWorldPresEntity: fades living world entities in when they spawn and out with the
/// camera distance (ghost technique while not opaque), and binds their opacity to the shader.

#include "livingworldpresentity.h"

#include "presentation/presentation.h"
#include "render/modelinstance.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {

static Util::PooledString m("1");
static cVarBoolRef kRenderLivingWorldOpacityEnabled("Render_Settings", "kRenderLivingWorldOpacityEnabled", "Enable Livingworld Distance Based Opacity", true, NULL);
static cVarFloatRef kLivingWorldTransparancyFadeinFrames("Render_Settings", "kLivingWorldTransparancyFadeinFrames", "Living World Transparancy Fadein Frames", 30.0, 1.0, 120.0, NULL);

/**
  \brief Creates the presentation entity of a living world object, fully opaque.
  \param entityID        The living world entity.
  \param modelAttribKey  The livingworld_models collection of its model.
  \param recipe          Its character recipe (pedestrians), or NULL.
  \param entType         The entity type.
*/
// 0x82E91088
cLivingWorldPresEntity::cLivingWorldPresEntity(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, eEntityType entType)
    : PresentationEntity(recipe, entType)
    , mModelAttribs(modelAttribKey, 0)
    , mEntityID(entityID)
{
    mSpawnTransparency = rw::math::vpu::VecFloat(1.0f);
    mIsGhosted = false;
    mTransparency = rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f);
}

// 0x82E8D748
cLivingWorldPresEntity::~cLivingWorldPresEntity()
{
}

/**
  \brief Advances the spawn fade-in by one frame and sets the opacity: with distance based opacity
         on, the entity fades out between its model's opaque and transparent radii when far from
         the camera, and between its close opaque and close transparent radii when near it; it
         never shows more than its spawn fade-in. Selects the ghost technique while not opaque.
*/
// 0x82E9AC38 (#line: the asserts report lines 59 and 67, as in the binary)
void cLivingWorldPresEntity::Update()
#line 38
{
    // The spawn fade-in reaches full opacity after kLivingWorldTransparancyFadeinFrames frames.
    mSpawnTransparency += 1.0f / kLivingWorldTransparancyFadeinFrames;
    mSpawnTransparency = rw::math::vpu::Clamp(mSpawnTransparency, rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_One());

    if (kRenderLivingWorldOpacityEnabled)
    {
        rw::math::vpu::VecFloat opacity(1.0f);

        const rw::math::vpu::VecFloat mOpaqueRadius(mModelAttribs.Opaque_Radius());
        const rw::math::vpu::VecFloat mTransparentRadius(mModelAttribs.Transparent_Radius());
        const rw::math::vpu::VecFloat mCloseOpaqueRadius(mModelAttribs.Close_Opaque_Radius());
        const rw::math::vpu::VecFloat mCloseTransparentRadius(mModelAttribs.Close_Transparent_Radius());

        const rw::math::vpu::Vector3 cameraPosition = Presentation::Get()->GetCameraPresentation().GetMatrix().GetW();
        const rw::math::vpu::VecFloat distance = Math::Magnitude(cameraPosition - rw::math::vpu::Vector3(GetBoundsCenter().mV));

        if (distance > mOpaqueRadius)
        {
            // Far: fades out from the opaque radius to the transparent radius.

            XCORE_ASSERT(!Math::IsSimilar(mOpaqueRadius, mTransparentRadius));
            opacity -= (rw::math::vpu::Clamp(distance, mOpaqueRadius, mTransparentRadius) - mOpaqueRadius) / (mTransparentRadius - mOpaqueRadius);
        }
        else if (mCloseOpaqueRadius > distance)
        {
            // Near: fades out from the close opaque radius in to the close transparent radius, so
            // the entity does not block the view.

            XCORE_ASSERT(!Math::IsSimilar(mCloseOpaqueRadius, mCloseTransparentRadius));
            opacity -= (mCloseOpaqueRadius - rw::math::vpu::Clamp(distance, mCloseTransparentRadius, mCloseOpaqueRadius)) / (mCloseOpaqueRadius - mCloseTransparentRadius);
        }

        SetOpacity(rw::math::vpu::Min(opacity, mSpawnTransparency));
    }
    else
    {
        SetOpacity(1.0f);
    }

    if (mIsGhosted)
        SetTechnique(Render::RenderMan::GetGhostEffectHash());
    else
        SetTechnique(Render::RenderMan::GetDefaultEffectHash());
}

/**
  \brief Binds the shader constants of the current LOD's model instances, and the opacity as the
         pixel shader's ghostfactor.
*/
// 0x82E98900
#line 100
void cLivingWorldPresEntity::BindConstants()
{
    PresentationEntity::BindConstants();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "ghostfactor", &mTransparency, Render::cModelInstance::instanceLevelParam, 1);
}

} // namespace Sk8
