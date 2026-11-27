// (c) Electronic Arts. All Rights Reserved.
/// \file simplepresentity.cpp
/// Sk8::SimplePresEntity: a static entity lit by the world shadow map (sun matrix rows and the
/// lighting texture).

#include "simplepresentity.h"

#include "render/modelinstance.h"
#include "render/worldshadowman.h"

namespace Sk8 {

// 0x82E83CF0
#line 8
SimplePresEntity::SimplePresEntity() : PresentationEntity(NULL, eEntTypStatic)
{
    poseBuffer = NULL;
}

// 0x82E5CA38
#line 15
SimplePresEntity::~SimplePresEntity()
{
}

// 0x82E839A0
#line 21
void SimplePresEntity::Init(Schema::CharacterSchema *recipe)
{

    AddRecipe(recipe);
}

/**
  \brief Binds the entity's shader constants, then per part of the current LOD the world shadow
         lighting texture and the sun matrix rows.
*/
// 0x82E57B80
#line 29
void SimplePresEntity::BindConstants()
{


    PresentationEntity::BindConstants();
    // The texture itself goes where the parameter value's address is expected, as in every
    // lightingTexture binding of the binary.
    const renderengine::Texture *lightingTexture = Render::RenderMan::Get()->GetWorldShadowMan()->GetTexture();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "lightingTexture", (renderengine::Texture *const *)lightingTexture, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sunmatx", &m_SunMatX, Render::cModelInstance::instanceLevelParam, 1);

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sunmatz", &m_SunMatZ, Render::cModelInstance::instanceLevelParam, 1);
    }
}

/**
  \brief Fills the world shadow sun matrix rows at the entity's position and binds the lighting
         texture again.
*/
// 0x82E57EB8
#line 47
void SimplePresEntity::Update()
{



    const rw::math::vpu::Matrix44 matLtoW = GetLocalToWorldMatrix();
    const rw::math::vpu::Vector4 boundsCenter(matLtoW.wAxis.GetX(), matLtoW.wAxis.GetY(), matLtoW.wAxis.GetZ(), 0.0f);


    Render::RenderMan::Get()->GetWorldShadowMan()->FillShadow(boundsCenter, m_SunMatX, m_SunMatZ);
    const renderengine::Texture *lightingTexture = Render::RenderMan::Get()->GetWorldShadowMan()->GetTexture();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "lightingTexture", (renderengine::Texture *const *)lightingTexture, Render::cModelInstance::effectLevelParam, 1);
    }
}

/**
  \brief Draws the recipe's name 2 m above the entity.
*/
// 0x82E53678
#line 67
void SimplePresEntity::DebugRender()
{
    // Shipped as is: the name is passed as the format string.
    const rw::math::vpu::Vector4 pos = m_MatLtoW.wAxis + rw::math::vpu::Vector4(0.0f, 2.0f, 0.0f, 0.0f);
    Render::Debug::Text3D text;
    text.DrawText3D(rw::math::vpu::Vector3(pos.GetX(), pos.GetY(), pos.GetZ()), 100.0f, xcore::tRGBA::kOrange, m_Recipe->GetSchemaName());
}

} // namespace Sk8
