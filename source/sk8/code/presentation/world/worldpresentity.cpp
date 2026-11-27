// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::WorldPresEntity: one static world model instance (or the sky box) of the world presentation,
/// with per-mesh bounding boxes for frustum culling.

#include "worldpresentity.h"

#include "presentation/presentation.h"
#include "render/frustum.h"
#include "render/meshdebug.h"
#include "render/modelinstance.h"
#include "pegasus/rmeshdata.h"

#include <string.h>

namespace Sk8 {

bool WorldPresEntity::mEnableRender = true;

// (#line: the profile markers and asserts report the lines of the original file.)

// 0x82DF1F38
void WorldPresEntity::EnableWorldPresEntityRender()
{
    mEnableRender = true;
}

// 0x82DF1F50
void WorldPresEntity::DisableWorldPresEntityRender()
{
    mEnableRender = false;
}

// 0x82E31710
/**
  \brief Creates the entity of one world model instance: places it at the instance's transform,
         makes it the sky box when the model is named "skybox", and builds the per-mesh bounding
         boxes (local, world and the cull flags), padded to a multiple of four for the VMX cull.
  \param modelData  The world model instance.
*/
WorldPresEntity::WorldPresEntity(const pegasus::tInstance *modelData)
    : PresentationEntity(NULL, eEntTypWorld),
      m_pvpMeshList(NULL)
{
#line 37
    PROFILE_FUNCTION();

    XCORE_ASSERT(modelData != NULL);
    AddModelInstances(&modelData, 1);

    // Pushed after the real boxes until there are a multiple of four.
    static pegasus::tAABB fillerBB;

    rw::math::vpu::Matrix44 matLToW(modelData->m_TransformMatrix);
    SetLocalToWorldMatrix(matLToW);

    // The first entry of the bone name list is the model's name.
    if (strncmp((const char *)modelData->m_pRModel->m_pBoneNameList, "skybox", 6) == 0)
    {
        m_EntityType = eEntTypSkyBox;
        const unsigned int numMeshes = m_vLODMeshes[m_uiCurrLODLvl].size();
        for (unsigned int meshIndex = 0; meshIndex < numMeshes; ++meshIndex)
            m_vLODMeshes[m_uiCurrLODLvl][meshIndex]->m_EntType = m_EntityType;

        Presentation::Get()->GetWorldPresentation().SetSkyBox(this);
    }

    m_vMeshBB.clear();
    m_vLocalMeshBB.clear();
    m_vMeshCullBB.clear();
    m_uiNumActualBB = 0;

    for (unsigned int partIndex = 0; partIndex < m_uiLODNumParts[m_uiCurrLODLvl]; ++partIndex)
    {
        const pegasus::tRModelData *model = m_vLODMdlInstances[m_uiCurrLODLvl][partIndex].GetModel();
        m_uiNumActualBB += model->m_iNumMeshes;

        pegasus::tRModelData::tMeshData *meshData = model->m_pMeshTable;
        for (unsigned int meshIndex = 0; meshIndex < model->m_iNumMeshes; ++meshIndex, ++meshData)
        {
            m_vLocalMeshBB.push_back(meshData->m_pMesh->m_BBox);
            m_vMeshBB.push_back(meshData->m_pMesh->m_BBox);
            m_vMeshCullBB.push_back(false);
        }
    }

    // Frustum::Cull_VMX tests four boxes at a time.
    const unsigned int numFillers = 4 - (m_uiNumActualBB & 3);
    if (numFillers != 4)
    {
        for (unsigned int fillerIndex = 0; fillerIndex < numFillers; ++fillerIndex)
        {
            m_vLocalMeshBB.push_back(fillerBB);
            m_vMeshBB.push_back(fillerBB);
            m_vMeshCullBB.push_back(false);
        }
    }

    CalculateWorldSpaceBoundingBoxes();
    BindConstants();

    m_pvpMeshList = &m_vLODMeshes[m_uiCurrLODLvl];
    m_pvCulledMtlSortKeys = &m_vLODMtlSortKeys[m_uiCurrLODLvl];

    for (unsigned int partIndex = 0; partIndex < m_uiLODNumParts[m_uiCurrLODLvl]; ++partIndex)
    {
        const pegasus::tRModelData *model = m_vLODMdlInstances[m_uiCurrLODLvl][partIndex].GetModel();
        Render::GetModelVB(model, (const char *)model->m_pBoneNameList);
    }
}

// 0x82E054C0
WorldPresEntity::~WorldPresEntity()
{
    if (m_EntityType == eEntTypSkyBox)
        Presentation::Get()->GetWorldPresentation().RemoveSkyBox();
}

// 0x82E05610
bool WorldPresEntity::IsEnabled()
{
    return mEnableRender;
}

// 0x82DF9CF8
/**
  \brief Transforms the local mesh bounding boxes to world space (corners as points, stored
         with w = 0); nothing to do while the global bounds centre equals the local one.
*/
void WorldPresEntity::CalculateWorldSpaceBoundingBoxes()
{
    if (m_globalBC != m_localBC)
    {
        const unsigned int numBoxes = m_vLocalMeshBB.size();
        for (unsigned int boxIndex = 0; boxIndex < numBoxes; ++boxIndex)
        {
            rw::math::vpu::Vector4 corner = m_vLocalMeshBB[boxIndex].m_Min;
            corner.SetW(1.0f);
            m_vMeshBB[boxIndex].m_Min = corner * GetLocalToWorldMatrix();
            m_vMeshBB[boxIndex].m_Min.SetW(0.0f);

            corner = m_vLocalMeshBB[boxIndex].m_Max;
            corner.SetW(1.0f);
            m_vMeshBB[boxIndex].m_Max = corner * GetLocalToWorldMatrix();
            m_vMeshBB[boxIndex].m_Max.SetW(0.0f);
        }
    }
}

// 0x82DF1F68
void WorldPresEntity::UpdateConstants()
{
}

// 0x82E0CBB0
void WorldPresEntity::BindConstants()
#line 153
{
    PROFILE_FUNCTION();
    PresentationEntity::BindConstants();
}

// 0x82E31D70
/**
  \brief Collects the meshes of the current LOD whose world bounding box is not outside the
         frustum (and their material sort keys) into the culled lists. The sky box is never culled.
  \param CamFrustum  The camera frustum.
*/
void WorldPresEntity::CullMeshes(Render::Frustum &CamFrustum)
{
    if (m_EntityType != eEntTypSkyBox)
    {
        m_vpCulledMeshes.clear();
        m_vCulledMtlSortKeys.clear();

        for (unsigned int meshIndex = 0; meshIndex < m_uiNumActualBB; ++meshIndex)
        {
            if (CamFrustum.TestAABB(m_vMeshBB[meshIndex]) != Render::eFrustum_Outside)
            {
                m_vpCulledMeshes.push_back(m_vLODMeshes[m_uiCurrLODLvl][meshIndex]);
                m_vCulledMtlSortKeys.push_back(m_vLODMtlSortKeys[m_uiCurrLODLvl][meshIndex]);
            }
        }

        m_pvpMeshList = &m_vpCulledMeshes;
        m_pvCulledMtlSortKeys = &m_vCulledMtlSortKeys;
    }
}

// 0x82E31F78
/**
  \brief CullMeshes with the VMX frustum test, which flags four boxes at a time in m_vMeshCullBB
         (true: culled).
  \param CamFrustum  The camera frustum.
*/
void WorldPresEntity::CullMeshes_VMX(Render::Frustum &CamFrustum)
{
    if (m_EntityType != eEntTypSkyBox)
    {
        m_vpCulledMeshes.clear();
        m_vCulledMtlSortKeys.clear();

        const unsigned int uiMshCnt = m_vMeshCullBB.size();
#line 201
        XCORE_ASSERT(m_vMeshCullBB.size() % 4 == 0);
        XCORE_ASSERT(m_vMeshBB.size() % 4 == 0);
        CamFrustum.Cull_VMX(uiMshCnt, m_vMeshBB, m_vMeshCullBB);

        const xcore::xvector<Render::MeshContext *,37,0> &lodMeshes = m_vLODMeshes[m_uiCurrLODLvl];
        const xcore::xvector<SORT_KEY_TYPE,37,0> &lodSortKeys = m_vLODMtlSortKeys[m_uiCurrLODLvl];
        for (unsigned int meshIndex = 0; meshIndex < m_uiNumActualBB; ++meshIndex)
        {
            if (!m_vMeshCullBB[meshIndex])
            {
                m_vpCulledMeshes.push_back(lodMeshes[meshIndex]);
                m_vCulledMtlSortKeys.push_back(lodSortKeys[meshIndex]);
            }
        }

        m_pvpMeshList = &m_vpCulledMeshes;
        m_pvCulledMtlSortKeys = &m_vCulledMtlSortKeys;
    }
}

// 0x82DF1F70
/**
  \brief The mesh list to draw this frame (the culled list after a cull); the next call returns
         the full list of the current LOD unless the entity is culled again.
*/
const xcore::xvector<Render::MeshContext *,37,0> &WorldPresEntity::GetCulledMeshList()
{
    const xcore::xvector<Render::MeshContext *,37,0> *meshList = m_pvpMeshList;
    m_pvpMeshList = &m_vLODMeshes[m_uiCurrLODLvl];
    return *meshList;
}

// 0x82DF1F98
/**
  \brief The material sort keys to draw this frame; reset like GetCulledMeshList.
*/
const xcore::xvector<SORT_KEY_TYPE,37,0> &WorldPresEntity::GetMtlSrtKeyList()
{
    const xcore::xvector<SORT_KEY_TYPE,37,0> *sortKeys = m_pvCulledMtlSortKeys;
    m_pvCulledMtlSortKeys = &m_vLODMtlSortKeys[m_uiCurrLODLvl];
    return *sortKeys;
}

// 0x82DF1FC0
void WorldPresEntity::Update()
{
    UpdateConstants();
}

} // namespace Sk8
