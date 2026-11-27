// (c) Electronic Arts. All Rights Reserved.
/// \file fullhandfaceprespedestrian.cpp
/// Sk8::cFullHandFacePresPedestrian: the marquee living world pedestrian, whose full hands and face
/// animate: its local SQT block and inverse bind pose, and its world shadow lighting.

#include "fullhandfaceprespedestrian.h"

#include "presentation/livingworld/livingworldskinnedpresentity.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"
#include "render/modelinstance.h"
#include "render/renderman.h"
#include "render/worldshadowman.h"
#include "util/memstore.h"

namespace Sk8 {

/**
  \brief Creates the pedestrian (see cPresPedestrian), takes a local SQT block from the SQT store and
         sets every bone of it to identity; the entity spawns fully transparent.
  \param faceBindPoseGUID  The face bind pose of the pedestrian.
  \param InvBPBuffer       Its inverse bind pose buffer, a block of matrixMemStore it frees.
*/
// 0x82E9B508
cFullHandFacePresPedestrian::cFullHandFacePresPedestrian(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, MemStore &matrixMemStore, MemStore &sqtMemStore, rw::math::vpu::Vector4 colours[2], tLivingWorldPresEntityTypeAnimData &animData, unsigned int faceBindPoseGUID, rw::math::vpu::Matrix44 *InvBPBuffer)
    : cPresPedestrian(entityID, modelAttribKey, recipe, matrixMemStore, sqtMemStore, colours, animData, InvBPBuffer)
    , FaceBindPoseGUID(faceBindPoseGUID)
    , FullHandFaceLocalSQTs(NULL)
    , FullInvBindPoseBuffer(InvBPBuffer)
    , FullHandFaceMatrixMemStore(matrixMemStore)
    , FullHandFaceLocalSQTMemStore(sqtMemStore)
#line 27
{
    FullHandFaceLocalSQTs = reinterpret_cast<AnimCmdSys::SQTExt *>(sqtMemStore.RequestBlock());
    XCORE_ASSERT(this->FullHandFaceLocalSQTs != 0);

    const unsigned int numBones = animData.mHir->mNbBones;
    for (unsigned int bone = 0; bone < numBones; ++bone)
    {
        FullHandFaceLocalSQTs[bone].mScale = rw::math::vpu::GetVector4_One();
        FullHandFaceLocalSQTs[bone].mQuat = rw::math::vpu::GetQuaternion_Identity();
        FullHandFaceLocalSQTs[bone].mTrans = rw::math::vpu::GetVector4_Zero();
    }

    BindConstants();

    SetSpawnTransparency(rw::math::vpu::VecFloat(0.0f));
}

/**
  \brief Returns the local SQT block and the inverse bind pose buffer to their stores.
*/
// 0x82E8DB28
cFullHandFacePresPedestrian::~cFullHandFacePresPedestrian()
#line 45
{
    XCORE_ASSERT(this->FullHandFaceLocalSQTs != 0);
    FullHandFaceLocalSQTMemStore.FreeBlock(FullHandFaceLocalSQTs);
    FullHandFaceLocalSQTs = NULL;
    FullHandFaceMatrixMemStore.FreeBlock(FullInvBindPoseBuffer);
    FullInvBindPoseBuffer = NULL;
}

/**
  \brief Switches to another level of detail and sets the skinning up for its meshes.
  \param uiNewLOD  The new level of detail.
*/
// 0x82E8DBE8
void cFullHandFacePresPedestrian::SwitchLOD(unsigned int uiNewLOD)
#line 54
{
    PresentationEntity::SwitchLOD(uiNewLOD);
    InitSkinning();
}

/**
  \brief Binds the pedestrian's shader constants, then per mesh of the current level of detail the
         world shadow lighting texture and the sun matrix rows.
*/
// 0x82E98DA8
void cFullHandFacePresPedestrian::BindConstants()
#line 58
{
    cPresPedestrian::BindConstants();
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
  \brief Updates the pedestrian (cLivingWorldSkinnedPresEntity::Update), then fills its world shadow
         sun matrix rows at its position and binds the lighting texture again.
*/
// 0x82E9B668
void cFullHandFacePresPedestrian::Update()
#line 71
{
    cLivingWorldSkinnedPresEntity::Update();

    const rw::math::vpu::Matrix44 matLtoW = GetLocalToWorldMatrix();
    const rw::math::vpu::Vector4 boundsCenter(matLtoW.wAxis.GetX(), matLtoW.wAxis.GetY(), matLtoW.wAxis.GetZ(), 0.0f);
    Render::RenderMan::Get()->GetWorldShadowMan()->FillShadow(boundsCenter, m_SunMatX, m_SunMatZ);

    const renderengine::Texture *lightingTexture = Render::RenderMan::Get()->GetWorldShadowMan()->GetTexture();
    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "lightingTexture", (renderengine::Texture *const *)lightingTexture, Render::cModelInstance::effectLevelParam, 1);
    }
}

} // namespace Sk8
