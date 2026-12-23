// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Render::RenderMan: frame rendering in the scene and front-end render modes, lighting and shader parameters.
#include "renderman.h"

#include "framestats.h"
#include "gpuprofile.h"
#include "screenshot.h"
#include "worldshadowman.h"
#include "assets/gameassetmanager.h"
#include "audio/audiosystem.h"
#include "fe/fe.h"
#include "ICE/runtime/common/icemanager.h"
#include "juice/juicehookmanager.h"
#include "juice/juiceskatepresmanager.h"
#include "juice/skatejuiceextension.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "presentation/presentation.h"
#include "presentation/world/worldpresentity.h"
#include "recipes/schemamanager.h"
#include "render/rpostfx/rwgpfxrendertarget.h"
#include "render/skinning/skinning.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/statehelper.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/singletons/thexallocator.h"

#include <d3d9.h>
#include <string.h>
#include <xtl.h>
#if !defined(EA_PLATFORM_XENON)
#include "sk8pc/options.h"   // GetDebugOverlays (PC)
#endif

/// game types.
enum eShowLightingState
{
    kShowLightingState_Off = 0,
    kShowLightingState_LightMapOnly = 1,
    kShowLightingState_SpecularOnly = 2,
    kShowLightingState_DiffuseOnly = 3,
    kShowLightingState_AllLighting = 4,
    kShowLightingState_NUM = 5,
};

enum eShowMemStatsState
{
    kShowMemState_Off = 0,
    kShowMemState_MemAvail = 1,
    kShowMemState_MemAvailVerbose = 2,
    kShowMemState_Category = 3,
    kShowMemState_CategoryVerbose = 4,
    kShowMemState_SOAStatus = 5,
    kShowMemState_NUM = 6,
};

enum eShowShadowState
{
    kShowShadowState_Off = 0,
    kShowShadowState_LightDepth = 1,
    kShowShadowState_ShadowDepth = 2,
    kShowShadowState_NoVariance = 3,
    kShowShadowState_TestResult = 4,
    kShowShadowState_NUM = 5,
};

enum eShowTBNState
{
    kShowTBNState_Off = 0,
    kShowTBNState_Tangent = 1,
    kShowTBNState_Binormal = 2,
    kShowTBNState_Normal = 3,
    kShowTBNState_CalcNormal = 4,
    kShowTBNState_NUM = 5,
};

enum eShowTextureState
{
    kShowTextureState_Off = 0,
    kShowTextureState_Detail = 1,
    kShowTextureState_Diffuse = 2,
    kShowTextureState_Eccentricity = 3,
    kShowTextureState_Environment = 4,
    kShowTextureState_Normal = 5,
    kShowTextureState_SpecularMask = 6,
    kShowTextureState_NUM = 7,
};

namespace Sk8 {
namespace Render {

rw::IResourceAllocator *RecEffectsUserInit::mAllocator;
RenderMan *RenderMan::m_singleton;

} // namespace Render
} // namespace Sk8

static bool update_done;
namespace Sk8 {
namespace Render {

GraphicsMan<XBox2GraphicsMan> *GfxMan;

} // namespace Render
} // namespace Sk8

// Singletons RenderMan uses.
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > TheSchemaManager;
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > TheAudioSystem;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> > TheSkateJuiceExtension;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > TheJuiceHookManager;
typedef SingletonHolder<Juice::SkatePresManager::JuiceSkatePresManager, DynamicMemorySingletonTypeTraits<Juice::SkatePresManager::JuiceSkatePresManager> > TheJuiceSkatePresManager;
typedef SingletonHolder<Sk8::Debug::Graph, DynamicMemorySingletonTypeTraits<Sk8::Debug::Graph> > TheDebugGraph;

// File static of an earlier source of the render_lib unity build (renderview.cpp): in the unity translation unit
// this declaration refers to it.
extern cVarBoolRef kbRenderWireframe;

static cVarBoolRef kbEnableFishEye("Render_PostFx", "kbEnableFishEye", "Enable FishEye", true, NULL);
static cVarBoolRef kbEnableDof("Render_PostFx", "kbEnableDof", "Enable Motion Blur", true, NULL);
static cVarBoolRef kbDrawFPS("Render_Metrics", "kbDrawFPS", "Draw FPS", true, NULL);
static cVarBoolRef kbDrawDebugVisualFX("Render_PostFx", "kbDrawDebugVisualFX", "Show VisualFX State", false, NULL);
static cVarBoolRef kbDrawCSM("Render_CSM", "kbDrawCSM", "Show CSM ", false, NULL);
static cVarBoolRef kbEnableBloom("Render_PostFx", "kbEnableBloom", "Enable Bloom", true, NULL);
static cVarBoolRef kbEnableTint("Render_PostFx", "kbEnableTint", "Enable Color Tint", true, NULL);
static cVarBoolRef kbReloadShaders("Render", "kbReloadShaders", "Reload shaders", false, NULL);
static cVarBoolRef kbDoScreenShot("Render", "kbDoScreenShot", "Do Screen Shot", false, NULL);
static cVarBoolRef kbDrawCollisionData("Render_Debug", "kbDrawCollisionData", "Draw Collision Data", false, NULL);
static cVarBoolRef kbDrawDebugShadow("Render_Debug", "kbDrawDebugShadow", "Draw Debug Shadow", false, NULL);
static cVarBoolRef kbDoImageOperateTest("Render_Debug", "kbDoImageOperateTest", "Image operate test", false, NULL);
static cVarBoolRef kbWorldShadowTexture("Render_Debug", "kbWorldShadowTexture", "World Shadow Texture", false, NULL);
static cVarBoolRef kbShowLightmapLUTTexture("Render_Debug", "kbShowLightmapLUTTexture", "Light Map LUT Tetxure", false, NULL);
static cVarBoolRef kShowPauseManagerStates("Debug", "kShowPauseManagerStates", "Show Pause Manager States", false, NULL);
static cVarBoolRef kDisplayVersionNumber("Debug", "kDisplayVersionNumber", "Display Version Number", true, NULL);
static cVarIntRef kGPR_Main("Render_x360", "kGPR_Main", "GPR - Main", 105, 26, 112, NULL);
static cVarBoolRef kbRenderStats("Render_Metrics", "kbRenderStats", "Render Stats", true, NULL);

/// The zd build's debug overlays: always on the console; on PC off unless enabled (sk8pc::GetDebugOverlays:
/// video.ini debug_overlays, --debug-overlays, the settings menu).
static bool DebugOverlaysOn()
{
#if !defined(EA_PLATFORM_XENON)
    return sk8pc::GetDebugOverlays();
#else
    return true;
#endif
}

/// A debug menu switch the PC settings drive: the setting (video.ini, the settings menu's EFFECTS page) sets it when
/// off at start and whenever it changes; otherwise it keeps its own value (startup.ini, the debug menu).
#if !defined(EA_PLATFORM_XENON)
static bool PcSettingSwitch(cVarBoolRef &debugSwitch, bool setting, bool &seen)
{
    if (setting != seen)
    {
        seen = setting;
        debugSwitch.Set(setting);
    }
    return debugSwitch;
}
#endif

/// The debug menu's Enable Motion Blur (kbEnableDof); PC: video.ini motion_blur, MOTION BLUR.
static bool MotionBlurOn()
{
#if !defined(EA_PLATFORM_XENON)
    static bool sSetting = true;
    return PcSettingSwitch(kbEnableDof, sk8pc::GetOptions().motionBlur, sSetting);
#else
    return kbEnableDof;
#endif
}

/// The debug menu's Enable Color Tint (kbEnableTint: the district colour cube); PC: video.ini color_tint, COLOR TINT.
static bool ColorTintOn()
{
#if !defined(EA_PLATFORM_XENON)
    static bool sSetting = true;
    return PcSettingSwitch(kbEnableTint, sk8pc::GetOptions().colorTint, sSetting);
#else
    return kbEnableTint;
#endif
}
static cVarBoolRef kbShowRenderMetrics("Render_Metrics", "kbShowRenderMetrics", "Show Render Metrics", false, NULL);
static cVarEnumRef kShowMemStatsState("Memory", "kShowMemStatsState", "Show Memory Stats", 1, "Off,MemAvail,MemAvailVerbose,Category,CategoryVerbose,SOAStatus,", NULL);
static cVarBoolRef kUseCalcNormal("Render_Debug", "kUseCalcNormal", "Use Shader Calculated Normals", false, NULL);
static cVarEnumRef kShowTBNState("Render_Debug", "kShowTBNState", "Show TBN", 0, "Off,Tangent,Binormal,Normal,CalcNormal,", NULL);
static cVarEnumRef kShowTextureState("Render_Debug", "kShowTextureState", "Show Texture", 0, "Off,Detail,Diffuse,Eccentricity,Environment,Normal,SpecularMask,", NULL);
static cVarEnumRef kShowLightingState("Render_Debug", "kShowLightingState", "Show Lighting", 0, "Off,LightMapOnly,SpecularOnly,DiffuseOnly,AllLighting,", NULL);
static cVarEnumRef kShowShadowState("Render_Debug", "kShowShadowState", "Show Shadow", 0, "Off,LightDepth,ShadowDepth,NoVariance,TestResult,", NULL);
static cVarBoolRef kICEEditorAllowsDebugDraw("NIS", "kICEEditorAllowsDebugDraw", "ICE Allows Debug Draw", false, NULL);
static cVarBoolRef kICEEditorAllowsFEDraw("NIS", "kICEEditorAllowsFEDraw", "ICE Allows FE Draw", true, NULL);
static Util::PooledString szshader_debug0("shader_debug0");
static Util::PooledString szvLightDir("vLightDir");
static Util::PooledString szvViewDir("vViewDir");
static Util::PooledString szvViewPos("vViewPos");
static Util::PooledString szvCubeMapCentre("vCubeMapCentre");
namespace Sk8 {
namespace Render {

static cVarBoolRef kRenderShadows("Render_Settings", "kRenderShadows", "Render Shadows", true, NULL);
xcore::MemCategoryID ScopeUserInit::mMemCategory("Scope");

xcore::MemCategoryID RecEffectsUserInit::mMemCategory("RecEffects");

/**
  \brief The resource allocator of the rec effects (the RecEffects category's, fetched on first use).
  \return The allocator.
*/
// 0x82F0B900
rw::IResourceAllocator &RecEffectsUserInit::GetAllocator()
{
    if (mAllocator == NULL)
    {
        mAllocator = &TheXAllocator::Get().GetResourceAllocator(kMemCategory_RecEffects);
    }

    return *mAllocator;
}

/**
  \brief Creates the render manager (the singleton): the attribute collections, the image operate and world
         shadow managers, post FX, skinning, the render views on the game viewport camera, the shader constants
         it publishes in the global scope and the lightmap lookup texture.
*/
// 0x82F45DA0
RenderMan::RenderMan()
    : m_renderAttribs(0xD7EDBD362D7D2152ull /* "default" */, 0),
      m_fishEyeAttribs(0x087FA3A103AB3B04ull /* "fisheye" */, 0),
      m_characterprobe(0xFC732252DE3F8E82ull /* "characterprobe" */, 0),
      m_feprobe(0x90443E3BE2A7E4DBull /* "feprobe" */, 0),
      m_xgamesprobe(0x08673FA48BE00C18ull /* "xgamesprobe" */, 0),
      m_stdprobe(0x6C97A19E64EA14BBull /* name unknown */, 0),
      m_lightMapLUTAttrib(0x2256FA0A67857D00ull /* "lightmap_lut" */, 0),
      m_elapsedTime(0.0f),
      m_elapsedFrames(0),
      m_iFPS(0),
      m_bRenderingEnabled(true)
{
#line 242
    XCORE_ASSERT(!RenderMan::m_singleton);
    m_singleton = this;

    m_imageOperateMan = new (kMemCategory_Render, "ImageOperateMan", EA::Allocator::MEM_PERM) cImageOperateMan();
    m_worldshadowMan = new (kMemCategory_Render, "WorldShadowMan", EA::Allocator::MEM_PERM) cWorldShadowMan();
    m_worldshadowMan->Initialise();
    m_PostFX.Init();
    InitSkinningJob();
    renderengine::StateHelper::Initialize();

    m_curRenderMode = eRenderMode3DScene;
    m_SceneView.SetViewType(eSceneView);
    m_FESceneView.SetViewType(eFESceneView);
    m_TrickTutorialView.SetViewType(eTrickTutorialView);
    m_ShadowView.SetViewType(eShadowView);
    m_SceneView.SetViewCamera(&GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1));
    m_ShadowView.SetViewCamera(&GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1));
    m_FESceneView.SetViewCamera(&GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1));
    m_TrickTutorialView.SetViewCamera(&GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1));

    m_ShaderDebug0.SetX(0.0f);
    m_ShaderDebug0.SetY(0.0f);
    m_ShaderDebug0.SetZ(0.0f);
    m_ShaderDebug0.SetW(0.0f);

    GlobalScope &globalScope = GfxMan->GetGlobalScope();
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, szshader_debug0, &m_ShaderDebug0, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gVertexParam, szvLightDir, &m_RenderParams.vLightDir, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gVertexParam, szvViewDir, &m_RenderParams.vViewDir, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gVertexParam, szvViewPos, &m_RenderParams.vViewPos, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, szvLightDir, &m_RenderParams.vLightDir, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, szvViewDir, &m_RenderParams.vViewDir, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, szvViewPos, &m_RenderParams.vViewPos, 1, 0);

    // The cascaded shadow map matrices: three rows per cascade.
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_0_Mat_Row0", m_PostFX.Get_ShadowMap_CSM_MatRow0(0), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_0_Mat_Row1", m_PostFX.Get_ShadowMap_CSM_MatRow1(0), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_0_Mat_Row2", m_PostFX.Get_ShadowMap_CSM_MatRow2(0), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_1_Mat_Row0", m_PostFX.Get_ShadowMap_CSM_MatRow0(1), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_1_Mat_Row1", m_PostFX.Get_ShadowMap_CSM_MatRow1(1), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_1_Mat_Row2", m_PostFX.Get_ShadowMap_CSM_MatRow2(1), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_2_Mat_Row0", m_PostFX.Get_ShadowMap_CSM_MatRow0(2), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_2_Mat_Row1", m_PostFX.Get_ShadowMap_CSM_MatRow1(2), 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "CSM_2_Mat_Row2", m_PostFX.Get_ShadowMap_CSM_MatRow2(2), 1, 0);

    // The lighting parameters UpdateLighting fills in.
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "light_sun_intensities", &m_LightingParams.light_sun_intensities, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "light_sun_spec_intensities", &m_LightingParams.light_sun_spec_intensities, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "light_spec_powers", &m_LightingParams.light_spec_powers, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "light_shadow_intensities", &m_LightingParams.light_shadow_intensities, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "light_shadow_spec_intensities", &m_LightingParams.light_shadow_spec_intensities, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "key_light_direction", &m_LightingParams.key_light_direction, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "key_light_sun_color", &m_LightingParams.key_light_sun_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "key_light_sun_spec_color", &m_LightingParams.key_light_sun_spec_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "key_light_shadow_color", &m_LightingParams.key_light_shadow_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "key_light_shadow_spec_color", &m_LightingParams.key_light_shadow_spec_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "sec_light_direction", &m_LightingParams.sec_light_direction, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "sec_light_sun_color", &m_LightingParams.sec_light_sun_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "sec_light_sun_spec_color", &m_LightingParams.sec_light_sun_spec_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "sec_light_shadow_color", &m_LightingParams.sec_light_shadow_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "sec_light_shadow_spec_color", &m_LightingParams.sec_light_shadow_spec_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "fill_light_direction", &m_LightingParams.fill_light_direction, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "fill_light_sun_color", &m_LightingParams.fill_light_sun_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "fill_light_shadow_color", &m_LightingParams.fill_light_shadow_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "fill_light_spread", &m_LightingParams.fill_light_spread, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "rim_light_direction", &m_LightingParams.rim_light_direction, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "rim_light_sun_color", &m_LightingParams.rim_light_sun_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "rim_light_shadow_color", &m_LightingParams.rim_light_shadow_color, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "rim_light_spread", &m_LightingParams.rim_light_spread, 1, 0);

    // The characters' irradiance: 9 vectors of spherical harmonic coefficients.
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, "irradiance", m_LightingParams.charLightMan.GetIrradianceData(), 9, 0);

    CreateLightmapLUTTexture();
    GPUProfile::Initialize();
}

/**
  \brief Destroys the render manager: the image operate manager and the skinning job.
*/
// 0x82F3BCC8
RenderMan::~RenderMan()
{
    delete m_imageOperateMan;
    ShutdownSkinningJob();
    m_singleton = NULL;
}

/**
  \brief Debug view: draws the lightmap lookup texture on screen, a strip of it stretched over a 500 by 10
         pixel quad.
*/
// 0x82F292A8
void RenderMan::DEBUG_ShowLightmapLUT()
{
    static float right = 600.0f;
    static float left = 100.0f;
    static float top = 110.0f;
    static float bottom = 100.0f;

    // Every vertex samples the same texel row (v = 0.25).
    rw::math::vpu::Vector2 uv[4] =
    {
        rw::math::vpu::Vector2(0.0f, 0.25f),
        rw::math::vpu::Vector2(1.0f, 0.25f),
        rw::math::vpu::Vector2(1.0f, 0.25f),
        rw::math::vpu::Vector2(0.0f, 0.25f),
    };
    rw::math::vpu::Vector4 verts[4] =
    {
        rw::math::vpu::Vector4(left, bottom, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, bottom, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, top, 0.0f, 1.0f),
        rw::math::vpu::Vector4(left, top, 0.0f, 1.0f),
    };

    GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);
    SimpleDraw::Draw_QuadListTextured(4, verts, uv, m_pLightMapLUTTexture, xcore::tRGBA::kWhite);
}

/**
  \brief Rebuilds the lightmap lookup texture when the rendering attributes that define it changed. Each row
         ramps from the base colour (column 0) to the low colour (column lightmap_low_level), the med colour
         (column lightmaplut_med_level) and the top colour (last column).
*/
// 0x82EE7550
void RenderMan::Update_LightmapLUTTexture()
{
// A colour channel at t between two levels ((1 - t) * from + t * to), and an opaque
// A8R8G8B8 texel from three channels.
#define LUT_LERP(from, to) ((unsigned int)(t * (to) + (1.0f - t) * (from)))
#define LUT_ARGB(r, g, b) (0xFF000000 + ((r) << 16) + ((g) << 8) + (b))

    static int oldLevel_i = -1;
    static float oldLevel_r;
    static float oldLevel_g;
    static float oldLevel_b;

    int lowLevel = m_lightMapLUTAttrib.lightmap_low_level();
    int medLevel = m_lightMapLUTAttrib.lightmaplut_med_level();
    const float baseR = m_lightMapLUTAttrib.lightmaplut_colour_base().x * 255.0f;
    const float baseG = m_lightMapLUTAttrib.lightmaplut_colour_base().y * 255.0f;
    const float baseB = m_lightMapLUTAttrib.lightmaplut_colour_base().z * 255.0f;
    const float lowR = m_lightMapLUTAttrib.lightmaplut_colour_low().x * 255.0f;
    const float lowG = m_lightMapLUTAttrib.lightmaplut_colour_low().y * 255.0f;
    const float lowB = m_lightMapLUTAttrib.lightmaplut_colour_low().z * 255.0f;
    const float medR = m_lightMapLUTAttrib.lightmaplut_colour_med().x * 255.0f;
    const float medG = m_lightMapLUTAttrib.lightmaplut_colour_med().y * 255.0f;
    const float medB = m_lightMapLUTAttrib.lightmaplut_colour_med().z * 255.0f;
    const float topR = m_lightMapLUTAttrib.lightmaplut_colour_top().x * 255.0f;
    const float topG = m_lightMapLUTAttrib.lightmaplut_colour_top().y * 255.0f;
    const float topB = m_lightMapLUTAttrib.lightmaplut_colour_top().z * 255.0f;

    // Change detection: the two levels packed into one int, and the sum of the colours per channel.
    if (oldLevel_i != (medLevel << 16) + lowLevel
        || oldLevel_r != topR + medR + lowR + baseR
        || oldLevel_g != topG + medG + lowG + baseG
        || oldLevel_b != topB + medB + lowB + baseB)
    {
        oldLevel_i = (medLevel << 16) + lowLevel;
        oldLevel_r = topR + medR + lowR + baseR;
        oldLevel_g = topG + medG + lowG + baseG;
        oldLevel_b = topB + medB + lowB + baseB;

        renderengine::Texture::Locked texlock;
        m_pLightMapLUTTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, texlock);

        if (medLevel >= texlock.width)
        {
            medLevel = texlock.width - 1;
        }
        if (lowLevel > medLevel)
        {
            lowLevel = medLevel;
        }

        unsigned int *row = static_cast<unsigned int *>(texlock.pixelData);
        for (int y = 0; y < texlock.height; ++y)
        {
            int x = 0;

            for (; x < lowLevel; ++x)
            {
                const float t = (float)x / (float)lowLevel;
                row[x] = LUT_ARGB(LUT_LERP(baseR, lowR), LUT_LERP(baseG, lowG), LUT_LERP(baseB, lowB));
            }

            for (; x < medLevel; ++x)
            {
                const float t = (float)(x - lowLevel) / (float)(medLevel - lowLevel);
                row[x] = LUT_ARGB(LUT_LERP(lowR, medR), LUT_LERP(lowG, medG), LUT_LERP(lowB, medB));
            }

            for (; x < texlock.width; ++x)
            {
                const float t = (float)(x - medLevel) / (float)(texlock.width - medLevel - 1);
                row[x] = LUT_ARGB(LUT_LERP(medR, topR), LUT_LERP(medG, topG), LUT_LERP(medB, topB));
            }

            row += texlock.stride / sizeof(unsigned int);
        }

        m_pLightMapLUTTexture->Unlock(texlock);
    }
}
#undef LUT_LERP
#undef LUT_ARGB

/**
  \brief Creates the lightmap lookup texture (32 by 4, linear A8R8G8B8, one mip level) and fills it.
*/
// 0x82F0B9A0
void RenderMan::CreateLightmapLUTTexture()
{
    renderengine::Texture::Parameters texParams;
    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetFormat(renderengine::PIXELFORMAT_LIN_A8R8G8B8);
    texParams.SetWidth(32);
    texParams.SetHeight(4);
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);

    rw::ResourceDescriptor resDesc = renderengine::Texture::GetResourceDescriptor(texParams);
    rw::Resource resource;
    resource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(resDesc, NULL);
    m_pLightMapLUTTexture = renderengine::Texture::Initialize(resource, texParams);
    Update_LightmapLUTTexture();
}

/**
  \brief The render manager.
  \return The singleton (asserted to exist).
*/
// 0x82EE7D90
RenderMan *RenderMan::Get()
{
#line 521
    XCORE_ASSERT(RenderMan::m_singleton);
    return m_singleton;
}

/**
  \brief Fades the screen: draws the presentation's post front-end fade colour over the whole screen (alpha
         blended) when its alpha is above zero.
*/
// 0x82F294F0
void RenderMan::FinalQuadFade()
{
    const PostfxPresentation::PostFEPostFX_t &postFE = Presentation::Get()->GetPostfxPresentation().GetPostFEPostfx();

    if (postFE.screenFadeColour.GetW() > 0.0f)
    {
        xcore::tRGBA fadeColour;
        static_cast<rw::math::vpu::Vector4 &>(fadeColour) = rw::math::vpu::Vector4(postFE.screenFadeColour.X(), postFE.screenFadeColour.Y(), postFE.screenFadeColour.Z(), postFE.screenFadeColour.W());

        const float screenWidth = (float)GfxMan->GetScreenWidth();
        const float screenHeight = (float)GfxMan->GetScreenHeight();
        rw::math::vpu::Vector4 verts[4] =
        {
            rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f),
            rw::math::vpu::Vector4(screenWidth, 0.0f, 0.0f, 1.0f),
            rw::math::vpu::Vector4(screenWidth, screenHeight, 0.0f, 1.0f),
            rw::math::vpu::Vector4(0.0f, screenHeight, 0.0f, 1.0f),
        };
        xcore::tRGBA colours[4];
        colours[0] = fadeColour;
        colours[1] = fadeColour;
        colours[2] = fadeColour;
        colours[3] = fadeColour;

        cBlendStateHandle::AutoSetAndRestore blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
        GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);
        SimpleDraw::QuadListColoured(4, verts, colours).Draw();
    }
}

/**
  \brief Draws the debug statistics overlays the console variables select (memory, render metrics, version,
         frame rate, visual FX and shadow map state, pause manager, arena statistics), the debug graph and the
         active module's menu; hides the debug overlay while a full-screen statistics display is up.
*/
// 0x82F41B20
void RenderMan::RenderStats()
{
#line 565
    PROFILE_SCOPE(RenderStats);
    bool disableDebugOverlay = false;

    GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);
#if !defined(EA_PLATFORM_XENON)
    // PC, debug overlays off: no statistics, but the module's menu system still runs: it is real UI
    // (the "No storage device" choice at boot is a menusys menu, and it reads its input as it renders).
    if (!DebugOverlaysOn())
    {
        static_cast<GameModule *>(SK8App->GetActiveModule())->RenderMenuSys();
        return;
    }
#endif
    const float screenWidth = (float)GfxMan->GetScreenWidth();
    const float screenHeight = (float)GfxMan->GetScreenHeight();

    TheSchemaManager::Get().RenderStats();

    switch ((int)kShowMemStatsState)
    {
    case 1:
        DisplayMemAvail(screenWidth * 0.6f, screenHeight * 0.9f, false);
        break;
    case 2:
        DisplayMemAvail(screenWidth * 0.6f, screenHeight * 0.9f, true);
        break;
    case 3:
        DisplayCategoryStats(50.0f, 25.0f, false);
        disableDebugOverlay = true;
        break;
    case 4:
        DisplayCategoryStats(50.0f, 25.0f, true);
        disableDebugOverlay = true;
        break;
    case 5:
        DisplaySOAStatus(screenWidth * 0.1f, screenHeight * 0.1f, true);
        break;
    }

    if (kbShowRenderMetrics)
    {
        DisplayRenderMetrics(screenWidth * 0.6f, screenHeight * 0.7f, m_uiDrawMeshCallsMainWorld, m_uiDrawMeshCallsMainChar,
                             m_uiTrisMainWorld, m_uiTrisMainChar);
        disableDebugOverlay = true;
    }

    TheGameAssetManager::Get().RenderText();

    if (kDisplayVersionNumber)
    {
        static float fScaleW = 900.0f / 1280.0f;
        static float fScaleH = 28.0f / 720.0f;
        DisplayGameVersion(fScaleW * screenWidth, fScaleH * screenHeight, false, false);
    }

    if (kbDrawFPS)
    {
        static float fScaleW = 0.704f;
        static float fScaleH = 0.35f;
        DisplayFPS(fScaleW * screenWidth, fScaleH * screenHeight, m_iFPS);
    }

    if (kbDrawDebugVisualFX)
    {
        m_PostFX.DEBUG_Show_VisualFX_State();
    }
    if (kbDrawCSM)
    {
        m_PostFX.DEBUG_Show_CSM();
    }
    if (kShowPauseManagerStates)
    {
        ThePauseMan::Get().DebugRender();
    }

    if (Presentation::Get()->GetArenaStatsMan().DisplayEnabled())
    {
        disableDebugOverlay = true;
        Presentation::Get()->GetArenaStatsMan().Render(screenWidth * 0.1f, screenHeight * 0.1f);
    }

    // The debug overlay is switched only when the state changes, so that it can still be toggled otherwise.
    static bool sDisableDebugOverlay = disableDebugOverlay;
    if (disableDebugOverlay != sDisableDebugOverlay)
    {
        sDisableDebugOverlay = disableDebugOverlay;
        Presentation::Get()->GetDebugOverlayPresentation().SetEnabled(!disableDebugOverlay);
    }

    TheDebugGraph::Instance().Render();
    static_cast<GameModule *>(SK8App->GetActiveModule())->RenderMenuSys();
}

/**
  \brief Renders a frame: updates the camera and the lightmap lookup texture, renders in the current render
         mode (with the clear colour from the rendering attributes) and presents the back buffer.
  \param dT  The frame time in seconds.
*/
// 0x82F43FB0
#if !defined(EA_PLATFORM_XENON)
bool PcRenderSizeCheck(PostFX &postFX);   // pc_resize.cpp: a live render size change
#endif

void RenderMan::Render(float dT)
{
#line 686
    PROFILE_SCOPE(Render);
    SK8_PERF_MARK("render: size check, camera, LUT, begin frame");
#if !defined(EA_PLATFORM_XENON)
    PcRenderSizeCheck(m_PostFX);
#endif

    if (kbEnableTint)
    {
        m_PostFX.UpdateColourCubeBegin();
    }
    UpdateCamera();
    Update_LightmapLUTTexture();
    GPUProfile::FrameBegin();
    GfxMan->BeginFrame(false);
    GPUProfile::Start(GPUProfile::GPU_Total);
    GfxMan->SetDefaultState();

    const eRenderModeFlags renderMode = m_curRenderMode;
    const Attrib::Types::FloatColour col = m_renderAttribs.clearColor();
    GfxMan->SetClearColor(col.r, col.g, col.b, 0.0f);
    GfxMan->SetCurrentCameraIndex(CAMERAIDX_GAMEVIEWPORT1);
    Presentation::Get()->SyncLivingWorldAnim();

    if (renderMode == eRenderMode3DScene)
    {
        RenderModeScene(dT);
    }
    else if (renderMode == eRenderModeFullScreenFE)
    {
        RenderModeFE(dT);
    }

    renderengine::Device::GetD3DDevice()->SetShaderGPRAllocation(0, 0, 0);

    {
#line 733
        PROFILE_SCOPE(EndFrame);
        SK8_PERF_MARK("render: EndFrame");
        GPUProfile::Stop(GPUProfile::GPU_Total);
        GfxMan->EndFrame();
        GPUProfile::FrameEnd();
    }

    const bool doScreenShot = kbDoScreenShot;
    update_done = false;
    if (doScreenShot)
    {
        kbDoScreenShot.Set(false);
    }
}

// 0x82EE7DF8
bool RenderMan::IsRenderingEnabled()
{
    return m_bRenderingEnabled;
}

// 0x82EE7E08
void RenderMan::SetRenderingEnabled(bool bRenderingEnabled)
{
    m_bRenderingEnabled = bRenderingEnabled;
}

/**
  \brief Renders the 3D scene: culls and sorts the scene view, the cascaded shadow maps, the render instances
         and particles into the post FX target, the debug draws, post FX, the front end, the screen fade and the
         debug overlays. With rendering disabled only the front end and the overlays are drawn.
  \param dT  The frame time in seconds.
*/
// 0x82F42920
void RenderMan::RenderModeScene(float dT)
{
#line 764
    PROFILE_SCOPE(RenderModeScene);
    const bool renderingEnabled = m_bRenderingEnabled;

    if (!renderingEnabled)
    {
        GfxMan->Clear(false);
    }

    m_worldshadowMan->BeginFrame();

    if (kbReloadShaders)
    {
        GfxMan->ReloadAllEffects();
        cMaterialSystemScope::RebindAllScopes();
        kbReloadShaders.Set(false);
    }

    UpdateFPS(dT);

    {
#line 793
        PROFILE_SCOPE(SeceneViewSort_Cull);
        SK8_PERF_MARK("scene: cull + sort");
        m_SceneView.Cull();
        m_SceneView.Sort();
    }

    {
        PROFILE_SCOPE(ShadowViewCull);
    }

    m_worldshadowMan->EndFrame();

    if (kRenderShadows && renderingEnabled)
    {
#line 809
        PROFILE_SCOPE(ShadowPass);
        SK8_PERF_MARK("scene: shadow pass setup");
        m_PostFX.RenderShadows_CSM();
    }

    const unsigned int pixelGPRs = (int)kGPR_Main;
    renderengine::Device::GetD3DDevice()->SetShaderGPRAllocation(0, 128 - pixelGPRs, pixelGPRs);
    SK8_PERF_MARK("scene: render params, clear, PostFX begin");
    UpdateRenderParams(0.0f);
    StateShadow::FlushStates();
    GfxMan->SetDefaultState();

    if (kbRenderWireframe)
    {
        GfxMan->Clear(false);
    }
    else
    {
        GfxMan->Clear(true);
    }

    const bool doPostFX = kbEnablePostFX && renderingEnabled;
    if (doPostFX)
    {
#line 836
        PROFILE_SCOPE(PostFXBegin);
        m_PostFX.Begin();
    }

    if (renderingEnabled && kRenderSolidEnvironment)
    {
        SK8_PERF_MARK("scene: render instances");
        DrawRenderInstances();
        SK8_PERF_MARK("scene: particles");
        Presentation::Get()->GetParticlePresentation().Draw();
    }

    if (kbDrawCollisionData)
    {
        DrawCollisionMeshes();
    }

    SK8_PERF_MARK("scene: game asset manager, ICE, debug draw");
    if (renderingEnabled)
    {
        TheGameAssetManager::Get().Render();
    }

    if (TheICEManager.IsEditorOn())
    {
        TheICEManager.Render3D();
    }

    if (!doPostFX)
    {
        // Without post FX the debug draws go straight to the frame buffer here (DebugRender draws them after
        // post FX otherwise).
        if (TheICEManager.IsEditorOn())
        {
            if (kICEEditorAllowsDebugDraw)
            {
#line 874
                PROFILE_SCOPE(DebugDraw);
                Presentation::Get()->DebugDraw();
                m_sceneGraph.Draw();
            }
        }
        else
        {
#line 882
            PROFILE_SCOPE(DebugDraw);
            if (DebugOverlaysOn())
                Presentation::Get()->DebugDraw();
            m_sceneGraph.Draw();
        }
    }

    if (doPostFX)
    {
#line 893
        PROFILE_SCOPE(PostFXEnd);
        SK8_PERF_MARK("scene: PostFX End (MSAA resolves)");
        m_PostFX.End();
    }

    PostFX::ePostEffects activeEffects = PostFX::eNone;
    if (kbEnableFishEye)
    {
        activeEffects = PostFX::eFishEye;
    }
    if (MotionBlurOn())
    {
        activeEffects = (PostFX::ePostEffects)(activeEffects | PostFX::eDof);
    }
    if (kbEnableBloom)
    {
        activeEffects = (PostFX::ePostEffects)(activeEffects | PostFX::eBloom);
    }
    if (ColorTintOn())
    {
        activeEffects = (PostFX::ePostEffects)(activeEffects | PostFX::eTint);
    }

    GPUProfile::Start(GPUProfile::GPU_PostFX);
    {
#line 921
        PROFILE_SCOPE(PostFXApply);
        SK8_PERF_MARK("postfx: apply (parameters)");

        if (doPostFX)
        {
#line 924
            PROFILE_SCOPE(PostFX);
            m_PostFX.Apply(activeEffects);
            GfxMan->SetDefaultState();
        }
        else
        {
            m_PostFX.ApplyToneMap();
        }
    }
    GPUProfile::Stop(GPUProfile::GPU_PostFX);

    SK8_PERF_MARK("audio render, front end (Apt HUD)");
    TheAudioSystem::Get().Render();

    if (!TheICEManager.IsEditorOn())
    {
#line 943
        PROFILE_SCOPE(RenderFE);
        TheFrontEndManager::Instance().Render((int)(dT * 1000.0f));
    }

    SK8_PERF_MARK("fade, debug render");
    FinalQuadFade();
    DebugRender(dT, doPostFX);
}

/**
  \brief Draws the debug overlays: the screenshot the console variable asks for, the debug draws (when post FX
         ran, after it), the Juice displays, the presentation's state names, the debug textures and the render
         statistics. In the ICE editor: the front end (if allowed), the screen fade and the editor's 2D display.
  \param dT         The frame time in seconds.
  \param bDoPostfx  Whether post FX ran this frame.
*/
// 0x82F41FA8
void RenderMan::DebugRender(float dT, bool bDoPostfx)
{
#line 958
    PROFILE_SCOPE(DebugRender);

    if (kbDoScreenShot)
    {
        ScreenShot("skatescreenshot.jpg", "", ENUM_SCREENSHOT_LEVEL_FULLSCREEN);
    }

    if (TheICEManager.IsEditorOn())
    {
        if (kICEEditorAllowsFEDraw)
        {
            TheFrontEndManager::Instance().Render((int)(dT * 1000.0f));
        }

        FinalQuadFade();
        TheICEManager.Render2D();

        if (bDoPostfx && kICEEditorAllowsDebugDraw)
        {
            Presentation::Get()->DebugDraw();
            m_sceneGraph.Draw();

            if (kbRenderStats)
            {
                RenderStats();
            }
        }
    }
    else
    {
        if (bDoPostfx)
        {
#line 1007
            PROFILE_SCOPE(DebugDraw);
            if (DebugOverlaysOn())
                Presentation::Get()->DebugDraw();
            m_sceneGraph.Draw();
        }

        TheSkateJuiceExtension::Get().JuicePresentationUpdate();
        TheJuiceHookManager::Get().PresThreadTimeLogging(dT);
        if (DebugOverlaysOn())
        {
            TheSkateJuiceExtension::Get().DisplayJuiceSessionId();
            TheJuiceSkatePresManager::Get().GetJuiceDebugDraw()->Draw();
            Presentation::Get()->DisplayFEScreenNames();
            Presentation::Get()->DisplayBEStateNames();
            Presentation::Get()->DisplayNISState();
            Presentation::Get()->DisplayFECACAssetName();
        }

        if (kbDoImageOperateTest)
        {
            m_imageOperateMan->DoTest();
        }
        if (kbWorldShadowTexture)
        {
            m_worldshadowMan->RenderTexture();
        }
        if (kbShowLightmapLUTTexture)
        {
            DEBUG_ShowLightmapLUT();
        }

        if (kbRenderStats)
        {
            RenderStats();
        }
    }
}

/**
  \brief Renders the full-screen front end: the front-end and trick tutorial views, the create-a-character
         presentation, the front end itself (through post FX when it is on), particles, the screen fade and the
         debug overlays.
  \param dT  The frame time in seconds.
*/
// 0x82F42330
void RenderMan::RenderModeFE(float dT)
{
#line 1054
    PROFILE_SCOPE(RenderModeFE);

    m_worldshadowMan->BeginFrame();
    m_FESceneView.Cull();
    m_FESceneView.Sort();
    m_TrickTutorialView.Cull();
    m_TrickTutorialView.Sort();
    m_worldshadowMan->EndFrame();
    UpdateRenderParams(0.0f);
    Presentation::Get()->GetCacPresentation().Render();
    StateShadow::FlushStates();
    GfxMan->SetDefaultState();

    const bool doPostFX = kbEnablePostFX;
    if (doPostFX)
    {
        m_PostFX.Begin();
    }
    else
    {
        GfxMan->Clear(true);
    }

    m_PostFX.ApplyToneMap();
    TheFrontEndManager::Instance().Render((int)(dT * 1000.0f));
    GfxMan->SetCurrentCameraIndex(CAMERAIDX_GAMEVIEWPORT1);

    if (doPostFX)
    {
        m_PostFX.End();
#line 1103
        PROFILE_SCOPE(PostFX);
        m_PostFX.Apply(PostFX::eFE);
    }

    Presentation::Get()->GetParticlePresentation().Draw();
    FinalQuadFade();
    Presentation::Get()->GetCacPresentation().DebugRender();
    DebugRender(dT, kbEnablePostFX);
}

// 0x82EE7E18
SceneGraph &RenderMan::TemporaryGetSceneGraph()
{
    return m_sceneGraph;
}

/**
  \brief Sets the game viewport camera from the camera presentation: the view matrix (the inverse of the
         camera's matrix), the perspective projection and the frustum.
*/
// 0x82F29820
void RenderMan::UpdateCamera()
{
#line 1128
    PROFILE_FUNCTION();
    CameraPresentation &cameraPres = Presentation::Get()->GetCameraPresentation();
    ViewCamera &camera = GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1);

    const rw::math::vpu::Matrix44Affine viewMatInverse = rw::math::vpu::Inverse(cameraPres.GetMatrix());
    const rw::math::vpu::Matrix44 viewMatNotAffine(rw::math::vpu::Vector4(viewMatInverse.xAxis, 0.0f),
                                                   rw::math::vpu::Vector4(viewMatInverse.yAxis, 0.0f),
                                                   rw::math::vpu::Vector4(viewMatInverse.zAxis, 0.0f),
                                                   rw::math::vpu::Vector4(viewMatInverse.wAxis, 1.0f));
    camera.SetViewMatrix(viewMatNotAffine);
    camera.SetPerspectiveMatrixRadians(rw::math::fpu::DegToRad(cameraPres.GetFOVY()), cameraPres.GetNearPlane(),
                                       cameraPres.GetFarPlane());
    camera.ComputeFrustum(cameraPres.GetMatrix().wAxis);
}

/**
  \brief Updates the per-frame shader constants: the debug view selector (shader_debug0, from the console
         variables), the light direction (rendering attribute LightPosition, normalized), the view direction and
         position (from the camera presentation), then the lighting.
  \param fAlpha  Not used.
*/
// 0x82F1C6F0
void RenderMan::UpdateRenderParams(float fAlpha)
{
    // shader_debug0: x lighting view, y texture view, z TBN view, w shadow view (w first says whether the shader
    // computes the normals).
    if (kUseCalcNormal)
    {
        m_ShaderDebug0.SetW(1.0f);
    }
    else
    {
        m_ShaderDebug0.SetW(0.0f);
    }

    switch ((int)kShowTBNState)
    {
    case 1:
        m_ShaderDebug0.SetZ(2.0f);
        break;
    case 2:
        m_ShaderDebug0.SetZ(3.0f);
        break;
    case 3:
        m_ShaderDebug0.SetZ(1.0f);
        break;
    case 4:
        m_ShaderDebug0.SetZ(4.0f);
        break;
    default:
        m_ShaderDebug0.SetZ(0.0f);
        break;
    }

    switch ((int)kShowLightingState)
    {
    case 1:
        m_ShaderDebug0.SetX(1.0f);
        break;
    case 2:
        m_ShaderDebug0.SetX(2.0f);
        break;
    case 3:
        m_ShaderDebug0.SetX(3.0f);
        break;
    case 4:
        m_ShaderDebug0.SetX(4.0f);
        break;
    default:
        m_ShaderDebug0.SetX(0.0f);
        break;
    }

    switch ((int)kShowTextureState)
    {
    case 1:
        m_ShaderDebug0.SetY(1.0f);
        break;
    case 2:
        m_ShaderDebug0.SetY(2.0f);
        break;
    case 3:
        m_ShaderDebug0.SetY(3.0f);
        break;
    case 4:
        m_ShaderDebug0.SetY(4.0f);
        break;
    case 5:
        m_ShaderDebug0.SetY(5.0f);
        break;
    case 6:
        m_ShaderDebug0.SetY(6.0f);
        break;
    default:
        m_ShaderDebug0.SetY(0.0f);
        break;
    }

    switch ((int)kShowShadowState)
    {
    case 1:
        m_ShaderDebug0.SetW(1.0f);
        break;
    case 2:
        m_ShaderDebug0.SetW(2.0f);
        break;
    case 3:
        m_ShaderDebug0.SetW(3.0f);
        break;
    case 4:
        m_ShaderDebug0.SetW(4.0f);
        break;
    default:
        m_ShaderDebug0.SetW(0.0f);
        break;
    }

    const float lightX = RenderMan::Get()->m_renderAttribs.LightPosition(0);
    const float lightY = RenderMan::Get()->m_renderAttribs.LightPosition(1);
    const float lightZ = RenderMan::Get()->m_renderAttribs.LightPosition(2);
    m_RenderParams.vLightDir.SetX(lightX);
    m_RenderParams.vLightDir.SetY(lightY);
    m_RenderParams.vLightDir.SetZ(lightZ);
    m_RenderParams.vLightDir.SetW(0.0f);
    m_RenderParams.vLightDir = rw::math::vpu::Normalize(m_RenderParams.vLightDir);

    const rw::math::vpu::Matrix44Affine view = Presentation::Get()->GetCameraPresentation().GetMatrix();
    rw::math::vpu::Vector4 viewPos(view.wAxis);
    viewPos.SetW(0.0f);
    rw::math::vpu::Vector4 viewDir(rw::math::vpu::Normalize(view.zAxis));
    viewDir.SetW(0.0f);
    m_RenderParams.vViewDir = viewDir;
    m_RenderParams.vViewPos = viewPos;

    UpdateLighting();
}

/**
  \brief Counts frames: once more than a second has passed, the frame rate is the frame count over that time.
  \param dT  The frame time in seconds.
*/
// 0x82EE7E28
void RenderMan::UpdateFPS(float dT)
{
    m_elapsedTime += dT;
    ++m_elapsedFrames;

    if (m_elapsedTime > 1.0f)
    {
        m_iFPS = (int)((float)m_elapsedFrames / m_elapsedTime);
        m_elapsedTime = 0.0f;
        m_elapsedFrames = 0;
    }
}

/**
  \brief Updates the lighting parameters from the light probe of the current context (front end, X Games or
         the characters' probe): the characters' irradiance and, per directional light (key, secondary, fill,
         rim), its intensities, normalized direction (camera-relative lights rotated into the world, or the ICE
         light rig's modification applied) and colours; a disabled light gets zero intensities. The ICE light
         rig may then modify the intensities.
*/
// 0x82F0BAC0
void RenderMan::UpdateLighting()
{
    const rw::math::vpu::Matrix44Affine viewMatInverse = Presentation::Get()->GetCameraPresentation().GetMatrix();

    Attrib::Gen::light_probes *probe;
    if (m_curRenderMode == eRenderModeFullScreenFE)
    {
        probe = &m_feprobe;
    }
    else
    {
        Sk8::Audio::AudioSystem &audioSystem = TheAudioSystem::Get();
        probe = &m_xgamesprobe;
        if (!audioSystem.IsInXGames())
        {
            probe = &m_characterprobe;
        }
    }

    const cDirectionalLightData key_light = probe->key_light();
    const cDirectionalLightData sec_light = probe->sec_light();
    const cDirectionalLightData fill_light = probe->fill_light();
    const cDirectionalLightData rim_light = probe->rim_light();

    m_LightingParams.charLightMan.UpdateGlobalLighting(*probe);

    LightRigPresentation &lightRig = Presentation::Get()->GetLightRigPresentation();

    // The intensities hold one light per component: x key, y secondary, z fill, w rim.
    if (key_light.mEnable)
    {
        m_LightingParams.light_sun_intensities.SetX(key_light.mIntensity);
        m_LightingParams.light_sun_spec_intensities.SetX(key_light.mSpecIntensity);
        m_LightingParams.light_shadow_intensities.SetX(key_light.mShadowIntensity);
        m_LightingParams.light_shadow_spec_intensities.SetX(key_light.mShadowSpecIntensity);
        m_LightingParams.key_light_direction.SetX(key_light.mDirection_x);
        m_LightingParams.key_light_direction.SetY(key_light.mDirection_y);
        m_LightingParams.key_light_direction.SetZ(key_light.mDirection_z);
        m_LightingParams.key_light_direction.SetW(0.0f);
        m_LightingParams.key_light_direction = rw::math::vpu::Normalize(m_LightingParams.key_light_direction);
        m_LightingParams.key_light_sun_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(key_light.mColor);
        m_LightingParams.key_light_sun_spec_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(key_light.mSpecColor);
        m_LightingParams.key_light_shadow_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(key_light.mShadowColor);
        m_LightingParams.key_light_shadow_spec_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(key_light.mShadowSpecColor);

        if (key_light.mControl == kCameraRelative)
        {
            m_LightingParams.key_light_direction = m_LightingParams.key_light_direction * viewMatInverse;
        }
        else if (lightRig.IsICELightRig() == true)
        {
            lightRig.ApplyICEKeyLightMod(m_LightingParams.key_light_direction);
        }
    }
    else
    {
        m_LightingParams.light_sun_intensities.SetX(0.0f);
        m_LightingParams.light_sun_spec_intensities.SetX(0.0f);
        m_LightingParams.light_shadow_intensities.SetX(0.0f);
        m_LightingParams.light_shadow_spec_intensities.SetX(0.0f);
    }

    if (sec_light.mEnable)
    {
        m_LightingParams.light_sun_intensities.SetY(sec_light.mIntensity);
        m_LightingParams.light_sun_spec_intensities.SetY(sec_light.mSpecIntensity);
        m_LightingParams.light_shadow_intensities.SetY(sec_light.mShadowIntensity);
        m_LightingParams.light_shadow_spec_intensities.SetY(sec_light.mShadowSpecIntensity);
        m_LightingParams.sec_light_direction.SetX(sec_light.mDirection_x);
        m_LightingParams.sec_light_direction.SetY(sec_light.mDirection_y);
        m_LightingParams.sec_light_direction.SetZ(sec_light.mDirection_z);
        m_LightingParams.sec_light_direction.SetW(0.0f);
        m_LightingParams.sec_light_direction = rw::math::vpu::Normalize(m_LightingParams.sec_light_direction);
        m_LightingParams.sec_light_sun_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(sec_light.mColor);
        m_LightingParams.sec_light_sun_spec_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(sec_light.mSpecColor);
        m_LightingParams.sec_light_shadow_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(sec_light.mShadowColor);
        m_LightingParams.sec_light_shadow_spec_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(sec_light.mShadowSpecColor);

        if (sec_light.mControl == kCameraRelative)
        {
            m_LightingParams.sec_light_direction = m_LightingParams.sec_light_direction * viewMatInverse;
        }
        else if (lightRig.IsICELightRig() == true)
        {
            lightRig.ApplyICESecLightMod(m_LightingParams.sec_light_direction);
        }
    }
    else
    {
        m_LightingParams.light_sun_intensities.SetY(0.0f);
        m_LightingParams.light_sun_spec_intensities.SetY(0.0f);
        m_LightingParams.light_shadow_intensities.SetY(0.0f);
        m_LightingParams.light_shadow_spec_intensities.SetY(0.0f);
    }

    if (fill_light.mEnable)
    {
        m_LightingParams.light_sun_intensities.SetZ(fill_light.mIntensity);
        m_LightingParams.light_sun_spec_intensities.SetZ(fill_light.mSpecIntensity);
        m_LightingParams.light_shadow_intensities.SetZ(fill_light.mShadowIntensity);
        m_LightingParams.light_shadow_spec_intensities.SetZ(fill_light.mShadowSpecIntensity);
        m_LightingParams.fill_light_direction.SetX(fill_light.mDirection_x);
        m_LightingParams.fill_light_direction.SetY(fill_light.mDirection_y);
        m_LightingParams.fill_light_direction.SetZ(fill_light.mDirection_z);
        m_LightingParams.fill_light_direction.SetW(0.0f);
        m_LightingParams.fill_light_direction = rw::math::vpu::Normalize(m_LightingParams.fill_light_direction);
        m_LightingParams.fill_light_sun_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(fill_light.mColor);
        m_LightingParams.fill_light_shadow_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(fill_light.mShadowColor);

        if (fill_light.mControl == kCameraRelative)
        {
            m_LightingParams.fill_light_direction = m_LightingParams.fill_light_direction * viewMatInverse;
        }
        else if (lightRig.IsICELightRig() == true)
        {
            lightRig.ApplyICEFillLightMod(m_LightingParams.fill_light_direction);
        }
    }
    else
    {
        m_LightingParams.light_sun_intensities.SetZ(0.0f);
        m_LightingParams.light_sun_spec_intensities.SetZ(0.0f);
        m_LightingParams.light_shadow_intensities.SetZ(0.0f);
        m_LightingParams.light_shadow_spec_intensities.SetZ(0.0f);
    }

    if (rim_light.mEnable)
    {
        m_LightingParams.light_sun_intensities.SetW(rim_light.mIntensity);
        m_LightingParams.light_sun_spec_intensities.SetW(rim_light.mSpecIntensity);
        m_LightingParams.light_shadow_intensities.SetW(rim_light.mShadowIntensity);
        m_LightingParams.light_shadow_spec_intensities.SetW(rim_light.mShadowSpecIntensity);
        m_LightingParams.rim_light_direction.SetX(rim_light.mDirection_x);
        m_LightingParams.rim_light_direction.SetY(rim_light.mDirection_y);
        m_LightingParams.rim_light_direction.SetZ(rim_light.mDirection_z);
        m_LightingParams.rim_light_direction.SetW(0.0f);
        m_LightingParams.rim_light_direction = rw::math::vpu::Normalize(m_LightingParams.rim_light_direction);
        m_LightingParams.rim_light_sun_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(rim_light.mColor);
        m_LightingParams.rim_light_shadow_color = reinterpret_cast<const rw::math::vpu::Vector4 &>(rim_light.mShadowColor);

        // The spread is a divisor in the shader: keep it away from zero.
        m_LightingParams.rim_light_spread.SetX(rim_light.mLightSpread_x >= 0.001f ? rim_light.mLightSpread_x : 0.001f);
        m_LightingParams.rim_light_spread.SetY(rim_light.mLightSpread_y >= 0.001f ? rim_light.mLightSpread_y : 0.001f);
        m_LightingParams.rim_light_spread.SetZ(0.0f);
        m_LightingParams.rim_light_spread.SetW(0.0f);

        if (rim_light.mControl == kCameraRelative)
        {
            m_LightingParams.rim_light_direction = m_LightingParams.rim_light_direction * viewMatInverse;
        }
        else if (lightRig.IsICELightRig() == true)
        {
            lightRig.ApplyICERimLightMod(m_LightingParams.rim_light_direction);
        }
    }
    else
    {
        m_LightingParams.light_sun_intensities.SetW(0.0f);
        m_LightingParams.light_sun_spec_intensities.SetW(0.0f);
        m_LightingParams.light_shadow_intensities.SetW(0.0f);
        m_LightingParams.light_shadow_spec_intensities.SetW(0.0f);
    }

    if (lightRig.IsICELightRig() == true)
    {
        lightRig.ApplyICELightIntensitiesMod(m_LightingParams.light_sun_intensities, m_LightingParams.light_sun_spec_intensities,
                                             m_LightingParams.light_shadow_intensities, m_LightingParams.light_shadow_spec_intensities);
    }
}

/**
  \brief Draws the shadow casters into one cascade of the shadow map.
  \param Cascade  The cascade.
*/
// 0x82F35DF0
void RenderMan::DrawShadowCasterInstances(unsigned int Cascade)
{
    m_ShadowView.Render(Cascade);
    // Binary bug, kept: the shadow metrics are read from the scene view, not the shadow view.
    m_SceneView.GetCharMetrics(m_uiDrawMeshCallsShadow, m_uiTrisShadow);
}

/**
  \brief Draws the scene view's render instances and records its world and character metrics.
*/
// 0x82F29A20
void RenderMan::DrawRenderInstances()
{
#line 1491
    PROFILE_FUNCTION();
    RenderView &sceneView = GetRenderView(eSceneView);
    sceneView.Render();
    sceneView.GetWorldMetrics(m_uiDrawMeshCallsMainWorld, m_uiTrisMainWorld);
    sceneView.GetCharMetrics(m_uiDrawMeshCallsMainChar, m_uiTrisMainChar);
}

/**
  \brief Debug view: shows the collision volume of the simulation island nearest to the camera.
*/
// 0x82F0C958
void RenderMan::DrawCollisionMeshes()
{
    static float fRadius = 2.0f;
    Physics::Island &island = TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland();
    island.DisplayNearestVolumeToPosition(m_RenderParams.vViewPos, fRadius);
}

// 0x82EE7EA8
void RenderMan::AddTexture(assman::cAssetID assetID)
{
}

// 0x82EE7EB0
void RenderMan::RemTexture(assman::cAssetID assetID)
{
}

/**
  \brief A render view of the manager.
  \param rvType  Which view.
  \return        The view (the scene view for an unknown type).
*/
// 0x82EE7EB8
RenderView &RenderMan::GetRenderView(eRenderViewType rvType)
{
    if (rvType == eSceneView)
    {
        return m_SceneView;
    }
    else if (rvType == eShadowView)
    {
        return m_ShadowView;
    }
    else if (rvType == eFESceneView)
    {
        return m_FESceneView;
    }
    else if (rvType == eTrickTutorialView)
    {
        return m_TrickTutorialView;
    }

    return m_SceneView;
}

} // namespace Render
} // namespace Sk8
