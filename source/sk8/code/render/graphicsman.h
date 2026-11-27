// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The graphics manager: cameras and their matrices (ViewMan), the device, the global shader scope,
/// effects and textures, with the frame calls forwarded to the platform's manager.

#ifndef RENDER_GRAPHICSMAN_H
#define RENDER_GRAPHICSMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "debugdraw.h"
#include "frustum.h"
#include "RenderView.h"
#include "simpledraw.h"
#include "materialman/attribmaterialresolver.h"
#include "materialman/materialman.h"
#include "receffectmaterialresolver/receffectresolver.h"
#include "receffects/effectman.h"
#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/font/fontmanager.h"
#include "render/materials/gameeffects.h"
#include "render/materials/gameshadermanager.h"
#include "render/materials/materialeffects.h"
#include "render/materials/scopeman.h"
#include "render/materials/textureman.h"
#include "renderengine/device.h"
#include "rw/math/vpu/matrix44.h"
#include "scaffold/util/singletonholder.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Render {

struct MeshContext;

} // namespace Render
} // namespace Sk8

namespace assman {

class cAssetManager;

} // namespace assman

namespace Sk8 {
namespace Render {

/// A camera: its view and projection matrices, their product, the transposes of the three (what the
/// shaders get) and the view frustum. A locked camera keeps its matrices.
class ViewCamera
{
    eCAMERA_TYPE mType;
    bool mLocked;
    float mFOVRadians;
    float mNearPlane;
    float mFarPlane;
    rw::math::vpu::Matrix44 mV;
    rw::math::vpu::Matrix44 mP;
    rw::math::vpu::Matrix44 mVP;
    rw::math::vpu::Matrix44 mTV;
    rw::math::vpu::Matrix44 mTP;
    rw::math::vpu::Matrix44 mTVP;
    Frustum mFrustum;

public:
    // 0x82EF2B40
    ViewCamera()
    {
        mLocked = false;
    }

    void SetLookAt(const rw::math::vpu::Vector4 &lookAt, const rw::math::vpu::Vector4 &eye, const rw::math::vpu::Vector4 &up);

    void SetViewMatrix(const rw::math::vpu::Matrix44 &v);

    // 0x82CBE200
    rw::math::vpu::Matrix44 &GetViewMatrix()
    {
        return mV;
    }

    // 0x828BD6A0
    rw::math::vpu::Matrix44 &GetViewMatrixTranspose()
    {
        return mTV;
    }

    void SetPerspectiveMatrixRadians(float radians, float nearPlane, float farPlane);
#if !defined(EA_PLATFORM_XENON)
    // PC: the projection for a given screen aspect (SetPerspectiveMatrixRadians passes the render size's).
    void SetPerspectiveMatrixRadiansAspect(float radians, float nearPlane, float farPlane, float aspect);
#endif

    // 0x82DEFAC0
    void SetPerspectiveMatrixDegrees(float degrees, float nearPlane, float farPlane)
    {
        SetPerspectiveMatrixRadians(degrees * 0.017453292f, nearPlane, farPlane);   // pi / 180
    }

    void SetOrthoMatrix(float left, float right, float top, float bottom, float nearPlane, float farPlane);

    void SetOrthoMatrixScreenSpace(float nearPlane, float farPlane);

#if !defined(EA_PLATFORM_XENON)
    // PC (docs/video_settings.md): how a screen of `aspect` widens the game's 16:9 projection. Wider
    // screens keep the vertical field of view and see more to the sides (Hor+); narrower ones keep the
    // horizontal one and see more above and below (Vert+). xAspect is the aspect the projection's x
    // term uses (16:9 or wider), yScale the factor on its y term (1 or smaller).
    static void ProjectionAspect(float aspect, float *xAspect, float *yScale);
    // The render size's aspect (the back buffer's).
    static float ScreenAspect();
    // Bumped by every live render size change (pc_resize.cpp): whoever set something up from the screen size
    // once (Apt cameras, the HUD's edge offset) does it again.
    static unsigned int RenderSizeGeneration();
    // A point of the 1280x720 layout of the debug text (written for the console's screen) on the
    // render size: scaled with the screen's height (its width when narrower than 16:9) and centred;
    // on a wider screen points left / right of the middle +-256 move out with the edges (hud_spread).
    // *scale is multiplied by the layout's scale.
    static void LayoutToScreen(float *x, float *y, float *scale);
#endif

    /// An orthographic projection of the unit square (0 to 1 across and down).
    // 0x82EF2BA0
    void SetOrthoMatrix01(float nearPlane, float farPlane)
    {
        SetOrthoMatrix(0.0f, 1.0f, 0.0f, 1.0f, nearPlane, farPlane);
    }

    void SetProjectionMatrix(const rw::math::vpu::Matrix44 &p);

    // 0x82CBE210
    rw::math::vpu::Matrix44 &GetProjectionMatrix()
    {
        return mP;
    }

    // 0x828BD6B0
    rw::math::vpu::Matrix44 &GetProjectionMatrixTranspose()
    {
        return mTP;
    }

    float GetNearPlane();

    float GetFarPlane();

    // 0x82DEFAD8
    rw::math::vpu::Matrix44 &GetViewProjectionMatrix()
    {
        return mVP;
    }

    // 0x828BD6C0
    rw::math::vpu::Matrix44 &GetViewProjectionMatrixTranspose()
    {
        return mTVP;
    }

    void SetFrustumDetails(float);

    // 0x82EDE1F8
    float GetFOV()
    {
        return mFOVRadians;
    }

    void SetDOF();

    // 0x82EDE208
    void SetType(eCAMERA_TYPE type)
    {
        mType = type;
    }

    // 0x82EDE218
    void Lock()
    {
        mLocked = true;
    }

    void Unlock();

    // 0x82C1D3E8
    Frustum &GetFrustum()
    {
        return mFrustum;
    }

    /// Recomputes the frustum from the view-projection matrix, for a camera at vCamPosition.
    // 0x82DEFAE8
    void ComputeFrustum(const rw::math::vpu::Vector3 &vCamPosition)
    {
        mFrustum.ComputeFrustum(vCamPosition, mVP, true);
    }
};

/// The cameras (one per eCAMERAIDX) and the current one, whose transposed matrices the shaders get
/// through mVP, mP and mV; also the device parameters and the screen's mode.
class ViewMan
{
    eCAMERAIDX mCurrentCam;
    ViewCamera mCameras[10];
    rw::math::vpu::Matrix44 *mVP;
    rw::math::vpu::Matrix44 *mP;
    rw::math::vpu::Matrix44 *mV;
protected:
    renderengine::Device::Parameters mDeviceParameters;
    bool mIsWidescreen;
    bool mIsHighDef;

public:
    ViewMan();

    ~ViewMan();

    void Init();

    void Purge();

    void ResetView();

    // Inline (no out-of-line copy in the final map; shadowmap_csm.cpp's caller has it inlined).
    ViewCamera &GetCurrentCamera()
    {
        return mCameras[mCurrentCam];
    }

    // 0x82880508
    eCAMERAIDX GetCurrentCameraIndex()
    {
        return mCurrentCam;
    }

    // 0x82C1D3F8
    ViewCamera &GetCamera(eCAMERAIDX i)
    {
        return mCameras[i];
    }

    /// Makes camera i current: the current matrices are its transposed ones.
    // 0x828BD6D0
    void SetCurrentCameraIndex(eCAMERAIDX i)
    {
        mCurrentCam = i;
        mVP = &mCameras[i].GetViewProjectionMatrixTranspose();
        mV = &mCameras[i].GetViewMatrixTranspose();
        mP = &mCameras[i].GetProjectionMatrixTranspose();
    }

    // 0x82889BD8
    unsigned int GetScreenWidth()
    {
        return mDeviceParameters.frontBufferWidth;
    }

    // 0x82889BE8
    unsigned int GetScreenHeight()
    {
        return mDeviceParameters.frontBufferHeight;
    }

    float GetAspectRatio();

    // 0x82961628
    bool IsWidescreen()
    {
        return mIsWidescreen;
    }

    bool IsTVWidescreen();

    // 0x82C1D410
    bool IsHighDef()
    {
        return mIsHighDef;
    }

    // 0x828BD708
    rw::math::vpu::Matrix44 *CurrentVPMatrix()
    {
        return mVP;
    }

    // 0x828BD718
    rw::math::vpu::Matrix44 *CurrentPMatrix()
    {
        return mP;
    }

    // 0x828BD728
    rw::math::vpu::Matrix44 *CurrentVMatrix()
    {
        return mV;
    }
};

/// Owner of the render engine device.
class DeviceMan
{
public:
    renderengine::Device *device;

    DeviceMan();

    ~DeviceMan();

    void Init();
};

/// The graphics manager, generic over the platform's manager T (XBox2GraphicsMan derives from
/// GraphicsMan<XBox2GraphicsMan>): Init, Purge and the frame calls do the shared work and forward
/// to T's. Also holds the font manager and simple draw singletons, the clear values, the viewport
/// and scissor rectangle, and the effect loader.
template <typename T>
class GraphicsMan : public ViewMan, public DeviceMan, public ScopeMan, public EffectMan, public TextureMan
{
public:
    cFontManager *fontMan;
    SimpleDraw *simpleDraw;
protected:
    bool mInitialized;
    renderengine::ClearColorParameters mClearColorParams;
    renderengine::ClearDepthStencilParameters mClearDepthStencilParams;
    renderengine::ViewportParameters mViewportParams;
    renderengine::ScissorRectParameters mScissorRectParams;
    EffectLoader mEffectLoader;

public:
    virtual ~GraphicsMan();

    bool IsInit();

    bool Init();

    void Purge();

    /// The platform's manager (this object).
    T *GetPlat()
    {
        return static_cast<T *>(this);
    }

    void BeginFrame(bool clear);

    void EndFrame();

    void SetCurrentCameraIndex(eCAMERAIDX i);

    void Clear(bool depthOnly);

    void SetDefaultState();

    void SetClearColor(float r, float g, float b, float a);

    void RenderMesh(MeshContext *pMeshCntxt);

    void RenderMeshList(unsigned int, MeshContext **);

protected:
    GraphicsMan(tGraphicsManParameters &params);
};

/**
  \brief Destroys the manager (members and bases: the effect loader shuts down).
*/
// 0x82F367D0: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline GraphicsMan<T>::~GraphicsMan()
{
}

/**
  \brief Starts a frame: the materials are dirtied, then the platform's manager begins the frame.
  \param clear  Whether to clear the targets.
*/
// 0x82BEE358: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::BeginFrame(bool clear)
{
    Dirty();
    GetPlat()->BeginFrame(clear);
}

/**
  \brief Ends the frame (the platform's manager).
*/
// 0x82BEE3B8: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::EndFrame()
{
    GetPlat()->EndFrame();
}

/**
  \brief Makes camera i current and points the global scope's matrices (GraphicsMan block: matVP,
         matV, matP, 4 rows each) at its transposed matrices.
  \param i  The camera.
*/
// 0x828F4AA0: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::SetCurrentCameraIndex(eCAMERAIDX i)
{
    ViewMan::SetCurrentCameraIndex(i);
    Dirty();
    GetGlobalScope().SetParamPointer("GraphicsMan", "matVP", &CurrentVPMatrix()->xAxis, 4);
    GetGlobalScope().SetParamPointer("GraphicsMan", "matV", &CurrentVMatrix()->xAxis, 4);
    GetGlobalScope().SetParamPointer("GraphicsMan", "matP", &CurrentPMatrix()->xAxis, 4);
}

/**
  \brief Clears the depth/stencil buffer, or all colour targets and the depth/stencil buffer, to
         the clear values.
  \param depthOnly  Whether to clear only the depth/stencil buffer.
*/
// 0x82EED158: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::Clear(bool depthOnly)
{
    if (depthOnly)
        renderengine::Device::Clear(mClearDepthStencilParams);
    else
        renderengine::Device::Clear(mClearColorParams, mClearDepthStencilParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
}

/**
  \brief Sets the default render states (the platform's manager).
*/
// 0x82BEE3C0: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::SetDefaultState()
{
    GetPlat()->SetDefaultState();
}

/**
  \brief Sets the colour Clear clears to.
  \param r  Red.
  \param g  Green.
  \param b  Blue.
  \param a  Alpha.
*/
// 0x82BF4C00: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::SetClearColor(float r, float g, float b, float a)
{
    mClearColorParams.SetColor(renderengine::RGBA32(r, g, b, a));
}

/**
  \brief Renders a mesh (the platform's manager).
  \param pMeshCntxt  The mesh and its state.
*/
// 0x82EED198: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::RenderMesh(MeshContext *pMeshCntxt)
{
    GetPlat()->RenderMesh(pMeshCntxt);
}

/**
  \brief Builds the manager from the asset system, the shader manager and the name of the texture
         that stands in for missing ones; it is initialized later (Init).
  \param params  The asset registry, loader and manager, the shader manager, the missing texture.
*/
// 0x82F39EC0: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline GraphicsMan<T>::GraphicsMan(tGraphicsManParameters &params)
    : EffectMan(params.shaderMan, params.assetRegistry, params.assetLoader, params.assetManager),
      TextureMan(params.assetRegistry, params.missingTextureName)
{
    mInitialized = false;
}

/**
  \brief Initializes the platform's manager, the cameras, the device, the effects (the game's
         effects added, all preloaded), the global scope's camera matrices, the font manager,
         simple draw and debug draw.
  \return What the platform's manager's Init returned.
*/
// 0x82C196C8: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline bool GraphicsMan<T>::Init()
{
    bool result = GetPlat()->Init();

    ViewMan::Init();
    DeviceMan::Init();
    EffectMan::Init();
    mEffectLoader.Init(this, &SingletonHolder<cGameShaderMan, DynamicMemorySingletonTypeTraits<cGameShaderMan> >::Instance());
    AddGameEffects(*this);
    ScopeMan::Init();

    cRECEffectResolver::ForceParamToBeAllocated("WorldViewProjection");
    GetGlobalScope().AddParam<rw::math::vpu::Vector4>("GraphicsMan", "matVP", CurrentVPMatrix(), 4, 0);
    GetGlobalScope().AddParam<rw::math::vpu::Vector4>("GraphicsMan", "matV", CurrentVMatrix(), 4, 0);
    GetGlobalScope().AddParam<rw::math::vpu::Vector4>("GraphicsMan", "matP", CurrentPMatrix(), 4, 0);

    mEffectLoader.PreLoadAllEffects();

    fontMan = &SingletonHolder<cFontManager, DynamicMemorySingletonTypeTraits<cFontManager> >::Instance();
    simpleDraw = &SingletonHolder<SimpleDraw, DynamicMemorySingletonTypeTraits<SimpleDraw> >::Instance();
    Debug::InitDebugDraw();

    mInitialized = true;
    return result;
}

/**
  \brief Destroys simple draw and the font manager, then purges the platform's manager.
*/
// 0x82C01C48: GraphicsMan<XBox2GraphicsMan>
template <typename T>
inline void GraphicsMan<T>::Purge()
{
    mInitialized = false;
    SingletonHolder<SimpleDraw, DynamicMemorySingletonTypeTraits<SimpleDraw> >::DestroyInstance();
    SingletonHolder<cFontManager, DynamicMemorySingletonTypeTraits<cFontManager> >::DestroyInstance();
    GetPlat()->Purge();
}

} // namespace Render
} // namespace Sk8

// The platform's manager derives from GraphicsMan, so it comes after it.
#include "xbox2graphicsman.h"

#endif // RENDER_GRAPHICSMAN_H
