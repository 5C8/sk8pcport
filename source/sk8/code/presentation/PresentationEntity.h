// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PresentationEntity: base class of the renderable entities of the presentation layer.

#ifndef PRESENTATION_PRESENTATIONENTITY_H
#define PRESENTATION_PRESENTATIONENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "command/commanddata.h"
#include "pegasus/pegasus.h"
#include "rw/math/vpu/matrix44.h"
#include "scaffold/util/StringPool.h"
#include "util/RefCounter.h"
#include "xcore/impl/assert.h"

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace pegasus {

struct tInstance;
struct tRMeshData;

} // namespace pegasus

namespace Sk8 {
namespace Render {

struct Frustum;
struct MeshContext;
class cModelInstance;

} // namespace Render

/// Base of every renderable entity (skaters, pedestrians, vehicles, world pieces, ribbons; see
/// eEntityType): its recipe (character schema), up to three LODs of model instances with their
/// mesh lists and material sort keys, bounds (box, sphere centre and radius), sun shadow vectors,
/// the shader technique of each LOD and the local-to-world matrix. Reference counted.
class PresentationEntity : public RefCounter
{
protected:
    eEntityType m_EntityType;
    Schema::CharacterSchema *m_Recipe;
    unsigned int m_uiCurrLODLvl;
    unsigned int m_uiLODNumParts[3];
    Render::cModelInstance *m_vLODMdlInstances[3];
    xcore::xvector<Render::MeshContext *,37,0> m_vLODMeshes[3];
    xcore::xvector<SORT_KEY_TYPE,37,0> m_vLODMtlSortKeys[3];
    pegasus::tAABB m_BB;
    rw::math::vpu::Vector4 m_localBC;
    rw::math::vpu::Vector4 m_globalBC;
    rw::math::vpu::Vector4 m_SunMatX;
    rw::math::vpu::Vector4 m_SunMatZ;
    unsigned char m_ShadowVisibleBits;
    float m_BR;
    Util::PooledString m_TechniqueHash[3];
    rw::math::vpu::Matrix44 m_MatLtoW;
    rw::math::vpu::Matrix44 m_MatLtoWTrans;

public:
    PresentationEntity(Schema::CharacterSchema *recipe, eEntityType entType);

    virtual ~PresentationEntity();

    virtual void Update();

    // 0x82DEFCC0
    virtual const xcore::xvector<SORT_KEY_TYPE,37,0> &GetMtlSrtKeyList()
    {
        return m_vLODMtlSortKeys[m_uiCurrLODLvl];
    }

    virtual const xcore::xvector<Render::MeshContext *,37,0> &GetMeshList();

    virtual const xcore::xvector<Render::MeshContext *,37,0> &GetCulledMeshList();

    virtual const rw::math::vpu::Matrix44 &GetLocalToWorldMatrix() const;

    virtual void SetLocalToWorldMatrix(const rw::math::vpu::Matrix44 &matLtoW);

    virtual void CullMeshes(Render::Frustum &CamFrustum);

    virtual void CullMeshes_VMX(Render::Frustum &CamFrustum);

    // 0x82DF28D0
    virtual const rw::math::vpu::Vector4 &GetBoundsCenter()
    {
        return m_globalBC;
    }

    // 0x82DF7370
    virtual const rw::math::vpu::Vector4 &GetPosition()
    {
        return m_MatLtoW.wAxis;
    }

    void SetTechnique(Util::PooledString new_hash);

    void SetTechnique(const char *name);

    // 0x82F33FC8
    // A copy: the pooled string's reference count goes up.
    Util::PooledString GetTechnique() const
    {
        return m_TechniqueHash[m_uiCurrLODLvl];
    }

    // 0x82DF28E0
    virtual bool IsEnabled()
    {
        return true;
    }

    // 0x82DEFCE0
    const pegasus::tAABB &GetAABB()
    {
        return m_BB;
    }

    // 0x82EE1C18
    const float &GetBRadius()
    {
        return m_BR;
    }

    // 0x82DEFCF0
    eEntityType GetEntityType()
    {
        return m_EntityType;
    }

    // 0x82F545B8
    void SetEntityType(eEntityType entityType)
    {
        m_EntityType = entityType;
    }

    void AddRecipe(Schema::CharacterSchema *recipe);

    virtual void Clear();

    virtual void BindConstants();

    // 0x82E05608
    virtual void DebugRender()
    {
    }

    /**
      \brief Switches to the LOD asked for or, when that LOD has no parts, to the nearest finer one
             that has some (nothing without a recipe).
      \param uiNewLOD  The LOD wanted (0 is the finest).
    */
    // 0x82EE1C28
    // (#line: the original header has this body on line 106, its assert on line 112, the line the
    // binary reports.)
    void UpdateLOD(unsigned int uiNewLOD)
#line 106
    {
        if (m_Recipe != NULL)
        {
            // Step down to the nearest LOD with parts: LOD 0 always has some.
            while (m_uiLODNumParts[uiNewLOD] == 0)
            {
                XCORE_ASSERT(uiNewLOD > 0);
                --uiNewLOD;
            }

            if (m_uiCurrLODLvl != uiNewLOD)
                SwitchLOD(uiNewLOD);
        }
    }

    // 0x82DEFD00
    Schema::CharacterSchema *GetRecipe()
    {
        return m_Recipe;
    }

    // 0x82DF28F0
    virtual void DrawName()
    {
    }

protected:
    void AddModelInstances(const pegasus::tInstance **modelData, const unsigned int uiNumParts);

    virtual void UpdateConstants();

    unsigned int GetNumMeshVerticesFromVB(pegasus::tRMeshData *pMesh);

    unsigned int GetNumMeshVerticesFromIB(pegasus::tRMeshData *pMesh);

    virtual void SwitchLOD(unsigned int uiNewLOD);

private:
    void AddLODModelInstances(unsigned int lodLevel, const pegasus::tInstance **modelData, const unsigned int uiNumParts);

    void CalculateBoundsInfo();
};

} // namespace Sk8

#endif // PRESENTATION_PRESENTATIONENTITY_H
