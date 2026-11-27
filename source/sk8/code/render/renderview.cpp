// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Render views: culling, sorting and rendering of the presentation entities seen by the scene, shadow and
/// front-end views.
#include "RenderView.h"

#include "debugdraw.h"
#include "modelinstance.h"
#include "renderman.h"
#include "xbox2graphicsman.h"
#include "EASTL/bonus/sort_extra.h"
#include "fe/cac/cacmanager.h"
#include "materials/gameeffects.h"
#include "presentation/livingworld/livingworldpresentity.h"
#include "presentation/presentation.h"
#include "scene/scenemanager.h"

#include <float.h>
#include <utility>
#if defined(SK8_PC)
#include <stdlib.h>
#include <xmmintrin.h>
#include "pegasus/rmeshdata.h"
#endif

/// game types.
enum eOWSamplerState
{
    kOWSamplerState_Off = 0,
    kOWSamplerState_BiLinear = 1,
    kOWSamplerState_BiLinear2 = 2,
    kOWSamplerState_BiLinear4 = 3,
    kOWSamplerState_BiLinear8 = 4,
    kOWSamplerState_BiLinear16 = 5,
    kOWSamplerState_TriLinear = 6,
    kOWSamplerState_TriLinear2 = 7,
    kOWSamplerState_TriLinear4 = 8,
    kOWSamplerState_TriLinear8 = 9,
    kOWSamplerState_TriLinear16 = 10,
    kOWSamplerState_NUM = 11,
};

static float maxShadowDistSquared = 900.0f;
namespace States {

cSamplerStateHandle *shadow;

} // namespace States
static cVarBoolRef kRenderEnvBBoxes("Render_Debug", "kRenderEnvBBoxes", "Render Environment Bounding Boxes", false, NULL);
static cVarBoolRef kRenderEntBBoxes("Render_Debug", "kRenderEntBBoxes", "Render Entities Bounding Boxes", false, NULL);
static cVarBoolRef kRenderEntDebugInfo("Render_Debug", "kRenderEntDebugInfo", "Render Entity Debug Info", false, NULL);

static cVarBoolRef kbRenderWireframe("Render_Settings", "kbRenderWireframe", "Wireframe", false, NULL);

// Texture filtering forced on every sampler of the scene's passes (0 = off), see SceneRenderView::Render.
enum
{
    kOWSampler_Off = 0,
    kOWSampler_BiLinear = 1,
    kOWSampler_BiLinear2 = 2,
    kOWSampler_BiLinear4 = 3,
    kOWSampler_BiLinear8 = 4,
    kOWSampler_BiLinear16 = 5,
    kOWSampler_TriLinear = 6,
    kOWSampler_TriLinear2 = 7,
    kOWSampler_TriLinear4 = 8,
    kOWSampler_TriLinear8 = 9,
    kOWSampler_TriLinear16 = 10
};

static cVarEnumRef kOWSamplerState("Render_OverWrite", "kOWSamplerState", "Overwrite Texture Filtering", 0,
                                   "Off,BiLinear,BiLinear2,BiLinear4,BiLinear8,BiLinear16,TriLinear,TriLinear2,TriLinear4,TriLinear8,TriLinear16,",
                                   NULL);

static cVarBoolRef kRenderMshBBoxes("Render_Debug", "kRenderMshBBoxes", "Render Mesh Bounding Boxes", false, NULL);

// Singletons the views ask about the game state.
typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > TheSceneManager;
typedef SingletonHolder<Sk8::FE::CaCManager, DynamicMemorySingletonTypeTraits<Sk8::FE::CaCManager> > TheCaCManager;

// Pedestrian model collections (livingworld_models) hidden while a photo challenge NIS plays; their names
// were not found.
#define kPhotoNISHiddenPedModel0 0x41331920F231425Bull
#define kPhotoNISHiddenPedModel1 0x4476A5627BFB5E87ull
#define kPhotoNISHiddenPedModel2 0xABCEB3806BCF9F86ull
#define kPhotoNISHiddenPedModel3 0x81FD2B62BFE71585ull

namespace Sk8 {
namespace Render {

typedef xcore::xhash_map<PresentationEntity *,PresentationEntity *,37,0,eastl::hash<PresentationEntity *>,eastl::equal_to<PresentationEntity *>,0> EntityMap;

/// The view's empty entity map and visible list.
// 0x82F38A98
RenderView::RenderView()
{
    m_EntityMap.clear();
}

// 0x82F35328
RenderView::~RenderView()
{
    m_EntityMap.clear();
}

/**
  \brief Adds a presentation entity to the view.
  \param pPresEntity  The entity.
*/
// 0x82F35408
void RenderView::AddEntity(Sk8::PresentationEntity *pPresEntity)
#line 82
{
    XCORE_ASSERT(pPresEntity != NULL);
    m_EntityMap.insert(EntityMap::value_type(pPresEntity, pPresEntity));
}

/**
  \brief Removes a presentation entity from the view.
  \param pPresEntity  The entity.
*/
// 0x82F1BE18
void RenderView::RemoveEntity(Sk8::PresentationEntity *pPresEntity)
#line 91
{
    XCORE_ASSERT(pPresEntity != NULL);
    m_EntityMap.erase(pPresEntity);
}

/// Removes every entity from the view.
// 0x82F1BE88
void RenderView::Clear()
{
    m_EntityMap.clear();
    m_VisibleEntityList.clear();
}

/**
  \brief Sets the camera the view looks through.
  \param pCamera  The camera.
*/
// 0x82EE7400
void RenderView::SetViewCamera(ViewCamera *pCamera)
#line 108
{
    XCORE_ASSERT(pCamera != NULL);
    m_ViewCamera = pCamera;
}

/**
  \brief Whether the game state wants the entity drawn at its finest LOD: NIS characters, the skater
         during a replay NIS, and everything while create-a-character is active.
  \param presentationEntity  The entity.
  \return                    True to force LOD 0.
*/
// 0x82F0B458
bool RenderView::DetermineForceHighLODFromGameState(Sk8::PresentationEntity *presentationEntity)
{
    bool forceHighLOD = false;
    if (presentationEntity->GetEntityType() == eEntTypNISChar
        || (TheSceneManager::Get().IsInReplayNIS() && presentationEntity->GetEntityType() == eEntTypSkater))
    {
        forceHighLOD = true;
    }

    if (TheCaCManager::Get().IsActive())
        return true;
    return forceHighLOD;
}

/**
  \brief Whether the game state lets the entity be drawn. Outside NIS: enabled entities, but in the
         trickbook view NIS characters only while the trickbook character is enabled. In a flythrough or
         character NIS: only the enabled world, sky box and NIS characters. In a photo challenge NIS:
         enabled entities except some pedestrian models.
  \param presentationEntity  The entity.
  \return                    True if the entity may be drawn.
*/
// 0x82F0B548
bool RenderView::DetermineVisibilityFromGameState(Sk8::PresentationEntity *presentationEntity)
{
    bool visible = false;

    if (!TheSceneManager::Get().IsInNIS())
    {
        if (TheSceneManager::Get().IsInTrickbookView())
        {
            if (presentationEntity->IsEnabled())
            {
                visible = true;
                if (presentationEntity->GetEntityType() == eEntTypNISChar
                    && !TheSceneManager::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership).IsTrickbookCharacterEnabled())
                {
                    visible = false;
                }
            }
        }
        else if (presentationEntity->IsEnabled())
        {
            visible = true;
        }
    }
    else if (TheSceneManager::Get().IsInFlythroughNIS() || TheSceneManager::Get().IsInCharacterNIS())
    {
        // Only the scenery and the NIS characters.
        if (presentationEntity->IsEnabled())
        {
            const eEntityType entityType = presentationEntity->GetEntityType();
            if (entityType == eEntTypSkyBox || entityType == eEntTypWorld || entityType == eEntTypNISChar)
                visible = true;
        }
    }
    else if (TheSceneManager::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership).IsInPhotoChallengeNIS())
    {
        if (presentationEntity->IsEnabled())
        {
            visible = true;
            if (presentationEntity->GetEntityType() == eEntTypPedest)
            {
                const unsigned __int64 model = static_cast<cLivingWorldPresEntity *>(presentationEntity)->GetModelAttribs().GetCollection();
                if (model == kPhotoNISHiddenPedModel0 || model == kPhotoNISHiddenPedModel1
                    || model == kPhotoNISHiddenPedModel2 || model == kPhotoNISHiddenPedModel3)
                {
                    visible = false;
                }
            }
        }
    }
    else if (presentationEntity->IsEnabled())
    {
        visible = true;
    }

    return visible;
}
/// The scene view: rendering attributes of the "renderview" collection, room for 5000 sort keys.
// 0x82F3BA98
SceneRenderView::SceneRenderView()
: m_renderAttribs(0x51416546B54F421Dull /* "renderview" */, 0)
{
    m_EntityMap.clear();
    m_SortKeys.reserve(5000);
    m_RadixScratchPad.resize(5000);
}

// 0x82F354A8
SceneRenderView::~SceneRenderView()
{
}

/// Removes every entity and sort key from the view.
// 0x82F1BEF8
void SceneRenderView::Clear()
{
    RenderView::Clear();
    m_SortKeys.clear();
}

/**
  \brief Rebuilds the visible entity list: the entities the game state lets through whose bounding sphere
         touches the camera frustum (their meshes culled against it unless the sphere is inside), each one
         updated. Skinned entities outside the frustum but near the camera are still updated, for their
         shadows.
*/
// 0x82F3CE30
void SceneRenderView::Cull()
{
#line 315
    PROFILE_SCOPE(RenderViewCull);
    GetLODDistancesFromAttrib();

    m_CamPresPosition = Presentation::Get()->GetCameraPresentation().GetMatrix().GetW();
    m_CamPresPosition.SetW(1.0f);
    m_VisibleEntityList.clear();

    for (EntityMap::iterator it = m_EntityMap.begin(), itEnd = m_EntityMap.end(); it != itEnd; ++it)
    {
        PresentationEntity *pPresEntity = it->second;
        if (!DetermineVisibilityFromGameState(pPresEntity))
            continue;

        const float boundingRadius = pPresEntity->GetBRadius();
        const eFrustumIntersectFlags intersection = m_ViewCamera->GetFrustum().TestSphere_VMX(pPresEntity->GetBoundsCenter(), boundingRadius);
        if (intersection == eFrustum_Outside)
        {
            if ((pPresEntity->GetEntityType() & eEntTypSkinned) != 0)
            {
                const rw::math::vpu::Vector4 toCamera = m_CamPresPosition - pPresEntity->GetPosition();
                if (rw::math::vpu::Dot(toCamera, toCamera) < maxShadowDistSquared)
                {
                    pPresEntity->Update();
                    pPresEntity->GetMtlSrtKeyList();
                }
            }
        }
        else
        {
            if (intersection != eFrustum_Inside)
                pPresEntity->CullMeshes_VMX(m_ViewCamera->GetFrustum());
            pPresEntity->Update();
            m_VisibleEntityList.push_back(pPresEntity);
        }
    }
}

/// Sets the LOD of each visible entity: the finest where the game state forces it, else by distance.
// 0x82F0B878
void SceneRenderView::UpdateLODs()
{
    for (PresentationEntity **it = m_VisibleEntityList.begin(), **itEnd = m_VisibleEntityList.end(); it != itEnd; ++it)
    {
        if (DetermineForceHighLODFromGameState(*it))
            ForceHighLOD(*it);
        else
            UpdateEntityLOD(*it);
    }
}

/// Gathers the material sort keys of the visible entities and radix sorts them.
// 0x82F3BB60
void SceneRenderView::Sort()
#line 400
{
    PROFILE_SCOPE(RenderViewSort);
    m_SortKeys.clear();

    unsigned int entityCount = m_VisibleEntityList.size();
    if (entityCount != 0)
    {
        PresentationEntity **entities = &m_VisibleEntityList[0];
        for (; entityCount != 0; --entityCount, ++entities)
        {
            const xcore::xvector<SORT_KEY_TYPE,37,0> &sortKeys = (*entities)->GetMtlSrtKeyList();
            m_SortKeys.insert(m_SortKeys.end(), sortKeys.begin(), sortKeys.end());
        }

        if (m_SortKeys.size() != 0)
            eastl::radix_sort<SORT_KEY_TYPE *, eastl::extract_radix_key<SORT_KEY_TYPE> >(m_SortKeys.begin(), m_SortKeys.end(), &m_RadixScratchPad[0]);
    }
}

/**
  \brief The draw calls and triangles of the world meshes rendered.
  \param uiDrawMeshCalls  Receives the draw calls.
  \param uiNumTris        Receives the triangles.
*/
// 0x82EE7470
void RenderView::GetWorldMetrics(unsigned int &uiDrawMeshCalls, unsigned int &uiNumTris)
{
    uiDrawMeshCalls = m_uiDrawMeshCallsWorld;
    uiNumTris = m_uiNumTrisWorld;
}

/**
  \brief The draw calls and triangles of the character meshes rendered.
  \param uiDrawMeshCalls  Receives the draw calls.
  \param uiNumTris        Receives the triangles.
*/
// 0x82EE7490
void RenderView::GetCharMetrics(unsigned int &uiDrawMeshCalls, unsigned int &uiNumTris)
{
    uiDrawMeshCalls = m_uiDrawMeshCallsChar;
    uiNumTris = m_uiNumTrisChar;
}

#if defined(SK8_PC)
// PC only, changes nothing that is drawn: software prefetch of the meshes ahead of the one being drawn.
// Each RenderMesh walks sort key -> mesh context -> effect list -> instance scope, and mesh -> buffers and
// draw parameters; those objects are scattered over the heap and the render loop waited on memory
// (SceneRenderView::Render + DispatchEffect were ~20 % of the render thread). The chain is warmed in
// steps so each step reads a line the previous one fetched: the context 6 keys ahead, its effect list and
// mesh 4 ahead, their instance scope, buffers and draw parameters 2 ahead. Reads only pointers the coming
// RenderMesh calls read anyway; a prefetch never faults.
static inline void PrefetchMeshes(const SORT_KEY_TYPE *keys, unsigned int i, unsigned int count)
{
    if (i + 6 < count)
        _mm_prefetch(reinterpret_cast<const char *>(keys[i + 6].mpMshCntxt), _MM_HINT_T0);
    if (i + 4 < count)
    {
        const MeshContext *mc = keys[i + 4].mpMshCntxt;
        _mm_prefetch(reinterpret_cast<const char *>(mc->m_pEffectList), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char *>(mc->m_pMesh), _MM_HINT_T0);
    }
    if (i + 2 < count)
    {
        const MeshContext *mc = keys[i + 2].mpMshCntxt;
        _mm_prefetch(reinterpret_cast<const char *>(mc->m_pEffectList->GetCurrentInstanceScope()), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char *>(mc->m_pEffectList->GetCurrentVertexProgramState()), _MM_HINT_T0);
        const pegasus::tRMeshData *mesh = mc->m_pMesh;
        _mm_prefetch(reinterpret_cast<const char *>(mesh->m_pIndexBuffer), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char *>(mesh->m_pVertexBuffer), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char *>(mesh->m_DrawParams.m_pDrawIndexedParameters), _MM_HINT_T0);
    }
}
// SK8_RENDER_PREFETCH=0: no prefetch (A/B).
static const bool s_prefetchMeshes = getenv("SK8_RENDER_PREFETCH") == NULL || atoi(getenv("SK8_RENDER_PREFETCH")) != 0;
#endif

/**
  \brief Renders the sorted meshes. Meshes with the same effect form a group; each pass of the group's
         technique draws the whole group (the effect dispatched once per pass, the material scope again
         whenever the material changes), then the entity names, the LODs for the next frame and the debug
         overlay.
*/
// 0x82F28B30
void SceneRenderView::Render()
{
#line 474
    PROFILE_FUNCTION();
    Scope::cScope *pGlobalScope = GfxMan->GetMaterialMan().mGlobalScope;

    const unsigned int keyCount = m_SortKeys.size();
    if (keyCount == 0)
        return;

    int lastMaterialSortKey = -1;
    m_uiDrawMeshCallsWorld = 0;
    m_uiNumTrisWorld = 0;
    m_uiDrawMeshCallsChar = 0;
    m_uiNumTrisChar = 0;

    SORT_KEY_TYPE *sortKeys = &m_SortKeys[0];
    unsigned int keyIndex = 0;
    unsigned int pass = 0;
    cInstanceScope *scope = sortKeys[0].mpMshCntxt->m_pEffectList->GetCurrentInstanceScope();
    unsigned int lastPass = scope->GetEffectScope()->GetCurrentTechnique().GetPassCount() - 1;
    unsigned int groupStart = 0;

    int sortOrder, groupEffectSortKey, effectPassCount, materialSortKey;
    scope->UnpackInstanceSortKey(sortOrder, groupEffectSortKey, effectPassCount, materialSortKey);

    do
    {
        cEffectScope *effectScope = scope->GetEffectScope();
        effectScope->SetPass(pass);
        effectScope->DispatchEffect(pGlobalScope, true);

        if (kbRenderWireframe)
            States::RasterizerState_Wireframe->DispatchNoSave();
        if (TheCaCManager::Get().IsActive())
            States::RasterizerState_Solid->DispatchNoSave();

        // The meshes of the group, in sort order.
        int effectSortKey = groupEffectSortKey;
        while (effectSortKey == groupEffectSortKey)
        {
            if (materialSortKey != lastMaterialSortKey)
            {
                lastMaterialSortKey = materialSortKey;
                scope->GetMaterialScope()->DispatchEffect(pGlobalScope, false);
            }

#if defined(SK8_PC)
            if (s_prefetchMeshes)
                PrefetchMeshes(sortKeys, keyIndex, keyCount);
#endif
            GfxMan->RenderMesh(sortKeys[keyIndex].mpMshCntxt);
            UpdateMetrics(&sortKeys[keyIndex].mpMshCntxt, 1);
            ++keyIndex;

            // Texture filtering override (debug). Shipped bug, kept: the pass's sampler states are
            // overwritten and then restored at once, after the mesh was drawn, so it changes nothing.
            const int overwriteMode = kOWSamplerState;
            if (overwriteMode != kOWSampler_Off)
            {
                cSamplerStateHandle *overwriteSampler = NULL;
                switch (overwriteMode)
                {
                case kOWSampler_BiLinear:    overwriteSampler = States::StandardBilinearFilteredWrap; break;
                case kOWSampler_BiLinear2:   overwriteSampler = States::BilinearAniso2FilteredWrap; break;
                case kOWSampler_BiLinear4:   overwriteSampler = States::BilinearAniso4FilteredWrap; break;
                case kOWSampler_BiLinear8:   overwriteSampler = States::BilinearAniso8FilteredWrap; break;
                case kOWSampler_BiLinear16:  overwriteSampler = States::BilinearAniso16FilteredWrap; break;
                case kOWSampler_TriLinear:   overwriteSampler = States::TrilinearFilteredWrap; break;
                case kOWSampler_TriLinear2:  overwriteSampler = States::TrilinearAniso2FilteredWrap; break;
                case kOWSampler_TriLinear4:  overwriteSampler = States::TrilinearAniso4FilteredWrap; break;
                case kOWSampler_TriLinear8:  overwriteSampler = States::TrilinearAniso8FilteredWrap; break;
                case kOWSampler_TriLinear16: overwriteSampler = States::TrilinearAniso16FilteredWrap; break;
                }

                if (overwriteSampler != NULL)
                {
                    cSamplerStateHandle *savedSamplers[cEffectHandle::MaxSamplerSlots];
                    for (unsigned int slot = 0; slot < cEffectHandle::MaxSamplerSlots; ++slot)
                    {
                        cEffectHandle *effectHandle = effectScope->GetEffectResolver()->GetEffectHandle();
                        cSamplerStateHandle *sampler = effectHandle->GetSamplerStateHandle(slot);
                        savedSamplers[slot] = sampler;
                        if (sampler != NULL && sampler != States::shadow)
                            effectHandle->SetSamplerStateHandle(overwriteSampler, slot);
                    }

                    for (unsigned int slot = 0; slot < cEffectHandle::MaxSamplerSlots; ++slot)
                    {
                        if (savedSamplers[slot] != NULL && savedSamplers[slot] != States::shadow)
                            effectScope->GetEffectResolver()->GetEffectHandle()->SetSamplerStateHandle(savedSamplers[slot], slot);
                    }
                }
            }

            if (keyIndex >= keyCount)
                break;
            scope = sortKeys[keyIndex].mpMshCntxt->m_pEffectList->GetCurrentInstanceScope();
            scope->UnpackInstanceSortKey(sortOrder, effectSortKey, effectPassCount, materialSortKey);
        }

        if (pass < lastPass)
        {
            // Next pass over the same group; -1 makes its first mesh dispatch its material scope again.
            ++pass;
            keyIndex = groupStart;
            materialSortKey = -1;
            scope = sortKeys[groupStart].mpMshCntxt->m_pEffectList->GetCurrentInstanceScope();
        }
        else
        {
            if (keyIndex >= keyCount)
                break;

            // The next group.
            groupStart = keyIndex;
            pass = 0;
            scope = sortKeys[keyIndex].mpMshCntxt->m_pEffectList->GetCurrentInstanceScope();
            scope->UnpackInstanceSortKey(sortOrder, groupEffectSortKey, effectPassCount, materialSortKey);
            lastPass = scope->GetEffectScope()->GetCurrentTechnique().GetPassCount() - 1;
        }
    }
    while (keyIndex < keyCount);

    const unsigned int entityCount = m_VisibleEntityList.size();
    for (unsigned int i = 0; i < entityCount; ++i)
        m_VisibleEntityList[i]->DrawName();

    if (kbRenderWireframe)
        States::RasterizerState_Solid->DispatchNoSave();
    UpdateLODs();
    DebugRender();
}

/**
  \brief Debug overlay: the bounding boxes of the visible skinned (kRenderEntBBoxes) or world and sky box
         (kRenderEnvBBoxes) entities, and the entities' own debug drawing (kRenderEntDebugInfo).
*/
// 0x82F35558
void SceneRenderView::DebugRender()
{
    if (kRenderEntBBoxes || kRenderEnvBBoxes)
    {
        // Shipped quirk, kept: with no visible entity this returns before the entity debug info.
        unsigned int entityCount = m_VisibleEntityList.size();
        if (entityCount == 0)
            return;

        PresentationEntity **entities = &m_VisibleEntityList[0];
        const xcore::tRGBA white(1.0f, 1.0f, 1.0f, 1.0f);
        for (; entityCount != 0; --entityCount, ++entities)
        {
            PresentationEntity *presEntity = *entities;
            if ((kRenderEntBBoxes && (presEntity->GetEntityType() & eEntTypSkinned) != 0)
                || (kRenderEnvBBoxes && (presEntity->GetEntityType() & eEntTypWorld) != 0)
                || (kRenderEnvBBoxes && (presEntity->GetEntityType() & eEntTypSkyBox) != 0))
            {
                const rw::math::vpu::Vector3 halfSize((presEntity->GetAABB().m_Max - presEntity->GetAABB().m_Min) * 0.5f);
                rw::math::vpu::Vector4 centre = presEntity->GetBoundsCenter();
                rw::math::vpu::Matrix44 mat;
                mat.SetIdentity();
                centre.SetW(1.0f);
                mat.WAxis() = centre;
                Debug::WireBox(mat, halfSize, white).Draw();
            }
        }
    }

    if (kRenderEntDebugInfo)
    {
        for (EntityMap::iterator it = m_EntityMap.begin(), itEnd = m_EntityMap.end(); it != itEnd; ++it)
        {
            PresentationEntity *presEntity = it->second;
            if (presEntity->IsEnabled())
                presEntity->DebugRender();
        }
    }
}

/// The shadow view: empty shadow caster lists.
// 0x82F38C18
ShadowView::ShadowView()
{
}

// 0x82F358F0
ShadowView::~ShadowView()
{
}

} // namespace Render
} // namespace Sk8

/**
  \brief Classifies a bounding box against the light's clip space (x and y in [-1, 1]): its 8 corners are
         projected and tested against the 4 side planes.
  \param ModelViewProj  The box's object to light clip space matrix.
  \param aabb           The box, in object space.
  \return               eCompletelyOutside when every corner is beyond one plane, eCompletelyInside when
                        all of them are within the planes, else eClipping.
*/
// 0x82EF86D8
Sk8::Render::eShadowCullType IsInLightView(rw::math::vpu::Matrix44 &ModelViewProj, const pegasus::tAABB &aabb)
{
    const rw::math::vpu::Vector4 bounds[2] = { aabb.m_Min, aabb.m_Max };
    rw::math::vpu::Vector4 corners[8];
    rw::math::vpu::Vector4 projected[8];
    Sk8::Render::eShadowCullType result = Sk8::Render::eCompletelyOutside;
    int insideMask = 0;    // planes some corner is within
    int outsideMask = 0;   // planes some corner is beyond

    for (int i = 0; i < 8; ++i)
    {
        corners[i].SetX(bounds[i & 1].GetX());
        corners[i].SetY(bounds[(i >> 1) & 1].GetY());
        corners[i].SetZ(bounds[(i >> 2) & 1].GetZ());
        corners[i].SetW(1.0f);
        projected[i] = corners[i] * ModelViewProj;

        if (projected[i].GetX() < -1.0f)
            outsideMask |= 1;
        else
            insideMask |= 1;
        if (projected[i].GetX() > 1.0f)
            outsideMask |= 2;
        else
            insideMask |= 2;
        if (projected[i].GetY() < -1.0f)
            outsideMask |= 4;
        else
            insideMask |= 4;
        if (projected[i].GetY() > 1.0f)
            outsideMask |= 8;
        else
            insideMask |= 8;
    }

    if (insideMask == 15)
        return outsideMask != 0 ? Sk8::Render::eClipping : Sk8::Render::eCompletelyInside;
    return result;
}

namespace Sk8 {
namespace Render {

/**
  \brief Builds a cascade's shadow caster list: the visible entities near the camera whose box touches the
         light's view. Entities completely inside it leave m_VisibleEntityMap, so the next (larger) cascade
         does not test them again.
  \param Cascade        The cascade.
  \param LightViewProj  The cascade's light view-projection matrix.
*/
// 0x82F3D140
void ShadowView::Cull(unsigned int Cascade, rw::math::vpu::Matrix44 LightViewProj)
{
    xcore::xvector<PresentationEntity *,37,0> &shadowEntities = m_ShadowEntityList[Cascade];
    shadowEntities.clear();

    EntityMap::iterator it = m_VisibleEntityMap.begin();
    EntityMap::iterator itEnd = m_VisibleEntityMap.end();
    m_CamPresPosition = Presentation::Get()->GetCameraPresentation().GetMatrix().GetW();
    m_CamPresPosition.SetW(1.0f);

    while (it != itEnd)
    {
        PresentationEntity *pPresEntity = it->second;
        if (!DetermineVisibilityFromGameState(pPresEntity))
        {
            ++it;
            continue;
        }

        const rw::math::vpu::Vector4 toCamera = m_CamPresPosition - pPresEntity->GetPosition();
        const float distanceSquared = rw::math::vpu::Dot(toCamera, toCamera);
        rw::math::vpu::Matrix44 modelViewProj = rw::math::vpu::Mult(pPresEntity->GetLocalToWorldMatrix(), LightViewProj);
        const eShadowCullType cullType = IsInLightView(modelViewProj, pPresEntity->GetAABB());

        if (cullType != eCompletelyOutside && distanceSquared < maxShadowDistSquared)
            shadowEntities.push_back(pPresEntity);

        if (cullType == eCompletelyInside)
            it = m_VisibleEntityMap.erase(it);
        else
            ++it;
    }
}

/**
  \brief The height range the view's entities cover: each entity's world-space box centre height, padded
         by 0.15 times its box diagonal.
  \param outMinH  Receives the lowest height.
  \param outMaxH  Receives the highest height.
*/
// 0x82F1BF70
void ShadowView::Get_BBOX_Height(float *outMinH, float *outMaxH)
{
    float minHeight = FLT_MAX;
    float maxHeight = -FLT_MAX;

    for (EntityMap::iterator it = m_EntityMap.begin(), itEnd = m_EntityMap.end(); it != itEnd; ++it)
    {
        PresentationEntity *presEntity = it->second;
        const rw::math::vpu::Vector4 boxMin = presEntity->GetAABB().m_Min;
        const rw::math::vpu::Vector4 boxMax = presEntity->GetAABB().m_Max;
        rw::math::vpu::Vector4 centre = (boxMax + boxMin) * 0.5f;
        centre.SetW(1.0f);
        const rw::math::vpu::Vector4 worldCentre = centre * presEntity->GetLocalToWorldMatrix();
        const float padding = rw::math::vpu::Magnitude(boxMax - boxMin) * 0.15f;

        if (worldCentre.GetY() - padding < minHeight)
            minHeight = worldCentre.GetY() - padding;
        if (worldCentre.GetY() + padding > maxHeight)
            maxHeight = worldCentre.GetY() + padding;
    }

    *outMinH = minHeight;
    *outMaxH = maxHeight;
}

/// Starts the cascades: every entity of the view is a shadow caster candidate.
// 0x82F38D48
void ShadowView::Sort()
{
    m_VisibleEntityMap.clear();
    m_VisibleEntityMap.insert(m_EntityMap.begin(), m_EntityMap.end());
}

/**
  \brief Renders a cascade's shadow casters with their "shadow" technique (their own technique restored
         after each one).
  \param Cascade  The cascade.
*/
// 0x82F359B8
void ShadowView::Render(unsigned int Cascade)
#line 956
{
    // Shipped quirk, kept: the character draw call count is not reset.
    m_uiNumTrisWorld = 0;
    m_uiDrawMeshCallsWorld = 0;
    m_uiNumTrisChar = 0;

    xcore::xvector<PresentationEntity *,37,0> &shadowEntities = m_ShadowEntityList[Cascade];
    unsigned int entityCount = shadowEntities.size();
    if (entityCount == 0)
        return;

    PresentationEntity **entities = &shadowEntities[0];
    static Util::PooledString shadow_hash("shadow");

    for (; entityCount != 0; --entityCount, ++entities)
    {
        PresentationEntity *pPresEntity = *entities;

        // Shipped quirk, kept: the count comes from the full mesh list, the meshes drawn from the culled one.
        const unsigned int meshCount = pPresEntity->GetMeshList().size();
        if (meshCount == 0)
            continue;

        const Util::PooledString technique = pPresEntity->GetTechnique();
        pPresEntity->SetTechnique(shadow_hash);
#line 992
        rwASSERTM(pPresEntity->GetTechnique() == shadow_hash, ("Using a non shadow technique is invalid in the shadow generation pass."));

        const xcore::xvector<MeshContext *,37,0> &meshes = pPresEntity->GetCulledMeshList();
        MeshContext **meshList = const_cast<MeshContext **>(&meshes[0]);
        MeshContext **mesh = meshList;
        for (unsigned int i = meshCount; i != 0; --i, ++mesh)
        {
            GfxMan->GetMaterialMan().Dispatch((*mesh)->m_pEffectList->GetCurrentInstanceScope(), cMaterialManager::DISPATCHFLAG_NOFORCE);
            GfxMan->RenderMesh(*mesh);
        }

        pPresEntity->SetTechnique(technique);
        UpdateMetrics(meshList, meshCount);
    }
}

/// The front end's view.
// 0x82F38E30
FERenderView::FERenderView()
{
}

// 0x82F35DD8
FERenderView::~FERenderView()
{
}

/// Updates every entity of the view (the front end draws them all).
// 0x82F1C368
void FERenderView::Cull()
{
    for (EntityMap::iterator it = m_EntityMap.begin(), itEnd = m_EntityMap.end(); it != itEnd; ++it)
        it->second->Update();
}

// 0x82EE74B0
void FERenderView::Sort()
{
}

/// Renders the culled meshes of every entity of the view, then the debug overlay.
// 0x82F1C428
void FERenderView::Render()
{
    // Shipped quirk, kept: the character draw call count is not reset.
    m_uiNumTrisWorld = 0;
    m_uiDrawMeshCallsWorld = 0;
    m_uiNumTrisChar = 0;

    if (m_EntityMap.size() == 0)
        return;

    for (EntityMap::iterator it = m_EntityMap.begin(), itEnd = m_EntityMap.end(); it != itEnd; ++it)
    {
        PresentationEntity *presEntity = it->second;
        const unsigned int meshCount = presEntity->GetMeshList().size();
        presEntity->GetMtlSrtKeyList();
        if (meshCount == 0)
            continue;

        const xcore::xvector<MeshContext *,37,0> &meshes = presEntity->GetCulledMeshList();
        MeshContext **meshList = const_cast<MeshContext **>(&meshes[0]);
        MeshContext **mesh = meshList;
        for (unsigned int i = meshCount; i != 0; --i, ++mesh)
        {
            GfxMan->GetMaterialMan().Dispatch((*mesh)->m_pEffectList->GetCurrentInstanceScope(), cMaterialManager::DISPATCHFLAG_NOFORCE);
            GfxMan->RenderMesh(*mesh);
        }
        UpdateMetrics(meshList, meshCount);
    }

    DebugRender();
}

/// Debug overlay: the entities' own debug drawing (kRenderEntDebugInfo).
// 0x82F1C608
void FERenderView::DebugRender()
{
    if (kRenderEntDebugInfo)
    {
        for (EntityMap::iterator it = m_EntityMap.begin(), itEnd = m_EntityMap.end(); it != itEnd; ++it)
        {
            PresentationEntity *presEntity = it->second;
            if (presEntity->IsEnabled())
                presEntity->DebugRender();
        }
    }
}

} // namespace Render
} // namespace Sk8
