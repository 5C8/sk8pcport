// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Render model instance: one context per mesh of a pegasus model (effect list, colour), the bone
/// matrices and remap tables, and effect parameters set on every mesh's scopes at once.

#ifndef RENDER_MODELINSTANCE_H
#define RENDER_MODELINSTANCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "command/commanddata.h"
#include "pegasus/rmodeldata.h"   // pegasus::tRModelData (GetNumMeshes)
#include "render/materials/scopeman.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"
#include "xcore/impl/colour.h"   // xcore::tRGBA

namespace Sk8 {
namespace Render {

/// One mesh as the renderer draws it: the pegasus mesh, its effect list, the entity type it belongs
/// to, a colour (opaque white by default), its triangle count and its texture's width and height.
struct MeshContext
{
    pegasus::tRMeshData *m_pMesh;
    cEffectList *m_pEffectList;
    Sk8::eEntityType m_EntType;
    xcore::tRGBA m_MshClr;
    unsigned int m_uiNumTris;
    rw::math::vpu::Vector4 m_vTexWidthHeight;

    /**
      \brief A mesh context with no mesh or effect list yet, coloured white.
    */
    // 0x82EF2BD0
    MeshContext()
        : m_pMesh(NULL), m_pEffectList(NULL)
    {
    }
};

/// An instance of a pegasus model: a MeshContext per mesh, the bone matrices (packed and multiplied
/// by the local-to-world matrix for upload) and the per-mesh bone remap tables.
class cModelInstance
{
public:
    /// Which scope of each mesh effect a parameter is set in: the instance's own scope, its parent
    /// (the material's) or its grandparent (the effect's).
    enum ParamLevel
    {
        instanceLevelParam = 0,
        materialLevelParam = 1,
        effectLevelParam = 2,
    };

protected:
    const pegasus::tRModelData *m_model;
    xcore::xvector<MeshContext,37,0> m_arrMeshContext;
    rw::math::vpu::Matrix44 *m_matrices;
    int *m_meshRemapDepth;
    void **m_meshRemapTables;

public:
    cModelInstance();
    ~cModelInstance();
    void Init(const pegasus::tRModelData *model);

    void SetMatricesToIdentity();
    // The inline members below sit on their lines in the binary's line table (asserts on 75 and 92).
    // 0x82DEFB00
    rw::math::vpu::Matrix44 *GetMatrices() { XCORE_ASSERT(m_matrices); return m_matrices; }
    int GetBoneRemap(int, int);
    // 0x82E47708
    int GetNumMeshes() { return m_model->m_iNumMeshes; }
    int GetNumMatricesInMesh(int);
    // 0x82DEFB70, 0x82E47718
    const pegasus::tRModelData *GetModel() const { return m_model; }
    const xcore::xvector<MeshContext,37,0> &GetMeshCntxtList() { return m_arrMeshContext; }

    void Resolve();

    void SetTechnique(Util::PooledString techniqueHash);

    void PackAndMultiplyMatricesForUpload(const rw::math::vpu::Matrix44 &localToWorld);
    // 0x82E07078: SetParamPointer<renderengine::Texture *>
    template <typename T> void SetParamPointer(const Util::PooledString &pBlockName, const Util::PooledString &pParmName, const T *Reference, cModelInstance::ParamLevel level, unsigned int numElements)
    {
        XCORE_ASSERT_MSG(Reference != NULL, "SetParamPointer with a NULL ptr!");

        // Points the parameter at Reference in the scope of the chosen level of every effect of
        // every mesh.
        if (level == instanceLevelParam)
        {
            for (int meshIndex = 0; meshIndex < m_model->m_iNumMeshes; ++meshIndex)
            {
                cEffectList *effectList = m_arrMeshContext[meshIndex].m_pEffectList;

                for (cEffectList::tEffectIterator it = effectList->GetEffectsBegin(), itEnd = effectList->GetEffectsEnd(); it != itEnd; it++)
                    it->second.scope->SetParamPointer(pBlockName, pParmName, Reference, numElements);
            }
        }
        else if (level == effectLevelParam)
        {
            for (int meshIndex = 0; meshIndex < m_model->m_iNumMeshes; ++meshIndex)
            {
                cEffectList *effectList = m_arrMeshContext[meshIndex].m_pEffectList;

                for (cEffectList::tEffectIterator it = effectList->GetEffectsBegin(), itEnd = effectList->GetEffectsEnd(); it != itEnd; it++)
                    it->second.scope->GetParent()->GetParent()->SetParamPointer(pBlockName, pParmName, Reference, numElements);
            }
        }
        else if (level == materialLevelParam)
        {
            for (int meshIndex = 0; meshIndex < m_model->m_iNumMeshes; ++meshIndex)
            {
                cEffectList *effectList = m_arrMeshContext[meshIndex].m_pEffectList;

                for (cEffectList::tEffectIterator it = effectList->GetEffectsBegin(), itEnd = effectList->GetEffectsEnd(); it != itEnd; it++)
                    it->second.scope->GetParent()->SetParamPointer(pBlockName, pParmName, Reference, numElements);
            }
        }
    }

protected:
    void PatchTextureIntoScope(Scope::cScope *scope, const renderengine::Texture *pTex, const char *pTexChannelName);
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_MODELINSTANCE_H
