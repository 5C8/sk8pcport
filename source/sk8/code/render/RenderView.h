// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Render views: the camera views (scene, front end, shadow cascades) that cull, sort and render the
/// presentation entities, with the render module's shared enums and data structures.

#ifndef RENDER_RENDERVIEW_H
#define RENDER_RENDERVIEW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "EASTL/functional.h"
#include "command/commanddata.h"   // VFormat (defined there)
#include "ext-include/maths/matrix.h"
#include "generated/attribsys/classes/rendering.h"
#include "presentation/PresentationEntity.h"
#include "render/frustum.h"   // eFrustumIntersectFlags (defined there)
#include "render/modelinstance.h"   // MeshContext (UpdateMetrics reads its entity type and triangle count)
#include "renderengine/vertexdescriptor.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/impl/assert.h"

class ShaderMan;
namespace Sk8 {
namespace Render {

struct MeshContext;
class ViewCamera;

} // namespace Render
} // namespace Sk8

namespace assman {

class cAssetManager;

} // namespace assman

class cSamplerStateHandle;
namespace pegasus {

struct tAABB;

} // namespace pegasus

namespace Sk8 {
namespace Render {

/// Vertex formats and vertex element types with their names (for the vertex declaration dumps).
struct ELEMFORMAT
{
    renderengine::VertexFormat format;
    char szFormat[256];
};

struct ELEM_TYPE
{
    renderengine::VertexDescriptor::ElementType elemType;
    char szElem[256];
};

/// Screenshot resolution: the full screen or a half, quarter or eighth of it.
enum ENUM_SCREENSHOT_LEVEL
{
    ENUM_SCREENSHOT_LEVEL_FULLSCREEN = 0,
    ENUM_SCREENSHOT_LEVEL_HALFSCREEN = 1,
    ENUM_SCREENSHOT_LEVEL_QUARTERSCREEN = 2,
    ENUM_SCREENSHOT_LEVEL_EIGHTHSCREEN = 3,
};

/// The kind of a render view (eRenderViewAll stands for every view).
enum eRenderViewType
{
    eRenderViewAll = 0,
    eSceneView = 1,
    eFESceneView = 2,
    eTrickTutorialView = 3,
    eShadowView = 4,
};

/// Base of the render views: the presentation entities seen through one camera (the entity map and
/// the list of the visible ones) and the draw call and triangle counts of the world and character
/// meshes it rendered.
class RenderView
{
    // PostFX::CalculateDeckShadowMatrix calls the protected DetermineVisibilityFromGameState (mangled IAA).
    friend class PostFX;

protected:
    unsigned int m_uiDrawMeshCallsWorld;
    unsigned int m_uiNumTrisWorld;
    unsigned int m_uiDrawMeshCallsChar;
    unsigned int m_uiNumTrisChar;
    eRenderViewType m_ViewType;
    ViewCamera *m_ViewCamera;
    xcore::xhash_map<Sk8::PresentationEntity *,Sk8::PresentationEntity *,37,0,eastl::hash<Sk8::PresentationEntity *>,eastl::equal_to<Sk8::PresentationEntity *>,0> m_EntityMap;
    xcore::xvector<Sk8::PresentationEntity *,37,0> m_VisibleEntityList;

public:
    RenderView();

    virtual ~RenderView();

    void SetViewCamera(ViewCamera *pCamera);

    void AddEntity(Sk8::PresentationEntity *pPresEntity);

    void RemoveEntity(Sk8::PresentationEntity *pPresEntity);

    virtual void Clear();

    // 0x82F353E8
    virtual void Cull() {}
    // 0x82F353F0
    virtual void Sort() {}
    // 0x82F353F8
    virtual void Render() {}
    // 0x82F35400
    virtual void DebugRender() {}

    xcore::xvector<Sk8::PresentationEntity *,37,0> &GetVisibleEntityList();

    // 0x82EE1D00
    void SetViewType(eRenderViewType viewType) { m_ViewType = viewType; }
    // 0x82E47728
    eRenderViewType GetViewType() { return m_ViewType; }

    void GetWorldMetrics(unsigned int &uiDrawMeshCalls, unsigned int &uiNumTris);

    void GetCharMetrics(unsigned int &uiDrawMeshCalls, unsigned int &uiNumTris);

    /**
      \brief Adds the draw calls and triangles of rendered meshes to the world or character metrics.
      \param mshList      The meshes.
      \param uiMeshCount  Number of meshes in mshList.
    */
    // 0x82EE1D10
    void UpdateMetrics(MeshContext **mshList, unsigned int uiMeshCount)
    {
        for (unsigned int i = 0; i < uiMeshCount; ++i)
        {
            const MeshContext *mesh = mshList[i];
            if (mesh->m_EntType == eEntTypWorld)
            {
                m_uiNumTrisWorld += mesh->m_uiNumTris;
                ++m_uiDrawMeshCallsWorld;
            }
            // Always true: the shipped code ORs where it means to test the skinned bit, so every mesh
            // that is not world geometry counts as a character mesh.
            else if (mesh->m_EntType | eEntTypSkinned)
            {
                m_uiNumTrisChar += mesh->m_uiNumTris;
                ++m_uiDrawMeshCallsChar;
            }
        }
    }

    xcore::xhash_map<Sk8::PresentationEntity *,Sk8::PresentationEntity *,37,0,eastl::hash<Sk8::PresentationEntity *>,eastl::equal_to<Sk8::PresentationEntity *>,0> &GetEntityMap();

protected:
    bool DetermineForceHighLODFromGameState(Sk8::PresentationEntity *presentationEntity);

    bool DetermineVisibilityFromGameState(Sk8::PresentationEntity *presentationEntity);
};

/// The front end's render view.
class FERenderView : public RenderView
{
public:
    FERenderView();

    virtual ~FERenderView();

    virtual void Cull();

    virtual void Sort();

    virtual void Render();

    virtual void DebugRender();
};

/// LOD switch distances, squared (compared with squared distances to the camera).
struct LodDistParams
{
    float LOD0;
    float LOD1;
    float LOD2;
};

/// Depth of field planes of the post effects.
struct PostFXParams
{
    float fNearPlane;
    float fFocalPlane1;
    float fFocalPlane2;
    float fFarPlane;
};

/// The game scene's render view: culls the entities, sorts the visible meshes by sort key (radix
/// sort) and renders them, and sets each entity's LOD from its distance to the camera.
class SceneRenderView : public RenderView
{
protected:
    xcore::xvector<Sk8::SORT_KEY_TYPE,37,0> m_SortKeys;
    xcore::xvector<Sk8::SORT_KEY_TYPE,37,0> m_RadixScratchPad;
    rw::math::vpu::Vector4 m_CamPresPosition;
    LodDistParams m_CharLODDist;
    LodDistParams m_VehicleLODDist;
    Attrib::Gen::rendering m_renderAttribs;

public:
    SceneRenderView();

    virtual ~SceneRenderView();

    virtual void Clear();

    virtual void Cull();

    virtual void Sort();

    virtual void Render();

    virtual void DebugRender();

protected:
    void UpdateMeshList();

    void UpdateLODs();

    /// Reads the character and vehicle LOD switch distances from the rendering attributes, squared.
    // 0x82EE1DA8
    void GetLODDistancesFromAttrib()
    {
        m_CharLODDist.LOD0 = m_renderAttribs.CharacterLODSwitchDistances(0) * m_renderAttribs.CharacterLODSwitchDistances(0);
        m_CharLODDist.LOD1 = m_renderAttribs.CharacterLODSwitchDistances(1) * m_renderAttribs.CharacterLODSwitchDistances(1);
        m_CharLODDist.LOD2 = m_renderAttribs.CharacterLODSwitchDistances(2) * m_renderAttribs.CharacterLODSwitchDistances(2);
        m_VehicleLODDist.LOD0 = m_renderAttribs.VehicleLODSwitchDistance(0) * m_renderAttribs.VehicleLODSwitchDistance(0);
        m_VehicleLODDist.LOD1 = m_renderAttribs.VehicleLODSwitchDistance(1) * m_renderAttribs.VehicleLODSwitchDistance(1);
        m_VehicleLODDist.LOD2 = m_renderAttribs.VehicleLODSwitchDistance(2) * m_renderAttribs.VehicleLODSwitchDistance(2);
    }

    /// Sets the entity's LOD from its squared distance to the camera: 0 nearer than the first switch
    /// distance, 1 nearer than the second, 2 beyond.
    // 0x82EF30C0
    // (#line: the original header has this body on line 210, its assert on line 211, the line the
    // binary reports.)
    void UpdateEntityLOD(Sk8::PresentationEntity *pPresEntity)
#line 210
    {
        XCORE_ASSERT(pPresEntity != NULL);
        const eEntityType entityType = pPresEntity->GetEntityType();

        // Always true: the shipped code ORs where it means to test the skinned bit.
        if (entityType | eEntTypSkinned)
        {
            const float distanceSquared = rw::math::vpu::MagnitudeSquared(pPresEntity->GetPosition() - m_CamPresPosition);
            const LodDistParams lodDists = GetLODDists(entityType);
            if (distanceSquared >= lodDists.LOD0)
                pPresEntity->UpdateLOD(distanceSquared < lodDists.LOD1 ? 1 : 2);
            else
                pPresEntity->UpdateLOD(0);
        }
    }

    // 0x82EE2078
    void ForceHighLOD(Sk8::PresentationEntity *pPresEntity)
    {
        pPresEntity->UpdateLOD(0);
    }

    /// The LOD switch distances of an entity type: the vehicle ones for vehicles, else the
    /// character ones.
    // 0x82EE2088
    LodDistParams &GetLODDists(Sk8::eEntityType entType)
    {
        if (entType == eEntTypVehicle)
            return m_VehicleLODDist;
        return m_CharLODDist;
    }
};

/// The shadow map view: per cascade, the list of the shadow casting entities in the light's view.
class ShadowView : public RenderView
{
protected:
    rw::math::vpu::Vector4 m_CamPresPosition;
    xcore::xvector<Sk8::PresentationEntity *,37,0> m_ShadowEntityList[3];
    xcore::xhash_map<Sk8::PresentationEntity *,Sk8::PresentationEntity *,37,0,eastl::hash<Sk8::PresentationEntity *>,eastl::equal_to<Sk8::PresentationEntity *>,0> m_VisibleEntityMap;

public:
    ShadowView();

    virtual ~ShadowView();

    void Cull(unsigned int Cascade, rw::math::vpu::Matrix44 LightViewProj);

    virtual void Sort();

    void Render(unsigned int Cascade);

    void Get_BBOX_Height(float *outMinH, float *outMaxH);
};

/// TGA file header (screenshots and saved images).
struct TargaHeader
{
    unsigned char IDLength;
    unsigned char ColormapType;
    unsigned char ImageType;
    unsigned char ColormapSpecification[5];
    unsigned short XOrigin;
    unsigned short YOrigin;
    unsigned short ImageWidth;
    unsigned short ImageHeight;
    unsigned char PixelDepth;
    unsigned char ImageDescriptor;
};

/// The render cameras: orthographic and screen-space cameras, debug cameras, the game viewports,
/// the Apt screen and movie cameras and the shadow map camera; and their projection type.
enum eCAMERAIDX
{
    CAMERAIDX_ORTHO_01 = 0,
    CAMERAIDX_ORTHO_SCREENSPACE = 1,
    CAMERAIDX_ORTHO_SCREENSPACE_01DEPTH = 2,
    CAMERAIDX_DEBUGIDENTITY = 3,
    CAMERAIDX_DEBUGPERSP = 4,
    CAMERAIDX_GAMEVIEWPORT1 = 5,
    CAMERAIDX_GAMEVIEWPORT2 = 6,
    CAMERAIDX_APT_SCREENSCAMERA = 7,
    CAMERAIDX_APT_MOVIECAMERA = 8,
    CAMERAIDX_SHADOWMAP1 = 9,
    CAMERAIDX_NUMCAMERAS = 10,
};

enum eCAMERA_TYPE
{
    CAMERA_TYPE_ORTHO = 0,
    CAMERA_TYPE_PERSP = 1,
};

/// The fonts of the debug and HUD text renderer.
enum eFont
{
    eFont_BitKitBold = 0,
    eFont_CourierBlot = 1,
    eFont_CourierBlotStroke = 2,
    eFont_TradeStroke = 3,
    eFont_Trade = 4,
    eFont_SkateMonospaced = 5,
    eFont_DEBUG = 6,
    eFont_Count = 7,
};

/// Light setup modes: lights relative to the world or the camera, in world or character space.
enum eLightControl
{
    kWorldRelative = 0,
    kCameraRelative = 1,
};

enum eLightSpace
{
    kLightSpace_worldSpace = 0,
    kLightSpace_characterSpace = 1,
};

/// Render modes: the 3D scene, or the full-screen front end only.
enum eRenderModeFlags
{
    eRenderMode3DScene = 0,
    eRenderModeFullScreenFE = 1,
};

/// File formats of saved images.
enum eSaveImageFormat
{
    eSaveImageFormat_TGA = 0,
    eSaveImageFormat_JPG = 1,
    eSaveImageFormat_Num = 2,
};

/// How a bounding box lies against the light view of a shadow cascade (IsInLightView).
enum eShadowCullType
{
    eCompletelyOutside = 0,
    eCompletelyInside = 1,
    eClipping = 2,
};

/// States of the full-screen visual effects (game, bail, personal best, out of bounds, challenge
/// completed).
enum eVisualFX_State
{
    VISFX_UNKNOWN = 0,
    VISFX_Game = 1,
    VISFX_Bail = 2,
    VISFX_PB = 3,
    VISFX_OOB = 4,
    VISFX_CHALLENGE_COMPLETED = 5,
};

/// Bitmap font data: the per-character table, the font file to Flash font mapping, the font file
/// header and the shape (texture page) records.
struct tCharTbl
{
    unsigned short index;
    unsigned char width;
    unsigned char height;
    unsigned short u;
    unsigned short v;
    signed char advance;
    signed char xoffset;
    signed char yoffset;
    unsigned char padto12bytes;
};

struct tFontFileMapping
{
    const char *fileName;
    const char *flashName;
    float scaleX;
    float scaleY;
    float offsetX;
    float offsetY;
    float scaleLineHeight;
    float uvPadding;
};

struct tFontHeader
{
    signed char id[4];
    int size;
    short version;
    short num;
    int flags;
    signed char xcenter;
    signed char ycenter;
    signed char ascent;
    signed char descent;
    int chartbl;
    int kerntbl;
    int shape;
};

/// What GraphicsMan is initialized with: the asset registry, loader and manager, the shader
/// manager and the name of the texture to use for missing ones.
struct tGraphicsManParameters
{
    assman::cAssetRegistry *assetRegistry;
    assman::cAssetLoader *assetLoader;
    assman::cAssetManager *assetManager;
    ShaderMan *shaderMan;
    const char *missingTextureName;
};

struct tShape
{
    unsigned int type : 8;
    int next : 24;
    short width;
    short height;
    short centerx;
    short centery;
    int shapex : 12;
    unsigned int referenced : 1;
    unsigned int swizzled : 1;
    unsigned int transposed : 1;
    unsigned int reserved : 1;
    int shapey : 12;
    unsigned int mipmaps : 4;
};

/// Colours and light directions passed to the shaders.
struct tVTShaderData
{
    Attrib::Types::Vector4 m3DColor;
    Attrib::Types::Vector4 m2DColor;
    Attrib::Types::Vector4 mLightAColor;
    Attrib::Types::Vector4 mLightADir;
    Attrib::Types::Vector4 mLightBColor;
    Attrib::Types::Vector4 mLightBDir;
};

/// Depth range of a viewport: near and far planes, minimum and maximum Z.
struct tViewportData
{
    float mNearPlane;
    float mFarPlane;
    float mMinZ;
    float mMaxZ;
};

} // namespace Render
} // namespace Sk8

Sk8::Render::eShadowCullType IsInLightView(rw::math::vpu::Matrix44 &ModelViewProj, const pegasus::tAABB &aabb);

namespace States {

extern cSamplerStateHandle *shadow;

} // namespace States

#endif // RENDER_RENDERVIEW_H
