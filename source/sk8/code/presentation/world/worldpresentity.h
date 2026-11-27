// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::WorldPresEntity: the presentation entity of one static world model instance or the sky box.

#ifndef PRESENTATION_WORLD_WORLDPRESENTITY_H
#define PRESENTATION_WORLD_WORLDPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "presentation/PresentationEntity.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace Render {

struct Frustum;
struct MeshContext;

} // namespace Render
} // namespace Sk8

/// Debug menu switch: draw the environment solid.
static cVarBoolRef kRenderSolidEnvironment("Render_Settings", "kRenderSolidEnvironment", "Render Solid Environment", true, NULL);

namespace Sk8 {

/// Presentation entity of one static world model instance (or the sky box, a model named "skybox", which is
/// never culled): per-mesh local and world bounding boxes (padded to a multiple of four for the VMX frustum
/// test), the meshes and material sort keys that survived the last cull, and a global render switch.
class WorldPresEntity : public PresentationEntity
{
    static bool mEnableRender;
    xcore::xvector<pegasus::tAABB,37,0> m_vLocalMeshBB;
    xcore::xvector<pegasus::tAABB,37,0> m_vMeshBB;
    xcore::xvector<bool,37,0> m_vMeshCullBB;
    unsigned int m_uiNumActualBB;
    xcore::xvector<Render::MeshContext *,37,0> m_vpCulledMeshes;
    xcore::xvector<SORT_KEY_TYPE,37,0> m_vCulledMtlSortKeys;
    xcore::xvector<Render::MeshContext *,37,0> *m_pvpMeshList;
    xcore::xvector<SORT_KEY_TYPE,37,0> *m_pvCulledMtlSortKeys;

public:
    WorldPresEntity(const pegasus::tInstance *modelData);

    virtual ~WorldPresEntity();

    static void EnableWorldPresEntityRender();

    static void DisableWorldPresEntityRender();

    virtual void UpdateConstants();

    void CalculateWorldSpaceBoundingBoxes();

    virtual void CullMeshes(Render::Frustum &CamFrustum);

    virtual void CullMeshes_VMX(Render::Frustum &CamFrustum);

    virtual const xcore::xvector<Render::MeshContext *,37,0> &GetCulledMeshList();

    virtual const xcore::xvector<SORT_KEY_TYPE,37,0> &GetMtlSrtKeyList();

    virtual bool IsEnabled();

    virtual void Update();

protected:
    virtual void BindConstants();
};

} // namespace Sk8

#endif // PRESENTATION_WORLD_WORLDPRESENTITY_H
