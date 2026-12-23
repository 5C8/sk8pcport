// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::PostFX: the post-processing pass (depth of field and motion blur down-samples, bloom,
/// the visual FX and uber pixel programs, tone map, colour cube grading, front end brightness and the
/// visual FX animation states), and its shader parameter lists.

#include "postprocessor.h"

#include "gpuprofile.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "audio/audiosystem.h"
#include "presentation/postfx/postfxpresentation.h"
#include "presentation/presentation.h"
#include "presentation/skater/skaterpresentity.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "presentation/visualdirector/vdreader.h"
#include "receffects/stateman.h"
#include "render/font/font.h"
#include "render/rpostfx/rwgpfxhelper.h"
#include "render/rpostfx/rwgpfxrendertarget.h"
#if !defined(EA_PLATFORM_XENON)
#include <chrono>
#include <cmath>
#include "sk8pc/options.h"   // fx_reference_fps (PC)
#endif
// The post-FX programs: Xbox 360 microcode arrays; on PC the re-authored RWSH containers under the same
// symbol names (port/shaders/tools/build_shaders.py -> port/shaders/out/postfx, design 5.7).
#if defined(SK8_PC) && __has_include("postfx/uberpostfx_ps.h")
#include "postfx/uberpostfx_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/uberpostfx_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/visualfx_ps.h")
#include "postfx/visualfx_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/visualfx_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/dofdownsample_ps.h")
#include "postfx/dofdownsample_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/dofdownsample_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/motionblurdownsample_ps.h")
#include "postfx/motionblurdownsample_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/motionblurdownsample_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/motionblurdofdownsample_ps.h")
#include "postfx/motionblurdofdownsample_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/motionblurdofdownsample_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap4_minusthreshold_alphalum_ps.h")
#include "postfx/tap4_minusthreshold_alphalum_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/tap4_minusthreshold_alphalum_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap4_minusthreshold_ps.h")
#include "postfx/tap4_minusthreshold_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/tap4_minusthreshold_ps.h"
#endif
#include "renderengine/texture3d.h"
#include "renderengine/texturehelper.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"
#include "xcore/impl/fileloader.h"
#include "util/WorldPainter/layerman.h"

#include <math.h>
#include <string.h>
#include <xtl.h>

/// The game asset manager singleton (as the game's other units name it).
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
/// The file loader singleton.
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
/// The simulation singleton.
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;
/// The audio system singleton.
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > TheAudioSystem;

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace States {

cDepthStencilStateHandle *ZTestDisable_ZWriteDisable;
cBlendStateHandle *AlphaBlendDisabled_AlphaTestDisabled;
cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add;
cBlendStateHandle *AlphaBlendDisabled_AlphaTestEnabled;

} // namespace States

static cVarBoolRef kbToneMapEnable("Render_PostFx", "kbToneMapEnable", "Tone Map Enable", true, NULL);
static cVarBoolRef kbShowLuminanceTexture("Render_PostFx", "kbShowLuminanceTexture", "ShowLuminanceTexture", false, NULL);
static cVarBoolRef kbShowShadowTexture("Render_Debug", "kbShowShadowTexture", "ShowShadowTexture", false, NULL);

#if !defined(EA_PLATFORM_XENON)
// PC: the console steps some post-FX smoothing once per rendered frame at ~30 fps (the PB pulse's
// 0.033333335 is 1 / 30): the tone map exposure feedback, the district colour cube crossfade, the noise
// scroll and the PB pulse phase. At PC frame rates that runs several times faster, so each of those
// steps is scaled to "console frames" of real time: steps = frame time * fx_reference_fps (video.ini,
// default 30; 0 = one step per rendered frame as on the console). Updated once per PostFX::Apply.
static float s_pcFxSteps = 1.0f;
static double s_pcFxLastTime = -1.0;

static void PcFxUpdateSteps()
{
    const float ref = sk8pc::GetOptions().fxReferenceFps;
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    double dt = s_pcFxLastTime < 0.0 ? 1.0 / 30.0 : now - s_pcFxLastTime;
    s_pcFxLastTime = now;
    if (dt > 0.1)
        dt = 0.1;  // a hitch or a pause (loading, FE): at most 0.1 s of smoothing in one frame
    if (dt < 0.0)
        dt = 0.0;
    s_pcFxSteps = ref > 0.0f ? static_cast<float>(dt * ref) : 1.0f;
}

static float PcFxSteps()
{
    return s_pcFxSteps;
}
#endif

namespace Sk8 {
namespace Render {

/**
  \brief Creates the attribute instances of every post effect, visual FX animation and tone map
  collection, and gets the PostFX resource allocator.
*/
// 0x82F173E0
PostFX::PostFX()
: m_fishEyeAttribs(0x087FA3A103AB3B04ull /* "fisheye" */, 0),
  m_deckAOArtribs(0x031C083F119190B8ull /* "deck_ao" */, 0),
  m_MainAttribs(0x316A03931530B5E6ull /* "main" */, 0),
  m_NISAttribsFX_Control(0x2AD5DCE2E62FEA4Dull /* "fx_control" */, 0),
  m_NISAttribsNear(0x6BDC81C31D383E5Dull /* "nis" */, 0),
  m_FinalAttribs(0x67A15AAFD8FB0A04ull /* name unknown */, 0),
  m_NISAttribsFar(0x35DE5876464D2876ull /* "nisfar" */, 0),
  m_DebugAttribs(0x550740B00AA8D4ACull /* "debug" */, 0),
  m_SkateWatermarkAttribs(0x7084FD225E986209ull /* "skate" */, 0),
  m_CheatWatermarkAttribs(0xA85F48832811BF27ull /* "cheat" */, 0),
  m_ToneMap(0x8D222C04395B48CCull /* "tonemap" */, 0),
  m_ToneMap_XGames(0x5133EA95720CD990ull /* "tonemap_xgames" */, 0),
  m_materialModel(0xD7EDBD362D7D2152ull /* "default" */, 0),
  m_materialModel_char(0x4AA1F13C69033FF2ull /* "character" */, 0),
  m_bail_control(0x1E4B0313B0BC4703ull /* "bail_control" */, 0),
  m_bail_fall(0xF07F357D588F76BBull /* "bail_fall" */, 0),
  m_bail_pain(0xCD1DD4622188E044ull /* "bail_pain" */, 0),
  m_bail_impact(0xFA42055B9C46A01Eull /* "bail_impact" */, 0),
  m_bail_rest(0x627BCBDCA3F168C7ull /* "bail_rest" */, 0),
  m_pb_control(0x7C581EDAE70A9662ull /* "pb_control" */, 0),
  m_pb_intro(0x59E60EADA2584B34ull /* "pb_intro" */, 0),
  m_pb_sine(0x1DB9C52E72694769ull /* "pb_sine" */, 0),
  m_pb_acheived(0x7EC860FF67496023ull /* "pb_achieved" */, 0),
  m_challenge_completed_control(0xA275A9BDA2E25B85ull /* "challenge_completed_control" */, 0),
  m_challenge_completed(0xE8AA13C0991C6909ull /* "challenge_complete" */, 0),
  m_gameAttribs(0x55BF8D817FD20157ull /* "game" */, 0),
  m_outofboundsAttribs(0x5FBF9C564A1E7567ull /* "outofbounds" */, 0),
  m_personalbestAttribs(0xD2865143A1095837ull /* "personalbest" */, 0),
  m_debuganimAttribs(0x550740B00AA8D4ACull /* "debug" */, 0),
  m_replay_0(0xD594A8D0E7F089E4ull /* "replay_0" */, 0),
  m_replay_1(0x9F21390C51DAB30Cull /* "replay_1" */, 0),
  m_replay_2(0xD9E298B1BAB381BDull /* "replay_2" */, 0),
  m_replay_3(0xA15973DADD636CC5ull /* "replay_3" */, 0),
  m_replay_4(0x824210B0FC3F5983ull /* "replay_4" */, 0),
  m_replay_5(0xD69D099A997D90C0ull /* "replay_5" */, 0),
  m_replay_6(0xC67A7A7E47B5DC91ull /* "replay_6" */, 0),
  m_replay_7(0x4CD2AAB6776C211Aull /* "replay_7" */, 0),
  m_replay_8(0xF81FA5961BB2CDADull /* "replay_8" */, 0),
  m_replay_9(0x61E3F265746F2A15ull /* "replay_9" */, 0),
  m_replay_10(0xACF78D0A7A4B2C28ull /* "replay_10" */, 0),
  m_CSMAttribs(0xB9A92367E7AC68B9ull /* "cascade_shadowmap" */, 0),
  m_pWaterMarkEnabled(true)
{
    m_Allocator = &TheXAllocator::Get().GetResourceAllocator(kMemCategory_PostFX);
}

/**
  \brief Stops the colour cube blend, unloads the colour cubes and frees their resources.
*/
// 0x82F17EA8
PostFX::~PostFX()
{
    StopAllPostEffects();
    UnloadColourCubes();

    for (int i = 0; i < 2; ++i)
    {
        m_Allocator->Free(m_ColourCubeResource[i]);
    }
}

/**
  \brief Ends a running colour cube blend and stops the colour cube manager.
*/
// 0x82F18178
void PostFX::StopAllPostEffects()
{
    if (ColourCubeManager::s_texture != NULL)
        ColourCubeManager::BlendEnd();
    ColourCubeManager::Stop();
}

/**
  \brief Projects a world position to the screen through a camera.
  \param screenX   Out: the screen x in pixels.
  \param screenY   Out: the screen y in pixels.
  \param worldPos  The position.
  \param camid     The camera.
  \return          The projected depth (z of the view-projected position).
*/
// 0x82F08B58
float PostFX::CalculateScreenPos(float &screenX, float &screenY, rw::math::vpu::Vector4 worldPos, eCAMERAIDX camid)
{
    rw::math::vpu::Vector4 uvOffset = m_deviceRt->GetHalfPixelOffset();
    rw::math::vpu::Vector4 viewPos = worldPos * GfxMan->GetCamera(camid).GetViewProjectionMatrix();

    const float projX = (static_cast<float>(viewPos.GetX()) / static_cast<float>(viewPos.GetW()) + 1.0f) * 0.5f;
    const float projY = 1.0f - (static_cast<float>(viewPos.GetY()) / static_cast<float>(viewPos.GetW()) + 1.0f) * 0.5f;

    // The fish-eye warp of the visual FX program, applied to the position.
    screenX = static_cast<float>(uvOffset.GetX()) + projX - 0.5f;
    screenY = static_cast<float>(uvOffset.GetY()) + projY - 0.5f;
    screenX *= static_cast<float>(m_adjust_hv_ratio.GetX());
    screenY *= static_cast<float>(m_adjust_hv_ratio.GetY());

    float dist_sq = screenX * screenX + screenY * screenY;
    float warp = rw::math::vpu::Pow(dist_sq, m_warp_vignette_power.GetX());

    screenX += m_hv_warp_multiplier.GetX() * warp * screenX;
    screenY += m_hv_warp_multiplier.GetY() * warp * screenY;
    screenX = screenX * static_cast<float>(m_hv_upscaler.GetX()) + 0.5f;
    screenY = screenY * static_cast<float>(m_hv_upscaler.GetY()) + 0.5f;
    screenX -= (screenX - projX) * 2.0f;
    screenY -= (screenY - projY) * 2.0f;

    // The warped position is overwritten: the result is the plain projection (shipped behaviour).
    screenX = (float)GfxMan->GetScreenWidth() * projX;
    screenY = (float)GfxMan->GetScreenHeight() * projY;

    return static_cast<float>(viewPos.GetZ());
}

/**
  \brief Sets the parameter's program variable and the data it uploads.
  \param handle     The program variable.
  \param name       The variable's name.
  \param data       The values (Vector4s).
  \param numValues  How many Vector4s.
*/
// 0x82EE5D50
void PostFxParameter::SetParam(renderengine::ProgramVariableHandle handle, const char *name, void *data, int numValues)
{
    mHandle = handle;
    mName = name;
    mData = data;
    mNumValues = numValues;
}

/**
  \brief Uploads the parameter's values to its shader constants (nothing when the program does not
  have the variable).
*/
// 0x82F08FD0
void PostFxParameter::Apply()
{
    if (mHandle.m_numConstants != 0)
    {
        renderengine::FloatShaderStateIterator it;
        renderengine::Device::BeginShaderStates(mHandle, it);
        it.Write(static_cast<const rw::math::fpu::Vector4Template<float> *>(mData), mNumValues);
        renderengine::Device::EndShaderStates(it);
    }
}

/**
  \brief An empty parameter list.
*/
// 0x82F09040
PostFxParamList::PostFxParamList()
{
    m_ParamList.clear();
}

/**
  \brief Adds a parameter for a program variable.
  \param pProgram   The program.
  \param mName      The variable's name.
  \param mData      The values the parameter uploads.
  \param numValues  How many Vector4s.
*/
// 0x82F382C0
void PostFxParamList::AddParam(renderengine::ProgramBuffer *pProgram, const char *mName, void *mData, int numValues)
{
    renderengine::ProgramVariableHandle handle;
    PostFxParameter param;

    pProgram->GetVariableHandleByName(mName, handle);

    param.SetParam(handle, mName, mData, numValues);
    m_ParamList.push_back(param);
}

/**
  \brief Uploads every parameter of the list.
*/
// 0x82F09078
void PostFxParamList::Apply()
{
    const int numParams = (int)m_ParamList.size();

    for (int i = 0; i < numParams; ++i)
    {
        m_ParamList.at(i).Apply();
    }
}

/**
  \brief A value limited to [0, 1].
  \param in  The value.
  \return    in clamped to [0, 1].
*/
// 0x82EE5D70
static float Saturate(float in)
{
    if (in < 0.0f)
        return 0.0f;
    if (in > 1.0f)
        return 1.0f;
    return in;
}

/**
  \brief Fills the tiling rectangles of a 1280x720 render target for no, 2x and 4x multisampling
  (EDRAM holds one 1280x720 tile, two 640x720 tiles or three 1280x256 tiles).
  \param isWideScreen  Unused.
  \param rect1XMSAA    Out: the rectangles without multisampling.
  \param rect2XMSAA    Out: the rectangles with 2x multisampling.
  \param rect4XMSAA    Out: the rectangles with 4x multisampling.
*/
// 0x82EE5DA8
void PostFX::SetRects(bool isWideScreen, renderengine::postfx::RenderTargetRects *rect1XMSAA, renderengine::postfx::RenderTargetRects *rect2XMSAA, renderengine::postfx::RenderTargetRects *rect4XMSAA)
{
#if !defined(EA_PLATFORM_XENON)
    // PC: no EDRAM, no tiling (docs/design_render_pc.md 4.3): one rectangle of the whole render size for
    // every sample count, so RenderTarget's per-tile loop runs once and resolves the full surface.
    renderengine::postfx::RenderTargetRects *const rects[3] = {rect1XMSAA, rect2XMSAA, rect4XMSAA};
    for (int i = 0; i < 3; ++i)
    {
        rects[i]->mNumSamples = 1 << i;
        rects[i]->mNumRects = 1;
        rects[i]->mViewport_Width = m_screenWidth;
        rects[i]->mViewport_Height = m_screenHeight;
        rects[i]->mRects[0].x1 = 0;
        rects[i]->mRects[0].y1 = 0;
        rects[i]->mRects[0].x2 = m_screenWidth;
        rects[i]->mRects[0].y2 = m_screenHeight;
    }
    return;
#endif
    rect4XMSAA->mNumSamples = 4;
    rect4XMSAA->mViewport_Height = 256;
    rect4XMSAA->mRects[0].y2 = 256;
    rect4XMSAA->mRects[1].y1 = 256;
    rect4XMSAA->mNumRects = 3;
    rect4XMSAA->mViewport_Width = 1280;
    rect4XMSAA->mRects[0].x1 = 0;
    rect4XMSAA->mRects[0].x2 = 1280;
    rect4XMSAA->mRects[0].y1 = 0;
    rect4XMSAA->mRects[1].x1 = 0;
    rect4XMSAA->mRects[1].x2 = 1280;
    rect4XMSAA->mRects[1].y2 = 512;
    rect4XMSAA->mRects[2].x1 = 0;
    rect4XMSAA->mRects[2].x2 = 1280;
    rect4XMSAA->mRects[2].y1 = 512;
    rect4XMSAA->mRects[2].y2 = 720;
    rect2XMSAA->mViewport_Width = 640;
    rect2XMSAA->mRects[0].x2 = 640;
    rect2XMSAA->mRects[1].x1 = 640;
    rect2XMSAA->mViewport_Height = 736;
    rect2XMSAA->mNumSamples = 2;
    rect2XMSAA->mNumRects = 2;
    rect2XMSAA->mRects[0].x1 = 0;
    rect2XMSAA->mRects[0].y1 = 0;
    rect2XMSAA->mRects[0].y2 = 720;
    rect2XMSAA->mRects[1].x2 = 1280;
    rect2XMSAA->mRects[1].y1 = 0;
    rect2XMSAA->mRects[1].y2 = 720;
    rect1XMSAA->mViewport_Width = 1280;
    rect1XMSAA->mViewport_Height = 736;
    rect1XMSAA->mNumSamples = 1;
    rect1XMSAA->mNumRects = 1;
    rect1XMSAA->mRects[0].x1 = 0;
    rect1XMSAA->mRects[0].x2 = 1280;
    rect1XMSAA->mRects[0].y1 = 0;
    rect1XMSAA->mRects[0].y2 = 720;
}

/**
  \brief Creates the render targets: the main scene targets (with a depth/stencil texture), the
  quarter size bloom targets, the 1/16 size and 32x16 system memory luminance targets, the half
  size depth of field target and the device's own target.
*/
// 0x82F34D08
void PostFX::InitBuffers_Xbox360()
{
    {
        renderengine::postfx::RenderTarget::Parameters rtParams_Main;

        rtParams_Main.SetAllocator(m_Allocator);
        rtParams_Main.SetWidth(m_screenWidth);
        rtParams_Main.SetHeight(m_screenHeight);
        rtParams_Main.GetColorTargetParameters(0).SetMultisampleFormat(0);
        rtParams_Main.GetColorTargetParameters(0).SetBufferAddress(NULL);
        rtParams_Main.SetDepthStencilMode(renderengine::postfx::RenderTarget::eRenderTarget_CREATE);
        rtParams_Main.SetUseDepthStencilAsTexture(true);
        rtParams_Main.GetDepthStencilParameters().SetBufferFormat(renderengine::PIXELFORMAT_D24S8);
        rtParams_Main.GetDepthStencilParameters().SetTextureFormat(renderengine::PIXELFORMAT_D24S8);
        rtParams_Main.GetDepthStencilParameters().SetMultisampleFormat(0);
        rtParams_Main.GetDepthStencilParameters().SetBaseEDRAM(1024);
        SetRects(true, &rtParams_Main.m_Rect1XMSAA, &rtParams_Main.m_Rect2XMSAA, &rtParams_Main.m_Rect4XMSAA);

        m_mainRt = renderengine::postfx::RenderTarget::Initialize(rtParams_Main);
        rtParams_Main.SetDepthStencilMode(renderengine::postfx::RenderTarget::eRenderTarget_NONE);
        m_main2Rt = renderengine::postfx::RenderTarget::Initialize(rtParams_Main);
    }

    {
        renderengine::postfx::RenderTarget::Parameters bloom_RtParams;

        bloom_RtParams.SetAllocator(m_Allocator);
        bloom_RtParams.SetWidth(m_screenWidth / 4);
        bloom_RtParams.SetHeight(m_screenHeight / 4);
        bloom_RtParams.SetDepthStencilMode(renderengine::postfx::RenderTarget::eRenderTarget_NONE);
        bloom_RtParams.GetColorTargetParameters(0).SetBaseEDRAM(0);
        m_bloomRt = renderengine::postfx::RenderTarget::Initialize(bloom_RtParams);
        m_bloom2Rt = m_bloomRt;

        bloom_RtParams.SetWidth(m_screenWidth / 16);
        bloom_RtParams.SetHeight(m_screenHeight / 16);
        m_bloomRtLow = renderengine::postfx::RenderTarget::Initialize(bloom_RtParams);
        m_bloomRt2Low = m_bloomRtLow;

        // The luminance targets the CPU reads back.
        bloom_RtParams.SetWidth(32);
        bloom_RtParams.SetHeight(16);
        bloom_RtParams.GetColorTargetParameters(0).SetUseSystemMemory(true);
        for (int i = 0; i < 3; ++i)
        {
            m_bloomRtUberLow[i] = renderengine::postfx::RenderTarget::Initialize(bloom_RtParams);
        }
        m_iBloomRT_Render = 0;
        m_iBloomRT_Read = 0;
    }

    {
        renderengine::postfx::RenderTarget::Parameters DOF_RtParams;

        DOF_RtParams.SetAllocator(m_Allocator);
        DOF_RtParams.SetWidth(m_screenWidth / 2);
        DOF_RtParams.SetHeight(m_screenHeight / 2);
        DOF_RtParams.SetDepthStencilMode(renderengine::postfx::RenderTarget::eRenderTarget_NONE);
        DOF_RtParams.GetColorTargetParameters(0).SetBaseEDRAM(1024);
        DOF_RtParams.GetDepthStencilParameters().SetBaseEDRAM(1536);
        m_newDepthOfFieldRt = renderengine::postfx::RenderTarget::Initialize(DOF_RtParams);
        m_newDepthOfField2Rt = m_newDepthOfFieldRt;
    }

    {
        renderengine::postfx::RenderTarget::Parameters device_RtParams;

        device_RtParams.SetWidth(GfxMan->GetScreenWidth());
        device_RtParams.SetHeight(GfxMan->GetScreenHeight());
        device_RtParams.SetColorMode(renderengine::postfx::RenderTarget::eRenderTarget_USE_DEVICE);
        device_RtParams.SetDepthStencilMode(renderengine::postfx::RenderTarget::eRenderTarget_USE_DEVICE);
        device_RtParams.SetUseDepthStencilAsTexture(false);
        device_RtParams.GetColorTargetParameters(0).SetMultisampleFormat(0);
        device_RtParams.GetDepthStencilParameters().SetMultisampleFormat(0);
        m_deviceRt = renderengine::postfx::RenderTarget::Initialize(device_RtParams);
    }
}

/**
  \brief Creates the post effect helper, the render targets, the cascaded shadow maps, the post
  effect pixel programs and their parameter lists, the noise and black textures, the colour cube
  volume textures, and the sun's shadow matrix.
*/
// 0x82F3A5D8
void PostFX::Init()
{
#if defined(EA_PLATFORM_XENON)
    m_screenWidth = 1280;
    m_screenHeight = 720;
#else
    // PC: the render size is the device's back buffer (design 4.6; 1280x720 in stage 1).
    m_screenWidth = renderengine::Device::GetBackBuffer()->GetWidth();
    m_screenHeight = renderengine::Device::GetBackBuffer()->GetHeight();
#endif

    renderengine::postfx::PfxHelper::Parameters helperParams;
    helperParams.allocator = m_Allocator;

    rw::ResourceDescriptor resDesc;
    resDesc = renderengine::postfx::PfxHelper::GetResourceDescriptor(helperParams);
    renderengine::postfx::PfxHelper::Initialize(m_Allocator->Allocate(resDesc), helperParams);

    InitBuffers_Xbox360();
    Shadows_CSM_Init();

    m_BloomProgram = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap4_minusthreshold_PS, sizeof(tap4_minusthreshold_PS), m_Allocator);
    m_BloomParamList.AddParam(m_BloomProgram, "coefficients", m_bloomCoefficient, 1);
    m_BloomParamList.AddParam(m_BloomProgram, "luminance", m_bloomLuminance, 1);
    m_BloomParamList.AddParam(m_BloomProgram, "sampleOffsets", m_blur4SampleOffsets, 4);

    m_BloomProgram_Alpha = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap4_minusthreshold_alphalum_PS, sizeof(tap4_minusthreshold_alphalum_PS), m_Allocator);
    m_BloomAlphaParamList.AddParam(m_BloomProgram_Alpha, "coefficients", m_bloomCoefficient, 1);
    m_BloomAlphaParamList.AddParam(m_BloomProgram_Alpha, "luminance", m_bloomLuminance, 1);
    m_BloomAlphaParamList.AddParam(m_BloomProgram_Alpha, "sampleOffsets", m_blur4SampleOffsets, 4);

    m_DOFDownsample = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)dofdownsample_PS, sizeof(dofdownsample_PS), m_Allocator);
    m_DOFParamList.AddParam(m_DOFDownsample, "g_focalConstantsNear", m_focalConstantsNear, 1);
    m_DOFParamList.AddParam(m_DOFDownsample, "g_focalConstantsFar", m_focalConstantsFar, 1);
    m_DOFParamList.AddParam(m_DOFDownsample, "g_DOFCameraInfoX", &m_DOFCameraInfoX, 1);
    m_DOFParamList.AddParam(m_DOFDownsample, "g_DOFCameraInfoY", &m_DOFCameraInfoY, 1);

    m_MotionBlurDownsample = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)motionblurdownsample_PS, sizeof(motionblurdownsample_PS), m_Allocator);
    m_MotionBlurParamList.AddParam(m_MotionBlurDownsample, "g_focalConstantsNear", m_focalConstantsNear, 1);
    m_MotionBlurParamList.AddParam(m_MotionBlurDownsample, "g_focalConstantsFar", m_focalConstantsFar, 1);
    m_MotionBlurParamList.AddParam(m_MotionBlurDownsample, "g_DOFCameraInfoX", &m_DOFCameraInfoX, 1);
    m_MotionBlurParamList.AddParam(m_MotionBlurDownsample, "g_DOFCameraInfoY", &m_DOFCameraInfoY, 1);

    m_MotionBlurDOFDownsample = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)motionblurdofdownsample_PS, sizeof(motionblurdofdownsample_PS), m_Allocator);
    m_MotionBlurDOFParamList.AddParam(m_MotionBlurDOFDownsample, "g_focalConstantsNear", m_focalConstantsNear, 1);
    m_MotionBlurDOFParamList.AddParam(m_MotionBlurDOFDownsample, "g_focalConstantsFar", m_focalConstantsFar, 1);
    m_MotionBlurDOFParamList.AddParam(m_MotionBlurDOFDownsample, "g_DOFCameraInfoX", &m_DOFCameraInfoX, 1);
    m_MotionBlurDOFParamList.AddParam(m_MotionBlurDOFDownsample, "g_DOFCameraInfoY", &m_DOFCameraInfoY, 1);

    m_visualFXProgram = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)visualFX_PS, sizeof(visualFX_PS), m_Allocator);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_focalConstantsNear", m_focalConstantsNear, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_focalConstantsFar", m_focalConstantsFar, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_DOFCameraInfoX", &m_DOFCameraInfoX, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_DOFCameraInfoY", &m_DOFCameraInfoY, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_bDOFLerpScale", &m_lerpScale, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_adjust_hv_ratio", &m_adjust_hv_ratio, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_warp_vignette_power", &m_warp_vignette_power, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_warp_multiplier", &m_warp_multiplier, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_hv_upscaler", &m_hv_upscaler, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_vignette_multiplier", &m_vignette_multiplier, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_hv_warp_multiplier", &m_hv_warp_multiplier, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_bBloom", &m_Bloom, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_NISNear_Dist", &m_NISNearDist, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_NISFar_Dist", &m_NISFarDist, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Saturate_Colour_A", &m_saturate_Colour_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_PostBrightness_A", &m_postbrightness_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_PostModulate_A", &m_postmodulate_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_PostQuantise_A", &m_postquantise_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Saturate_Intensity_A", &m_saturate_Intensity_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FxMatrixR_A", &m_FXMatrixR_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FxMatrixG_A", &m_FXMatrixG_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FxMatrixB_A", &m_FXMatrixB_A, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Saturate_Colour_B", &m_saturate_Colour_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_PostBrightness_B", &m_postbrightness_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_PostModulate_B", &m_postmodulate_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_PostQuantise_B", &m_postquantise_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Saturate_Intensity_B", &m_saturate_Intensity_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FxMatrixR_B", &m_FXMatrixR_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FxMatrixG_B", &m_FXMatrixG_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FxMatrixB_B", &m_FXMatrixB_B, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_GrungeVignette_Radius_Feather", &m_grunge_vignette, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_GrungeVignette_Center", &m_grunge_vignette_center, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Quantise_Radius_Feather", &m_quantise_vignette, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FinalMatrixR", &m_FXFinalMatrixR, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FinalMatrixG", &m_FXFinalMatrixG, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FinalMatrixB", &m_FXFinalMatrixB, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_StencilLerpMod", &m_stencillerpmod, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_MotionBlurMatrix_row1", &m_MotionBlurMatrix_row1, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_MotionBlurMatrix_row2", &m_MotionBlurMatrix_row2, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_MotionBlurMatrix_row3", &m_MotionBlurMatrix_row3, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_MotionBlur_Intensity", &m_MotionBlurIntensity, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_bDOF", &m_DOF, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Deck_Matrix_row1", &m_DeckMatrix_row1, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Deck_Matrix_row2", &m_DeckMatrix_row2, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_Deck_Matrix_row3", &m_DeckMatrix_row3, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "g_FOV", &m_FOV, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "DeckAO_XLen", &m_DeckAO_XLen, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "DeckAO_ZLen", &m_DeckAO_ZLen, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "DeckAO_Radius", &m_DeckAO_Radius, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "DeckAO_HeightFallOff", &m_DeckAO_HeightFallOff, 1);
    m_visualFXParamList.AddParam(m_visualFXProgram, "DeckAO_Colour", &m_DeckAO_Colour, 1);

    m_uberProgram = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)uberPostFX_PS, sizeof(uberPostFX_PS), m_Allocator);
    m_UberParamList.AddParam(m_uberProgram, "g_vPixelSizeLow", &m_pixelSizeLow, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_vPixelSizeHigh", &m_pixelSizeHigh, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_focalConstantsNear", m_focalConstantsNear, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_focalConstantsFar", m_focalConstantsFar, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_DOFCameraInfoX", &m_DOFCameraInfoX, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_DOFCameraInfoY", &m_DOFCameraInfoY, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_bDOFLerpScale", &m_lerpScale, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_adjust_hv_ratio", &m_adjust_hv_ratio, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_warp_vignette_power", &m_warp_vignette_power, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_warp_multiplier", &m_warp_multiplier, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_hv_upscaler", &m_hv_upscaler, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_vignette_multiplier", &m_vignette_multiplier, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_hv_warp_multiplier", &m_hv_warp_multiplier, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_bDOF", &m_DOF, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_bBloom", &m_Bloom, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_bTint", &m_Tint, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_bShowStencil", &m_ShowStencil, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_EnableNISEffects", &m_enableNISEffects, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_NoiseOffset1", &m_NoiseOffset1, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_NoiseModulate1", &m_NoiseModulate1, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_NoiseBrightness1", &m_NoiseBrightness1, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_NoiseScale1", &m_NoiseScale1, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_NoiseDotP1", &m_NoiseDotP1, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_NISNear_Dist", &m_NISNearDist, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_NISFar_Dist", &m_NISFarDist, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_Saturate_Colour_A", &m_saturate_Colour_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_PostBrightness_A", &m_postbrightness_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_PostModulate_A", &m_postmodulate_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_PostQuantise_A", &m_postquantise_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_Saturate_Intensity_A", &m_saturate_Intensity_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FxMatrixR_A", &m_FXMatrixR_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FxMatrixG_A", &m_FXMatrixG_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FxMatrixB_A", &m_FXMatrixB_A, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_Saturate_Colour_B", &m_saturate_Colour_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_PostBrightness_B", &m_postbrightness_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_PostModulate_B", &m_postmodulate_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_PostQuantise_B", &m_postquantise_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_Saturate_Intensity_B", &m_saturate_Intensity_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FxMatrixR_B", &m_FXMatrixR_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FxMatrixG_B", &m_FXMatrixG_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FxMatrixB_B", &m_FXMatrixB_B, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_GrungeVignette_Radius_Feather", &m_grunge_vignette, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_GrungeVignette_Center", &m_grunge_vignette_center, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_Quantise_Radius_Feather", &m_quantise_vignette, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FinalMatrixR", &m_FXFinalMatrixR, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FinalMatrixG", &m_FXFinalMatrixG, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_FinalMatrixB", &m_FXFinalMatrixB, 1);
    m_UberParamList.AddParam(m_uberProgram, "g_StencilLerpMod", &m_stencillerpmod, 1);

    m_pTexWaterMark = NULL;
    m_pTexCheat = NULL;
    m_pTexGrunge = NULL;
    m_FromFE_Brightness = 0.0f;
    m_FromFE_Contrast = 0.0f;
    m_MovieWidth = 640;
    m_MovieHeight = 360;

    CreateNoiseTexture_ARGB32();
    CreateBlacktexture_ARGB32();
    m_NoiseOffset1 = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    // The 32x32x32 colour cube volume textures, cleared.
    renderengine::Texture3D::Parameters texParams;
    texParams.width = 32;
    texParams.height = 32;
    texParams.depth = 32;
    texParams.mipLevels = 1;
    texParams.format = renderengine::PIXELFORMAT_A8R8G8B8;
    resDesc = renderengine::Texture3D::GetResourceDescriptor(texParams);

    // Binary bug, kept: the loop runs over the three volume textures but m_ColourCubeResource has
    // two elements, so the third resource is written over m_uiCur3dTexture .. m_eColourCubeState
    // (all set again below).
    for (int i = 0; i < 3; ++i)
    {
        renderengine::Texture::Locked textureLock;

        m_ColourCubeResource[i] = m_Allocator->Allocate(resDesc);
        m_p3DTexture[i] = renderengine::Texture3D::Initialize(m_ColourCubeResource[i], texParams);
        m_p3DTexture[i]->Lock(renderengine::Texture::LOCK_WRITE, 0, textureLock);
        memset(textureLock.pixelData, 0, 32 * 32 * 32 * 4);
        m_p3DTexture[i]->Unlock(textureLock);
    }

    m_uiCur3dTexture = 0;
    m_iCubeDistrictCurrent = -1;
    m_iCubeDistrictTarget = -1;
    m_fColourCubeBlend = 0.0f;
    m_eColourCubeState = E_COLOURCUBE_WAITING;
    LoadColourCubes();
    ColourCubeManager::Start();
    SetColorCubeSamplerState();

    // The sun's view basis: the rows of the shadow matrix are its right, up and direction axes.
    m_SunDir = rw::math::vpu::Vector3(-0.79771f, -0.443888f, -0.408195f);
    m_SunDir = rw::math::vpu::Normalize(m_SunDir);

    rw::math::vpu::Vector3 SunUp(0.0f, 1.0f, 0.0f);
    m_ShadowMatrix.SetW(rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));

    rw::math::vpu::Vector3 SunRight = rw::math::vpu::Cross(m_SunDir, SunUp);
    SunUp = rw::math::vpu::Cross(m_SunDir, SunRight);

    m_ShadowMatrix.SetX(rw::math::vpu::Vector4(SunRight.GetX(), SunUp.GetX(), m_SunDir.GetX(), 0.0f));
    m_ShadowMatrix.SetY(rw::math::vpu::Vector4(SunRight.GetY(), SunUp.GetY(), m_SunDir.GetY(), 0.0f));
    m_ShadowMatrix.SetZ(rw::math::vpu::Vector4(SunRight.GetZ(), SunUp.GetZ(), m_SunDir.GetZ(), 0.0f));
}


/**
  \brief Gets the watermark, grunge and cheat icon textures from the asset registry.
*/
// 0x82F09150
void PostFX::SetTexturePointers()
{
    tGameTextureAsset *pTexAssetWaterMark = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assman::cAssetID("logo_watermark.Texture"));
#line 833
    XCORE_ASSERT(pTexAssetWaterMark);

    tGameTextureAsset *pTexAssetGrunge = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assman::cAssetID("CoreX_Grunge.Texture"));
    XCORE_ASSERT(pTexAssetGrunge);

    tGameTextureAsset *pTexAssetCheat = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assman::cAssetID("cheat_icon50.Texture"));
    XCORE_ASSERT(pTexAssetCheat);

    if (pTexAssetWaterMark != NULL)
        m_pTexWaterMark = pTexAssetWaterMark->mTexture;
    if (pTexAssetGrunge != NULL)
        m_pTexGrunge = pTexAssetGrunge->mTexture;
    if (pTexAssetCheat != NULL)
        m_pTexCheat = pTexAssetCheat->mTexture;
}

/**
  \brief Creates the 64x64 DXT1 noise texture (every 4x4 block white/black with random indices)
  and its linearly filtered sampler state.
*/
// 0x82F09330
void PostFX::CreateNoiseTexture_DXT1()
{
    renderengine::Texture::Parameters texParams;

    m_NoiseTexWidth = 64;
    m_NoiseTexHeight = 64;
    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetFlags(0);
    texParams.SetWidth(64);
    texParams.SetHeight(64);
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);
    texParams.SetFormat(renderengine::PIXELFORMAT_DXT1);

    rw::ResourceDescriptor resDesc = renderengine::Texture::GetResourceDescriptor(texParams);
    rw::Resource resource;
    resource = m_Allocator->Allocate(resDesc);
    m_pNoiseTexture = renderengine::Texture::Initialize(resource, texParams);

    renderengine::Texture::Locked texlock;
    m_pNoiseTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, texlock);

    unsigned int *pRow = static_cast<unsigned int *>(texlock.pixelData);
    for (int y = 0; y < texlock.height; y += 4)
    {
        unsigned short *pBlock = reinterpret_cast<unsigned short *>(pRow);
        for (int x = 0; x < texlock.width; x += 4)
        {
            // DXT1 block: colour 0 white, colour 1 black, random 2-bit indices.
            *pBlock++ = 0xFFFF;
            *pBlock++ = 0;
            *pBlock++ = (unsigned short)rw::math::Random();
            *pBlock++ = (unsigned short)rw::math::Random();
        }
        pRow += texlock.stride / 2;
    }

    m_pNoiseTexture->Unlock(texlock);

    renderengine::SamplerState::Parameters ssParams;
    ssParams.SetMagFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    ssParams.SetMinFilter(renderengine::SamplerState::FILTERMODE_LINEAR);

    rw::ResourceDescriptor resDescSamp = renderengine::SamplerState::GetResourceDescriptor(ssParams);
    rw::Resource resourcesamp;
    resourcesamp = m_Allocator->Allocate(resDescSamp);
    m_pNoiseSamplerState = renderengine::SamplerState::Initialize(resourcesamp, ssParams);
}

/**
  \brief Creates the 64x64 A8R8G8B8 noise texture (random pixels) and its linearly filtered
  sampler state.
*/
// 0x82F095E8
void PostFX::CreateNoiseTexture_ARGB32()
{
    renderengine::Texture::Parameters texParams;

    m_NoiseTexWidth = 64;
    m_NoiseTexHeight = 64;
    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetFlags(0);
    texParams.SetWidth(64);
    texParams.SetHeight(64);
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);
    texParams.SetFormat(renderengine::PIXELFORMAT_A8R8G8B8);

    rw::ResourceDescriptor resDesc = renderengine::Texture::GetResourceDescriptor(texParams);
    rw::Resource resource;
    resource = m_Allocator->Allocate(resDesc);
    m_pNoiseTexture = renderengine::Texture::Initialize(resource, texParams);

    renderengine::Texture::Locked texlock;
    m_pNoiseTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, texlock);

    unsigned int *pPixel = static_cast<unsigned int *>(texlock.pixelData);
    for (int y = 0; y < texlock.height; ++y)
    {
        for (int x = 0; x < texlock.width; ++x)
        {
            unsigned char r = (unsigned char)(rw::math::Random() >> 8);
            unsigned char g = (unsigned char)(rw::math::Random() >> 8);
            unsigned char b = (unsigned char)(rw::math::Random() >> 8);
            unsigned char a = (unsigned char)(rw::math::Random() >> 8);
            *pPixel++ = (((((a << 8) + r) << 8) + g) << 8) + b;
        }
        pPixel += texlock.stride / 4 - texlock.width;
    }

    m_pNoiseTexture->Unlock(texlock);

    renderengine::SamplerState::Parameters ssParams;
    ssParams.SetMagFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    ssParams.SetMinFilter(renderengine::SamplerState::FILTERMODE_LINEAR);

    rw::ResourceDescriptor resDescSamp = renderengine::SamplerState::GetResourceDescriptor(ssParams);
    rw::Resource resourcesamp;
    resourcesamp = m_Allocator->Allocate(resDescSamp);
    m_pNoiseSamplerState = renderengine::SamplerState::Initialize(resourcesamp, ssParams);
}

/**
  \brief Creates the 32x32 black A8R8G8B8 texture.
*/
// 0x82F098D8
void PostFX::CreateBlacktexture_ARGB32()
{
    renderengine::Texture::Parameters texParams;

    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetFlags(0);
    texParams.SetWidth(32);
    texParams.SetHeight(32);
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);
    texParams.SetFormat(renderengine::PIXELFORMAT_A8R8G8B8);

    rw::ResourceDescriptor resDesc = renderengine::Texture::GetResourceDescriptor(texParams);
    rw::Resource resource;
    resource = m_Allocator->Allocate(resDesc);
    m_pBlackTexture = renderengine::Texture::Initialize(resource, texParams);

    renderengine::Texture::Locked texlock;
    m_pBlackTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, texlock);

    unsigned int *pPixel = static_cast<unsigned int *>(texlock.pixelData);
    for (int y = 0; y < texlock.height; ++y)
    {
        for (int x = 0; x < texlock.width; ++x)
        {
            *pPixel++ = 0;
        }
        pPixel += texlock.stride / 4 - texlock.width;
    }

    m_pBlackTexture->Unlock(texlock);
}

/**
  \brief Sets the size of the movie recorded from the down-sampled screen texture, limited to
  1x1 .. 640x360.
  \param width   The width.
  \param height  The height.
*/
// 0x82EE5EA8
void PostFX::SetMovieSize(int width, int height)
{
    if (width > 640)
        width = 640;
    if (height > 360)
        height = 360;
    if (width < 1)
        width = 1;
    if (height < 1)
        height = 1;
    m_MovieWidth = width;
    m_MovieHeight = height;
}

/**
  \brief The size of the down-sampled screen texture and of the movie area in it.
  \param texWidth    Out: the texture width.
  \param texHeight   Out: the texture height.
  \param viewWidth   Out: the movie width.
  \param viewHeight  Out: the movie height.
  \param bufferSize  Out (optional): the size of the texture's linear buffer in bytes.
*/
// 0x82EE5EF8
void PostFX::GetDownSampledScreenTextureSize(int *texWidth, int *texHeight, int *viewWidth, int *viewHeight, unsigned int *bufferSize)
{
    *texWidth = 640;
    *texHeight = 360;
    *viewWidth = m_MovieWidth;
    *viewHeight = m_MovieHeight;

    if (bufferSize != NULL)
        *bufferSize = static_cast<renderengine::TextureHelper *>(m_newDepthOfFieldRt->GetTexture(0))->GetLinearBufferSize(0);
}

/**
  \brief Creates the sampler state of the colour cube volume textures (clamped, trilinear).
*/
// 0x82F09A90
void PostFX::SetColorCubeSamplerState()
{
    renderengine::SamplerState::Parameters samplerStateParams;

    samplerStateParams.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
    samplerStateParams.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
    samplerStateParams.SetAddressW(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
    samplerStateParams.SetMagFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    samplerStateParams.SetMinFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    samplerStateParams.SetMipFilter(renderengine::SamplerState::FILTERMODE_LINEAR);

    rw::ResourceDescriptor samplerStateResDesc = renderengine::SamplerState::GetResourceDescriptor(samplerStateParams);
    rw::Resource samplerStateResource = m_Allocator->Allocate(samplerStateResDesc);
    m_p3DSamplerState = renderengine::SamplerState::Initialize(samplerStateResource, samplerStateParams);
}

#if defined(SK8_PC)
// PC: the debug menu's MSAA mode and the msaa video setting (video.ini, the options screens) are one setting
// (docs/video_settings.md "MSAA"), with the PC's 8x added. PcMsaaSync keeps them equal.
static cVarEnumRef kbMSAAMode("Render_PostFx", "kbMSAAMode", "MSAA Mode", 2, "NONE, 2X, 4X, 8X", NULL);

namespace {

/// The kbMSAAMode index of an msaa video setting (-1 = the game's 4x, 1 = off, 2, 4, 8).
int PcMsaaIndexOf(int msaa)
{
    return msaa < 0 ? 2 : msaa >= 8 ? 3 : msaa >= 4 ? 2 : msaa >= 2 ? 1 : 0;
}

int gPcMsaaCvarSeen = -1;    // kbMSAAMode as PcMsaaSync last left it (-1: not yet)
int gPcMsaaOptionSeen = -1;  // the msaa setting (as an index) as PcMsaaSync last left it

} // namespace

/**
  \brief PC, once per main loop pass (Sk8AppMan::PreUpdate: the thread the debug menu and the options screens
  run on): keeps kbMSAAMode and the msaa video setting equal. A change of the debug menu's MSAA mode becomes the
  setting (written to video.ini, applied by the renderer at its next present, as from the options screens); a
  change of the setting (start-up, options screens) becomes the debug menu's value.
*/
void PcMsaaSync()
{
    const int option = PcMsaaIndexOf(sk8pc::GetOptions().msaa);
    const int cvar = (int)kbMSAAMode;
    if (gPcMsaaCvarSeen >= 0 && cvar != gPcMsaaCvarSeen && cvar >= 0 && cvar <= 3)
    {
        static const char *const kValues[4] = { "off", "2", "4", "8" };
        if (cvar != option)
            sk8pc::SetVideoSetting("msaa", kValues[cvar], true);
        gPcMsaaCvarSeen = cvar;
        gPcMsaaOptionSeen = cvar;
        return;
    }
    if (option != gPcMsaaOptionSeen || cvar != option)
    {
        if (cvar != option)
            kbMSAAMode.Set(option);
        gPcMsaaCvarSeen = option;
        gPcMsaaOptionSeen = option;
    }
}
#else
static cVarEnumRef kbMSAAMode("Render_PostFx", "kbMSAAMode", "MSAA Mode", 2, "NONE, 2X, 4X", NULL);
#endif

/**
  \brief Starts rendering the scene into the main render target, with the multisampling kbMSAAMode
  selects.
*/
// 0x82EF51C0
void PostFX::Begin()
{
#if defined(SK8_PC)
    // PC: the target's multisampled buffer gets the sample count of the msaa setting (re_pc PixelBufferTexture),
    // which PcMsaaSync keeps equal to kbMSAAMode; the 4x buffer stands for every MSAA mode (2x, 4x, 8x).
    m_mainRt->SetMSAAMode((int)kbMSAAMode == 0 ? 1 : 4);
    m_mainRt->Begin();
    return;
#endif
    if ((int)kbMSAAMode == 0)
        m_mainRt->SetMSAAMode(1);
    if ((int)kbMSAAMode == 1)
        m_mainRt->SetMSAAMode(2);
    if ((int)kbMSAAMode == 2)
        m_mainRt->SetMSAAMode(4);
    m_mainRt->Begin();
}

/**
  \brief Ends rendering into the main render target (resolving colour and depth) and switches it
  back to no multisampling.
*/
// 0x82F09B88
void PostFX::End()
{
    m_mainRt->End(true, true, NULL);
    m_mainRt->SetMSAAMode(1);
}

/**
  \brief Swaps two render target pointers.
  \param pSrc  The first.
  \param pDst  The second.
*/
// 0x82EE5F78
void PostFX::SwapBuffers(renderengine::postfx::RenderTarget **pSrc, renderengine::postfx::RenderTarget **pDst)
{
    renderengine::postfx::RenderTarget *pTemp = *pSrc;
    *pSrc = *pDst;
    *pDst = pTemp;
}

/**
  \brief Renders the depth of field buffer: down-samples the scene with its circle of confusion
  into the half size target, then blurs it horizontally and vertically.
*/
// 0x82F26668
void PostFX::GenerateDOFBuffers()
{
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState alphaTestState(States::AlphaBlendDisabled_AlphaTestEnabled);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    m_newDepthOfFieldRt->Begin();
    renderengine::Device::SetPixelProgram(m_DOFDownsample);
    renderengine::Device::SetResource(m_main2Rt->GetTexture(0), 0);
    renderengine::Device::SetState(m_main2Rt->GetSamplerState(0), 0);
    renderengine::Device::SetResource(m_mainRt->GetDepthStencilTextureA8R8G8B8(), 1);
    renderengine::Device::SetState(m_mainRt->GetDepthStencilSamplerState(), 1);
    m_DOFParamList.Apply();

    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();
    helper->RenderQuad(NULL);
    m_newDepthOfFieldRt->End(true, true, NULL);

    // The depth of field blur takes no camera information (uninitialized vectors).
    helper->Blur9DOF(m_newDepthOfField2Rt, m_newDepthOfFieldRt, m_MotionBlurMatrix_row1, m_MotionBlurMatrix_row2, m_MotionBlurMatrix_row3, m_MotionBlurIntensity, rw::math::vpu::Vector4(), rw::math::vpu::Vector4(), 0.0f, m_CoC, 1.0f, 1.0f);
    helper->Blur9DOF(m_newDepthOfFieldRt, m_newDepthOfField2Rt, m_MotionBlurMatrix_row1, m_MotionBlurMatrix_row2, m_MotionBlurMatrix_row3, m_MotionBlurIntensity, rw::math::vpu::Vector4(), rw::math::vpu::Vector4(), rw::math::fpu::HALF_PI, m_CoC, 1.0f, 1.0f);
}

/**
  \brief Renders the motion blur buffer: down-samples the scene with its velocities into the half
  size target, then blurs it along the motion.
*/
// 0x82F268A8
void PostFX::GenerateMotionBlurBuffers()
{
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState alphaTestState(States::AlphaBlendDisabled_AlphaTestEnabled);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    m_newDepthOfField2Rt->Begin();
    renderengine::Device::SetPixelProgram(m_MotionBlurDownsample);
    renderengine::Device::SetResource(m_mainRt->GetTexture(0), 0);
    renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);
    renderengine::Device::SetResource(m_mainRt->GetDepthStencilTextureA8R8G8B8(), 1);
    renderengine::Device::SetState(m_mainRt->GetDepthStencilSamplerState(), 1);
    renderengine::Device::SetResource(m_mainRt->GetDepthStencilTextureA8R8G8B8(), 2);
    renderengine::Device::SetState(m_mainRt->GetDepthStencilSamplerState(), 2);
    m_MotionBlurParamList.Apply();

    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();
    helper->RenderQuad(NULL);
    m_newDepthOfField2Rt->End(true, true, NULL);

    helper->Blur9MotionBlur(m_newDepthOfFieldRt, m_newDepthOfField2Rt, m_MotionBlurMatrix_row1, m_MotionBlurMatrix_row2, m_MotionBlurMatrix_row3, m_MotionBlurIntensity, m_DOFCameraInfoX, m_DOFCameraInfoY, 0.0f, m_CoC, 1.0f, 1.0f);
}

/**
  \brief Renders the combined depth of field and motion blur buffer: down-samples the scene into
  the half size target, blurs it along the motion, then blurs it vertically for the depth of field.
*/
// 0x82F26AC8
void PostFX::GenerateDOFMotionBlurBuffers()
{
    GPUProfile::Start(GPUProfile::GPU_PostFX_MBDOFGeneration);

    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState alphaTestState(States::AlphaBlendDisabled_AlphaTestEnabled);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    m_newDepthOfFieldRt->Begin();
    renderengine::Device::SetPixelProgram(m_MotionBlurDOFDownsample);
    renderengine::Device::SetResource(m_main2Rt->GetTexture(0), 0);
    renderengine::Device::SetState(m_main2Rt->GetSamplerState(0), 0);
    renderengine::Device::SetResource(m_mainRt->GetDepthStencilTextureA8R8G8B8(), 1);
    renderengine::Device::SetState(m_mainRt->GetDepthStencilSamplerState(), 1);
    renderengine::Device::SetResource(m_mainRt->GetDepthStencilTextureA8R8G8B8(), 2);
    renderengine::Device::SetState(m_mainRt->GetDepthStencilSamplerState(), 2);
    m_MotionBlurDOFParamList.Apply();

    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();
    helper->RenderQuad(NULL);
    m_newDepthOfFieldRt->End(true, true, NULL);

    helper->Blur9DOFMotionBlur(m_newDepthOfField2Rt, m_newDepthOfFieldRt, m_MotionBlurMatrix_row1, m_MotionBlurMatrix_row2, m_MotionBlurMatrix_row3, m_MotionBlurIntensity, m_DOFCameraInfoX, m_DOFCameraInfoY, 0.0f, m_CoC, 1.0f, 1.0f);
    helper->Blur9DOF(m_newDepthOfFieldRt, m_newDepthOfField2Rt, m_MotionBlurMatrix_row1, m_MotionBlurMatrix_row2, m_MotionBlurMatrix_row3, m_MotionBlurIntensity, rw::math::vpu::Vector4(), rw::math::vpu::Vector4(), rw::math::fpu::HALF_PI, m_CoC, 1.0f, 1.0f);

    GPUProfile::Stop(GPUProfile::GPU_PostFX_MBDOFGeneration);
}

/**
  \brief Debug view of the bloom process: draws the scene, bloom, luminance, depth of field and
  grunge textures as thumbnails into the main render target.
*/
// 0x82F181C0
void PostFX::Debug_DrawBloomProcess()
{
    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    m_mainRt->Begin();
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);
    rw::math::vpu::Vector4 uvScale(0.15f, 0.15f, 1.0f, 1.0f);
    rw::math::vpu::Vector4 uvTrans(0.7f, 0.7f, 0.0f, 0.0f);

    // A 3x3 grid of thumbnails, each a third of the screen.
    uvScale.SetX(0.33333334f);
    uvScale.SetY(0.33333334f);

    renderengine::Device::SetResource(m_mainRt->GetTexture(0), 0);
    uvTrans.SetX(-0.66666f);
    uvTrans.SetY(0.66666f);
    helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);

    renderengine::Device::SetResource(m_bloomRt->GetTexture(0), 0);
    uvTrans.SetX(-0.66666f);
    uvTrans.SetY(-0.66666f);
    helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);

    renderengine::Device::SetResource(m_bloomRtLow->GetTexture(0), 0);
    uvTrans.SetX(0.0f);
    uvTrans.SetY(-0.66666f);
    helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);

    renderengine::Device::SetResource(m_bloomRtUberLow[m_iBloomRT_Render]->GetTexture(0), 0);
    uvTrans.SetX(0.66666f);
    uvTrans.SetY(-0.66666f);
    helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);

    renderengine::Device::SetResource(m_newDepthOfFieldRt->GetTexture(0), 0);
    uvTrans.SetX(-0.66666f);
    uvTrans.SetY(0.0f);
    helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);

    renderengine::Device::SetResource(m_mainRt->GetTexture(0), 0);
    uvTrans.SetX(0.0f);
    uvTrans.SetY(0.0f);
    helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);

    if (m_pTexGrunge != NULL)
    {
        renderengine::Device::SetResource(m_pTexGrunge, 0);
        uvTrans.SetX(0.66666f);
        uvTrans.SetY(0.0f);
        helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);
    }

    m_mainRt->End(true, true, NULL);
}

/**
  \brief Debug view of the luminance texture (empty in this build).
*/
// 0x82EE5F98
void PostFX::DisplayLuminanceTexture()
{
}

/**
  \brief Copies the main render target to the device's render target (pillarboxed to 4:3 on a
  non-widescreen display), with the luminance and shadow map debug thumbnails on top.
*/
// 0x82F186F8
void PostFX::Blit_ToDeviceRT()
{
    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    m_deviceRt->Begin();
    rw::math::vpu::Vector4 uvScale(1.0f, 1.0f, 1.0f, 1.0f);
    rw::math::vpu::Vector4 uvTrans(0.0f, 0.0f, 0.0f, 0.0f);
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    renderengine::Device::SetResource(m_mainRt->GetTexture(0), 0);
    renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);
    rw::math::vpu::Vector4 uvOffset = m_deviceRt->GetHalfPixelOffset();

#if !defined(EA_PLATFORM_XENON)
    // PC: the scene is rendered at the screen's own aspect (Vert+ below 16:9, ViewCamera::ProjectionAspect),
    // so the whole image is shown at every aspect. The console's 4:3 crop below undid its 16:9 projection
    // squeezed into a 4:3 buffer; here it stretched the picture 4/3 times across on screens under 1.5.
    if (true)
#else
    if (GfxMan->IsWidescreen())
#endif
    {
        uvScale.SetX(1.0f);
        uvScale.SetY(1.0f);
        uvTrans.SetX(uvOffset.GetX());
        uvTrans.SetY(uvOffset.GetY());
    }
    else
    {
        // 4:3: the middle three quarters of the image.
        uvScale.SetX(0.75f);
        uvScale.SetY(1.0f);
        uvTrans.SetX(static_cast<float>(uvOffset.GetX()) + 0.125f);
        uvTrans.SetY(uvOffset.GetY());
    }
    helper->RenderQuad_UVTransform(&uvTrans, &uvScale);

    if ((bool)kbShowLuminanceTexture)
    {
        renderengine::Device::SetResource(m_bloomRtUberLow[0]->GetTexture(0), 0);
        {
            rw::math::vpu::Vector4 uvuvtrans(0.0f, 0.0f, 0.0f, 0.0f);
            uvScale.SetX(0.25f);
            uvScale.SetY(0.25f);
            uvTrans.SetX(0.66666f);
            uvTrans.SetY(-0.7f);
            helper->RenderQuad_Transform(&uvScale, &uvTrans, &uvuvtrans, renderengine::postfx::PfxHelper::SHOWALPHA);
        }

        renderengine::Device::SetResource(m_bloomRtUberLow[1]->GetTexture(0), 0);
        {
            rw::math::vpu::Vector4 uvuvtrans1(0.0f, 0.0f, 0.0f, 0.0f);
            uvScale.SetX(0.25f);
            uvScale.SetY(0.25f);
            uvTrans.SetX(0.66666f);
            uvTrans.SetY(0.0f);
            helper->RenderQuad_Transform(&uvScale, &uvTrans, &uvuvtrans1, renderengine::postfx::PfxHelper::SHOWALPHA);
        }

        renderengine::Device::SetResource(m_bloomRtUberLow[2]->GetTexture(0), 0);
        {
            rw::math::vpu::Vector4 uvuvtrans2(0.0f, 0.0f, 0.0f, 0.0f);
            uvScale.SetX(0.25f);
            uvScale.SetY(0.25f);
            uvTrans.SetX(0.66666f);
            uvTrans.SetY(0.6f);
            helper->RenderQuad_Transform(&uvScale, &uvTrans, &uvuvtrans2, renderengine::postfx::PfxHelper::SHOWALPHA);
        }
    }

    if ((bool)kbShowShadowTexture)
    {
        renderengine::Device::SetResource(m_pShadowMap_ATLAS->GetTexture(0), 0);
        rw::math::vpu::Vector4 uvuvtrans(0.0f, 0.0f, 0.0f, 0.0f);
        uvScale.SetX(0.25f);
        uvScale.SetY(0.25f);
        uvTrans.SetX(0.66666f);
        uvTrans.SetY(-0.7f);
        helper->RenderQuad_Transform(&uvScale, &uvTrans, &uvuvtrans, renderengine::postfx::PfxHelper::SHOWALPHA);
    }

    m_deviceRt->End(true, true, NULL);
}

/**
  \brief Down-samples the main render target into the movie area of the depth of field target
  (the screenshot and movie recording source), with the skate logo watermark on top.
*/
// 0x82F26DE0
void PostFX::DownsampleForScreenshot()
{
    GPUProfile::Start(GPUProfile::GPU_PostFX_Screenshot);

    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    m_newDepthOfFieldRt->Begin();

    renderengine::ViewportParameters viewportParams;
    renderengine::ScissorRectParameters scissorParams;
    viewportParams.SetRectangle(0, 0, m_MovieWidth, m_MovieHeight);
    scissorParams.SetRectangle(0, 0, m_MovieWidth, m_MovieHeight);
    renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);

    helper->DownSample(m_newDepthOfFieldRt, m_mainRt, renderengine::postfx::PfxHelper::METHOD_16TAP_WITH_BILINEAR, false);

    rw::math::vpu::Vector4 uvScale(0.15f, 0.15f, 1.0f, 1.0f);
    rw::math::vpu::Vector4 uvTrans(0.7f, 0.7f, 0.0f, 0.0f);
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

    if (m_pTexWaterMark != NULL && m_pWaterMarkEnabled)
    {
        renderengine::Device::SetResource(m_pTexWaterMark, 0);
        renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);

        // The logo offset is in [0, 1] texture space; the quad position is in [-1, 1].
        uvScale.SetX(m_SkateWatermarkAttribs.logo_scale().GetX());
        uvScale.SetY(m_SkateWatermarkAttribs.logo_scale().GetY());
        uvTrans.SetX(m_SkateWatermarkAttribs.logo_offset().GetX() * 2.0f - 1.0f);
        uvTrans.SetY(m_SkateWatermarkAttribs.logo_offset().GetY() * 2.0f - 1.0f);
        helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);
    }

    m_newDepthOfFieldRt->End(true, true, NULL);

    GPUProfile::Stop(GPUProfile::GPU_PostFX_Screenshot);
}

/**
  \brief Starts rendering the create-a-character snapshot into the main render target.
*/
// 0x82EF5280
void PostFX::BeginCACSnapShot()
{
    m_mainRt->Begin();

    renderengine::ViewportParameters viewportParams;
    renderengine::ScissorRectParameters scissorParams;
    viewportParams.SetRectangle(0, 0, m_mainRt->GetWidth(), m_mainRt->GetHeight());
    viewportParams.SetZRange(0.0f, 1.0f);
    scissorParams.SetRectangle(0, 0, m_mainRt->GetWidth(), m_mainRt->GetHeight());
    renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
}

/**
  \brief Ends the create-a-character snapshot: resolves the main render target, copies it into
  the snapshot texture and goes back to the device's render target.
*/
// 0x82F350F8
void PostFX::EndCACSnapShot()
{
    m_mainRt->End(true, true, NULL);
    CopyMainToScreenShot();
    renderengine::Device::SetState(renderengine::Device::GetDefaultRenderTargetState());

    renderengine::ViewportParameters viewportParams;
    renderengine::ScissorRectParameters scissorParams;
    viewportParams.SetRectangle(0, 0, GfxMan->GetScreenWidth(), GfxMan->GetScreenHeight());
    viewportParams.SetZRange(0.0f, 1.0f);
    scissorParams.SetRectangle(0, 0, GfxMan->GetScreenWidth(), GfxMan->GetScreenHeight());
    renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);

    StateShadow::FlushStates();
    GfxMan->Dirty();
}

/**
  \brief The create-a-character snapshot texture.
  \return  The depth of field target's colour texture (EndCACSnapShot copies the snapshot there).
*/
// 0x82EE5FA0
renderengine::Texture *PostFX::GetCACSnapShotTexture()
{
    return m_newDepthOfFieldRt->GetTexture(0);
}

/**
  \brief Sets the bloom pixel programs' coefficients: the bloom colour and the brightness threshold.
  \param threshold  The threshold.
  \param color      The colour (x, y, z).
*/
// 0x82EF53A8
void PostFX::SetBloomCoeefs(float threshold, const rw::math::vpu::Vector4 &color)
{
    m_bloomCoefficient[0] = color.GetX();
    m_bloomCoefficient[1] = color.GetY();
    m_bloomCoefficient[2] = color.GetZ();
    m_bloomCoefficient[3] = threshold;
}

/**
  \brief Sets the bloom pixel programs' luminance constants.
  \param luminance        The luminance scale.
  \param stencilRef       The stencil reference.
  \param lerpCoefficient  The blend factor.
*/
// 0x82EE5FB0
void PostFX::SetBloomLuminanceScale(float luminance, float stencilRef, float lerpCoefficient)
{
    m_bloomLuminance[0] = luminance;
    m_bloomLuminance[1] = stencilRef;
    m_bloomLuminance[2] = lerpCoefficient;
}

/**
  \brief Renders the bloom buffers (the bright parts of the scene at 1/4 and 1/16 size, blurred and
  combined) and the 32x16 luminance target, and adapts the tone map exposure of the world and
  character materials to the luminance target read back from an earlier frame.
*/
// 0x82F272F0
void PostFX::GenerateBloomBuffers()
{
    GPUProfile::Start(GPUProfile::GPU_PostFX_BloomGeneration);

    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState alphaTestState(States::AlphaBlendDisabled_AlphaTestEnabled);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    // Scene -> quarter size bloom target (the bright parts).
    renderengine::postfx::PfxHelper::InitWeights_Blur16WithBilinear(m_blur4SampleOffsets, m_mainRt->GetWidth(), m_mainRt->GetHeight());
    renderengine::Device::SetPixelProgram(m_BloomProgram);
    renderengine::Device::SetResource(m_mainRt->GetTexture(0), 0);
    renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);

    rw::math::vpu::Vector4 uvOffset = m_bloomRt->GetHalfPixelOffset();
    m_BloomParamList.Apply();
    uvOffset.SetX(m_DebugAttribs.debug_bloomuvoffset() / (float)m_mainRt->GetWidth());
    uvOffset.SetY(m_DebugAttribs.debug_bloomuvoffset() / (float)m_mainRt->GetHeight());
    m_bloomRt->Begin();
    helper->RenderQuad(&uvOffset);
    m_bloomRt->End(true, true, NULL);

    // Quarter size -> 1/16 size.
    renderengine::Device::SetPixelProgram(m_BloomProgram_Alpha);
    renderengine::postfx::PfxHelper::InitWeights_Blur16WithBilinear(m_blur4SampleOffsets, m_bloomRt->GetWidth(), m_bloomRt->GetHeight());
    m_BloomAlphaParamList.Apply();
    uvOffset.SetX(m_DebugAttribs.debug_bloomuvoffset() / (float)m_bloomRt->GetWidth());
    uvOffset.SetY(m_DebugAttribs.debug_bloomuvoffset() / (float)m_bloomRt->GetHeight());
    m_bloomRtLow->Begin();
    renderengine::Device::SetResource(m_bloomRt->GetTexture(0), 0);
    renderengine::Device::SetState(m_bloomRt->GetSamplerState(0), 0);
    helper->RenderQuad(&uvOffset);
    m_bloomRtLow->End(true, true, NULL);

    // 1/16 size -> this frame's 32x16 luminance target.
    m_bloomRtUberLow[m_iBloomRT_Render]->Begin();
    uvOffset.SetX(m_DebugAttribs.debug_bloomuvoffset() / (float)m_bloomRtLow->GetWidth());
    uvOffset.SetY(m_DebugAttribs.debug_bloomuvoffset() / (float)m_bloomRtLow->GetHeight());
    renderengine::postfx::PfxHelper::InitWeights_Blur16WithBilinear(m_blur4SampleOffsets, m_bloomRtLow->GetWidth(), m_bloomRtLow->GetHeight());
    m_BloomAlphaParamList.Apply();
    renderengine::Device::SetResource(m_bloomRtLow->GetTexture(0), 0);
    renderengine::Device::SetState(m_bloomRtLow->GetSamplerState(0), 0);
    helper->RenderQuad(&uvOffset);
    m_bloomRtUberLow[m_iBloomRT_Render]->End(true, true, NULL);

    helper->Blur9(m_bloom2Rt, m_bloomRt, 0.0f, 4.5f, 1.0f);
    helper->Blur9(m_bloomRt2Low, m_bloomRtLow, 0.0f, 4.5f, 1.0f);
    helper->Blur9(m_bloomRtLow, m_bloomRt2Low, rw::math::fpu::HALF_PI, 4.5f, 1.0f);
    helper->Blur9_combined3(m_bloomRt, m_bloom2Rt, m_bloomRtLow, &m_bloomMultiply, rw::math::fpu::HALF_PI, 4.5f, 1.0f);

    if ((bool)kbToneMapEnable)
    {
        // Average luminance of the luminance target an earlier frame rendered (the alpha byte of
        // each pixel), without its top ySkip rows.
        renderengine::Texture::Locked texlock;
        m_bloomRtUberLow[m_iBloomRT_Read]->GetTexture(0)->Lock(renderengine::Texture::LOCK_READ, 0, 0, texlock);

        const unsigned char *pPixel = static_cast<const unsigned char *>(texlock.pixelData);
        float luminance = 0.0f;
        int ySkip = (int)((float)texlock.height * m_ToneMap.tonemap_yline_skip());
        if (ySkip >= texlock.height)
            ySkip = texlock.height - 1;

        float damping;
        float desiredLuminance;
        float maxExposure;
        float minExposure;
        float maxExposureCharacter;
        float minExposureCharacter;
        if (TheAudioSystem::Get().IsInXGames())
        {
            damping = m_ToneMap_XGames.tonemap_damping();
            desiredLuminance = m_ToneMap_XGames.tonemap_desiredluminance();
            maxExposure = m_ToneMap_XGames.tonemap_MaxExposure();
            minExposure = m_ToneMap_XGames.tonemap_MinExposure();
            maxExposureCharacter = m_ToneMap_XGames.tonemap_max_exposure_character();
            minExposureCharacter = m_ToneMap_XGames.tonemap_min_exposure_character();
        }
        else
        {
            damping = m_ToneMap.tonemap_damping();
            desiredLuminance = m_ToneMap.tonemap_desiredluminance();
            maxExposure = m_ToneMap.tonemap_MaxExposure();
            minExposure = m_ToneMap.tonemap_MinExposure();
            maxExposureCharacter = m_ToneMap.tonemap_max_exposure_character();
            minExposureCharacter = m_ToneMap.tonemap_min_exposure_character();
        }

        for (int y = 0; y < texlock.height; ++y)
        {
            if (y < ySkip)
            {
                pPixel += 4 * texlock.width;
            }
            else
            {
                for (int x = 0; x < texlock.width; ++x)
                {
#if defined(EA_PLATFORM_XENON)
                    luminance += (float)*pPixel * (1.0f / 255.0f);
#else
                    // PC: the console's A, R, G, B bytes of an A8R8G8B8 pixel are B, G, R, A in
                    // memory; the luminance is the alpha byte, the last one (byte 0 is blue).
                    luminance += (float)pPixel[3] * (1.0f / 255.0f);
#endif
                    pPixel += 4;
                }
            }
            pPixel += 4 * (texlock.stride / 4 - texlock.width);
        }

        m_bloomRtUberLow[m_iBloomRT_Read]->GetTexture(0)->Unlock(texlock);

        // The exposure attributes are the materials' shader constants: written in place.
        Attrib::Types::Vector4 &exposure = const_cast<Attrib::Types::Vector4 &>(m_materialModel.exposure());
        Attrib::Types::Vector4 &exposureCharacter = const_cast<Attrib::Types::Vector4 &>(m_materialModel_char.exposure());

        const float averageLuminance = luminance / ((float)(texlock.height - ySkip) * (float)texlock.width);
#if defined(EA_PLATFORM_XENON)
        float newExposure = ((desiredLuminance - averageLuminance) * damping + 1.0f) * exposure.x;
#else
        // PC: the per-frame factor applied once per console frame of real time (PcFxSteps).
        float exposureStep = (desiredLuminance - averageLuminance) * damping + 1.0f;
        if (exposureStep < 0.0001f)
            exposureStep = 0.0001f;
        float newExposure = std::pow(exposureStep, PcFxSteps()) * exposure.x;
#endif
        if (newExposure > maxExposure)
            newExposure = maxExposure;
        if (newExposure < minExposure)
            newExposure = minExposure;
        exposure.x = newExposure;
        exposure.y = 0.0f;
        m_tonemap_CurrExposure = newExposure;
        m_tonemap_CurrLuminance = averageLuminance;

        if (newExposure > maxExposureCharacter)
            newExposure = maxExposureCharacter;
        if (newExposure < minExposureCharacter)
            newExposure = minExposureCharacter;
        exposureCharacter.x = newExposure;
        exposureCharacter.y = 0.0f;
    }
    else
    {
        const_cast<Attrib::Types::Vector4 &>(m_materialModel.exposure()).x = 1.0f;
    }

    // An ICE (in-game cinematic) sequence sets the exposure itself.
    PostfxPresentation &postfxPresentation = Presentation::Get()->GetPostfxPresentation();
    if (postfxPresentation.IsICEPostfx() == true)
    {
        Attrib::Types::Vector4 &exposure = const_cast<Attrib::Types::Vector4 &>(m_materialModel.exposure());
        Attrib::Types::Vector4 &exposureCharacter = const_cast<Attrib::Types::Vector4 &>(m_materialModel_char.exposure());
        exposure.x = postfxPresentation.GetICEPostfx().tonemapValue;
        exposureCharacter.x = postfxPresentation.GetICEPostfx().tonemapValue;
    }

    GPUProfile::Stop(GPUProfile::GPU_PostFX_BloomGeneration);
}

/**
  \brief Turns the tone map off: exposure 1 for the world and character materials.
*/
// 0x82EE5FC8
void PostFX::ApplyToneMap()
{
    Attrib::Types::Vector4 &exposure = const_cast<Attrib::Types::Vector4 &>(m_materialModel.exposure());
    Attrib::Types::Vector4 &exposureCharacter = const_cast<Attrib::Types::Vector4 &>(m_materialModel_char.exposure());
    exposure.x = 1.0f;
    exposureCharacter.x = 1.0f;
}

/**
  \brief Sets the depth of field focal constants: blur ramps from the near plane to the first focal
  plane and from the second focal plane to the far plane.
  \param nearPlane    Where the near blur is full.
  \param focalPlane1  Where the near blur ends.
  \param focalPlane2  Where the far blur starts.
  \param farPlane     Where the far blur is full.
  \param lerp_scale   Unused.
*/
// 0x82EE6098
void PostFX::SetLinearFocalPlanes(float nearPlane, float focalPlane1, float focalPlane2, float farPlane, float lerp_scale)
{
    m_focalConstantsNear[0] = 1.0f / (focalPlane1 - nearPlane);
    m_focalConstantsNear[1] = focalPlane1;
    m_focalConstantsNear[2] = 0.0f;
    m_focalConstantsNear[3] = 0.0f;
    m_focalConstantsFar[0] = -1.0f / (farPlane - focalPlane2);
    m_focalConstantsFar[1] = focalPlane2;
    m_focalConstantsFar[2] = 0.0f;
    m_focalConstantsFar[3] = 0.0f;
}

/**
  \brief Builds the final colour matrix of the visual FX program: the final tints, mono contrast and
  brightness and RGB brightness of the final postfx attributes, the presentation's screen fade and
  the front end brightness.
*/
// 0x82EF5400
void PostFX::SetFinalMatrix()
{
    rw::math::vpu::Matrix44 matrix;
    matrix.SetIdentity();

    rw::math::vpu::Vector4 blueTint(m_FinalAttribs.final_Blue_tint().x, m_FinalAttribs.final_Blue_tint().y, m_FinalAttribs.final_Blue_tint().z, 0.0f);
    rw::math::vpu::Vector4 greenTint(m_FinalAttribs.final_Green_tint().x, m_FinalAttribs.final_Green_tint().y, m_FinalAttribs.final_Green_tint().z, 0.0f);
    rw::math::vpu::Vector4 redTint(m_FinalAttribs.final_Red_tint().x, m_FinalAttribs.final_Red_tint().y, m_FinalAttribs.final_Red_tint().z, 0.0f);
    rw::math::vpu::Vector4 rgbBrightness(m_FinalAttribs.final_RGB_brightness().x, m_FinalAttribs.final_RGB_brightness().y, m_FinalAttribs.final_RGB_brightness().z, 0.0f);
    const float monoBrightness = m_FinalAttribs.final_mono_brightness();
    const float monoContrast = m_FinalAttribs.final_mono_contrast();
    const float monoContrastMidpoint = m_FinalAttribs.final_mono_contrast_midpoint();

    // Read but never applied (and from the RGB brightness, not final_RGB_contrast).
    rw::math::vpu::Vector4 rgbContrast(m_FinalAttribs.final_RGB_brightness().x, m_FinalAttribs.final_RGB_brightness().y, m_FinalAttribs.final_RGB_brightness().z, 0.0f);

    // Mono contrast around the midpoint, then the brightness.
    const float monoOffset = monoContrastMidpoint - monoContrastMidpoint * monoContrast + monoBrightness;
    rw::math::vpu::Matrix44 matrixComp(rw::math::vpu::Vector4(monoContrast, 0.0f, 0.0f, monoOffset),
                                       rw::math::vpu::Vector4(0.0f, monoContrast, 0.0f, monoOffset),
                                       rw::math::vpu::Vector4(0.0f, 0.0f, monoContrast, monoOffset),
                                       rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));

    // The tints: output channel i is tint i applied to the input colour.
    matrix = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(redTint.GetX(), greenTint.GetX(), blueTint.GetX(), 0.0f),
                                     rw::math::vpu::Vector4(redTint.GetY(), greenTint.GetY(), blueTint.GetY(), 0.0f),
                                     rw::math::vpu::Vector4(redTint.GetZ(), greenTint.GetZ(), blueTint.GetZ(), 0.0f),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    matrixComp = rw::math::vpu::Mult(matrix, matrixComp);

    matrix = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(rgbBrightness.GetX(), 0.0f, 0.0f, 0.0f),
                                     rw::math::vpu::Vector4(0.0f, rgbBrightness.GetY(), 0.0f, 0.0f),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, rgbBrightness.GetZ(), 0.0f),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    matrixComp = rw::math::vpu::Mult(matrix, matrixComp);

    // The screen fade: towards the fade colour by its alpha.
    rw::math::vpu::Vector4 vecColour = Presentation::Get()->GetPostfxPresentation().GetGeneralPostfx().screenFadeColour;
    const float fadeAlpha = vecColour.GetW();
    const float invFadeAlpha = 1.0f - fadeAlpha;
    matrix = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(invFadeAlpha, 0.0f, 0.0f, static_cast<float>(vecColour.GetX() * fadeAlpha)),
                                     rw::math::vpu::Vector4(0.0f, invFadeAlpha, 0.0f, static_cast<float>(vecColour.GetY() * fadeAlpha)),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, invFadeAlpha, static_cast<float>(vecColour.GetZ() * fadeAlpha)),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    matrixComp = rw::math::vpu::Mult(matrix, matrixComp);

    // The front end brightness; its contrast is reset and not applied.
    m_FromFE_Contrast = 1.0f;
    matrix = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, m_FromFE_Brightness),
                                     rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, m_FromFE_Brightness),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, m_FromFE_Brightness),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    matrixComp = rw::math::vpu::Mult(matrix, matrixComp);

    m_FXFinalMatrixR = matrixComp.XAxis();
    m_FXFinalMatrixG = matrixComp.YAxis();
    m_FXFinalMatrixB = matrixComp.ZAxis();
}

/**
  \brief Builds the colour matrix and the saturate/posterize constants of one NIS effect.
  \param in                  The effect (a NisFX_t).
  \param FXMatrixR           Out: row R of the colour matrix.
  \param FXMatrixG           Out: row G.
  \param FXMatrixB           Out: row B.
  \param saturate_Colour     Out: the saturate colour.
  \param saturate_Intensity  Out: the saturate intensity.
  \param postbrightness      Out: the posterize brightness (times the quantise steps).
  \param postmodulate        Out: the posterize modulation (times the quantise steps).
  \param postquantise        Out: the posterize quantise steps.
*/
// 0x82EF6008
void PostFX::ApplyFX(void *in, rw::math::vpu::Vector4 &FXMatrixR, rw::math::vpu::Vector4 &FXMatrixG, rw::math::vpu::Vector4 &FXMatrixB, rw::math::vpu::Vector4 &saturate_Colour, float &saturate_Intensity, float &postbrightness, float &postmodulate, float &postquantise)
{
    const NisFX_t *fx = static_cast<const NisFX_t *>(in);

    m_contrast = fx->contrast;
    m_brightness = fx->brightness;
    m_contrast_midpoint = fx->contrastMidpoint;
    m_negative = fx->negative;
    m_greyscale = fx->greyscale;

    // Contrast around the midpoint, then the brightness.
    const float offset = m_contrast_midpoint - m_contrast_midpoint * m_contrast + m_brightness;
    rw::math::vpu::Matrix44 matrixComp(rw::math::vpu::Vector4(m_contrast, 0.0f, 0.0f, offset),
                                       rw::math::vpu::Vector4(0.0f, m_contrast, 0.0f, offset),
                                       rw::math::vpu::Vector4(0.0f, 0.0f, m_contrast, offset),
                                       rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));

    // Greyscale: blend each channel towards the luminance (0.3, 0.6, 0.1).
    rw::math::vpu::Matrix44 matrix(rw::math::vpu::Vector4((1.0f - m_greyscale) * 0.7f + 0.3f, m_greyscale * 0.6f, m_greyscale * 0.1f, 0.0f),
                                   rw::math::vpu::Vector4(m_greyscale * 0.3f, (1.0f - m_greyscale) * 0.4f + 0.6f, m_greyscale * 0.1f, 0.0f),
                                   rw::math::vpu::Vector4(m_greyscale * 0.3f, m_greyscale * 0.6f, (1.0f - m_greyscale) * 0.9f + 0.1f, 0.0f),
                                   rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    matrixComp = rw::math::vpu::Mult(matrix, matrixComp);

    if (fx->negative != 0.0f)
    {
        matrix = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(-1.0f, 0.0f, 0.0f, 1.0f),
                                         rw::math::vpu::Vector4(0.0f, -1.0f, 0.0f, 1.0f),
                                         rw::math::vpu::Vector4(0.0f, 0.0f, -1.0f, 1.0f),
                                         rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
        matrixComp = rw::math::vpu::Mult(matrix, matrixComp);
    }

    // The luminance goes to alpha.
    matrix = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f),
                                     rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 0.0f),
                                     rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),
                                     rw::math::vpu::Vector4(0.3f, 0.6f, 0.1f, 0.0f));
    matrixComp = rw::math::vpu::Mult(matrix, matrixComp);

    saturate_Colour = rw::math::vpu::Vector4(fx->saturateColour.GetX(), fx->saturateColour.GetY(), fx->saturateColour.GetZ(), 0.0f);
    saturate_Intensity = fx->saturateIntensity;
    postbrightness = fx->postBrightness * fx->postQuantise;
    postmodulate = fx->postModulate * fx->postQuantise;
    postquantise = fx->postQuantise;
    FXMatrixR = matrixComp.XAxis();
    FXMatrixG = matrixComp.YAxis();
    FXMatrixB = matrixComp.ZAxis();
}

/**
  \brief An affine matrix as a full 4x4 matrix.
  \param mat  The affine matrix.
  \return     The matrix with the column (0, 0, 0, 1).
*/
// 0x82EF6600
rw::math::vpu::Matrix44 ConvertToMatrix44(const rw::math::vpu::Matrix44Affine &mat)
{
    return rw::math::vpu::Matrix44(rw::math::vpu::Vector4(mat.XAxis().GetX(), mat.XAxis().GetY(), mat.XAxis().GetZ(), 0.0f),
                                   rw::math::vpu::Vector4(mat.YAxis().GetX(), mat.YAxis().GetY(), mat.YAxis().GetZ(), 0.0f),
                                   rw::math::vpu::Vector4(mat.ZAxis().GetX(), mat.ZAxis().GetY(), mat.ZAxis().GetZ(), 0.0f),
                                   rw::math::vpu::Vector4(mat.WAxis().GetX(), mat.WAxis().GetY(), mat.WAxis().GetZ(), 1.0f));
}

/**
  \brief Sets the visual FX program's deck ambient occlusion constants: the local skater's deck
  matrix in camera space, the field of view and the deck AO attributes (neutral colour while the
  skater is not visible).
*/
// 0x82F18E98
void PostFX::CalculateDeckShadowMatrix()
{
    SkaterPresentation &skaterPresentation = Presentation::Get()->GetSkaterPresentation();
    CameraPresentation &cameraPresentation = Presentation::Get()->GetCameraPresentation();
    const unsigned int localPlayer = skaterPresentation.GetLocalPlayerIndex();

    bool visible = false;
    if (localPlayer != (unsigned int)-1)
    {
        SkaterPresEntity *skater = skaterPresentation.GetSkaterPresEntityFromPlayerIndex(localPlayer);
        if (skater != NULL)
            visible = RenderMan::Get()->GetRenderView(eSceneView).DetermineVisibilityFromGameState(skater);
    }

    if (visible)
    {
        rw::math::vpu::Matrix44 deckMatrix = skaterPresentation.GetDeckMatrix(localPlayer);
        rw::math::vpu::Matrix44 camMat44 = ConvertToMatrix44(cameraPresentation.GetMatrix());
        // Computed and dropped: the deck goes into the camera's space through the deck inverse.
        rw::math::vpu::Matrix44 camMat44Inv = rw::math::vpu::Inverse(camMat44);
        rw::math::vpu::Matrix44 deckMatrixInv = rw::math::vpu::Inverse(deckMatrix);
        rw::math::vpu::Matrix44 deckMatrixInView = rw::math::vpu::Mult(camMat44, deckMatrixInv);

        // The shader takes the matrix as columns.
        deckMatrixInView = rw::math::vpu::Transpose(deckMatrixInView);
        m_DeckMatrix_row1 = deckMatrixInView.XAxis();
        m_DeckMatrix_row2 = deckMatrixInView.YAxis();
        m_DeckMatrix_row3 = deckMatrixInView.ZAxis();

        // The vertical and horizontal (16:9) field of view, in quarter turns.
#if !defined(EA_PLATFORM_XENON)
        // PC: the extents of the widened projection (Hor+ / Vert+, ViewCamera::ProjectionAspect).
        float xAspect, yScale;
        ViewCamera::ProjectionAspect(ViewCamera::ScreenAspect(), &xAspect, &yScale);
        const float fovY = cameraPresentation.GetFOVY() * rw::math::fpu::DEGREES_TO_RADIANS * 0.63661975f / yScale;  // 2 / pi
        const float fovX = fovY * yScale * xAspect;
#else
        const float fovY = cameraPresentation.GetFOVY() * rw::math::fpu::DEGREES_TO_RADIANS * 0.63661975f;  // 2 / pi
        const float fovX = fovY * (16.0 / 9.0);
#endif
        m_FOV = rw::math::vpu::Vector4(fovX * -2.0f, fovY * -2.0f, 0.0f, 0.0f);

        m_DeckAO_XLen = m_deckAOArtribs.deck_ao_xlen();
        m_DeckAO_ZLen = m_deckAOArtribs.deck_ao_zlen();
        m_DeckAO_Radius = m_deckAOArtribs.deck_ao_radius();
        m_DeckAO_HeightFallOff = m_deckAOArtribs.deck_ao_heightfalloff();
        m_DeckAO_Colour = rw::math::vpu::Vector4(m_deckAOArtribs.deck_ao_colour().x, m_deckAOArtribs.deck_ao_colour().y, m_deckAOArtribs.deck_ao_colour().z, 1.0f);
    }
    else
    {
        m_DeckAO_Colour = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

/**
  \brief Runs the visual FX program: main render target (with depth and bloom) into the second
  main render target.
  \param activeEffects  Unused.
*/
// 0x82F19308
void PostFX::ApplyVisualFX(PostFX::ePostEffects activeEffects)
{
    GPUProfile::Start(GPUProfile::GPU_PostFX_ApplyVisualFX);

    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    m_main2Rt->SetMSAAMode(1);
    m_main2Rt->Begin();
    renderengine::Device::SetPixelProgram(m_visualFXProgram);
    renderengine::Device::SetResource(m_mainRt->GetTexture(0), 0);
    renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);
    renderengine::Device::SetResource(m_mainRt->GetDepthStencilTextureA8R8G8B8(), 1);
    renderengine::Device::SetState(m_mainRt->GetDepthStencilSamplerState(), 1);
    renderengine::Device::SetResource(m_bloomRt->GetTexture(0), 3);
    renderengine::Device::SetState(m_bloomRt->GetSamplerState(0), 3);

    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    CalculateDeckShadowMatrix();
    m_visualFXParamList.Apply();

    rw::math::vpu::Vector4 uvOffset = m_main2Rt->GetHalfPixelOffset();
    helper->RenderQuad(&uvOffset);
    m_main2Rt->End(true, true, NULL);

    AutoDepthState overlayDepthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState overlayBlendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

    GPUProfile::Stop(GPUProfile::GPU_PostFX_ApplyVisualFX);
}

/**
  \brief Down-samples the main render target into the 640x360 screenshot texture (the depth of
  field target).
*/
// 0x82F282A8
void PostFX::CopyMainToScreenShot()
{
    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    m_newDepthOfFieldRt->Begin();

    renderengine::ScissorRectParameters scissorParams;
    renderengine::ViewportParameters viewportParams;
    viewportParams.SetRectangle(0, 0, 640, 360);
    scissorParams.SetRectangle(0, 0, 640, 360);
    renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);

    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);

    helper->DownSample(m_newDepthOfFieldRt, m_mainRt, renderengine::postfx::PfxHelper::METHOD_16TAP_WITH_BILINEAR, false);
    m_newDepthOfFieldRt->End(true, true, NULL);
}

/**
  \brief Copies the main render target to the device's render target (the front end path).
*/
// 0x82F19648
void PostFX::ApplyFE()
{
    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    m_deviceRt->Begin();
    rw::math::vpu::Vector4 uvScale(0.0f, 0.0f, 1.0f, 1.0f);
    rw::math::vpu::Vector4 uvTrans(0.0f, 0.0f, 0.0f, 0.0f);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);

    renderengine::Device::SetResource(m_mainRt->GetTexture(0), 0);
    renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);
    rw::math::vpu::Vector4 uvOffset = m_deviceRt->GetHalfPixelOffset();
    uvScale.SetX(1.0f);
    uvScale.SetY(1.0f);
    uvTrans.SetX(0.0f);
    uvTrans.SetY(0.0f);
    helper->RenderQuad_Transform(&uvScale, &uvTrans, &uvOffset, renderengine::postfx::PfxHelper::NORMAL);

    m_deviceRt->End(true, true, NULL);
}

/**
  \brief Runs the uber pixel program: the visual FX result, depth of field, grunge, noise and colour
  cube into the main render target, with the fish-eye constants (from ICE or the fisheye
  attributes) and the effect switches, then the cheat icon on top.
  \param activeEffects  The effects to apply (ePostEffects flags).
*/
// 0x82F19918
void PostFX::ApplyUber(PostFX::ePostEffects activeEffects)
{
    GPUProfile::Start(GPUProfile::GPU_PostFX_ApplyUber);

    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();

    m_mainRt->Begin();
    renderengine::Device::SetPixelProgram(m_uberProgram);
    renderengine::Device::SetResource(m_main2Rt->GetTexture(0), 0);
    renderengine::Device::SetState(m_main2Rt->GetSamplerState(0), 0);
    renderengine::Device::SetResource(m_newDepthOfFieldRt->GetTexture(0), 1);
    renderengine::Device::SetState(m_newDepthOfFieldRt->GetSamplerState(0), 1);
    if (m_pTexGrunge != NULL)
    {
        renderengine::Device::SetResource(m_pTexGrunge, 2);
        renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 2);
    }
    else
    {
        renderengine::Device::SetResource(m_pBlackTexture, 2);
        renderengine::Device::SetState(m_pNoiseSamplerState, 2);
    }
    renderengine::Device::SetResource(m_pNoiseTexture, 3);
    renderengine::Device::SetState(m_pNoiseSamplerState, 3);
    if (m_p3DTexture[m_uiCur3dTexture] != NULL)
    {
        renderengine::Device::SetResource(m_p3DTexture[m_uiCur3dTexture], 4);
        renderengine::Device::SetState(m_p3DSamplerState, 4);
    }

    // Next frame's luminance target; the read one is the oldest of the three.
    if (++m_iBloomRT_Render == 3)
        m_iBloomRT_Render = 0;
    m_iBloomRT_Read = m_iBloomRT_Render + 1;
    if (m_iBloomRT_Read == 3)
        m_iBloomRT_Read = 0;

    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    PostfxPresentation &postfxPresentation = Presentation::Get()->GetPostfxPresentation();
    if (postfxPresentation.IsICEPostfx())
    {
        const PostfxPresentation::ICEPostFX_t &ice = postfxPresentation.GetICEPostfx();
        m_adjust_hv_ratio = rw::math::vpu::Vector4(ice.fisheyeAdjustHRatio * 2.0f, ice.fisheyeAdjustVRatio * 2.0f, 0.0f, 0.0f);
        m_warp_vignette_power = rw::math::vpu::Vector4(ice.fisheyeWarpPower * 0.5f, ice.fisheyeVignettePower * 0.5f, 0.0f, 0.0f);
        m_warp_multiplier.SetX(ice.fisheyeWarpMultiplier);
        m_hv_upscaler = rw::math::vpu::Vector4(ice.fisheyeHUpscaler * 0.5f, ice.fisheyeVUpscaler * 0.5f, 0.0f, 0.0f);
        m_hv_warp_multiplier = rw::math::vpu::Vector4(ice.fisheyeHWarpMultiplier * ice.fisheyeWarpMultiplier, ice.fisheyeVWarpMultiplier * ice.fisheyeWarpMultiplier, 0.0f, 0.0f);
        m_vignette_multiplier.SetX(ice.fisheyeVignetteMultiplier);
    }
    else
    {
        m_adjust_hv_ratio = rw::math::vpu::Vector4(m_fishEyeAttribs.FishEye_adjust_h_ratio() * 2.0f, m_fishEyeAttribs.FishEye_adjust_v_ratio() * 2.0f, 0.0f, 0.0f);
        m_warp_vignette_power = rw::math::vpu::Vector4(m_fishEyeAttribs.FishEye_warp_power() * 0.5f, m_fishEyeAttribs.FishEye_vignette_power() * 0.5f, 0.0f, 0.0f);
        m_warp_multiplier.SetX(m_fishEyeAttribs.FishEye_warp_multiplier());
        m_hv_upscaler = rw::math::vpu::Vector4(m_fishEyeAttribs.FishEye_h_upscaler() * 0.5f, m_fishEyeAttribs.FishEye_v_upscaler() * 0.5f, 0.0f, 0.0f);
        m_hv_warp_multiplier = rw::math::vpu::Vector4(m_fishEyeAttribs.FishEye_h_warp_multiplier() * m_fishEyeAttribs.FishEye_warp_multiplier(),
                                                      m_fishEyeAttribs.FishEye_v_warp_multiplier() * m_fishEyeAttribs.FishEye_warp_multiplier(), 0.0f, 0.0f);
        m_vignette_multiplier.SetX(m_fishEyeAttribs.FishEye_vignette_multiplier());
    }

    if ((activeEffects & eFishEye) == 0)
    {
        // No warp.
        m_adjust_hv_ratio = rw::math::vpu::Vector4(1.0f, 1.0f, 0.0f, 0.0f);
        m_warp_vignette_power.SetX(1.0f);
        m_warp_multiplier.SetX(1.0f);
        m_hv_upscaler = rw::math::vpu::Vector4(1.0f, 1.0f, 0.0f, 0.0f);
        m_hv_warp_multiplier = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);
    }

    m_pixelSizeLow = m_newDepthOfFieldRt->GetInvSize();
    m_pixelSizeHigh = m_mainRt->GetInvSize();

    if ((activeEffects & eDof) != 0 && m_MainAttribs.motion_blur_enable())
        m_DOF = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    else
        m_DOF = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    if ((activeEffects & eBloom) != 0)
        m_Bloom = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    else
        m_Bloom = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    if ((activeEffects & eTint) != 0)
        m_Tint = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    else
        m_Tint = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    // Binary bug, kept: tests the array (never NULL), not the current colour cube texture.
    if (m_p3DTexture == NULL)
        m_Tint = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    m_UberParamList.Apply();
    rw::math::vpu::Vector4 uvOffset = m_deviceRt->GetHalfPixelOffset();
    helper->RenderQuad(&uvOffset);

    rw::math::vpu::Vector4 uvScale(0.15f, 0.15f, 1.0f, 1.0f);
    rw::math::vpu::Vector4 uvTrans(0.7f, 0.7f, 0.0f, 0.0f);
    AutoDepthState overlayDepthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState overlayBlendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

    if (m_pTexCheat != NULL && postfxPresentation.GetICEPostfx().cheatEnable)
    {
        renderengine::Device::SetResource(m_pTexCheat, 0);
        renderengine::Device::SetState(m_mainRt->GetSamplerState(0), 0);
        uvScale.SetX(m_CheatWatermarkAttribs.logo_scale().GetX());
        uvScale.SetY(m_CheatWatermarkAttribs.logo_scale().GetY());
        uvTrans.SetX(m_CheatWatermarkAttribs.logo_offset().GetX() * 2.0f - 1.0f);
        uvTrans.SetY(m_CheatWatermarkAttribs.logo_offset().GetY() * 2.0f - 1.0f);
        helper->RenderQuad_Transform(&uvScale, &uvTrans, NULL, renderengine::postfx::PfxHelper::NORMAL);
    }

    m_mainRt->End(true, false, NULL);

    GPUProfile::Stop(GPUProfile::GPU_PostFX_ApplyUber);
}

/**
  \brief Sets the grunge and quantise vignettes and the stencil lerp of the visual FX program from
  two postfx attribute sets blended by lerp.
  \param pFX   The first set.
  \param pFX2  The second set.
  \param lerp  The blend factor (0: pFX, 1: pFX2).
*/
// 0x82EF6780
void PostFX::SetParameters_Vignette(Attrib::Gen::postfx *pFX, Attrib::Gen::postfx *pFX2, float lerp)
{
    const float invLerp = 1.0f - lerp;

    // Radius and 1 / feather width of the grunge vignette.
    const float grungeRadius = pFX->fx_grunge_vignette_radius() * invLerp + pFX2->fx_grunge_vignette_radius() * lerp;
    float grungeWidth = pFX->fx_grunge_vignette_width() * invLerp + pFX2->fx_grunge_vignette_width() * lerp;
    if (grungeWidth < 0.0001f)
        grungeWidth = 0.0001f;
    m_grunge_vignette = rw::math::vpu::Vector4(grungeRadius, 1.0f / grungeWidth, 0.0f, 0.0f);

    m_grunge_vignette_center = rw::math::vpu::Vector4(pFX->fx_grunge_vignette_center().GetX() * invLerp + pFX2->fx_grunge_vignette_center().GetX() * lerp,
                                                      pFX->fx_grunge_vignette_center().GetY() * invLerp + pFX2->fx_grunge_vignette_center().GetY() * lerp,
                                                      pFX->fx_grunge_vignette_center().GetZ() * invLerp + pFX2->fx_grunge_vignette_center().GetZ() * lerp,
                                                      pFX->fx_grunge_vignette_center().GetW() * invLerp + pFX2->fx_grunge_vignette_center().GetW() * lerp);

    // Radius and 1 / feather width of the quantise vignette.
    const float quantiseRadius = pFX->fx_quantise_radius() * invLerp + pFX2->fx_quantise_radius() * lerp;
    float quantiseWidth = pFX->fx_quantise_width() * invLerp + pFX2->fx_quantise_width() * lerp;
    if (quantiseWidth < 0.0001f)
        quantiseWidth = 0.0001f;
    m_quantise_vignette = rw::math::vpu::Vector4(quantiseRadius, 1.0f / quantiseWidth, 0.0f, 0.0f);

    m_stencillerpmod = pFX->fx_StencilIntensity() * invLerp + pFX2->fx_StencilIntensity() * lerp;
}

/**
  \brief Builds one NIS effect from two postfx attribute sets blended by lerp (the negative switch
  from the nearer one) and makes its colour matrix and posterize constants (ApplyFX).
  \param pFX1                The first set.
  \param pFX2                The second set.
  \param lerp                The blend factor (0: pFX1, 1: pFX2).
  \param FXMatrixR           Out: row R of the colour matrix.
  \param FXMatrixG           Out: row G.
  \param FXMatrixB           Out: row B.
  \param saturate_Colour     Out: the saturate colour.
  \param saturate_Intensity  Out: the saturate intensity.
  \param postbrightness      Out: the posterize brightness.
  \param postmodulate        Out: the posterize modulation.
  \param postquantise        Out: the posterize quantise steps.
*/
// 0x82EF6E98
void PostFX::SetParameters_FX(Attrib::Gen::postfx *pFX1, Attrib::Gen::postfx *pFX2, float lerp, rw::math::vpu::Vector4 &FXMatrixR, rw::math::vpu::Vector4 &FXMatrixG, rw::math::vpu::Vector4 &FXMatrixB, rw::math::vpu::Vector4 &saturate_Colour, float &saturate_Intensity, float &postbrightness, float &postmodulate, float &postquantise)
{
    const float invLerp = 1.0f - lerp;
    NisFX_t fx;

    fx.contrast = pFX1->fx_Contrast() * invLerp + pFX2->fx_Contrast() * lerp;
    fx.brightness = pFX1->fx_Brightness() * invLerp + pFX2->fx_Brightness() * lerp;
    fx.contrastMidpoint = pFX1->fx_Contrast_Midpoint() * invLerp + pFX2->fx_Contrast_Midpoint() * lerp;
    fx.negative = (float)(invLerp <= 0.5f ? pFX2 : pFX1)->fx_Negative();
    fx.greyscale = pFX1->fx_Greyscale() * invLerp + pFX2->fx_Greyscale() * lerp;
    fx.saturateIntensity = pFX1->fx_Saturate_Intensity() * invLerp + pFX2->fx_Saturate_Intensity() * lerp;
    fx.postBrightness = pFX1->fx_PostBrightness() * invLerp + pFX2->fx_PostBrightness() * lerp;
    fx.postModulate = pFX1->fx_PostModulate() * invLerp + pFX2->fx_PostModulate() * lerp;
    fx.postQuantise = pFX1->fx_PostQuantise() * invLerp + pFX2->fx_PostQuantise() * lerp;
    fx.saturateColour = rw::math::vpu::Vector3(pFX1->fx_Saturate_Colour().x * invLerp + pFX2->fx_Saturate_Colour().x * lerp,
                                               pFX1->fx_Saturate_Colour().y * invLerp + pFX2->fx_Saturate_Colour().y * lerp,
                                               pFX1->fx_Saturate_Colour().z * invLerp + pFX2->fx_Saturate_Colour().z * lerp);

    ApplyFX(&fx, FXMatrixR, FXMatrixG, FXMatrixB, saturate_Colour, saturate_Intensity, postbrightness, postmodulate, postquantise);
}

/**
  \brief Sets the constants of every post effect program for this frame: the motion blur matrix
  (current camera against the previous one), depth of field, NIS effects, noise and vignettes (from
  the ICE presentation, or from the main postfx attributes and the visual FX animation), the replay
  effect, the stencil debug view, the camera planes and the final colour matrix.
*/
// 0x82F1A908
void PostFX::SetParameters()
{
    CameraPresentation &camera = Presentation::Get()->GetCameraPresentation();

    // Motion blur: from the current view back to the previous one.
    rw::math::vpu::Matrix44Affine camMat = camera.GetMatrix();
    rw::math::vpu::Matrix44Affine camMatOld = camera.GetMatrixPrevious();
    rw::math::vpu::Matrix44 camMat44 = ConvertToMatrix44(camMat);
    rw::math::vpu::Matrix44 camMatOld44 = ConvertToMatrix44(camMatOld);
    // Computed and dropped.
    rw::math::vpu::Matrix44 camMat44Inv = rw::math::vpu::Inverse(camMat44);
    rw::math::vpu::Matrix44 camMatOld44Inv = rw::math::vpu::Inverse(camMatOld44);
    rw::math::vpu::Matrix44 newViewMat = rw::math::vpu::Mult(camMat44, camMatOld44Inv);
    m_MotionBlurMatrix_row1 = newViewMat.GetXColumn();
    m_MotionBlurMatrix_row2 = newViewMat.GetYColumn();
    m_MotionBlurMatrix_row3 = newViewMat.GetZColumn();

    PostfxPresentation &postfxPresentation = Presentation::Get()->GetPostfxPresentation();
    PostfxPresentation::ICEPostFX_t postfxPresCopy;
    postfxPresCopy = postfxPresentation.GetICEPostfx();

    float focalPlane2;
    float farPlane;
    if (postfxPresentation.IsICEPostfx())
    {
        // Depth of field from the ICE camera.
        const float dofDepth = camera.GetDOFDepth();
        const float dofFocalDistance = camera.GetDOFFocalDistance();
        focalPlane2 = dofDepth + dofFocalDistance * 0.5f;
        farPlane = camera.GetDOFBlurFalloff() + dofFocalDistance * 0.5f + dofDepth;
        m_CoC = camera.GetDOFBlurIntensity() * 5.0f;
        m_lerpScale = m_CoC * 0.5f;
        if (m_CoC < 2.0f)
            m_CoC = 2.0f;

        const float bloomThreshold = postfxPresCopy.bloomThreshold;
        m_enableNISEffects = 1.0f;
        m_NISNearDist = postfxPresCopy.nisFarStart;
        m_NISFarDist = postfxPresCopy.nisFarEnd;
        ApplyFX(&postfxPresCopy.nisNear, m_FXMatrixR_A, m_FXMatrixG_A, m_FXMatrixB_A, m_saturate_Colour_A, m_saturate_Intensity_A, m_postbrightness_A, m_postmodulate_A, m_postquantise_A);
        ApplyFX(&postfxPresCopy.nisFar, m_FXMatrixR_B, m_FXMatrixG_B, m_FXMatrixB_B, m_saturate_Colour_B, m_saturate_Intensity_B, m_postbrightness_B, m_postmodulate_B, m_postquantise_B);

        m_grunge_vignette = rw::math::vpu::Vector4(10.0f, 0.0f, 0.0f, 0.0f);
        m_grunge_vignette_center = rw::math::vpu::Vector4(0.5f, 0.5f, 0.5f, 0.0f);
        m_quantise_vignette = rw::math::vpu::Vector4(10.0f, 0.0f, 0.0f, 0.0f);
        m_bloomMultiply = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 0.0f);
        SetBloomCoeefs(bloomThreshold, rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        SetBloomLuminanceScale(1.0f, 0.0f, 0.5f);

        // Noise: brightness 1 - intensity, colour scaled by the intensity, scrolled offset.
        postfxPresCopy.noiseIntensity = 1.0f - postfxPresCopy.noiseIntensity;
        m_NoiseBrightness1 = rw::math::vpu::Vector4(postfxPresCopy.noiseIntensity, postfxPresCopy.noiseIntensity, postfxPresCopy.noiseIntensity, 0.0f);
        m_NoiseScale1 = rw::math::vpu::Vector4(postfxPresCopy.noiseScaleX * 20.0f, postfxPresCopy.noiseScaleY * 11.25f, 0.0f, 0.0f);
        postfxPresCopy.noiseColour.SetX(postfxPresCopy.noiseColour.GetX() * (1.0f - postfxPresCopy.noiseIntensity));
        postfxPresCopy.noiseColour.SetY(postfxPresCopy.noiseColour.GetY() * (1.0f - postfxPresCopy.noiseIntensity));
        postfxPresCopy.noiseColour.SetZ(postfxPresCopy.noiseColour.GetZ() * (1.0f - postfxPresCopy.noiseIntensity));
        m_NoiseModulate1 = rw::math::vpu::Vector4(postfxPresCopy.noiseColour.GetX(), postfxPresCopy.noiseColour.GetY(), postfxPresCopy.noiseColour.GetZ(), 1.0f);

#if defined(EA_PLATFORM_XENON)
        m_NoiseOffset1 += rw::math::vpu::Vector4(postfxPresCopy.noiseScrollX, postfxPresCopy.noiseScrollY, postfxPresCopy.noiseScrollRate, 0.0f);
#else
        m_NoiseOffset1 += rw::math::vpu::Vector4(postfxPresCopy.noiseScrollX * PcFxSteps(), postfxPresCopy.noiseScrollY * PcFxSteps(), postfxPresCopy.noiseScrollRate * PcFxSteps(), 0.0f);
#endif
        if (m_NoiseOffset1.GetX() >= 1.0f)
            m_NoiseOffset1.SetX(m_NoiseOffset1.GetX() - 1.0f);
        if (m_NoiseOffset1.GetY() >= 1.0f)
            m_NoiseOffset1.SetY(m_NoiseOffset1.GetY() - 1.0f);
        if (m_NoiseOffset1.GetZ() >= 1.0f)
            m_NoiseOffset1.SetZ(m_NoiseOffset1.GetZ() - 1.0f);

        // The noise channel weights: the scroll phase (z) fades through the four channels.
        const float phase = m_NoiseOffset1.GetZ() * 4.0f;
        rw::math::vpu::Vector4 color;
        if (phase < 1.0f)
            color = rw::math::vpu::Vector4(1.0f - phase, phase, 0.0f, 0.0f);
        else if (phase < 2.0f)
            color = rw::math::vpu::Vector4(0.0f, 2.0f - phase, phase - 1.0f, 0.0f);
        else if (phase < 3.0f)
            color = rw::math::vpu::Vector4(0.0f, 0.0f, 3.0f - phase, phase - 2.0f);
        else
            color = rw::math::vpu::Vector4(phase - 3.0f, 0.0f, 0.0f, 4.0f - phase);
        m_NoiseDotP1 = color;

        m_stencillerpmod = postfxPresCopy.characterEffectMaskValue;
        m_MotionBlurIntensity = rw::math::vpu::Vector4(postfxPresCopy.motionBlurValue, 0.0f, 0.0f, 0.0f);
    }
    else
    {
        m_MotionBlurIntensity = rw::math::vpu::Vector4(m_MainAttribs.motion_blur_intensity(), 0.0f, 0.0f, 0.0f);

        // Only the far planes are used: the near blur is off (see SetLinearFocalPlanes below).
        const float nearPlane = m_MainAttribs.DOF_planes().GetX();
        const float focalPlane1 = m_MainAttribs.DOF_planes().GetY();
        focalPlane2 = m_MainAttribs.DOF_planes().GetZ();
        farPlane = m_MainAttribs.DOF_planes().GetW();
        m_CoC = m_MainAttribs.maxCoC();
        m_lerpScale = m_MainAttribs.maxCoC() * 0.5f;

        // The circle of confusion follows the tone map exposure.
        const float minExposure = m_MainAttribs.DOF_Exposure_Min_Value();
        const float minCoCExposure = m_MainAttribs.DOF_Exposure_Min_CoC();
        const float maxExposure = m_MainAttribs.DOF_Exposure_Max_Value();
        const float maxCoCExposure = m_MainAttribs.DOF_Exposure_Max_CoC();
        float exposureRange = maxExposure - minExposure;
        if (exposureRange <= 0.0f)
            exposureRange = 0.0001f;
        float exposureLerp = (m_materialModel.exposure().x - minExposure) / exposureRange;
        if (exposureLerp >= 0.0f)
        {
            if (exposureLerp > 1.0f)
                exposureLerp = 1.0f;
        }
        else
        {
            exposureLerp = 0.0f;
        }
        float cocRange = maxCoCExposure - minCoCExposure;
        if (cocRange <= 0.0f)
            cocRange = 0.0001f;
        m_CoC = cocRange * exposureLerp + minCoCExposure;

        // Read but not used.
        const float bloomThreshold = m_MainAttribs.bloom_threshold();

        m_enableNISEffects = m_NISAttribsFX_Control.aEnableNISEffects() ? 1.0f : 0.0f;
        VisualFX_Animation();
    }

    // A replay effect, unless the debug animation overrides it.
    const int replayFXState = postfxPresentation.GetReplayFXState();
    const bool debugOverride = m_debuganimAttribs.debug_overide_replay();
    if (replayFXState >= 0 && !debugOverride)
    {
        Attrib::Gen::postfx_animation *replay;
        switch (replayFXState)
        {
        case 1:
            replay = &m_replay_1;
            break;
        case 2:
            replay = &m_replay_2;
            break;
        case 3:
            replay = &m_replay_3;
            break;
        case 4:
            replay = &m_replay_4;
            break;
        case 5:
            replay = &m_replay_5;
            break;
        case 6:
            replay = &m_replay_6;
            break;
        case 7:
            replay = &m_replay_7;
            break;
        case 8:
            replay = &m_replay_8;
            break;
        case 9:
            replay = &m_replay_9;
            break;
        case 10:
            replay = &m_replay_10;
            break;
        case 0:
        default:
            replay = &m_replay_0;
            break;
        }

        PostFX_Params params_FX;
        VisualFX_Animation_Evaluate(*replay, 0.0f, params_FX);
        VisualFX_Animation_Commit(params_FX);
    }

    if (m_DebugAttribs.debug_showstencil())
        m_ShowStencil = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    else
        m_ShowStencil = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    // The near blur ramp lies behind the camera (no near blur).
    SetLinearFocalPlanes(-1000.0f, -500.0f, focalPlane2, farPlane, m_lerpScale);

    // The camera planes for turning z buffer values back into view depths.
    const float cameraNear = camera.GetNearPlane();
    const float cameraFar = camera.GetFarPlane();
    m_DOFCameraInfoX = rw::math::vpu::Vector4(-(cameraFar * cameraNear / (cameraFar - cameraNear)));
    m_DOFCameraInfoY = rw::math::vpu::Vector4(cameraFar / (cameraFar - cameraNear));

    SetFinalMatrix();
}

static cVarIntRef kGPR_PostFX("Render_x360", "kGPR_PostFX", "GPR - PostFX", 112, 26, 112, NULL);

/**
  \brief The colour cube of the district the camera is in (the world painter's colour cube layer).
  \return  The colour cube index (as LoadColourCubes loads them), or -1 when the layer names none.
*/
// 0x82F09BF8
int PostFX::GetColourCubeIndexFromViewPosition()
{
    const rw::math::vpu::Vector4 &viewPos = RenderMan::Get()->GetRenderParams().vViewPos;
    rw::math::vpu::Vector2 vPosXZ(viewPos.GetX(), viewPos.GetZ());

    WorldPainter::LayerMan &layerMan = TheSimulation::Get().GetWorldPainter();

    // The layer's keys of the colour cubes: StringToKey of each cube's name.
    unsigned __int64 aKeys[9];
    aKeys[0] = 0x2D383845689B9F4Aull;   // "cc_danny"
    aKeys[1] = 0x63A53C7F253025F7ull;   // "cc_financial"
    aKeys[2] = 0xD4F8B798F4FD9C7Aull;   // "cc_oldtown"
    aKeys[3] = 0xD49B542CDF915EB1ull;   // "cc_outskirts"
    aKeys[4] = 0xB89404211ECB4A77ull;   // "cc_park"
    aKeys[5] = 0xF2856E0DCB7B03A0ull;   // "cc_planb"
    aKeys[6] = 0x4864D5FD90D078DAull;   // "cc_suburbs"
    aKeys[7] = 0x06110B6FA4753C77ull;   // "cc_urbanrez"
    aKeys[8] = 0x787B79FAB71A3E98ull;   // "cc_xgames"

    const unsigned __int64 key = layerMan.GetAttribData(WorldPainter::eColorCube, vPosXZ, NULL);
    for (unsigned int i = 0; i < 9; ++i)
    {
        if (key == aKeys[i])
            return i;
    }
    return -1;
}

/**
  \brief Starts or steps the colour cube blend: when the camera enters another district, blends from
  the current district's cube to the new one over 1 / BLEND_INC frames, into the next of the three
  volume textures.
*/
// 0x82F1BB40
void PostFX::UpdateColourCubeBegin()
{
    static float BLEND_INC = 0.001f;

    const int cubeIndex = GetColourCubeIndexFromViewPosition();
    if (cubeIndex == -1)
        return;

    switch (m_eColourCubeState)
    {
    case E_COLOURCUBE_WAITING:
        if (m_iCubeDistrictCurrent != cubeIndex)
        {
            m_iCubeDistrictTarget = cubeIndex;
            if (m_iCubeDistrictCurrent == -1)
            {
                // No cube yet: start the new one almost fully blended in.
                m_iCubeDistrictCurrent = cubeIndex;
                m_fColourCubeBlend = 1.0f - BLEND_INC * 2.0f;
            }
            else
            {
                m_fColourCubeBlend = 0.0f;
            }
            m_eColourCubeState = E_COLOURCUBE_TOGGLE;
        }
        break;

    case E_COLOURCUBE_TOGGLE:
        ColourCubeManager::SetBlendFactor(m_fColourCubeBlend, 0);
        ColourCubeManager::SetBlendFactor(1.0f - m_fColourCubeBlend, 1);
        ColourCubeManager::SetData(m_ColourCubeData[m_iCubeDistrictTarget], 0);
        ColourCubeManager::SetData(m_ColourCubeData[m_iCubeDistrictCurrent], 1);
        if (!ColourCubeManager::CubeLocked())
            ColourCubeManager::BlendBegin(m_p3DTexture[m_uiCur3dTexture]);
        m_eColourCubeState = E_COLOURCUBE_BLENDING;
        break;

    case E_COLOURCUBE_BLENDING:
        ColourCubeManager::SetBlendFactor(m_fColourCubeBlend, 0);
        ColourCubeManager::SetBlendFactor(1.0f - m_fColourCubeBlend, 1);
#if defined(EA_PLATFORM_XENON)
        m_fColourCubeBlend += BLEND_INC;
#else
        m_fColourCubeBlend += BLEND_INC * PcFxSteps();
#endif
        if (m_fColourCubeBlend < 1.0f)
        {
            if (!ColourCubeManager::CubeLocked())
            {
                m_uiCur3dTexture = (m_uiCur3dTexture + 1) % 3;
                ColourCubeManager::BlendBegin(m_p3DTexture[m_uiCur3dTexture]);
            }
        }
        else
        {
            m_iCubeDistrictCurrent = m_iCubeDistrictTarget;
            m_eColourCubeState = E_COLOURCUBE_WAITING;
        }
        break;
    }
}

/**
  \brief Loads the colour cubes of the nine districts (data\colourcubes\cc_*.rgb).
*/
// 0x82F09E58
void PostFX::LoadColourCubes()
{
    char filename[9][256] =
    {
        "cc_danny.rgb",
        "cc_financial.rgb",
        "cc_oldtown.rgb",
        "cc_outskirts.rgb",
        "cc_park.rgb",
        "cc_planb.rgb",
        "cc_suburbs.rgb",
        "cc_urbanrez.rgb",
        "cc_xgames.rgb",
    };

    for (int i = 0; i < 9; ++i)
    {
        char buffer[256];
        unsigned int size;

        xcore::ConvertSlashes("data\\colourcubes\\", buffer);
        strcat(buffer, filename[i]);
        m_ColourCubeData[i] = FileLoaderSingleton::Get().SyncLoad(buffer, &size, EA::Allocator::MEM_PERM, 128, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_PostFX));
    }
}

/**
  \brief Frees the colour cubes.
*/
// 0x82F0A168
void PostFX::UnloadColourCubes()
{
    for (int i = 0; i < 9; ++i)
    {
        TheXAllocator::Get().GetCoreAllocator(kMemCategory_PostFX).Free(m_ColourCubeData[i], 0);
    }
}

/**
  \brief Runs the post-processing pass on the rendered scene and presents it on the device's render
  target (the front end path only copies the scene).
  \param activeEffects  The effects to apply (ePostEffects flags).
*/
// 0x82F28408
void PostFX::Apply(PostFX::ePostEffects activeEffects)
{
    m_InScreenShotMode = true;
    StateShadow::FlushStates();
#if !defined(EA_PLATFORM_XENON)
    PcFxUpdateSteps();
#endif

    if (activeEffects == eFE)
    {
        ApplyFE();
        return;
    }

    SetParameters();
    if ((activeEffects & eDof) == 0)
        m_MotionBlurIntensity = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);
#if !defined(EA_PLATFORM_XENON)
    // PC: depth of field off (video.ini depth_of_field): visual FX's depth of field weight is 0, so uberPostFX takes
    // the half size buffer only where motion blur weighs it in (nowhere with motion blur off too).
    const bool pcDepthOfField = sk8pc::GetOptions().depthOfField;
    if (!pcDepthOfField)
        m_lerpScale = 0.0f;
#endif

    // The pixel shader GPR share of the post effects.
    const int pixelGPRs = (int)kGPR_PostFX;
    renderengine::Device::GetD3DDevice()->SetShaderGPRAllocation(0, 128 - pixelGPRs, pixelGPRs);

    if ((activeEffects & eBloom) != 0)
        GenerateBloomBuffers();
    ApplyVisualFX(activeEffects);
    if ((activeEffects & eDof) != 0)
        GenerateDOFMotionBlurBuffers();
#if !defined(EA_PLATFORM_XENON)
    // PC: motion blur off (debug menu kbEnableDof, video.ini motion_blur) still renders the depth of field buffer.
    // uberPostFX blends towards it by visual FX's depth of field weight either way; without this it holds the
    // previous frame's DownsampleForScreenshot, a shrunken copy of the picture fed back into the top left (the
    // console code has the same bug, reachable there only through the debug menu). Both off: no buffer, weight 0.
    else if (pcDepthOfField)
        GenerateDOFBuffers();
#endif
    ApplyUber(activeEffects);
    if (m_DebugAttribs.debug_showprocess())
        Debug_DrawBloomProcess();
    DownsampleForScreenshot();
    Blit_ToDeviceRT();

    AutoBlendState alphaTestState(States::AlphaBlendDisabled_AlphaTestEnabled);
    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

    renderengine::Device::SetState(renderengine::Device::GetDefaultRenderTargetState());
    renderengine::ScissorRectParameters scissorParams;
    renderengine::ViewportParameters viewportParams;
    viewportParams.SetRectangle(0, 0, GfxMan->GetScreenWidth(), GfxMan->GetScreenHeight());
    scissorParams.SetRectangle(0, 0, GfxMan->GetScreenWidth(), GfxMan->GetScreenHeight());
    renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    StateShadow::FlushStates();
    GfxMan->Dirty();

    if ((activeEffects & eTint) != 0 && ColourCubeManager::CubeLocked())
        ColourCubeManager::BlendEnd();
}

/**
  \brief Waits for a running colour cube blend to finish.
*/
// 0x82EF75F8
void PostFX::UpdateColourCubeEnd()
{
    if (ColourCubeManager::CubeLocked())
        ColourCubeManager::BlendEnd();
}

/**
  \brief Evaluates every graph of a visual FX animation attribute set at one point of the animation.
  \param attrib    The animation's attributes.
  \param fAnimVal  Where on the graphs.
  \param params    Out: the effect parameters.
*/
// 0x82EE60F8
void PostFX::VisualFX_Animation_Evaluate(Attrib::Gen::postfx_animation &attrib, float fAnimVal, PostFX_Params &params)
{
    params.fx_near.contrast = attrib.near_contrast().Evaluate(fAnimVal);
    params.fx_near.brightness = attrib.near_brightness().Evaluate(fAnimVal);
    params.fx_near.contrastMidpoint = attrib.near_contrast_midpoint().Evaluate(fAnimVal);
    params.fx_near.negative = (float)(attrib.near_negative().Evaluate(fAnimVal) > 0.5f);
    params.fx_near.greyscale = attrib.near_greyscale().Evaluate(fAnimVal);
    params.fx_near.saturateIntensity = attrib.near_colour_intensity().Evaluate(fAnimVal);
    params.fx_near.postBrightness = attrib.near_post_brightness().Evaluate(fAnimVal);
    params.fx_near.postModulate = attrib.near_post_modulate().Evaluate(fAnimVal);
    params.fx_near.postQuantise = attrib.near_post_quantize().Evaluate(fAnimVal);
    params.fx_near.saturateColour = rw::math::vpu::Vector3(attrib.near_colour_red().Evaluate(fAnimVal),
                                                           attrib.near_colour_green().Evaluate(fAnimVal),
                                                           attrib.near_colour_blue().Evaluate(fAnimVal));

    params.fx_far.contrast = attrib.far_contrast().Evaluate(fAnimVal);
    params.fx_far.brightness = attrib.far_brightness().Evaluate(fAnimVal);
    params.fx_far.contrastMidpoint = attrib.far_contrast_midpoint().Evaluate(fAnimVal);
    params.fx_far.negative = (float)(attrib.far_negative().Evaluate(fAnimVal) > 0.5f);
    params.fx_far.greyscale = attrib.far_greyscale().Evaluate(fAnimVal);
    params.fx_far.saturateIntensity = attrib.far_colour_intensity().Evaluate(fAnimVal);
    params.fx_far.postBrightness = attrib.far_post_brightness().Evaluate(fAnimVal);
    params.fx_far.postModulate = attrib.far_post_modulate().Evaluate(fAnimVal);
    params.fx_far.postQuantise = attrib.far_post_quantize().Evaluate(fAnimVal);
    params.fx_far.saturateColour = rw::math::vpu::Vector3(attrib.far_colour_red().Evaluate(fAnimVal),
                                                          attrib.far_colour_green().Evaluate(fAnimVal),
                                                          attrib.far_colour_blue().Evaluate(fAnimVal));

    // Radius and 1 / feather width of the vignettes.
    params.Grunge_radius = attrib.common_grunge_vignette_radius().Evaluate(fAnimVal);
    float grungeWidth = attrib.common_grunge_vignette_width().Evaluate(fAnimVal);
    if (grungeWidth < 0.0001f)
        grungeWidth = 0.0001f;
    params.Grunge_feather = 1.0f / grungeWidth;
    params.Grunge_CentreX = attrib.common_grunge_vignette_centreX().Evaluate(fAnimVal);
    params.Grunge_CentreY = attrib.common_grunge_vignette_centreY().Evaluate(fAnimVal);
    params.Quantise_radius = attrib.common_quantize_radius().Evaluate(fAnimVal);
    float quantiseWidth = attrib.common_quantize_width().Evaluate(fAnimVal);
    if (quantiseWidth < 0.0001f)
        quantiseWidth = 0.0001f;
    params.Quantise_feather = 1.0f / quantiseWidth;

    params.NIS_NearDist = attrib.common_near_dist().Evaluate(fAnimVal);
    params.NIS_FarDist = attrib.common_far_dist().Evaluate(fAnimVal);
    params.Bloom_Threshold = attrib.bloom_threshold().Evaluate(fAnimVal);
    params.Bloom_Low = attrib.bloom_multiply_low().Evaluate(fAnimVal);
    params.Bloom_Med = attrib.bloom_multiply_med().Evaluate(fAnimVal);
    params.Bloom_High = attrib.bloom_multiply_high().Evaluate(fAnimVal);
    params.Noise_Modulate_Red = attrib.noise_modulate_red().Evaluate(fAnimVal);
    params.Noise_Modulate_Green = attrib.noise_modulate_green().Evaluate(fAnimVal);
    params.Noise_Modulate_Blue = attrib.noise_modulate_blue().Evaluate(fAnimVal);
    params.Noise_Brightness_Red = attrib.noise_brightness_red().Evaluate(fAnimVal);
    params.Noise_Brightness_Green = attrib.noise_brightness_green().Evaluate(fAnimVal);
    params.Noise_Brightness_Blue = attrib.noise_brightness_blue().Evaluate(fAnimVal);
    params.Noise_ScaleX = attrib.noise_scale_x().Evaluate(fAnimVal) * 20.0f;
    params.Noise_ScaleY = attrib.noise_scale_y().Evaluate(fAnimVal) * 11.25f;
    params.Noise_ScrollX = attrib.noise_scroll_x().Evaluate(fAnimVal);
    params.Noise_ScrollY = attrib.noise_scroll_y().Evaluate(fAnimVal);
    params.Noise_ScrollTime = attrib.noise_scroll_time().Evaluate(fAnimVal);
    params.StencilLerp_Mod = attrib.common_stencil_modulate().Evaluate(fAnimVal);
}

/**
  \brief Blends two sets of effect parameters.
  \param paramsOut  Out: params1 * Blend + params2 * (1 - Blend).
  \param params1    The first set.
  \param params2    The second set.
  \param Blend      The weight of params1.
*/
// 0x82EF7618
void PostFX::VisualFX_Animation_Blend(PostFX_Params &paramsOut, PostFX_Params &params1, PostFX_Params &params2, float Blend)
{
    const float invBlend = 1.0f - Blend;

    paramsOut.fx_near.contrast = params2.fx_near.contrast * invBlend + params1.fx_near.contrast * Blend;
    paramsOut.fx_near.brightness = params1.fx_near.brightness * Blend + params2.fx_near.brightness * invBlend;
    paramsOut.fx_near.contrastMidpoint = params2.fx_near.contrastMidpoint * invBlend + params1.fx_near.contrastMidpoint * Blend;
    paramsOut.fx_near.negative = params2.fx_near.negative * invBlend + params1.fx_near.negative * Blend;
    paramsOut.fx_near.greyscale = params2.fx_near.greyscale * invBlend + params1.fx_near.greyscale * Blend;
    paramsOut.fx_near.saturateIntensity = params2.fx_near.saturateIntensity * invBlend + params1.fx_near.saturateIntensity * Blend;
    paramsOut.fx_near.postBrightness = params2.fx_near.postBrightness * invBlend + params1.fx_near.postBrightness * Blend;
    paramsOut.fx_near.postModulate = params2.fx_near.postModulate * invBlend + params1.fx_near.postModulate * Blend;
    paramsOut.fx_near.postQuantise = params2.fx_near.postQuantise * invBlend + params1.fx_near.postQuantise * Blend;
    paramsOut.fx_near.saturateColour = rw::math::vpu::Vector3(params1.fx_near.saturateColour.GetX() * Blend + params2.fx_near.saturateColour.GetX() * invBlend,
                                                              params1.fx_near.saturateColour.GetY() * Blend + params2.fx_near.saturateColour.GetY() * invBlend,
                                                              params1.fx_near.saturateColour.GetZ() * Blend + params2.fx_near.saturateColour.GetZ() * invBlend);

    paramsOut.fx_far.contrast = params2.fx_far.contrast * invBlend + params1.fx_far.contrast * Blend;
    paramsOut.fx_far.brightness = params2.fx_far.brightness * invBlend + params1.fx_far.brightness * Blend;
    paramsOut.fx_far.contrastMidpoint = params2.fx_far.contrastMidpoint * invBlend + params1.fx_far.contrastMidpoint * Blend;
    paramsOut.fx_far.negative = params2.fx_far.negative * invBlend + params1.fx_far.negative * Blend;
    paramsOut.fx_far.greyscale = params2.fx_far.greyscale * invBlend + params1.fx_far.greyscale * Blend;
    paramsOut.fx_far.saturateIntensity = params2.fx_far.saturateIntensity * invBlend + params1.fx_far.saturateIntensity * Blend;
    paramsOut.fx_far.postBrightness = params2.fx_far.postBrightness * invBlend + params1.fx_far.postBrightness * Blend;
    paramsOut.fx_far.postModulate = params2.fx_far.postModulate * invBlend + params1.fx_far.postModulate * Blend;
    paramsOut.fx_far.postQuantise = params2.fx_far.postQuantise * invBlend + params1.fx_far.postQuantise * Blend;
    paramsOut.fx_far.saturateColour = rw::math::vpu::Vector3(params1.fx_far.saturateColour.GetX() * Blend + params2.fx_far.saturateColour.GetX() * invBlend,
                                                             params1.fx_far.saturateColour.GetY() * Blend + params2.fx_far.saturateColour.GetY() * invBlend,
                                                             params1.fx_far.saturateColour.GetZ() * Blend + params2.fx_far.saturateColour.GetZ() * invBlend);

    paramsOut.Grunge_radius = params2.Grunge_radius * invBlend + params1.Grunge_radius * Blend;
    paramsOut.Grunge_feather = params2.Grunge_feather * invBlend + params1.Grunge_feather * Blend;
    paramsOut.Grunge_CentreX = params2.Grunge_CentreX * invBlend + params1.Grunge_CentreX * Blend;
    paramsOut.Grunge_CentreY = params2.Grunge_CentreY * invBlend + params1.Grunge_CentreY * Blend;
    paramsOut.Quantise_radius = params2.Quantise_radius * invBlend + params1.Quantise_radius * Blend;
    paramsOut.Quantise_feather = params2.Quantise_feather * invBlend + params1.Quantise_feather * Blend;
    paramsOut.NIS_NearDist = params2.NIS_NearDist * invBlend + params1.NIS_NearDist * Blend;
    paramsOut.NIS_FarDist = params2.NIS_FarDist * invBlend + params1.NIS_FarDist * Blend;
    paramsOut.Bloom_Threshold = params2.Bloom_Threshold * invBlend + params1.Bloom_Threshold * Blend;
    paramsOut.Bloom_Low = params2.Bloom_Low * invBlend + params1.Bloom_Low * Blend;
    paramsOut.Bloom_Med = params2.Bloom_Med * invBlend + params1.Bloom_Med * Blend;
    paramsOut.Bloom_High = params2.Bloom_High * invBlend + params1.Bloom_High * Blend;
    paramsOut.Noise_Modulate_Red = params2.Noise_Modulate_Red * invBlend + params1.Noise_Modulate_Red * Blend;
    paramsOut.Noise_Modulate_Green = params2.Noise_Modulate_Green * invBlend + params1.Noise_Modulate_Green * Blend;
    paramsOut.Noise_Modulate_Blue = params2.Noise_Modulate_Blue * invBlend + params1.Noise_Modulate_Blue * Blend;
    paramsOut.Noise_Brightness_Red = params2.Noise_Brightness_Red * invBlend + params1.Noise_Brightness_Red * Blend;
    paramsOut.Noise_Brightness_Green = params2.Noise_Brightness_Green * invBlend + params1.Noise_Brightness_Green * Blend;
    paramsOut.Noise_Brightness_Blue = params2.Noise_Brightness_Blue * invBlend + params1.Noise_Brightness_Blue * Blend;
    paramsOut.Noise_ScaleX = params2.Noise_ScaleX * invBlend + params1.Noise_ScaleX * Blend;
    paramsOut.Noise_ScaleY = params2.Noise_ScaleY * invBlend + params1.Noise_ScaleY * Blend;
    paramsOut.Noise_ScrollX = params2.Noise_ScrollX * invBlend + params1.Noise_ScrollX * Blend;
    paramsOut.Noise_ScrollY = params2.Noise_ScrollY * invBlend + params1.Noise_ScrollY * Blend;
    paramsOut.Noise_ScrollTime = params2.Noise_ScrollTime * invBlend + params1.Noise_ScrollTime * Blend;
    paramsOut.StencilLerp_Mod = params2.StencilLerp_Mod * invBlend + params1.StencilLerp_Mod * Blend;
}

/**
  \brief Sets the program constants of a set of effect parameters (far effect into set A, near
  effect into set B, vignettes, NIS distances, bloom and noise).
  \param params  The parameters.
*/
// 0x82EF7D48
void PostFX::VisualFX_Animation_Commit(PostFX_Params &params)
{
    ApplyFX(&params.fx_far, m_FXMatrixR_A, m_FXMatrixG_A, m_FXMatrixB_A, m_saturate_Colour_A, m_saturate_Intensity_A, m_postbrightness_A, m_postmodulate_A, m_postquantise_A);
    ApplyFX(&params.fx_near, m_FXMatrixR_B, m_FXMatrixG_B, m_FXMatrixB_B, m_saturate_Colour_B, m_saturate_Intensity_B, m_postbrightness_B, m_postmodulate_B, m_postquantise_B);

    m_grunge_vignette = rw::math::vpu::Vector4(params.Grunge_radius, params.Grunge_feather, 0.0f, 0.0f);
    m_grunge_vignette_center = rw::math::vpu::Vector4(params.Grunge_CentreX, params.Grunge_CentreY, 0.0f, 0.0f);
    m_quantise_vignette = rw::math::vpu::Vector4(params.Quantise_radius, params.Quantise_feather, 0.0f, 0.0f);
    m_NISFarDist = params.NIS_FarDist;
    m_NISNearDist = params.NIS_NearDist;
    SetBloomCoeefs(params.Bloom_Threshold, rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    SetBloomLuminanceScale(1.0f, 0.0f, 0.5f);
    m_bloomMultiply = rw::math::vpu::Vector4(params.Bloom_Low, params.Bloom_Med, params.Bloom_High, 0.0f);

    m_NoiseModulate1 = rw::math::vpu::Vector4(params.Noise_Modulate_Red, params.Noise_Modulate_Green, params.Noise_Modulate_Blue, 0.0f);
    m_NoiseBrightness1 = rw::math::vpu::Vector4(params.Noise_Brightness_Red, params.Noise_Brightness_Green, params.Noise_Brightness_Blue, 0.0f);
    m_NoiseScale1 = rw::math::vpu::Vector4(params.Noise_ScaleX, params.Noise_ScaleY, 0.0f, 0.0f);
#if defined(EA_PLATFORM_XENON)
    m_NoiseOffset1 += rw::math::vpu::Vector4(params.Noise_ScrollX, params.Noise_ScrollY, params.Noise_ScrollTime, 0.0f);
#else
    m_NoiseOffset1 += rw::math::vpu::Vector4(params.Noise_ScrollX * PcFxSteps(), params.Noise_ScrollY * PcFxSteps(), params.Noise_ScrollTime * PcFxSteps(), 0.0f);
#endif
    if (m_NoiseOffset1.GetX() >= 1.0f)
        m_NoiseOffset1.SetX(m_NoiseOffset1.GetX() - 1.0f);
    if (m_NoiseOffset1.GetY() >= 1.0f)
        m_NoiseOffset1.SetY(m_NoiseOffset1.GetY() - 1.0f);
    if (m_NoiseOffset1.GetZ() >= 1.0f)
        m_NoiseOffset1.SetZ(m_NoiseOffset1.GetZ() - 1.0f);

    // The noise channel weights: the scroll phase (z) fades through the four channels.
    const float phase = m_NoiseOffset1.GetZ() * 4.0f;
    rw::math::vpu::Vector4 color;
    if (phase < 1.0f)
        color = rw::math::vpu::Vector4(1.0f - phase, phase, 0.0f, 0.0f);
    else if (phase < 2.0f)
        color = rw::math::vpu::Vector4(0.0f, 2.0f - phase, phase - 1.0f, 0.0f);
    else if (phase < 3.0f)
        color = rw::math::vpu::Vector4(0.0f, 0.0f, 3.0f - phase, phase - 2.0f);
    else
        color = rw::math::vpu::Vector4(phase - 3.0f, 0.0f, 0.0f, 4.0f - phase);
    m_NoiseDotP1 = color;

    m_stencillerpmod = params.StencilLerp_Mod;
}

/**
  \brief Debug overlay of the tone map, luminance targets, fun meter and the visual FX animation
  state.
*/
// 0x82F3C7F8
void PostFX::DEBUG_Show_VisualFX_State()
{
    VisualDirector::VDReaderData vdData(Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData());

#line 3284
    XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);

    cFont *font = GfxMan->fontMan->GetDebugFont();
    font->SetColor(xcore::tRGBA::kWhite);
    font->SetDrawShadow(true);
    font->Printf(1000.0f, 220.0f, "Curr Exposure = %1.2f", m_tonemap_CurrExposure);
    font->Printf(1000.0f, 240.0f, "Curr Luminance= %1.2f", m_tonemap_CurrLuminance);
    font->Printf(1000.0f, 260.0f, "Target ID= %d, %d", m_iBloomRT_Render, m_iBloomRT_Read);

    // The fun meter as a row of ten marks.
    const float funPercent = vdData.fFunMeter * 100.0f;
    font->Printf(1000.0f, 280.0f, "Funometer = %1.2f", vdData.fFunMeter);
    for (int x = 1000; x < 1100; x += 10)
    {
        if (funPercent <= (float)(x - 990))
            font->Printf((float)x, 280.0f, ".");
        else
            font->Printf((float)x, 280.0f, "*");
    }
    font->SetDrawShadow(false);

    if (m_VisFX_State == VISFX_Bail)
    {
        font->Printf(1000.0f, 300.0f, "BAIL - VisFX");
        font->Printf(1000.0f, 320.0f, "Game Blend  = %1.2f", m_blend_game);
        font->Printf(1000.0f, 340.0f, "Pain Blend  = %1.2f", m_blend_pain);
        font->Printf(1000.0f, 360.0f, "Rest Blend   = %1.2f", m_blend_rest);
        font->Printf(1000.0f, 400.0f, "Severity = %1.2f", vdData.fBailSeverity);
        font->Printf(1000.0f, 420.0f, "Head Impact Force= %1.2f", vdData.fHeadImpactForce);
        font->Printf(1000.0f, 440.0f, "Time in Recovery = %1.2f", m_time_in_recovery);
    }

    if (m_VisFX_State == VISFX_PB)
    {
        font->Printf(1000.0f, 300.0f, "PB - VisFX");
        font->Printf(1000.0f, 320.0f, "Game Blend  = %1.2f", m_blend_game);
        font->Printf(1000.0f, 340.0f, "Sin blend = %1.2f", m_PB_sinBlend);
        font->Printf(1000.0f, 360.0f, "%         = %1.2f", m_PB_normTime);
    }

    if (m_VisFX_State == VISFX_CHALLENGE_COMPLETED)
    {
        font->Printf(1000.0f, 300.0f, "Challenge Complete - VisFX");
        font->Printf(1000.0f, 320.0f, "Game Blend  = %1.2f", m_blend_game);
        font->Printf(1000.0f, 340.0f, "Norm Time = %1.2f", m_normTime);
    }

    font->SetDrawShadow(false);
}

/**
  \brief Plays the visual FX animation the debug attributes select at their debug time.
  \return  true when the debug override is on (the effect parameters are set).
*/
// 0x82EF8368
bool PostFX::VisualFX_Animation_DEBUGOVERIDE()
{
    static float SinVal;

    const int debugOveride = m_debuganimAttribs.debug_overide();
    if (debugOveride == 0)
        return false;

    PostFX_Params params;
    switch (debugOveride)
    {
    case 1:
        VisualFX_Animation_Evaluate(m_bail_fall, m_debuganimAttribs.debug_time(), params);
        break;
    case 2:
        VisualFX_Animation_Evaluate(m_bail_pain, m_debuganimAttribs.debug_time(), params);
        break;
    case 3:
        VisualFX_Animation_Evaluate(m_bail_impact, m_debuganimAttribs.debug_time(), params);
        break;
    case 4:
        VisualFX_Animation_Evaluate(m_bail_rest, m_debuganimAttribs.debug_time(), params);
        break;
    case 6:
        VisualFX_Animation_Evaluate(m_gameAttribs, m_debuganimAttribs.debug_time(), params);
        break;
    case 7:
        VisualFX_Animation_Evaluate(m_outofboundsAttribs, m_debuganimAttribs.debug_time(), params);
        break;
    case 8:
        VisualFX_Animation_Evaluate(m_pb_intro, m_debuganimAttribs.debug_time(), params);
        break;
    case 9:
        {
            // The personal best sine, between its two ends.
            PostFX_Params params_PB_Min;
            PostFX_Params params_PB_Max;
            VisualFX_Animation_Evaluate(m_pb_sine, 0.0f, params_PB_Min);
            VisualFX_Animation_Evaluate(m_pb_sine, 1.0f, params_PB_Max);
#if defined(EA_PLATFORM_XENON)
            SinVal += m_pb_control.pb_sin_freq() * 6.28f * 0.033333335f;
#else
            SinVal += m_pb_control.pb_sin_freq() * 6.28f * 0.033333335f * PcFxSteps();
#endif
            if (SinVal >= 3.1415927f)
                SinVal -= 3.1415927f;
            VisualFX_Animation_Blend(params, params_PB_Min, params_PB_Max, rw::math::vpu::Sin(SinVal));
            VisualFX_Animation_Commit(params);
            return true;
        }
    case 10:
        VisualFX_Animation_Evaluate(m_pb_acheived, m_debuganimAttribs.debug_time(), params);
        break;
    case 11:
        VisualFX_Animation_Evaluate(m_challenge_completed, m_debuganimAttribs.debug_time(), params);
        break;
    default:
        VisualFX_Animation_Evaluate(m_gameAttribs, m_debuganimAttribs.debug_time(), params);
        break;
    }

    VisualFX_Animation_Commit(params);
    return true;
}

/**
  \brief The personal best visual FX: the intro while the attempt is under the record, then the
  pulsing sine, blended into the achieved effect once the record is set.
  \param pPB  The personal best.
*/
// 0x82F0A510
void PostFX::VisualFX_Animation_PB(Sk8::VisualDirector::VD_PersonalBestInfo &pPB)
{
    static float SinVal;

    VisualDirector::VDReaderData vdData(Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData());
    m_VisFX_State = VISFX_PB;
    m_PB_normTime = pPB.mNormalizedUntilBroken;

    if (m_PB_normTime >= 1.0f)
    {
        PostFX_Params params_PB_Min;
        PostFX_Params params_PB_Max;
        VisualFX_Animation_Evaluate(m_pb_sine, 0.0f, params_PB_Min);
        VisualFX_Animation_Evaluate(m_pb_sine, 1.0f, params_PB_Max);

#if defined(EA_PLATFORM_XENON)
        SinVal += m_pb_control.pb_sin_freq() * 6.28f * 0.033333335f;
#else
        SinVal += m_pb_control.pb_sin_freq() * 6.28f * 0.033333335f * PcFxSteps();
#endif
        if (SinVal >= 3.1415927f)
            SinVal -= 3.1415927f;

        float timeBroken = pPB.mTimeInPBBroken;
        if (timeBroken >= 0.0f)
        {
            if (timeBroken > 1.0f)
                timeBroken = 1.0f;
        }
        else
        {
            timeBroken = 0.0f;
        }

        // The sine around 0.5, its amplitude growing after the record is broken.
        m_PB_sinBlend = rw::math::vpu::Sin(SinVal) * 0.5f * m_pb_control.pb_sine_amplitude().Evaluate(timeBroken) + 0.5f;
        if (pPB.mRecorded)
            m_PB_sinBlend = rw::math::vpu::Sin(SinVal) * 0.5f * m_pb_control.pb_sine_amplitude().Evaluate(1.0f) + 0.5f;

        PostFX_Params params_PB_SinBlend;
        VisualFX_Animation_Blend(params_PB_SinBlend, params_PB_Min, params_PB_Max, m_PB_sinBlend);
        if (!pPB.mRecorded)
        {
            VisualFX_Animation_Commit(params_PB_SinBlend);
        }
        else
        {
            float startTime = m_pb_acheived.aaaStartTime();
            float endTime = m_pb_acheived.aabEndTime();
            if (endTime <= startTime)
                endTime = startTime + 0.0001f;
            float recordedTime = (pPB.mTimeInPBRecorded - startTime) / (endTime - startTime);
            if (recordedTime >= 0.0f)
            {
                if (recordedTime > 1.0f)
                    recordedTime = 1.0f;
            }
            else
            {
                recordedTime = 0.0f;
            }

            PostFX_Params params_PB_Recorded;
            VisualFX_Animation_Evaluate(m_pb_acheived, recordedTime, params_PB_Recorded);
            PostFX_Params params_PB_Sine_Achieved_Blend;
            VisualFX_Animation_Blend(params_PB_Sine_Achieved_Blend, params_PB_SinBlend, params_PB_Recorded, m_pb_control.pb_sine_to_achieved_blend().Evaluate(recordedTime));
            VisualFX_Animation_Commit(params_PB_Sine_Achieved_Blend);
        }
    }
    else
    {
        PostFX_Params params_Game;
        PostFX_Params params_PB_Intro;
        VisualFX_Animation_Evaluate(m_gameAttribs, vdData.fFunMeterForRender, params_Game);
        VisualFX_Animation_Evaluate(m_pb_intro, m_PB_normTime, params_PB_Intro);
        m_blend_game = m_pb_control.pb_game_to_intro_blend().Evaluate(m_PB_normTime);

        PostFX_Params params_Game_Intro_Blend;
        VisualFX_Animation_Blend(params_Game_Intro_Blend, params_Game, params_PB_Intro, m_blend_game);
        VisualFX_Animation_Commit(params_Game_Intro_Blend);
    }
}

/**
  \brief The challenge completed visual FX, blended in from the game effect.
*/
// 0x82F0AAD0
void PostFX::VisualFX_Animation_ChallengeCompleted()
{
    VisualDirector::VDReaderData vdData(Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData());
    m_VisFX_State = VISFX_CHALLENGE_COMPLETED;

    PostFX_Params params_Game;
    VisualFX_Animation_Evaluate(m_gameAttribs, vdData.fFunMeterForRender, params_Game);

    const float startTime = m_challenge_completed.aaaStartTime();
    float endTime = m_challenge_completed.aabEndTime();
    if (endTime <= startTime)
        endTime = startTime + 0.0001f;
    float normTime = (vdData.sChallengeInfo.mNormalizedChallengeValue - startTime) / (endTime - startTime);
    if (normTime < 0.0f)
        normTime = 0.0f;
    else if (normTime > 1.0f)
        normTime = 1.0f;
    m_normTime = normTime;

    PostFX_Params params_Challenge;
    VisualFX_Animation_Evaluate(m_challenge_completed, normTime, params_Challenge);
    m_blend_game = m_challenge_completed_control.challenge_completed_game_blend().Evaluate(m_normTime);

    PostFX_Params params_Game_Blend;
    VisualFX_Animation_Blend(params_Game_Blend, params_Game, params_Challenge, m_blend_game);
    VisualFX_Animation_Commit(params_Game_Blend);
}

/**
  \brief The bail visual FX: the game effect blended through the fall, pain, head impact and rest
  effects as the bail goes on.
*/
// 0x82F0ACE0
void PostFX::VisualFX_Animation_Bail()
{
    VisualDirector::VDReaderData vdData(Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData());
    m_VisFX_State = VISFX_Bail;

    PostFX_Params params_Game;
    VisualFX_Animation_Evaluate(m_gameAttribs, vdData.fFunMeterForRender, params_Game);

    // Fall: by the time in the bail.
    float startTime = m_bail_fall.aaaStartTime();
    float endTime = m_bail_fall.aabEndTime();
    if (endTime <= startTime)
        endTime = startTime + 0.0001f;
    float fallTime = (vdData.fBailTime - startTime) / (endTime - startTime);
    fallTime = fallTime >= 0.0f ? (fallTime <= 1.0f ? fallTime : 1.0f) : 0.0f;

    PostFX_Params params_BailFall;
    VisualFX_Animation_Evaluate(m_bail_fall, fallTime, params_BailFall);
    m_blend_game = m_bail_control.bail_game_to_fall_blend().Evaluate(fallTime);
    PostFX_Params params_Game_Fall_Blend;
    VisualFX_Animation_Blend(params_Game_Fall_Blend, params_Game, params_BailFall, m_blend_game);

    // Pain: by the bail's severity.
    startTime = m_bail_pain.aaaStartTime();
    endTime = m_bail_pain.aabEndTime();
    if (endTime <= startTime)
        endTime = startTime + 0.0001f;
    float painTime = (vdData.fBailSeverity - startTime) / (endTime - startTime);
    painTime = painTime >= 0.0f ? (painTime <= 1.0f ? painTime : 1.0f) : 0.0f;

    PostFX_Params params_BailPain;
    VisualFX_Animation_Evaluate(m_bail_pain, painTime, params_BailPain);
    m_blend_pain = m_bail_control.bail_fall_to_pain_blend().Evaluate(painTime);
    PostFX_Params params_Pain_Blend;
    VisualFX_Animation_Blend(params_Pain_Blend, params_Game_Fall_Blend, params_BailPain, m_blend_pain);

    // Head impact: by the impact force.
    startTime = m_bail_impact.aaaStartTime();
    endTime = m_bail_impact.aabEndTime();
    if (endTime <= startTime)
        endTime = startTime + 0.0001f;
    float impactForce = (vdData.fHeadImpactForce - startTime) / (endTime - startTime);
    if (impactForce >= 0.0f)
    {
        if (impactForce > 1.0f)
            impactForce = 1.0f;
    }
    else
    {
        impactForce = 0.0f;
    }
    m_impact_force = impactForce;

    // Binary bug, kept: the impact effect is evaluated at the pain time, not the impact force.
    PostFX_Params params_BailImpact;
    VisualFX_Animation_Evaluate(m_bail_impact, painTime, params_BailImpact);
    PostFX_Params params_Impact_Blend;
    VisualFX_Animation_Blend(params_Impact_Blend, params_Pain_Blend, params_BailImpact, 1.0f - m_impact_force);

    // Rest: by the time in the recovery state.
    startTime = m_bail_rest.aaaStartTime();
    endTime = m_bail_rest.aabEndTime();
    if (endTime <= startTime)
        endTime = startTime + 0.0001f;
    m_time_in_recovery = vdData.fTimeInRecoveryState;
    const float restLerp = (vdData.fTimeInRecoveryState - startTime) / (endTime - startTime);
    const float restTime = restLerp >= 0.0f ? (restLerp <= 1.0f ? restLerp : 1.0f) : 0.0f;

    PostFX_Params params_BailRest;
    VisualFX_Animation_Evaluate(m_bail_rest, restTime, params_BailRest);
    m_blend_rest = m_bail_control.bail_rest_blend().Evaluate(restTime);
    if (restLerp < 0.0f)
        m_blend_rest = 1.0f;

    PostFX_Params params_Final_Blend;
    VisualFX_Animation_Blend(params_Final_Blend, params_Impact_Blend, params_BailRest, m_blend_rest);
    VisualFX_Animation_Commit(params_Final_Blend);
}

/**
  \brief Sets this frame's visual FX from the visual director's state: the debug override, a bail,
  a completed challenge, out of bounds, a personal best, or the game effect by the fun meter.
*/
// 0x82F0B2E0
void PostFX::VisualFX_Animation()
{
    VisualDirector::VDReaderData vdData(Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData());
    m_VisFX_State = VISFX_UNKNOWN;

    if (VisualFX_Animation_DEBUGOVERIDE())
        return;

    if (vdData.bIsBailForRender)
    {
        VisualFX_Animation_Bail();
        return;
    }

    if (vdData.bChallengeInfo)
    {
        VisualFX_Animation_ChallengeCompleted();
        return;
    }

    PostFX_Params params;
    if (vdData.bOutOfBounds)
    {
        VisualFX_Animation_Evaluate(m_outofboundsAttribs, vdData.fOutOfBoundsAmount, params);
        VisualFX_Animation_Commit(params);
        return;
    }

    bool personalBest = false;
    for (int i = 0; i < 11; ++i)
    {
        if (personalBest)
            break;
        if (vdData.bPersonalBest[i])
        {
            VisualFX_Animation_PB(vdData.sPersonalBestInfo[i]);
            personalBest = true;
        }
    }

    if (!personalBest)
    {
        PostFX_Params params_Game;
        VisualFX_Animation_Evaluate(m_gameAttribs, vdData.fFunMeterForRender, params_Game);
        VisualFX_Animation_Commit(params_Game);
    }
}

} // namespace Render
} // namespace Sk8

