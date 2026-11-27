// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::RibbonPresEntity: the render entity of one ribbon marker; binds its timer, scale, colours and
/// lights as shader constants and runs its looping animation timer.
#include "ribbonpresentity.h"

#include "render/modelinstance.h"
#include "scaffold/profiling/impl/profileimpl.h"

namespace Sk8 {

/**
  \brief Creates the entity of a ribbon model: timer at 0 and opaque, unit scale, white colours and
         lights, a 5 second animation, disabled.
  \param modelData  The ribbon model.
*/
// 0x82E32960
#line 25
RibbonPresEntity::RibbonPresEntity(const pegasus::tInstance *modelData)
    : WorldPresEntity(modelData),
      m_Timer(0.0f, 1.0f, 0.0f, 0.0f),

      m_ScaleFactor(1.0f, 0.0f, 0.0f, 0.0f),
      m_Colour2d(1.0f, 1.0f, 1.0f, 1.0f),
      m_Colour3d(1.0f, 1.0f, 1.0f, 1.0f),
      m_LightAColour(1.0f, 1.0f, 1.0f, 1.0f),

      m_LightBColour(1.0f, 1.0f, 1.0f, 1.0f),
      m_LightADir(1.0f, 1.0f, 1.0f, 0.0f),
      m_LightBDir(1.0f, 1.0f, 1.0f, 0.0f),
      m_AnimDuration(5.0f),
      m_Enable(false)
{
    m_EntityType = eEntTypRibbon;
    BindConstants();
}

// 0x82E059B0
#line 43
RibbonPresEntity::~RibbonPresEntity()
{
}

/// The constants are bound by pointer (BindConstants), so there is nothing to update.
// 0x82DF2028
#line 51
void RibbonPresEntity::UpdateConstants()
{
}

/// Binds the world entity constants, then points the ribbon shader parameters of every part of the
/// current LOD at the entity's timer, colours, scale and lights.
// 0x82E0CD08
#line 53
void RibbonPresEntity::BindConstants()
{
    WorldPresEntity::BindConstants();
    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "mTimer", &m_Timer, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "color3d", &m_Colour3d, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "scale_factor", &m_ScaleFactor, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "color2d", &m_Colour2d, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "lightAColor", &m_LightAColour, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "lightADir", &m_LightADir, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "lightBColor", &m_LightBColour, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "lightBDir", &m_LightBDir, Render::cModelInstance::instanceLevelParam, 1);
    }
}

/**
  \brief Advances the animation timer, wrapping it into [0, animation duration].
  \param dT  Frame time.
*/
// 0x82DFA720
#line 71
void RibbonPresEntity::Update(float dT)
{
    float time = m_Timer.GetX() + dT;

    if (time > m_AnimDuration)
    {
        time -= m_AnimDuration;
    }
    else if (time < 0.0f)
    {
        time += m_AnimDuration;
    }
    m_Timer.SetX(time);
}

} // namespace Sk8
