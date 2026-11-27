// (c) Electronic Arts. All Rights Reserved.
/// \file PresentationEntity.cpp
/// Sk8::PresentationEntity: model instances per LOD, mesh lists, sort keys, bounds and shader
/// constants of a renderable entity.

#include "PresentationEntity.h"

#include "materialman/materialman.h"
#include "pegasus/instancedata.h"
#include "pegasus/rmeshdata.h"
#include "recipes/characterschema.h"
#include "render/materials/scopeman.h"
#include "render/modelinstance.h"
#include "render/renderman.h"
#include "renderengine/indexbuffer.h"
#include "renderengine/meshhelper.h"
#include "scaffold/profiling/impl/profileimpl.h"

/// game types.
enum eOWLOD
{
    kOWLOD_Off = 0,
    kOWLOD_0 = 1,
    kOWLOD_1 = 2,
    kOWLOD_2 = 3,
    kOWLOD_NUM = 4,
};

enum
{
    /// Bone matrices a mesh's skinning shader takes; meshes with more are reported.
    kMaxMeshBoneMatrices = 61,
};

namespace Sk8 {

/// Number of LODs an entity keeps.
static const unsigned int kNumLODs = 3;

} // namespace Sk8

/// Forces one LOD for every entity ("Off" leaves SwitchLOD's choice).
#line 32
static cVarEnumRef kOWLOD("Render", "kOWLOD", "Overrride LOD Level", 0, "Off,0,1,2,", NULL);

/// The world matrix constant of the vertex shaders.
#line 40
static Util::PooledString szmatWorld("matWorld");

namespace Sk8 {

// 0x82E839A8
#line 43
PresentationEntity::PresentationEntity(Schema::CharacterSchema *recipe, eEntityType entType)
    : m_EntityType(entType), m_uiCurrLODLvl(0)
{


    for (unsigned int lod = 0; lod < kNumLODs; ++lod)
    {
        m_uiLODNumParts[lod] = 0;
        m_vLODMdlInstances[lod] = NULL;
        m_vLODMeshes[lod].clear();
        m_vLODMtlSortKeys[lod].clear();
        m_TechniqueHash[lod] = Render::RenderMan::GetDefaultEffectHash();
    }

    AddRecipe(recipe);


    m_SunMatX = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    m_SunMatZ = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    m_MatLtoW = rw::math::vpu::GetMatrix44_Identity();
    m_MatLtoWTrans = rw::math::vpu::Transpose(m_MatLtoW);
}

// 0x82E5C528
#line 71
PresentationEntity::~PresentationEntity()
{
    Clear();
}

/**
  \brief The number of vertices of a mesh: its first vertex buffer's size over the vertex stride.
*/
// 0x82E4C760
#line 78
unsigned int PresentationEntity::GetNumMeshVerticesFromVB(pegasus::tRMeshData *pMesh)
{


    renderengine::MeshHelper::Parameters meshParams;
    pMesh->m_pMeshHelper->GetParameters(meshParams);
    const renderengine::VertexBuffer *vertexBuffer = meshParams.GetVertexBuffer(0);


    renderengine::VertexDescriptor::Parameters vertexDescParams;
    pMesh->m_pVertexDescriptor->GetParameters(vertexDescParams);


    renderengine::VertexBuffer::Parameters vertexBufferParams;
    vertexBuffer->GetParameters(vertexBufferParams);


    return vertexBufferParams.GetBufferSize() / pMesh->m_pVertexDescriptor->GetStride();
}

/**
  \brief The number of indices of a mesh (from its index buffer).
*/
// 0x82E49418
#line 99
unsigned int PresentationEntity::GetNumMeshVerticesFromIB(pegasus::tRMeshData *pMesh)
{


    renderengine::MeshHelper::Parameters meshParams;
    pMesh->m_pMeshHelper->GetParameters(meshParams);

    renderengine::IndexBuffer::Parameters indexBufferParams;
    meshParams.GetIndexBuffer(0)->GetParameters(indexBufferParams);

    return indexBufferParams.GetNumIndices();
}

/**
  \brief Sets the recipe and builds the model instances of each of its LODs, then the bounds.
  \param recipe  The character schema, or NULL.
*/
// 0x82E837D8
#line 119
void PresentationEntity::AddRecipe(Schema::CharacterSchema *recipe)
{
    m_Recipe = recipe;
    PROFILE_FUNCTION();


    if (m_Recipe != NULL)
    {
        for (unsigned int lod = 0; lod < kNumLODs; ++lod)
        {
            m_uiLODNumParts[lod] = m_Recipe->GetNumParts(lod);

            if (m_uiLODNumParts[lod] != 0)
                AddLODModelInstances(lod, m_Recipe->GetTInstances(lod), m_Recipe->GetNumParts(lod));
        }

        CalculateBoundsInfo();
    }
}

/**
  \brief Builds LOD 0 from model data (no recipe), then the bounds.
*/
// 0x82E83918
#line 140
void PresentationEntity::AddModelInstances(const pegasus::tInstance **modelData, const unsigned int uiNumParts)
{
    PROFILE_FUNCTION();

    AddLODModelInstances(0, modelData, uiNumParts);

    CalculateBoundsInfo();
}

// 0x82E5D130
#line 148
void PresentationEntity::SetTechnique(const char *name)
{
    SetTechnique(Util::PooledString(name));
}

/**
  \brief Switches the current LOD's model instances to another shader technique and refreshes
         the material sort keys.
  \param new_hash  The technique.
*/
// 0x82E5C678
#line 152
void PresentationEntity::SetTechnique(Util::PooledString new_hash)
{
    PROFILE_FUNCTION();

    if (!(new_hash == m_TechniqueHash[m_uiCurrLODLvl]))
    {
        for (unsigned int part = 0; part < m_uiLODNumParts[m_uiCurrLODLvl]; ++part)
        {
            m_vLODMdlInstances[m_uiCurrLODLvl][part].SetTechnique(new_hash);

            // The technique changes the meshes' effects, so their sort keys change.
            const xcore::xvector<Render::MeshContext *,37,0> &meshes = m_vLODMeshes[m_uiCurrLODLvl];
            unsigned int numMeshes = meshes.size();
            for (unsigned int mesh = 0; mesh < numMeshes; ++mesh)
                m_vLODMtlSortKeys[m_uiCurrLODLvl][mesh].mKey = meshes[mesh]->m_pEffectList->GetCurrentInstanceScope()->GetInstanceSortKey();
        }


        m_TechniqueHash[m_uiCurrLODLvl] = new_hash;
    }
}

/**
  \brief Builds one LOD: a model instance per part, the mesh contexts (entity type and triangle
         count set) and their material sort keys.
  \param lodLevel    The LOD.
  \param modelData   The parts' instances.
  \param uiNumParts  The number of parts.
*/
// 0x82E831A8
#line 171
void PresentationEntity::AddLODModelInstances(unsigned int lodLevel, const pegasus::tInstance **modelData, const unsigned int uiNumParts)
{
    PROFILE_FUNCTION();

    if (uiNumParts > 0)
    {
        {
            PROFILE_SCOPE(cModelInstance_New);

            m_vLODMdlInstances[lodLevel] = new (kMemCategory_Render, "cModelInstance", EA::Allocator::MEM_PERM) Render::cModelInstance[uiNumParts];
        }

        m_uiLODNumParts[lodLevel] = uiNumParts;

        XCORE_ASSERT(m_vLODMdlInstances[lodLevel] != NULL);

        unsigned int numMeshes = 0;


        for (unsigned int i = 0; i < uiNumParts; ++i)
        {
            XCORE_ASSERT(modelData[i]->m_pRModel != NULL);


            for (unsigned int mesh = 0; mesh < modelData[i]->m_pRModel->m_iNumMeshes; ++mesh)
            {
                if (modelData[i]->m_pRModel->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats > kMaxMeshBoneMatrices)
                {
                    XCORE_PRINT("Render", "Asset with name %s, GUID %d, and Local GUID %d has invalid bone count = %d\n", (const char *)modelData[i]->m_Name.Pointer, modelData[i]->m_uiGuid, modelData[i]->m_uiGuidLocal, modelData[i]->m_pRModel->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats);
                }
            }


            m_vLODMdlInstances[lodLevel][i].Init(modelData[i]->m_pRModel);
            numMeshes += m_vLODMdlInstances[lodLevel][i].GetNumMeshes();
        }


        m_vLODMeshes[lodLevel].reserve(numMeshes);
        m_vLODMtlSortKeys[lodLevel].reserve(numMeshes);


        for (unsigned int i = 0; i < uiNumParts; ++i)
        {

            const xcore::xvector<Render::MeshContext,37,0> &meshContexts = m_vLODMdlInstances[lodLevel][i].GetMeshCntxtList();
            unsigned int numMeshContexts = meshContexts.size();
            for (unsigned int mesh = 0; mesh < numMeshContexts; ++mesh)
            {

                // The model instance hands out its mesh contexts read-only; the entity fills in
                // its type and the triangle count.
                Render::MeshContext *pMeshCntxt = const_cast<Render::MeshContext *>(&meshContexts[mesh]);
                pMeshCntxt->m_EntType = m_EntityType;
                pMeshCntxt->m_uiNumTris = GetNumMeshVerticesFromIB(pMeshCntxt->m_pMesh) / 3;
                m_vLODMeshes[lodLevel].push_back(pMeshCntxt);

                SORT_KEY_TYPE srtKey;
                srtKey.mKey = pMeshCntxt->m_pEffectList->GetCurrentInstanceScope()->GetInstanceSortKey();
                srtKey.mpMshCntxt = pMeshCntxt;
                m_vLODMtlSortKeys[lodLevel].push_back(srtKey);
            }
        }
    }
}

/**
  \brief The bounding box of LOD 0 (the union of its parts' boxes), the bounding sphere's radius
         (half the box diagonal) and its local centre (the box centre).
*/
// 0x82E4C810
#line 241
void PresentationEntity::CalculateBoundsInfo()
{
    m_BB = m_vLODMdlInstances[0][0].GetModel()->m_BBox;


    for (unsigned int part = 1; part < m_uiLODNumParts[0]; ++part)
    {
        const pegasus::tRModelData *model = m_vLODMdlInstances[0][part].GetModel();

        for (unsigned int axis = 0; axis < 3; ++axis)
        {
            m_BB.m_Min.SetComponent(axis, rw::math::vpu::Min(m_BB.m_Min[axis], model->m_BBox.m_Min[axis]));
            m_BB.m_Max.SetComponent(axis, rw::math::vpu::Max(m_BB.m_Max[axis], model->m_BBox.m_Max[axis]));
        }
    }



    m_BR = rw::math::vpu::Magnitude(m_BB.m_Max - m_BB.m_Min) * 0.5f;

    m_localBC = (m_BB.m_Max + m_BB.m_Min) * 0.5f;
    m_localBC.SetW(1.0f);
}

/**
  \brief Empties every LOD: mesh lists, sort keys and model instances.
*/
// 0x82E575D0
#line 266
void PresentationEntity::Clear()
{
    PROFILE_FUNCTION();



    for (unsigned int lod = 0; lod < kNumLODs; ++lod)
    {
        m_vLODMeshes[lod].clear();

        m_vLODMtlSortKeys[lod].clear();

        if (m_vLODMdlInstances[lod] != NULL)
        {
            delete[] m_vLODMdlInstances[lod];
            m_vLODMdlInstances[lod] = NULL;
        }

        m_uiLODNumParts[lod] = 0;
    }
}

// 0x82E49578
#line 287
const xcore::xvector<Render::MeshContext *,37,0> &PresentationEntity::GetMeshList()
{
    return m_vLODMeshes[m_uiCurrLODLvl];
}

// 0x82E49598
#line 292
void PresentationEntity::CullMeshes(Render::Frustum &CamFrustum)
{
}

// 0x82E495A0
#line 296
void PresentationEntity::CullMeshes_VMX(Render::Frustum &CamFrustum)
{
}

/// No culling: every mesh of the current LOD.
// 0x82E495A8
#line 302
const xcore::xvector<Render::MeshContext *,37,0> &PresentationEntity::GetCulledMeshList()
{
    return m_vLODMeshes[m_uiCurrLODLvl];
}

/**
  \brief Binds the current LOD's shader constants: the transposed world matrix, the shadow map
         and the lightmap lookup texture.
*/
// 0x82E576D0
#line 309
void PresentationEntity::BindConstants()
{
    PROFILE_FUNCTION();

    // The textures themselves go where the parameter value's address is expected, as in every
    // texture binding of the binary.


    const renderengine::Texture *shadowTexture = Render::RenderMan::Get()->GetPostFX().Get_ShadowMap_CSM(0);

    const renderengine::Texture *lightmapLUTTexture = Render::RenderMan::Get()->GetLightmapLUTTexture();

    // Shipped bug, kept: the loop counter is unused, so the current LOD is bound three times.
    for (unsigned int lod = 0; lod < kNumLODs; ++lod)
    {

        for (unsigned int part = 0; part < m_uiLODNumParts[m_uiCurrLODLvl]; ++part)
        {

            m_vLODMdlInstances[m_uiCurrLODLvl][part].SetParamPointer(gVertexParam, szmatWorld, &m_MatLtoWTrans.xAxis, Render::cModelInstance::instanceLevelParam, 4);





            m_vLODMdlInstances[m_uiCurrLODLvl][part].SetParamPointer(gPixelParam, "shadowTexture_CSM0", (renderengine::Texture *const *)shadowTexture, Render::cModelInstance::effectLevelParam, 1);


            m_vLODMdlInstances[m_uiCurrLODLvl][part].SetParamPointer(gPixelParam, "lightmapLUTTexture", (renderengine::Texture *const *)lightmapLUTTexture, Render::cModelInstance::effectLevelParam, 1);
        }
    }
}

// 0x82E495C8
#line 341
void PresentationEntity::Update()
{
}

// 0x82E495D0
#line 346
void PresentationEntity::UpdateConstants()
{
}

/**
  \brief Switches to a LOD (kOWLOD can force one) and binds its shader constants.
  \param uiNewLOD  The LOD.
*/
// 0x82E57A68
#line 351
void PresentationEntity::SwitchLOD(unsigned int uiNewLOD)
{
    PROFILE_FUNCTION();


    switch (kOWLOD)
    {
    // Forced LODs 0 to 2.




    case 1:
        m_uiCurrLODLvl = 0;
        break;
    case 2:
        m_uiCurrLODLvl = 1;
        break;
    case 3:
        m_uiCurrLODLvl = 2;
        break;
    case 0:     // Off
        m_uiCurrLODLvl = uiNewLOD;
        break;
    default:
        m_uiCurrLODLvl = uiNewLOD;
        break;
    }

    BindConstants();
}

// 0x82E495D8
#line 393
const rw::math::vpu::Matrix44 &PresentationEntity::GetLocalToWorldMatrix() const
{
    return m_MatLtoW;
}

/**
  \brief Sets the local-to-world matrix, its transpose (the shader constant) and the world
         bounds centre.
*/
// 0x82E495E8
#line 400
void PresentationEntity::SetLocalToWorldMatrix(const rw::math::vpu::Matrix44 &matLtoW)
{
    m_MatLtoW = matLtoW;
    m_MatLtoWTrans = rw::math::vpu::Transpose(matLtoW);

    m_globalBC = rw::math::vpu::Mult(m_localBC, GetLocalToWorldMatrix());
}

} // namespace Sk8
