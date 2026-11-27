// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The cascaded shadow maps: three 512x512 variance shadow maps of the sun's view around the camera, each
/// rendered, blurred and copied into one slot of the shadow map atlas.
#include "shadowmap_csm.h"

#include "gpuprofile.h"
#include "postprocessor.h"
#include "renderman.h"
#include "presentation/presentation.h"
#include "receffects/stateman.h"
#include "render/rpostfx/rwgpfxhelper.h"
#include "render/rpostfx/rwgpfxrendertarget.h"
// The post-FX programs: Xbox 360 microcode arrays; on PC the re-authored RWSH containers under the same
// symbol names (port/shaders/tools/build_shaders.py -> port/shaders/out/postfx, design 5.7).
#if defined(SK8_PC) && __has_include("postfx/variance_hblur_ps.h")
#include "postfx/variance_hblur_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/variance_hblur_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/variance_vblur_ps.h")
#include "postfx/variance_vblur_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/variance_vblur_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/variance_hblur_3_ps.h")
#include "postfx/variance_hblur_3_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/variance_hblur_3_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/variance_vblur_3_ps.h")
#include "postfx/variance_vblur_3_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/variance_vblur_3_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/variance_hblur_0_ps.h")
#include "postfx/variance_hblur_0_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/variance_hblur_0_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/variance_vblur_0_ps.h")
#include "postfx/variance_vblur_0_ps.h"
#else
#include "render/rpostfx/shaders/xbox360/variance_vblur_0_ps.h"
#endif
#include "renderengine/texture.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <d3dx9math.h>
#include <math.h>
#include <xtl.h>

namespace Sk8 {
namespace Render {

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

/**
  \brief The format of a render target's EDRAM buffer for a texture format: the EDRAM variants of the 16-bit
         two and four channel formats, else the format untiled.
  \param format  The texture format.
  \return        The buffer format.
*/
// 0x82EE7378
static renderengine::PixelFormat TextureFormatToPixelBufferFormat(renderengine::PixelFormat format)
{
    if (format == renderengine::PIXELFORMAT_G16R16)
        return renderengine::PIXELFORMAT_G16R16_EDRAM;
    if (format == renderengine::PIXELFORMAT_A16B16G16R16)
        return renderengine::PIXELFORMAT_A16B16G16R16_EDRAM;
    return static_cast<renderengine::PixelFormat>(format & ~D3DFORMAT_TILED_MASK);
}

/**
  \brief An off-centre orthographic projection (left-handed, D3DX).
  \param orthoMat   Receives the matrix.
  \param left       Left edge of the view volume.
  \param right      Right edge.
  \param top        Top edge.
  \param bottom     Bottom edge.
  \param nearplane  Near plane.
  \param farplane   Far plane.
*/
// 0x82EE73C8
void GetOrthoMatrix(rw::math::vpu::Matrix44 &orthoMat, float left, float right, float top, float bottom, float nearplane, float farplane)
{
    D3DXMatrixOrthoOffCenterLH(reinterpret_cast<D3DXMATRIX *>(&orthoMat), left, right, bottom, top, nearplane, farplane);
}

/**
  \brief Creates the cascaded shadow map targets (the 512x512 depth map, the horizontally blurred G16R16 map and
         the 2048x512 atlas of the cascades), the variance blur programs of each cascade and their parameters:
         a 5 tap (1 4 6 4 1) / 16 blur, tap offsets in 512ths of the map plus half a texel.
*/
// 0x82F38388
void PostFX::Shadows_CSM_Init()
{
    renderengine::postfx::RenderTarget::Parameters shadowmap_RtParams;
    shadowmap_RtParams.SetWidth(512);
    shadowmap_RtParams.SetHeight(512);
    shadowmap_RtParams.SetUseDepthStencilAsTexture(true);
    shadowmap_RtParams.SetColorMode(renderengine::postfx::RenderTarget::eRenderTarget_NONE);
    shadowmap_RtParams.GetDepthStencilParameters().SetBufferFormat(renderengine::PIXELFORMAT_D24S8);
    shadowmap_RtParams.SetDepthStencilMode(renderengine::postfx::RenderTarget::eRenderTarget_CREATE);
    m_pShadowMap_Z = renderengine::postfx::RenderTarget::Initialize(shadowmap_RtParams);

    shadowmap_RtParams.SetUseDepthStencilAsTexture(false);
    shadowmap_RtParams.SetColorMode(renderengine::postfx::RenderTarget::eRenderTarget_CREATE);
    shadowmap_RtParams.SetDepthStencilMode(renderengine::postfx::RenderTarget::eRenderTarget_NONE);
    shadowmap_RtParams.GetColorTargetParameters(0).SetMultisampleFormat(0);
    shadowmap_RtParams.GetDepthStencilParameters().SetMultisampleFormat(0);
    shadowmap_RtParams.GetColorTargetParameters(0).SetFilterMode(renderengine::SamplerState::FILTERMODE_LINEAR);
    shadowmap_RtParams.GetColorTargetParameters(0).SetBufferFormat(renderengine::PIXELFORMAT_G16R16_EDRAM);
    shadowmap_RtParams.GetColorTargetParameters(0).SetTextureFormat(renderengine::PIXELFORMAT_G16R16);
    m_pShadowMap_HBLUR = renderengine::postfx::RenderTarget::Initialize(shadowmap_RtParams);

    shadowmap_RtParams.SetWidth(2048);
    shadowmap_RtParams.SetHeight(512);
    m_pShadowMap_ATLAS = renderengine::postfx::RenderTarget::Initialize(shadowmap_RtParams);

    m_Variance_HBlurProgram[0] = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)Variance_HBlur_PS, sizeof(Variance_HBlur_PS), m_Allocator);
    m_Variance_VBlurProgram[0] = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)Variance_VBlur_PS, sizeof(Variance_VBlur_PS), m_Allocator);
    m_Variance_HBlurProgram[1] = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)Variance_HBlur_3_PS, sizeof(Variance_HBlur_3_PS), m_Allocator);
    m_Variance_VBlurProgram[1] = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)Variance_VBlur_3_PS, sizeof(Variance_VBlur_3_PS), m_Allocator);
    m_Variance_HBlurProgram[2] = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)Variance_HBlur_0_PS, sizeof(Variance_HBlur_0_PS), m_Allocator);
    m_Variance_VBlurProgram[2] = renderengine::postfx::PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)Variance_VBlur_0_PS, sizeof(Variance_VBlur_0_PS), m_Allocator);

    // Binomial weights (1 4 6 4 1) / 16; the filter only supplies the tap offsets.
    const float weights[5] = { 0.0625f, 0.25f, 0.375f, 0.25f, 0.0625f };
    FilterFunction filterFunction(5);

    m_NumTaps[0].SetX(rw::math::vpu::VecFloat(5.0f));
    m_NumTaps[1].SetX(rw::math::vpu::VecFloat(5.0f));
    m_NumTaps[2].SetX(rw::math::vpu::VecFloat(5.0f));

    for (int cascade = 0; cascade < 3; ++cascade)
    {
        // Offsets in 512ths of the map, moved by half a texel of the 512 high map (vertical) or of the 2048
        // wide atlas (horizontal); every cascade writes the same values.
        for (unsigned int tap = 0; tap < (unsigned int)m_NumTaps[cascade].GetX(); ++tap)
        {
            const float tapOffset = filterFunction.CalculateOffset(tap) / 512.0f;
            m_VerticalOffsets[tap] = rw::math::vpu::Vector4(0.0f, tapOffset + 1.0f / 1024.0f, weights[tap], 0.0f);
            m_HorizontalOffsets[tap] = rw::math::vpu::Vector4(tapOffset + 1.0f / 4096.0f, 0.0f, weights[tap], 0.0f);
        }

        m_Variance_HBlur_ParamList.AddParam(m_Variance_HBlurProgram[cascade], "numTaps", &m_NumTaps[cascade], 1);
        m_Variance_HBlur_ParamList.AddParam(m_Variance_HBlurProgram[cascade], "offsetsAndFactors", m_HorizontalOffsets, (int)m_NumTaps[cascade].GetX());
        m_Variance_VBlur_ParamList.AddParam(m_Variance_VBlurProgram[cascade], "numTaps", &m_NumTaps[cascade], 1);
        m_Variance_VBlur_ParamList.AddParam(m_Variance_VBlurProgram[cascade], "offsetsAndFactors", m_VerticalOffsets, (int)m_NumTaps[cascade].GetX());
    }
}

/**
  \brief Whether an entity is in a cascade's view: always (the cascades are culled by ShadowView::Cull).
  \param shadMatrix          The cascade's view-projection matrix.
  \param localToWorldMatrix  The entity's matrix.
  \return                    True.
*/
// 0x82EE73E0
bool PostFX::CSM_Cull_Entity(rw::math::vpu::Matrix44 &shadMatrix, rw::math::vpu::Matrix44 &localToWorldMatrix)
{
    return true;
}

/**
  \brief Renders the cascaded shadow maps. The sun's basis comes from the rendering attribute LightPosition;
         cascade n covers ScaleLevel[n] times csm_level_0_size_360 around the point csm_main_dir_offset sizes
         ahead of the camera, with depth the world height between the shadow casters' lowest and highest
         points. Each cascade's depth map is blurred horizontally and vertically (variance shadow map) into
         its 512 wide slot of the atlas; CSM_MatRow0..2 receive the transposed view-projection rows.
*/
// 0x82F3FFA8
void PostFX::RenderShadows_CSM()
{
    // Size of each cascade relative to cascade 0.
    static float ScaleLevel[3] = { 1.0f, 4.0f, 16.0f };

    const rw::math::vpu::Matrix44Affine matCam = Presentation::Get()->GetCameraPresentation().GetMatrix();

    // The sun's basis: its direction (towards the ground), right and up.
    rw::math::vpu::Vector3 SunUp(0.0f, 1.0f, 0.0f);
    rw::math::vpu::Vector3 SunDir;
    SunDir.SetX(RenderMan::Get()->m_renderAttribs.LightPosition(0));
    SunDir.SetY(RenderMan::Get()->m_renderAttribs.LightPosition(1));
    SunDir.SetZ(RenderMan::Get()->m_renderAttribs.LightPosition(2));
    SunDir = rw::math::vpu::Normalize(-rw::math::vpu::Normalize(SunDir));
    rw::math::vpu::Vector3 SunRight = rw::math::vpu::Normalize(rw::math::vpu::Cross(SunDir, SunUp));
    SunUp = rw::math::vpu::Normalize(rw::math::vpu::Cross(SunDir, SunRight));

    const eCAMERAIDX eCameraOld = GfxMan->GetCurrentCameraIndex();
    GfxMan->SetCurrentCameraIndex(CAMERAIDX_SHADOWMAP1);
    ViewCamera &gameCam = GfxMan->GetCurrentCamera();

    // Height range of the shadow casters, padded.
    ShadowView &shadowView = static_cast<ShadowView &>(RenderMan::Get()->GetRenderView(eShadowView));
    float minH;
    float maxH;
    shadowView.Get_BBOX_Height(&minH, &maxH);
    maxH += 1.0f;
    minH -= 5.0f;
    const float heightRange = maxH - minH;

    // Shipped code, kept: cascade 0's view, computed before the loop and not used (the loop computes it again).
    float size = m_CSMAttribs.csm_level_0_size_360() * ScaleLevel[0];
    rw::math::vpu::Matrix44 proj(rw::math::vpu::Vector4(1.0f / size, 0.0f, 0.0f, 0.0f),
                                 rw::math::vpu::Vector4(0.0f, 1.0f / size, 0.0f, 0.0f),
                                 rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),
                                 rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    float dirOffset = m_CSMAttribs.csm_main_dir_offset();
    rw::math::vpu::Vector4 offset((float)(matCam.ZAxis().GetX() * size * dirOffset + matCam.WAxis().GetX()),
                                  (float)(matCam.ZAxis().GetY() * size * dirOffset + matCam.WAxis().GetY()),
                                  (float)(matCam.ZAxis().GetZ() * size * dirOffset + matCam.WAxis().GetZ()),
                                  1.0f);
    rw::math::vpu::Matrix44 shadowMatrix(rw::math::vpu::Vector4(SunRight.GetX(), SunRight.GetY(), SunRight.GetZ(), 0.0f),
                                         rw::math::vpu::Vector4(SunUp.GetX(), SunUp.GetY(), SunUp.GetZ(), 0.0f),
                                         rw::math::vpu::Vector4(SunDir.GetX(), SunDir.GetY(), SunDir.GetZ(), 0.0f),
                                         offset);
    {
        const rw::math::vpu::Matrix44 invShadowMatrix = rw::math::vpu::Inverse(shadowMatrix);
    }

    GPUProfile::Start(GPUProfile::GPU_ShadowGeneration);
    shadowView.Sort();

    const float invHeightRange = 1.0f / heightRange;
    const rw::math::vpu::Vector4 scale(0.25f, 1.0f, 1.0f, 1.0f);   // one atlas slot
    const rw::math::vpu::Vector4 vZero(0.0f, 0.0f, 0.0f, 0.0f);
    renderengine::postfx::PfxHelper *helper = renderengine::postfx::PfxHelper::GetInstance();
    renderengine::postfx::resolve_RECT rect;
    rect.src_y1 = 0;
    rect.src_y2 = 512;
    rect.dst_y = 0;

    for (int cascade = 0; cascade < 3; ++cascade)
    {
        // Depth of the cascade.
        StateShadow::SetVertexProgram(NULL);
        StateShadow::SetPixelProgram(NULL);
        renderengine::ViewportParameters viewportParams;
        renderengine::ScissorRectParameters scissorParams;
        viewportParams.SetRectangle(0, 0, 512, 512);
        scissorParams.SetRectangle(0, 0, 512, 512);
        renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
        renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
        m_pShadowMap_Z->Begin();
        GfxMan->Clear(true);

        size = m_CSMAttribs.csm_level_0_size_360() * ScaleLevel[cascade];
        proj = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(1.0f / size, 0.0f, 0.0f, 0.0f),
                                       rw::math::vpu::Vector4(0.0f, 1.0f / size, 0.0f, 0.0f),
                                       rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),
                                       rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
        dirOffset = m_CSMAttribs.csm_main_dir_offset();
        offset.SetX(matCam.WAxis().GetX() + matCam.ZAxis().GetX() * size * dirOffset);
        offset.SetY(matCam.WAxis().GetY() + matCam.ZAxis().GetY() * size * dirOffset);
        offset.SetZ(matCam.WAxis().GetZ() + matCam.ZAxis().GetZ() * size * dirOffset);
        shadowMatrix = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(SunRight.GetX(), SunRight.GetY(), SunRight.GetZ(), 0.0f),
                                               rw::math::vpu::Vector4(SunUp.GetX(), SunUp.GetY(), SunUp.GetZ(), 0.0f),
                                               rw::math::vpu::Vector4(SunDir.GetX(), SunDir.GetY(), SunDir.GetZ(), 0.0f),
                                               offset);

        // The sun's view, with depth replaced by the world height scaled into the casters' range (1 at minH, 0
        // at maxH).
        rw::math::vpu::Matrix44 invShadowMatrix = rw::math::vpu::Inverse(shadowMatrix);
        invShadowMatrix.xAxis.SetZ(0.0f);
        invShadowMatrix.yAxis.SetZ(invHeightRange * -1.0f);
        invShadowMatrix.zAxis.SetZ(0.0f);
        invShadowMatrix.wAxis.SetZ(invHeightRange * maxH);
        rw::math::vpu::Matrix44 viewProj = rw::math::vpu::Mult(invShadowMatrix, proj);

        // Snap the translation to 1/256 steps, so the map does not shimmer as the camera moves.
        viewProj.wAxis.SetX((float)floor(viewProj.wAxis.GetX() * 256.0f) * 0.00390625f);
        viewProj.wAxis.SetY((float)floor(viewProj.wAxis.GetY() * 256.0f) * 0.00390625f);
        viewProj.wAxis.SetZ((float)floor(viewProj.wAxis.GetZ() * 256.0f) * 0.00390625f);

        shadowView.Cull(cascade, viewProj);
        gameCam.SetViewMatrix(rw::math::vpu::GetMatrix44_Identity());
        gameCam.SetProjectionMatrix(viewProj);
        GfxMan->SetCurrentCameraIndex(CAMERAIDX_SHADOWMAP1);

        AutoDepthState depthState(States::ZTestEnable_ZWriteEnable_Stencil255);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        RenderMan::Get()->DrawShadowCasterInstances(cascade);

        const rw::math::vpu::Matrix44 viewProjTranspose = rw::math::vpu::Transpose(viewProj);
        CSM_MatRow0[cascade] = viewProjTranspose.xAxis;
        CSM_MatRow1[cascade] = viewProjTranspose.yAxis;
        CSM_MatRow2[cascade] = viewProjTranspose.zAxis;
        m_pShadowMap_Z->End(true, true, NULL);

        // Horizontal blur of the depth map.
        AutoDepthState blurDepthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState blurBlendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        renderengine::Device::SetPixelProgram(m_Variance_HBlurProgram[cascade]);
        m_pShadowMap_HBLUR->Begin();
        renderengine::Device::SetResource(m_pShadowMap_Z->GetDepthStencilTextureA8R8G8B8(), 0);
        renderengine::Device::SetState(m_pShadowMap_HBLUR->GetSamplerState(0), 0);
        m_Variance_HBlur_ParamList.Apply();
        rw::math::vpu::Vector4 uvOffset = m_pShadowMap_HBLUR->GetHalfPixelOffset();
        helper->RenderQuad(&uvOffset);
        m_pShadowMap_HBLUR->End(true, true, NULL);

        // Vertical blur into the cascade's slot of the atlas.
        renderengine::Device::SetPixelProgram(m_Variance_VBlurProgram[cascade]);
        m_pShadowMap_ATLAS->Begin();
        renderengine::Device::SetResource(m_pShadowMap_HBLUR->GetTexture(0), 0);
        renderengine::Device::SetState(m_pShadowMap_HBLUR->GetSamplerState(0), 0);
        m_Variance_VBlur_ParamList.Apply();
        uvOffset = rw::math::vpu::Vector4(static_cast<float>((float)cascade * 0.5 - 0.75), 0.0f, 0.0f, 0.0f);
        helper->RenderQuad_Transform(&scale, &uvOffset, &vZero, renderengine::postfx::PfxHelper::NOOVERIDE_PS);
        rect.src_x1 = cascade * 512;
        rect.src_x2 = cascade * 512 + 512;
        rect.dst_x = cascade * 512;
        m_pShadowMap_ATLAS->End(true, true, &rect);
    }

    GfxMan->SetCurrentCameraIndex(eCameraOld);
    renderengine::Device::SetState(renderengine::Device::GetDefaultRenderTargetState());
    renderengine::ViewportParameters viewportParams;
    renderengine::ScissorRectParameters scissorParams;
    viewportParams.SetRectangle(0, 0, GfxMan->GetScreenWidth(), GfxMan->GetScreenHeight());
    scissorParams.SetRectangle(0, 0, GfxMan->GetScreenWidth(), GfxMan->GetScreenHeight());
    renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    StateShadow::FlushStates();
    GfxMan->GetMaterialMan().Begin();
    GPUProfile::Stop(GPUProfile::GPU_ShadowGeneration);
}

/// Debug overlay: the shadow map atlas on screen.
// 0x82F28748
void PostFX::DEBUG_Show_CSM()
{
    // Screen rectangle of the overlay.
    static float top = 200.0f;
    static float right = 800.0f;
    static float bottom = 50.0f;
    static float left = 50.0f;

    const rw::math::vpu::Vector4 verts[4] =
    {
        rw::math::vpu::Vector4(left, bottom, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, bottom, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, top, 0.0f, 1.0f),
        rw::math::vpu::Vector4(left, top, 0.0f, 1.0f),
    };
    const rw::math::vpu::Vector2 uv[4] =
    {
        rw::math::vpu::Vector2(0.0f, 1.0f),
        rw::math::vpu::Vector2(1.0f, 1.0f),
        rw::math::vpu::Vector2(1.0f, 0.0f),
        rw::math::vpu::Vector2(0.0f, 0.0f),
    };

    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
    GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);
    SimpleDraw::Draw_QuadListTextured(4, verts, uv, m_pShadowMap_ATLAS->GetTexture(0), xcore::tRGBA::kWhite);
}

// 0x82EE73F0
void PostFX::Begin_ShadowMapPass()
{
}

/**
  \brief Starts rendering a shadow map: into the main target.
  \param iMap  The map (unused).
*/
// 0x82EF86C8
void PostFX::Begin_CSM(int iMap)
{
    m_mainRt->Begin();
}

/// Ends rendering a shadow map: resolves the main target.
// 0x82F0B438
void PostFX::End_CSM()
{
    m_mainRt->End(true, true, NULL);
}

// 0x82EE73F8
void PostFX::End_ShadowMapPass()
{
}

} // namespace Render
} // namespace Sk8
