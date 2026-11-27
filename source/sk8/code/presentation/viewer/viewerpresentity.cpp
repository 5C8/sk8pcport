// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::ViewerPresEntity: the character previewer's entity; binds the character lighting constants and
/// poses the character in its bind pose (or the Maya bind pose), turned by the Previewer Rotate variable.
#include "viewerpresentity.h"

#include "anim/database.h"
#include "anim/databasemanager.h"
#include "debug/debugoverlay.h"
#include "presentation/presentationhelper.h"
#include "recipes/schemamanager.h"
#include "render/debugdraw.h"
#include "render/modelinstance.h"
#include "render/renderman.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > TheSchemaManager;

#line 8
static cVarFloatRef kPreviewerRotate("Previewer", "kPreviewerRotate", "Rotate", 0.0f, -3.15f, 3.15f, NULL);
static cVarBoolRef cvMayaBindPoseOnly("Previewer", "cvMayaBindPoseOnly", "Maya Bind pose", true, NULL);

namespace Sk8 {

/// Creates an empty skinned entity (the recipe comes with Init).
// 0x82E024F0
#line 15
ViewerPresEntity::ViewerPresEntity() : PresentationEntity(NULL, eEntTypSkinned)
{
    m_LastRotation = 0.0f;
    mMarqueeType = false;
    poseBuffer = NULL;
}

/// Frees the pose buffer and unloads the recipe.
// 0x82E02588
#line 23
ViewerPresEntity::~ViewerPresEntity()
{
    if (poseBuffer != NULL)
        delete[] poseBuffer;
    TheSchemaManager::Get().RequestUnload(m_Recipe, NULL);
}

/**
  \brief Shows a character recipe; marquee characters are flagged as such.
  \param recipe  The character recipe.
*/
// 0x82DF2AE0
#line 32
void ViewerPresEntity::Init(Schema::CharacterSchema *recipe)
{

    AddRecipe(recipe);
    mMarqueeType = recipe->GetCategory() == Schema::CharacterSchema::Category_Marquee;
}

/// Uploads the matrices of every part of the current LOD, then gives its material sort keys.
// 0x82DF2B40
#line 39
const xcore::xvector<SORT_KEY_TYPE,37,0> &ViewerPresEntity::GetMtlSrtKeyList()
{
    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].PackAndMultiplyMatricesForUpload(m_MatLtoW);
    }


    return m_vLODMtlSortKeys[m_uiCurrLODLvl];
}

/// Binds the entity constants, then points the character lighting parameters (light rig intensities,
/// key/sec/fill/rim lights; the 9 irradiance coefficients for the pixel and the vertex shaders) of every part of the current LOD at the
/// render manager's lighting.
// 0x82E0EF70
#line 51
void ViewerPresEntity::BindConstants()
{

    PresentationEntity::BindConstants();
    Render::LightingParams &lighting = Render::RenderMan::Get()->GetLightingParams();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "light_sun_intensities", &lighting.light_sun_intensities, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "light_sun_spec_intensities", &lighting.light_sun_spec_intensities, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "light_shadow_intensities", &lighting.light_shadow_intensities, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "light_shadow_spec_intensities", &lighting.light_shadow_spec_intensities, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "light_spec_powers", &lighting.light_spec_powers, Render::cModelInstance::effectLevelParam, 1);

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "key_light_direction", &lighting.key_light_direction, Render::cModelInstance::effectLevelParam, 1);

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "key_light_sun_color", &lighting.key_light_sun_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "key_light_sun_spec_color", &lighting.key_light_sun_spec_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "key_light_shadow_color", &lighting.key_light_shadow_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "key_light_shadow_spec_color", &lighting.key_light_shadow_spec_color, Render::cModelInstance::effectLevelParam, 1);


        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sec_light_direction", &lighting.sec_light_direction, Render::cModelInstance::effectLevelParam, 1);

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sec_light_sun_color", &lighting.sec_light_sun_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sec_light_sun_spec_color", &lighting.sec_light_sun_spec_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sec_light_shadow_color", &lighting.sec_light_shadow_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sec_light_shadow_spec_color", &lighting.sec_light_shadow_spec_color, Render::cModelInstance::effectLevelParam, 1);


        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "fill_light_direction", &lighting.fill_light_direction, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "fill_light_sun_color", &lighting.fill_light_sun_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "fill_light_shadow_color", &lighting.fill_light_shadow_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "fill_light_spread", &lighting.fill_light_spread, Render::cModelInstance::effectLevelParam, 1);

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "rim_light_direction", &lighting.rim_light_direction, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "rim_light_sun_color", &lighting.rim_light_sun_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "rim_light_shadow_color", &lighting.rim_light_shadow_color, Render::cModelInstance::effectLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "rim_light_spread", &lighting.rim_light_spread, Render::cModelInstance::effectLevelParam, 1);























        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "irradiance", reinterpret_cast<const rw::math::vpu::Vector4 *>(lighting.charLightMan.GetIrradianceData()), Render::cModelInstance::effectLevelParam, 9);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "irradiance", reinterpret_cast<const rw::math::vpu::Vector4 *>(lighting.charLightMan.GetIrradianceData()), Render::cModelInstance::effectLevelParam, 9);
    }

}

/// Poses the character (see PreviewerUpdate).
// 0x82E2DA30
#line 121
void ViewerPresEntity::Update()
{
    PreviewerUpdate();
}

/**
  \brief Poses the character from the bind pose of its animation database (or the identity, for the
         Maya bind pose), uploads the bone transforms, and turns the entity when Previewer Rotate changed.
*/
// 0x82E289A0
#line 126
void ViewerPresEntity::PreviewerUpdate()
{
    static rw::math::vpu::Matrix44 *mInvBindPoseBuffer = NULL;
    unsigned int maxBone;
    unsigned int *msBoneRemapTable[64];
    const Anim::HierarchyData *hierarchy = TheDataBaseManager::Get().GetDataBase(Util::FastString<36>(m_animation_db_name.c_str()))->GetHierarchy();





    for (unsigned int i = 0; i < m_Recipe->GetNumParts(m_uiCurrLODLvl); ++i)
        msBoneRemapTable[i] = RemapBones(m_vLODMdlInstances[m_uiCurrLODLvl][i].GetModel(), maxBone, hierarchy, "Hips");

    if (mInvBindPoseBuffer == NULL)
        mInvBindPoseBuffer = new (kMemCategory_CAC, "invBindPoseBuffer", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[hierarchy->mNbBones];
    FillInvBPBuffer(m_vLODMdlInstances[m_uiCurrLODLvl], m_Recipe->GetNumParts(m_uiCurrLODLvl), hierarchy, mInvBindPoseBuffer, "Hips");

    if (poseBuffer != NULL)
    {



        const unsigned int numBones = hierarchy->mNbBones;

        for (unsigned int bone = 0; bone < numBones; ++bone)
        {
            // The pose matrices are affine: clear the w column.
            poseBuffer[bone].GetX().SetW(0.0f);
            poseBuffer[bone].GetY().SetW(0.0f);
            poseBuffer[bone].GetZ().SetW(0.0f);
            poseBuffer[bone].GetW().SetW(1.0f);

            if (!cvMayaBindPoseOnly)
                poseBuffer[bone] = mInvBindPoseBuffer[bone] * poseBuffer[bone];
            else
                poseBuffer[bone].SetIdentity();
        }

        UpdateBoneTransforms(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], poseBuffer, msBoneRemapTable, m_MatLtoW);
    }
    for (unsigned int i = 0; i < m_Recipe->GetNumParts(m_uiCurrLODLvl); ++i)
        delete[] msBoneRemapTable[i];

    if (kPreviewerRotate != m_LastRotation)
    {
        // Undo the last rotation about y, then apply the new one.
        const rw::math::vpu::Matrix44 prev_mat = rw::math::vpu::Matrix44FromEulerXYZ(rw::math::vpu::Vector3(0.0f, -m_LastRotation, 0.0f));
        m_MatLtoW = rw::math::vpu::Matrix44FromEulerXYZ(rw::math::vpu::Vector3(0.0f, kPreviewerRotate, 0.0f)) * prev_mat * m_MatLtoW;

        m_LastRotation = kPreviewerRotate;
    }

}

/// Draws the recipe's name above the entity.
// 0x82E02668
#line 179
void ViewerPresEntity::DebugRender()
{


    // Shipped as is: the name is passed as the format string.
    const rw::math::vpu::Vector4 pos = m_MatLtoW.wAxis + rw::math::vpu::Vector4(0.0f, 2.0f, 0.0f, 0.0f);
    Render::Debug::Text3D text;
    text.DrawText3D(rw::math::vpu::Vector3(pos.GetX(), pos.GetY(), pos.GetZ()), 100.0f, xcore::tRGBA::kOrange, m_Recipe->GetSchemaName());
}

} // namespace Sk8
