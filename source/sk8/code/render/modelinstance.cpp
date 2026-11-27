// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cModelInstance: the per-mesh effect lists and contexts of a pegasus model instance, its bone matrices
/// and the packing of those matrices for upload.

#include "modelinstance.h"

#include "pegasus/rmaterialdata.h"
#include "pegasus/rmeshdata.h"
#include "receffects/stateshadow.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "renderengine/texture.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "scaffold/profiling/impl/profileimpl.h"

#include <stdlib.h>

namespace Sk8 {
namespace Render {

namespace {

enum
{
    /// Most bone matrices a mesh may use (the bone array of the skinning shaders).
    kMaxBonesPerMesh = 61,
};

} // namespace

/**
  \brief An instance with no model yet.
*/
// 0x82F24CD8
cModelInstance::cModelInstance()
    : m_model(NULL),
      m_matrices(NULL),
      m_meshRemapDepth(NULL),
      m_meshRemapTables(NULL)
{
}

/**
  \brief Frees the bone matrices and remap tables, and destroys every mesh's instance scopes and effect list.
*/
// 0x82F43C68
cModelInstance::~cModelInstance()
{
    if (m_matrices != NULL)
        delete[] m_matrices;
    if (m_meshRemapDepth != NULL)
        delete[] m_meshRemapDepth;
    if (m_meshRemapTables != NULL)
        delete[] m_meshRemapTables;

    if (m_model != NULL)
    {
        for (int mesh = 0; mesh < m_model->m_iNumMeshes; ++mesh)
        {
            cEffectList *effectList = m_arrMeshContext[mesh].m_pEffectList;

            for (cEffectList::tEffectIterator it = effectList->GetEffectsBegin(), itEnd = effectList->GetEffectsEnd(); it != itEnd; ++it)
            {
                if (it->second.scope != NULL)
                    GfxMan->GetMaterialMan().Destroy(it->second.scope);
            }

            delete effectList;
            m_arrMeshContext[mesh].m_pEffectList = NULL;
        }
    }
}

/**
  \brief Instances a model: allocates its bone matrices (set to identity) and a context per mesh, then
         resolves the meshes' effects.
  \param model  The model (at least one mesh).
*/
// 0x82F45C70
void cModelInstance::Init(const pegasus::tRModelData *model)
{
#line 61
    PROFILE_FUNCTION();

    XCORE_ASSERT(model);
    XCORE_ASSERT(model->m_iNumMeshes >= 1);

    m_model = model;
    if (m_matrices != NULL)
        delete[] m_matrices;
    m_matrices = new (kMemCategory_Render, "boneArray", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[m_model->m_iNumTotalBones];
    m_arrMeshContext.resize(model->m_iNumMeshes);

    SetMatricesToIdentity();
    Resolve();
}

/**
  \brief Selects a technique (effect) in the effect list of every mesh.
  \param techniqueHash  Pooled effect name.
*/
// 0x82F38190
void cModelInstance::SetTechnique(Util::PooledString techniqueHash)
{
    for (int mesh = 0; mesh < m_model->m_iNumMeshes; ++mesh)
        m_arrMeshContext[mesh].m_pEffectList->SetCurrentEffect(techniqueHash);
}

/**
  \brief Points every texture parameter of a scope that has a channel's name at a texture.
  \param scope            The scope.
  \param pTex             The texture.
  \param pTexChannelName  The texture channel (parameter) name.
*/
// 0x82F05578
void cModelInstance::PatchTextureIntoScope(Scope::cScope *scope, const renderengine::Texture *pTex, const char *pTexChannelName)
{
    for (int blockIndex = 0; blockIndex < scope->GetNumBlocks(); ++blockIndex)
    {
        Scope::cParamBlock *paramBlock = scope->GetBlockByIndex(blockIndex);

        for (int paramIndex = 0; paramIndex < paramBlock->GetNumParams(); ++paramIndex)
        {
            Scope::cParam *param = paramBlock->GetParamByIndex(paramIndex);

            if (param->GetType() == Scope::eTEXTURE && param->GetName().hash_value() == Util::PooledString::GetStringHash(pTexChannelName, strlen(pTexChannelName)))
                scope->SetParamPointer<renderengine::Texture *>(paramBlock->GetName(), param->GetName(), reinterpret_cast<renderengine::Texture *const *>(pTex), 1);
        }
    }
}

/**
  \brief Builds the effect list of every mesh from its pegasus material and fills the mesh contexts: each
         effect's instance scope gets the mesh's bones (boneArray, 3 vectors per bone, at most 61 bones;
         larger meshes are cut down) and a vertex program state for the mesh's vertex descriptor; diffusevideo
         effects show the down-sampled screen. Every mesh gets a random debug colour.
*/
// 0x82F44BD8
#line 116
void cModelInstance::Resolve()
{
    PROFILE_FUNCTION();

    // Each mesh's bones take 3 vectors (the transposed rows of its matrices, PackAndMultiplyMatricesForUpload).
    int ivector3Cnt = 0;
    rw::math::vpu::Vector4 *boneVectors = &m_matrices->xAxis;

    for (int mesh = 0; mesh < m_model->m_iNumMeshes; ++mesh)
    {
        cEffectList *effectList = GfxMan->CreateEffectListFromPegasusMaterial(m_model->m_pMeshTable[mesh].m_pMaterial);

        if (m_model->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats > kMaxBonesPerMesh)
        {
#line 134
            XCORE_SPAM("Model Mesh %d has %d bones. Max allowed is %d\n", mesh, m_model->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats, kMaxBonesPerMesh);
            m_model->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats = kMaxBonesPerMesh;
        }

        const renderengine::VertexDescriptor *pVertexDescriptor = m_model->m_pMeshTable[mesh].m_pMesh->m_pVertexDescriptor;

        for (cEffectList::tEffectIterator it = effectList->GetEffectsBegin(), itEnd = effectList->GetEffectsEnd(); it != itEnd; ++it)
        {
            cInstanceScope *scope = it->second.scope;

            if (scope->GetEffectScope()->GetName().hash_value() == Util::PooledString::GetStringHash("diffusevideo", strlen("diffusevideo")))
                PatchTextureIntoScope(scope, RenderMan::Get()->GetPostFX().GetDownSampledScreenTexture(), "diffuse");

            const Scope::cParam *boneArrayParam = scope->GetParam(gVertexParam, Util::PooledString("boneArray"));
            if (boneArrayParam != NULL)
                scope->SetParamPointer<rw::math::vpu::Vector4>(gVertexParam, Util::PooledString("boneArray"), boneVectors, 3 * m_model->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats);

            const renderengine::ProgramBuffer *pVertexProgramBuffer = scope->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetVertexShaderHandle().GetProgramBuffer();
#line 159
            XCORE_ASSERT(pVertexProgramBuffer != NULL && pVertexDescriptor != NULL);
            it->second.vpstate = const_cast<renderengine::VertexProgramState *>(StateShadow::GetStateFactoryInstance()->GetVertexProgramState(pVertexDescriptor, pVertexProgramBuffer));
        }

        effectList->SetCurrentEffect(RenderMan::GetDefaultEffectHash());

        ivector3Cnt += 3 * m_model->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats;
        boneVectors += 3 * m_model->m_pMeshTable[mesh].m_pMesh->m_uiNumBoneMats;
#line 166
        XCORE_ASSERT(ivector3Cnt <= m_model->m_iNumTotalBones*3);

        m_arrMeshContext[mesh].m_pMesh = m_model->m_pMeshTable[mesh].m_pMesh;
        m_arrMeshContext[mesh].m_pEffectList = effectList;
        // The arguments are evaluated last to first: the first random number is blue.
        m_arrMeshContext[mesh].m_MshClr = xcore::tRGBA((float)(rand() % 255) * (1.0f / 255.0f), (float)(rand() % 255) * (1.0f / 255.0f), (float)(rand() % 255) * (1.0f / 255.0f), 1.0f);
    }
}

/**
  \brief Sets every bone matrix of every mesh to the identity.
*/
// 0x82EF3320
void cModelInstance::SetMatricesToIdentity()
{
    rw::math::vpu::Matrix44 *matrix = m_matrices;

    for (int mesh = 0; mesh < m_model->m_iNumMeshes; ++mesh)
    {
        const pegasus::tRMeshData *pMesh = m_model->m_pMeshTable[mesh].m_pMesh;

        for (unsigned int bone = 0; bone < pMesh->m_uiNumBoneMats; ++bone)
            (matrix++)->SetIdentity();
    }
}

/**
  \brief Multiplies every bone matrix by the local-to-world matrix and packs the results in place for the
         shaders: the first three rows of each transposed matrix, 3 vectors per bone.
  \param localToWorld  The instance's local-to-world matrix.
*/
// 0x82EF3410
void cModelInstance::PackAndMultiplyMatricesForUpload(const rw::math::vpu::Matrix44 &localToWorld)
{
    rw::math::vpu::Matrix44 *matrix = m_matrices;
    // The packed vectors trail the matrices they come from (48 bytes per bone against 64).
    rw::math::vpu::Vector4 *packed = &m_matrices->xAxis;

    for (int bone = 0; bone < m_model->m_iNumTotalBones; ++bone)
    {
        const rw::math::vpu::Matrix44 transposed = rw::math::vpu::Transpose(rw::math::vpu::Mult(*matrix++, localToWorld));

        packed[0] = transposed.xAxis;
        packed[1] = transposed.yAxis;
        packed[2] = transposed.zAxis;
        packed += 3;
    }
}

} // namespace Render
} // namespace Sk8
