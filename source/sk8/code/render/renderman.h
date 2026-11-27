// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::RenderMan: the game's render manager (scene, front-end and shadow views, lighting, post FX,
/// render modes) and the per-frame shader constants it keeps (RenderParams).

#ifndef RENDER_RENDERMAN_H
#define RENDER_RENDERMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "graphicsman.h"
#include "postprocessor.h"
#include "RenderView.h"
#include "scenegraph.h"
#include "xbox2graphicsman.h"
#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "attribsys/runtime/attribsys.h"
#include "be/be_unlockables.h"
#include "presentation/visualdirector/vddata.h"
#include "render/jpeg.h"
#include "render/lighting/lightman.h"
#include "render/renderreflecttypes.h"
#include "xcore/containers/xhash_map.h"
#include "assman/assetid.h"
#include "generated/attribsys/classes/light_probes.h"
#include "generated/attribsys/classes/rendering.h"
#include "rw/math/vpu/matrix44.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/StringPool.h"

namespace Sk8 {
namespace Render {

/// Lighting setup of the renderer: colours, directions, spreads and shadow colours of the key, secondary,
/// rim and fill lights, the sun, shadow and specular intensities and powers, and the environment and
/// character light managers.
struct LightingParams
{
    rw::math::vpu::Vector4 key_light_sun_color;
    rw::math::vpu::Vector4 key_light_sun_spec_color;
    rw::math::vpu::Vector4 key_light_direction;
    rw::math::vpu::Vector4 key_light_spec_direction;
    rw::math::vpu::Vector4 key_light_spread;
    rw::math::vpu::Vector4 key_light_shadow_color;
    rw::math::vpu::Vector4 key_light_shadow_spec_color;
    rw::math::vpu::Vector4 sec_light_sun_color;
    rw::math::vpu::Vector4 sec_light_sun_spec_color;
    rw::math::vpu::Vector4 sec_light_direction;
    rw::math::vpu::Vector4 sec_light_spec_direction;
    rw::math::vpu::Vector4 sec_light_spread;
    rw::math::vpu::Vector4 sec_light_shadow_color;
    rw::math::vpu::Vector4 sec_light_shadow_spec_color;
    rw::math::vpu::Vector4 rim_light_sun_color;
    rw::math::vpu::Vector4 rim_light_direction;
    rw::math::vpu::Vector4 rim_light_spread;
    rw::math::vpu::Vector4 rim_light_shadow_color;
    rw::math::vpu::Vector4 fill_light_sun_color;
    rw::math::vpu::Vector4 fill_light_shadow_color;
    rw::math::vpu::Vector4 fill_light_direction;
    rw::math::vpu::Vector4 fill_light_spread;
    rw::math::vpu::Vector4 light_sun_intensities;
    rw::math::vpu::Vector4 light_sun_spec_intensities;
    rw::math::vpu::Vector4 light_shadow_intensities;
    rw::math::vpu::Vector4 light_shadow_spec_intensities;
    rw::math::vpu::Vector4 light_spec_powers;
    cLightMan envLightMan;
    cLightMan charLightMan;
};

} // namespace Render
} // namespace Sk8

namespace Sk8 {
namespace Render {

class cImageOperateMan;
class cWorldShadowMan;

} // namespace Render
} // namespace Sk8

// Console variable that switches the post FX pass (each file including this header has its own copy and
// dynamic initializer: 0x841219A8 and 38 more).
static cVarBoolRef kbEnablePostFX("Render_PostFx", "kbEnablePostFX", "Enable PostFX", true, NULL);

namespace Sk8 {
namespace Render {

/// Per-frame shader constants: the shadow light's view-projection and direction, the view direction, position
/// and velocity, the cube map centre, and the two values the GPU skinning flag constant takes.
struct RenderParams
{
    rw::math::vpu::Matrix44 lightVP;
    rw::math::vpu::Vector4 vLightDir;
    rw::math::vpu::Vector4 vViewDir;
    rw::math::vpu::Vector4 vViewPos;
    rw::math::vpu::Vector4 vViewVel;
    rw::math::vpu::Vector4 vCubeMapCentre;
    rw::math::vpu::Vector4 fDoGPUSkinOff;
    rw::math::vpu::Vector4 fDoGPUSkinOn;

    // 0x82EF31E8
    RenderParams()
        : vLightDir(1.0f, 1.0f, 1.0f, 0.0f),
          vViewDir(0.0f, 0.0f, 1.0f, 0.0f),
          vViewPos(0.0f, 0.0f, 0.0f, 0.0f),
          vViewVel(0.0f, 0.0f, 0.0f, 0.0f),
          vCubeMapCentre(0.0f, 0.0f, 0.0f, 0.0f),
          fDoGPUSkinOff(0.0f, 0.0f, 0.0f, 0.0f),
          fDoGPUSkinOn(1.0f, 0.0f, 0.0f, 0.0f)
    {
    }
};

extern GraphicsMan<XBox2GraphicsMan> *GfxMan;

/// The game's render manager (singleton, Get()): owns the lighting parameters, post FX, the scene, front-end,
/// trick tutorial and shadow views and the scene graph, and renders a frame in the current render mode.
class RenderMan
{
public:
    cWorldShadowMan *m_worldshadowMan;
    Attrib::Gen::rendering m_renderAttribs;
    Attrib::Gen::rendering m_fishEyeAttribs;
    Attrib::Gen::light_probes m_characterprobe;
    Attrib::Gen::light_probes m_feprobe;
    Attrib::Gen::light_probes m_xgamesprobe;
    Attrib::Gen::light_probes m_stdprobe;
    Attrib::Gen::rendering m_lightMapLUTAttrib;
    rw::math::vpu::Vector4 m_ShaderDebug0;
private:
    renderengine::Texture *m_pPlaceholderTexture;
    renderengine::Texture *m_pLightMapLUTTexture;
    static RenderMan *m_singleton;
    cImageOperateMan *m_imageOperateMan;
    LightingParams m_LightingParams;
    PostFX m_PostFX;
    SceneRenderView m_SceneView;
    SceneRenderView m_FESceneView;
    SceneRenderView m_TrickTutorialView;
    ShadowView m_ShadowView;
    eRenderModeFlags m_curRenderMode;
    char m_pszCurrTechnique[64];
    SceneGraph m_sceneGraph;
    EA::Thread::Mutex m_RenderModeMutex;
    RenderParams m_RenderParams;
    float m_elapsedTime;
    int m_elapsedFrames;
    int m_iFPS;
    unsigned int m_uiDrawMeshCallsMainWorld;
    unsigned int m_uiDrawMeshCallsMainChar;
    unsigned int m_uiDrawMeshCallsShadow;
    unsigned int m_uiTrisMainWorld;
    unsigned int m_uiTrisMainChar;
    unsigned int m_uiTrisShadow;
    bool m_bRenderingEnabled;

public:
    /// The pooled "default" effect name (built on first use).
    // 0x82E12540
    static Util::PooledString GetDefaultEffectHash()
    {
        static Util::PooledString defaultHash("default");
        return defaultHash;
    }

    /// The pooled "ghost" effect name (built on first use).
    // 0x82E12618
    static Util::PooledString GetGhostEffectHash()
    {
        static Util::PooledString ghostHash("ghost");
        return ghostHash;
    }

    /// The pooled "onthetop" effect name (built on first use).
    // 0x82E126F0
    static Util::PooledString GetOnTheTopEffectHash()
    {
        static Util::PooledString onTopHash("onthetop");
        return onTopHash;
    }

    RenderMan();

    ~RenderMan();

    static RenderMan *Get();

    void Render(float dT);

    void RenderModeScene(float dT);

    void RenderModeFE(float dT);

    void AddTexture(assman::cAssetID assetID);

    void RemTexture(assman::cAssetID assetID);

    void DrawRenderInstances();

    void DrawShadowCasterInstances(unsigned int Cascade);

    float GetElapsedTime();

    void UpdateLighting();

    // 0x82DF0FB0
    LightingParams &GetLightingParams()
    {
        return m_LightingParams;
    }

    // 0x82DF0FC0
    RenderParams &GetRenderParams()
    {
        return m_RenderParams;
    }

    void UpdateRenderParams(float fAlpha);

    // 0x82DF0FD0
    cWorldShadowMan *GetWorldShadowMan()
    {
        return m_worldshadowMan;
    }

    eRenderModeFlags GetRenderMode();

    // 0x82E47C50
    void SetRenderMode(eRenderModeFlags newRenderMode)
    {
        m_curRenderMode = newRenderMode;
    }

    // 0x82CCF158
    cImageOperateMan *GetImageOperateMan()
    {
        return m_imageOperateMan;
    }

    RenderView &GetRenderView(eRenderViewType rvType);

    // 0x82BE9370
    PostFX &GetPostFX()
    {
        return m_PostFX;
    }

    SceneGraph &TemporaryGetSceneGraph();

    // 0x82E47C60
    renderengine::Texture *GetLightmapLUTTexture()
    {
        return m_pLightMapLUTTexture;
    }

    void DEBUG_ShowLightmapLUT();

    bool IsRenderingEnabled();

    void SetRenderingEnabled(bool bRenderingEnabled);

    /// Online games cull only objects smaller than 3 pixels in the game viewport (19 offline).
    // 0x82C1EFA0
    void SetEnterOnlineGame()
    {
        GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1).GetFrustum().SetMinPixelCullSize(3);
    }

    /// Back to the offline cull size: objects smaller than 19 pixels in the game viewport.
    // 0x82C1EFC0
    void SetLeaveOnlineGame()
    {
        GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1).GetFrustum().SetMinPixelCullSize(19);
    }

private:
    void FinalQuadFade();

    void RenderStats();

    void DebugRender(float dT, bool bDoPostfx);

    void UpdateCamera();

    void UpdateFPS(float dT);

    void DrawCollisionMeshes();

    void Update_LightmapLUTTexture();

    void CreateLightmapLUTTexture();
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_RENDERMAN_H
