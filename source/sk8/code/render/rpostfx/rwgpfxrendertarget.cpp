// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::postfx::Target and RenderTarget: the post effect render targets (EDRAM pixel buffers for
/// 1x/2x/4x MSAA, the textures they resolve into, their render target states, tiling and resolve).

#include "rwgpfxrendertarget.h"

#include "rwgpfxhelper.h"
#include "rwgpfxrendertargetdebugger.h"
#include "receffects/stateshadow.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/stateparams.h"
#include "renderengine/states.h"
#include "renderengine/texture.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "rw/math/math.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <new>
#include <string.h>
#include <windef.h>
#include <xtl.h>

namespace renderengine {
namespace postfx {

RenderTargetDebugger *RenderTarget::m_debugger;

#if !defined(EA_PLATFORM_XENON)
/// PC: whether the target's texture keeps a CPU copy (SetUseSystemMemory; AllocateAndInitializeTexture).
bool Target::Parameters::GetUseSystemMemory() const
{
    return m_bSystemMemory;
}
#endif

/**
  \brief An empty target: no pixel buffer, texture or sampler state, not shared.
*/
// 0x82EE2878
Target::Target()
: m_pCurrentPixelBuffer(NULL),
  m_pTexture(NULL),
  m_pSamplerState(NULL),
  m_pStencilTexture(NULL),
  m_bIsShared(false)
{
}

/**
  \brief Frees the texture and sampler state, unless the target shares another target's (SetIsShared).
*/
// 0x82F07C68
void Target::Release()
{
    PfxHelper *helper = PfxHelper::GetInstance();
    if (!m_bIsShared)
    {
        helper->SafeRelease(m_pTexture);
        helper->SafeRelease(m_pSamplerState);
    }
}

/**
  \brief Allocates a texture from the target's allocator and initializes it.
  \param params     The target parameters (their allocator is used).
  \param texParams  The texture to create.
  \return           The texture.
*/
// 0x82F15C28
static renderengine::Texture *AllocateAndInitializeTexture(const Target::Parameters &params, const renderengine::Texture::Parameters &texParams)
{
#if !defined(EA_PLATFORM_XENON)
    // PC: a target's texture is a GPU resource of the renderer (re_pc), filled by resolves; only the system memory
    // targets (the 32x16 luminance the CPU reads back through Lock) need a CPU copy of their pixels. The console
    // allocates that copy for every target from the physical heap (MainGFX), and on PC the screen-sized ones grow
    // with the render size: at 5120x2880 the main colour, main depth, second main colour and depth of field
    // copies took ~190 of MainGFX's ~213 MB, and loading a skater save then ran the heap out (a NULL block written
    // in NonLocalAllocator::MallocAligned: the 2026-11-29 player crash with full screen and render scale 2).
    if (!params.GetUseSystemMemory())
    {
        renderengine::Texture::Parameters gpuOnly = texParams;
        gpuOnly.SetFlags(texParams.flags | renderengine::Texture::FLAG_DONTALLOCATE);
        rw::ResourceDescriptor gpuOnlyDesc = renderengine::Texture::GetResourceDescriptor(gpuOnly);
        rw::Resource gpuOnlyResource;
        gpuOnlyResource = params.GetAllocator()->Allocate(gpuOnlyDesc);
        return renderengine::Texture::Initialize(gpuOnlyResource, gpuOnly);
    }
#endif
    rw::ResourceDescriptor resDesc = renderengine::Texture::GetResourceDescriptor(texParams);
    rw::Resource resource;
    resource = params.GetAllocator()->Allocate(resDesc);
    return renderengine::Texture::Initialize(resource, texParams);
}

/**
  \brief Creates the 2D texture a color target resolves into (A8R8G8B8 unless the parameters name a
         texture format) and, when it was created, its clamped sampler state with the target's filter.
  \param params  The target parameters.
*/
// 0x82F15CF0
void Target::CreateColorTexture(const Target::Parameters &params)
{
    renderengine::Texture::Parameters texParams;
    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetFlags(0);
    texParams.SetWidth(params.GetTextureWidth());
    texParams.SetHeight(params.GetTextureHeight());
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);
    texParams.SetFormat(params.GetTextureFormat() == PIXELFORMAT_NA ? PIXELFORMAT_A8R8G8B8 : params.GetTextureFormat());
    m_pTexture = AllocateAndInitializeTexture(params, texParams);

    if (m_pTexture != NULL)
    {
        renderengine::SamplerState::Parameters ssParams;
        ssParams.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        ssParams.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        ssParams.SetMagFilter(params.GetFilterMode());
        ssParams.SetMinFilter(params.GetFilterMode());

        rw::ResourceDescriptor resDesc = renderengine::SamplerState::GetResourceDescriptor(ssParams);
        m_pSamplerState = renderengine::SamplerState::Initialize(params.GetAllocator()->Allocate(resDesc), ssParams);
    }
}

/**
  \brief Creates a color target: its texture (CreateColorTexture) and an EDRAM render target pixel
         buffer for 1x MSAA, plus 2x and 4x MSAA ones when the parameters have tile rectangles for them.
  \param params  The target parameters (sizes come from the MSAA rectangles).
*/
// 0x82F15E40
void Target::CreateColor(const Target::Parameters &params)
{
    rw::ResourceDescriptor resDesc;     // unused (the binary still constructs it)

    CreateColorTexture(params);

    // The pixel buffers live in EDRAM only (no memory of their own); without a texture format they
    // are A8R8G8B8, else of the buffer format.
    renderengine::PixelBuffer::Parameters pixelBufferParams;
    pixelBufferParams.SetType(renderengine::PixelBuffer::TYPE_RENDERTARGET);
    pixelBufferParams.SetFlags(renderengine::PixelBuffer::FLAG_DONTALLOCATE);
    pixelBufferParams.SetFormat(params.GetTextureFormat() == PIXELFORMAT_NA ? PIXELFORMAT_A8R8G8B8 : params.GetBufferFormat());

    pixelBufferParams.SetWidth(params.mp_Rect1XMSAA->mViewport_Width);
    pixelBufferParams.SetHeight(params.mp_Rect1XMSAA->mViewport_Height);
    pixelBufferParams.SetMultiSampleType(D3DMULTISAMPLE_NONE);
    rw::ResourceDescriptor bufferResDesc1XMSAA = renderengine::PixelBuffer::GetResourceDescriptor(pixelBufferParams);
    rw::Resource bufferResource1XMSAA = params.GetAllocator()->Allocate(bufferResDesc1XMSAA);
    m_pPixelBuffer1XMSAA = renderengine::PixelBuffer::Initialize(bufferResource1XMSAA, pixelBufferParams);
    m_pPixelBuffer1XMSAA->Xbox2SetBaseEDRAM(params.GetBaseEDRAM());

    if (params.mp_Rect2XMSAA->mNumRects != 0)
    {
        pixelBufferParams.SetWidth(params.mp_Rect2XMSAA->mViewport_Width);
        pixelBufferParams.SetHeight(params.mp_Rect2XMSAA->mViewport_Height);
        pixelBufferParams.SetMultiSampleType(D3DMULTISAMPLE_2_SAMPLES);
        rw::ResourceDescriptor bufferResDesc2XMSAA = renderengine::PixelBuffer::GetResourceDescriptor(pixelBufferParams);
        rw::Resource bufferResource2XMSAA = params.GetAllocator()->Allocate(bufferResDesc2XMSAA);
        m_pPixelBuffer2XMSAA = renderengine::PixelBuffer::Initialize(bufferResource2XMSAA, pixelBufferParams);
        m_pPixelBuffer2XMSAA->Xbox2SetBaseEDRAM(params.GetBaseEDRAM());
    }

    if (params.mp_Rect4XMSAA->mNumRects != 0)
    {
        pixelBufferParams.SetWidth(params.mp_Rect4XMSAA->mViewport_Width);
        pixelBufferParams.SetHeight(params.mp_Rect4XMSAA->mViewport_Height);
        pixelBufferParams.SetMultiSampleType(D3DMULTISAMPLE_4_SAMPLES);
        rw::ResourceDescriptor bufferResDesc4XMSAA = renderengine::PixelBuffer::GetResourceDescriptor(pixelBufferParams);
        rw::Resource bufferResource4XMSAA = params.GetAllocator()->Allocate(bufferResDesc4XMSAA);
        m_pPixelBuffer4XMSAA = renderengine::PixelBuffer::Initialize(bufferResource4XMSAA, pixelBufferParams);
        m_pPixelBuffer4XMSAA->Xbox2SetBaseEDRAM(params.GetBaseEDRAM());
    }

    m_pCurrentPixelBuffer = m_pPixelBuffer1XMSAA;
}

/**
  \brief Creates a depth/stencil target: its depth texture (D24S8 unless the parameters name a texture
         format), with GetUseStencil an A8R8G8B8 texture sharing the depth texture's memory, EDRAM depth
         pixel buffers for 1x and (when the parameters have tile rectangles) 2x/4x MSAA, and a clamped
         sampler state with the target's filter unless the target already has one.
  \param params  The target parameters.
*/
// 0x82F16060
void Target::CreateDepth(const Target::Parameters &params)
{
    rw::ResourceDescriptor resDesc;     // unused (the binary still constructs it)

    renderengine::Texture::Parameters depthTexParams;
    depthTexParams.SetType(renderengine::Texture::TYPE_2D);
    depthTexParams.SetFlags(0);
    depthTexParams.SetWidth(params.GetTextureWidth());
    depthTexParams.SetHeight(params.GetTextureHeight());
    depthTexParams.SetDepth(1);
    depthTexParams.SetMipLevels(1);
    depthTexParams.SetFormat(PIXELFORMAT_D24S8);
    if (params.GetTextureFormat() != PIXELFORMAT_NA)
    {
        depthTexParams.SetFormat(params.GetTextureFormat());
    }
    m_pTexture = AllocateAndInitializeTexture(params, depthTexParams);

    m_pStencilTexture = NULL;
    if (params.GetUseStencil())
    {
        // An A8R8G8B8 view of the depth texture: allocated without memory, then pointed at the depth
        // texture's data.
        depthTexParams.SetFlags(renderengine::Texture::FLAG_DONTALLOCATE);
        depthTexParams.SetFormat(PIXELFORMAT_A8R8G8B8);
        m_pStencilTexture = AllocateAndInitializeTexture(params, depthTexParams);
        m_pStencilTexture->Xbox2SetAddress(m_pTexture->Xbox2GetAddress());
    }

    renderengine::PixelBuffer::Parameters pixelBufferParams;
    pixelBufferParams.SetType(renderengine::PixelBuffer::TYPE_DEPTHSTENCIL);
    pixelBufferParams.SetFlags(renderengine::PixelBuffer::FLAG_DONTALLOCATE);
    pixelBufferParams.SetFormat(params.GetTextureFormat() == PIXELFORMAT_NA ? PIXELFORMAT_D24S8 : params.GetBufferFormat());

    pixelBufferParams.SetWidth(params.mp_Rect1XMSAA->mViewport_Width);
    pixelBufferParams.SetHeight(params.mp_Rect1XMSAA->mViewport_Height);
    pixelBufferParams.SetMultiSampleType(D3DMULTISAMPLE_NONE);
    rw::ResourceDescriptor bufferResDesc1XMSAA = renderengine::PixelBuffer::GetResourceDescriptor(pixelBufferParams);
    rw::Resource bufferResource1XMSAA = params.GetAllocator()->Allocate(bufferResDesc1XMSAA);
    m_pPixelBuffer1XMSAA = renderengine::PixelBuffer::Initialize(bufferResource1XMSAA, pixelBufferParams);
    m_pPixelBuffer1XMSAA->Xbox2SetBaseHierarchicalZ(params.GetHierarchicalZAddress());
    m_pPixelBuffer1XMSAA->Xbox2SetBaseEDRAM(params.GetBaseEDRAM());

    if (params.mp_Rect2XMSAA->mNumRects != 0)
    {
        pixelBufferParams.SetWidth(params.mp_Rect2XMSAA->mViewport_Width);
        pixelBufferParams.SetHeight(params.mp_Rect2XMSAA->mViewport_Height);
        pixelBufferParams.SetMultiSampleType(D3DMULTISAMPLE_2_SAMPLES);
        rw::ResourceDescriptor bufferResDesc2XMSAA = renderengine::PixelBuffer::GetResourceDescriptor(pixelBufferParams);
        rw::Resource bufferResource2XMSAA = params.GetAllocator()->Allocate(bufferResDesc2XMSAA);
        m_pPixelBuffer2XMSAA = renderengine::PixelBuffer::Initialize(bufferResource2XMSAA, pixelBufferParams);
        m_pPixelBuffer2XMSAA->Xbox2SetBaseHierarchicalZ(params.GetHierarchicalZAddress());
        m_pPixelBuffer2XMSAA->Xbox2SetBaseEDRAM(params.GetBaseEDRAM());
    }

    if (params.mp_Rect4XMSAA->mNumRects != 0)
    {
        pixelBufferParams.SetWidth(params.mp_Rect4XMSAA->mViewport_Width);
        pixelBufferParams.SetHeight(params.mp_Rect4XMSAA->mViewport_Height);
        pixelBufferParams.SetMultiSampleType(D3DMULTISAMPLE_4_SAMPLES);
        rw::ResourceDescriptor bufferResDesc4XMSAA = renderengine::PixelBuffer::GetResourceDescriptor(pixelBufferParams);
        rw::Resource bufferResource4XMSAA = params.GetAllocator()->Allocate(bufferResDesc4XMSAA);
        m_pPixelBuffer4XMSAA = renderengine::PixelBuffer::Initialize(bufferResource4XMSAA, pixelBufferParams);
        m_pPixelBuffer4XMSAA->Xbox2SetBaseHierarchicalZ(params.GetHierarchicalZAddress());
        m_pPixelBuffer4XMSAA->Xbox2SetBaseEDRAM(params.GetBaseEDRAM());
    }

    m_pCurrentPixelBuffer = m_pPixelBuffer1XMSAA;

    if (m_pSamplerState == NULL)
    {
        renderengine::SamplerState::Parameters ssParams;
        ssParams.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        ssParams.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        ssParams.SetMagFilter(params.GetFilterMode());
        ssParams.SetMinFilter(params.GetFilterMode());

        rw::ResourceDescriptor resDesc = renderengine::SamplerState::GetResourceDescriptor(ssParams);
        m_pSamplerState = renderengine::SamplerState::Initialize(params.GetAllocator()->Allocate(resDesc), ssParams);
    }
}

/**
  \brief Resolves the current pixel buffer into the target's texture (if it has one), then flushes
         the shadowed states.
*/
// 0x82EE28A0
void Target::Resolve()
{
    if (m_pTexture != NULL)
    {
        m_pCurrentPixelBuffer->Xbox2ResolveTo(m_pTexture, 0, 0, 0, 0, 0, NULL, 1.0f, 0);
        StateShadow::FlushStates();
    }
}

/**
  \brief Memory a render target needs.
  \param params  The creation parameters (unused).
  \return        A main memory descriptor of sizeof(RenderTarget), 16 byte aligned.
*/
// 0x82F16420
rw::ResourceDescriptor RenderTarget::GetResourceDescriptor(const RenderTarget::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(RenderTarget), 16);
}

/**
  \brief Constructs a render target in the resource's memory (see GetResourceDescriptor).
  \param resource  Memory allocated for the descriptor.
  \param params    The creation parameters.
  \return          The render target, or NULL when the resource has no memory.
*/
// 0x82F34020
RenderTarget *RenderTarget::Initialize(const rw::Resource &resource, const RenderTarget::Parameters &params)
{
    return new (resource.GetMemoryResource()) RenderTarget(params);
}

/**
  \brief Allocates and constructs a render target, from the parameters' allocator or else the default
         resource allocator.
  \param params  The creation parameters.
  \return        The render target, or NULL when the allocation failed.
*/
// 0x82F34040
RenderTarget *RenderTarget::Initialize(const RenderTarget::Parameters &params)
{
    rw::ResourceDescriptor resDesc = GetResourceDescriptor(params);

    rw::IResourceAllocator *allocator = params.GetAllocator();
    if (params.GetAllocator() == NULL)
    {
        allocator = &rw::ResourceAllocatorRegistry::GetDefaultAllocator();
    }
    return Initialize(allocator->Allocate(resDesc), params);
}

/**
  \brief Creates the targets the parameters ask for (a color target of the render target's size, a
         depth/stencil target, or the device's or a provided one) and a render target state for 1x
         MSAA and for each MSAA mode that has tile rectangles; starts in 1x MSAA.
  \param params  The creation parameters.
*/
// 0x82F24D08
RenderTarget::RenderTarget(const RenderTarget::Parameters &params)
: m_allocator(NULL),
  m_width(params.GetWidth()),
  m_height(params.GetHeight()),
  m_colorMode(params.GetColorMode()),
  m_depthStencilMode(params.GetDepthStencilMode()),
  m_bUseDepthStencilAsTexture(params.GetUseDepthStencilAsTexture()),
  m_CurrRTState(NULL)
{
    rw::ResourceDescriptor resDesc;     // unused (the binary still constructs it)

    m_Rect1XMSAA = params.m_Rect1XMSAA;
    m_Rect2XMSAA = params.m_Rect2XMSAA;
    m_Rect4XMSAA = params.m_Rect4XMSAA;

    // Without 1x MSAA rectangles the whole target is one rectangle.
    if (m_Rect1XMSAA.mNumRects == 0)
    {
        m_Rect1XMSAA.mNumSamples = 1;
        m_Rect1XMSAA.mNumRects = 1;
        m_Rect1XMSAA.mRects[0].x1 = 0;
        m_Rect1XMSAA.mRects[0].y1 = 0;
        m_Rect1XMSAA.mViewport_Width = m_width;
        m_Rect1XMSAA.mViewport_Height = m_height;
        m_Rect1XMSAA.mRects[0].x2 = m_width;
        m_Rect1XMSAA.mRects[0].y2 = m_height;
    }

    if (params.GetAllocator() == NULL)
    {
        m_allocator = &rw::ResourceAllocatorRegistry::GetDefaultAllocator();
    }
    else
    {
        m_allocator = params.GetAllocator();
    }

    Target::Parameters tParams = params.GetColorTargetParameters(0);
    tParams.mp_Rect1XMSAA = &m_Rect1XMSAA;
    tParams.mp_Rect2XMSAA = &m_Rect2XMSAA;
    tParams.mp_Rect4XMSAA = &m_Rect4XMSAA;
    tParams.SetTextureWidth(params.GetWidth());
    tParams.SetTextureHeight(params.GetHeight());
    tParams.SetAllocator(m_allocator);
    if (m_colorMode == eRenderTarget_CREATE)
    {
        m_colorTargets[0].CreateColor(tParams);
    }
    else if (m_colorMode == eRenderTarget_USE_DEVICE)
    {
        m_colorTargets[0].SetPixelBuffer(renderengine::Device::GetBackBuffer());
    }

    if (m_depthStencilMode == eRenderTarget_CREATE)
    {
        tParams = params.GetDepthStencilParameters();
        tParams.mp_Rect1XMSAA = &m_Rect1XMSAA;
        tParams.mp_Rect2XMSAA = &m_Rect2XMSAA;
        tParams.mp_Rect4XMSAA = &m_Rect4XMSAA;
        tParams.SetTextureWidth(params.GetWidth());
        tParams.SetTextureHeight(params.GetHeight());
        tParams.SetAllocator(m_allocator);
        tParams.SetUseStencil(params.GetUseDepthStencilAsTexture());
        m_depthStencilTarget.CreateDepth(tParams);
    }
    else if (m_depthStencilMode == eRenderTarget_USE_PROVIDED)
    {
        m_depthStencilTarget = *params.GetProvidedDepthStencilTarget();
        m_depthStencilTarget.SetIsShared(true);
    }

    CreateStates(params, &m_rtState1XMSAA, m_colorTargets[0].GetPixelBuffer1XMSAA(), m_depthStencilTarget.GetPixelBuffer1XMSAA());
    if (m_Rect2XMSAA.mNumRects != 0)
    {
        CreateStates(params, &m_rtState2XMSAA, m_colorTargets[0].GetPixelBuffer2XMSAA(), m_depthStencilTarget.GetPixelBuffer2XMSAA());
    }
    if (m_Rect4XMSAA.mNumRects != 0)
    {
        CreateStates(params, &m_rtState4XMSAA, m_colorTargets[0].GetPixelBuffer4XMSAA(), m_depthStencilTarget.GetPixelBuffer4XMSAA());
    }

    SetMSAAMode(1);
}

/**
  \brief Creates the render target state of one MSAA mode (when the color mode is NONE or CREATE)
         and the depth/stencil target's point sampled, clamped sampler state (when the depth/stencil
         buffer is used as a texture and is not a provided one; else none).
  \param params       The creation parameters.
  \param rtState      Receives the render target state.
  \param colorBuffer  The color pixel buffer of the mode.
  \param depthBuffer  The depth/stencil pixel buffer of the mode.
*/
// 0x82F16468
void RenderTarget::CreateStates(const RenderTarget::Parameters &params, renderengine::RenderTargetState **rtState, renderengine::PixelBuffer *colorBuffer, renderengine::PixelBuffer *depthBuffer)
{
    rw::ResourceDescriptor resDesc;

    if (m_colorMode == eRenderTarget_CREATE || m_colorMode == eRenderTarget_NONE)
    {
        renderengine::RenderTargetState::Parameters rtParams;
        if (m_colorMode == eRenderTarget_NONE)
        {
            rtParams.SetTarget(renderengine::RenderTargetState::TARGETID_COLOR0, NULL);
        }
        else
        {
            rtParams.SetTarget(renderengine::RenderTargetState::TARGETID_COLOR0, colorBuffer);
        }

        if (m_depthStencilMode == eRenderTarget_CREATE || m_depthStencilMode == eRenderTarget_USE_PROVIDED)
        {
            rtParams.SetTarget(renderengine::RenderTargetState::TARGETID_DEPTHSTENCIL, depthBuffer);
        }
        else if (m_depthStencilMode == eRenderTarget_USE_DEVICE)
        {
            rtParams.SetTarget(renderengine::RenderTargetState::TARGETID_DEPTHSTENCIL, renderengine::Device::GetDepthStencilBuffer());
        }
        else
        {
            rtParams.SetTarget(renderengine::RenderTargetState::TARGETID_DEPTHSTENCIL, NULL);
        }

        resDesc = renderengine::RenderTargetState::GetResourceDescriptor(rtParams);
        *rtState = renderengine::RenderTargetState::Initialize(m_allocator->Allocate(resDesc), rtParams);
    }

    if (params.GetUseDepthStencilAsTexture() && m_depthStencilMode != eRenderTarget_USE_PROVIDED)
    {
        renderengine::SamplerState::Parameters dssParams;
        dssParams.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        dssParams.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);

        resDesc = renderengine::SamplerState::GetResourceDescriptor(dssParams);
        m_depthStencilTarget.m_pSamplerState = renderengine::SamplerState::Initialize(m_allocator->Allocate(resDesc), dssParams);
    }
    else
    {
        m_depthStencilTarget.m_pSamplerState = NULL;
    }
}

/**
  \brief Frees the render target states, the debugger and the targets' textures and sampler states.
*/
// 0x82F166E0
void RenderTarget::Release()
{
    DestroyStates();
    SafeRelease(m_debugger);
    m_depthStencilTarget.Release();
    for (unsigned int i = 0; i < renderengine::RenderTargetState::TARGETID_COLOR_ALL; ++i)
    {
        m_colorTargets[i].Release();
    }
}

/**
  \brief Frees the render target states of the three MSAA modes.
*/
// 0x82F07CE0
void RenderTarget::DestroyStates()
{
    SafeRelease(m_rtState1XMSAA);
    SafeRelease(m_rtState2XMSAA);
    SafeRelease(m_rtState4XMSAA);
}

/**
  \brief Selects the MSAA mode: its tile rectangles and render target state.
  \param MSAAMode  2 or 4 samples; anything else is 1x.
*/
// 0x82EE2910
void RenderTarget::SetMSAAMode(int MSAAMode)
{
    m_MSAAMode = MSAAMode;
    switch (MSAAMode)
    {
    case 2:
        mp_CurrRect = &m_Rect2XMSAA;
        m_CurrRTState = m_rtState2XMSAA;
        break;
    case 4:
        mp_CurrRect = &m_Rect4XMSAA;
        m_CurrRTState = m_rtState4XMSAA;
        break;
    default:
        mp_CurrRect = &m_Rect1XMSAA;
        m_CurrRTState = m_rtState1XMSAA;
        break;
    }
}

/**
  \brief Starts rendering into the target: sets its render target state (the device's for
         USE_DEVICE), begins predicated tiling over the mode's rectangles for MSAA or else clears the
         depth buffer, and sets the viewport and scissor rectangle to the whole target.
*/
// 0x82EF3C40
void RenderTarget::Begin()
{
    renderengine::Device::SetState(m_colorMode == eRenderTarget_USE_DEVICE ? renderengine::Device::GetDefaultRenderTargetState() : m_CurrRTState);

    renderengine::ViewportParameters viewportParams;
    renderengine::ScissorRectParameters scissorParams;

    if (m_MSAAMode > 1)
    {
        D3DDevice *device = renderengine::Device::GetD3DDevice();
        D3DVECTOR4 ClearColor = { 0.0f, 0.0f, 0.0f, 0.0f };
        device->BeginTiling(0, mp_CurrRect->mNumRects, mp_CurrRect->mRects, &ClearColor, 1.0f, 0);
    }
    else
    {
        D3DDevice *device = renderengine::Device::GetD3DDevice();
        D3DVECTOR4 ClearColor = { 0.0f, 0.0f, 0.0f, 0.0f };
        device->ClearF(D3DCLEAR_ZBUFFER, NULL, &ClearColor, 1.0f, 0);
    }

    viewportParams.SetRectangle(0, 0, m_width, m_height);
    viewportParams.SetZRange(0.0f, 1.0f);
    scissorParams.SetRectangle(0, 0, m_width, m_height);
    renderengine::Device::SetViewport(viewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    renderengine::Device::SetScissorRect(scissorParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
}

/**
  \brief Finishes rendering into the target: optionally resolves it, then ends tiling for MSAA.
  \param bResolve       Whether to resolve (Resolve).
  \param bResolveDepth  Whether the resolve includes the depth/stencil buffer.
  \param rect           Source and destination of the resolve, or NULL for the whole target.
*/
// 0x82F07D40
void RenderTarget::End(bool bResolve, bool bResolveDepth, resolve_RECT *rect)
{
    if (bResolve)
    {
        Resolve(bResolveDepth, rect);
    }

    D3DDevice *device = renderengine::Device::GetD3DDevice();
    if (m_MSAAMode > 1)
    {
        D3DVECTOR4 ClearColor = { 0.0f, 0.0f, 0.0f, 0.0f };
        device->EndTiling(0, NULL, NULL, &ClearColor, 1.0f, 0, NULL);
    }
}

/**
  \brief Resolves the color target (and with bResolveDepth the depth/stencil target used as a texture)
         into its texture. For MSAA each tile is resolved under its predication (depth from fragment 0,
         color with all fragments, clearing color and depth); in 1x MSAA a rectangle may be given.
  \param bResolveDepth  Whether to resolve the depth/stencil buffer too.
  \param inRect         Source rectangle and destination point (1x MSAA only), or NULL for all.
*/
// 0x82EF3E20
void RenderTarget::Resolve(bool bResolveDepth, resolve_RECT *inRect)
{
    D3DDevice *device = renderengine::Device::GetD3DDevice();
    D3DVECTOR4 ClearColorBlack = { 0.0f, 0.0f, 0.0f, 0.0f };

    if (m_MSAAMode > 1)
    {
        for (unsigned int i = 0; i < (unsigned int)mp_CurrRect->mNumRects; ++i)
        {
            device->SetPredication(D3DPRED_TILE(i));

            // Each tile resolves to the same place in the texture.
            const D3DRECT *tileRect = &mp_CurrRect->mRects[i];
            if (bResolveDepth && m_depthStencilTarget.GetTexture() != NULL)
            {
                device->Resolve(D3DRESOLVE_DEPTHSTENCIL | D3DRESOLVE_FRAGMENT0, tileRect, m_depthStencilTarget.GetTexture(),
                                reinterpret_cast<const D3DPOINT *>(tileRect), 0, 0, &ClearColorBlack, 1.0f, 0, NULL);
            }
            if (GetTexture(0) != NULL)
            {
                device->Resolve(D3DRESOLVE_RENDERTARGET0 | D3DRESOLVE_ALLFRAGMENTS | D3DRESOLVE_CLEARRENDERTARGET | D3DRESOLVE_CLEARDEPTHSTENCIL,
                                &mp_CurrRect->mRects[i], GetTexture(0), reinterpret_cast<const D3DPOINT *>(tileRect), 0, 0,
                                &ClearColorBlack, 1.0f, 0, NULL);
            }
        }

        device->SetPredication(0);
        StateShadow::FlushStates();
    }
    else
    {
        if (inRect != NULL)
        {
            D3DRECT rect;
            rect.x1 = inRect->src_x1;
            rect.x2 = inRect->src_x2;
            rect.y1 = inRect->src_y1;
            rect.y2 = inRect->src_y2;
            D3DPOINT point;
            point.x = inRect->dst_x;
            point.y = inRect->dst_y;

            if (GetTexture(0) != NULL)
            {
                device->Resolve(D3DRESOLVE_RENDERTARGET0, &rect, GetTexture(0), &point, 0, 0, &ClearColorBlack, 1.0f, 0, NULL);
            }
            if (m_bUseDepthStencilAsTexture && bResolveDepth)
            {
                device->Resolve(D3DRESOLVE_DEPTHSTENCIL, &rect, m_depthStencilTarget.GetTexture(), &point, 0, 0, &ClearColorBlack, 1.0f, 0, NULL);
            }
        }
        else
        {
            m_colorTargets[0].Resolve();
            if (m_bUseDepthStencilAsTexture && bResolveDepth && m_depthStencilTarget.GetTexture() != NULL)
            {
                m_depthStencilTarget.Resolve();
            }
        }

        StateShadow::FlushStates();
    }
}

/**
  \brief Shows the color target's texture with the render target debugger.
  \param idx  Screen quarter (RenderTargetDebugger::Render).
*/
// 0x82F16868
void RenderTarget::RenderDebug(unsigned int idx)
{
#line 1040
    rwASSERT(m_debugger);
    if (m_debugger != NULL)
    {
        m_debugger->Render(m_colorTargets[0].m_pTexture, m_colorTargets[0].m_pSamplerState, idx);
    }
}

/**
  \brief Half a texel of the target in texture coordinates.
  \return  (0.5 / width, 0.5 / height, 0, 0).
*/
// 0x82F07DF8
rw::math::vpu::Vector4 RenderTarget::GetHalfPixelOffset() const
{
    return GetInvSize() * 0.5f;
}

/**
  \brief One texel of the target in texture coordinates.
  \return  (1 / width, 1 / height, 0, 0).
*/
// 0x82EF4118
rw::math::vpu::Vector4 RenderTarget::GetInvSize() const
{
    return rw::math::vpu::Vector4(1.0f / (float)m_width, 1.0f / (float)m_height, 0.0f, 0.0f);
}

/**
  \brief Sets the debugger RenderDebug draws with (shared by all render targets).
  \param debugger  The debugger.
*/
// 0x82EE2978
void RenderTarget::SetDebugger(RenderTargetDebugger *debugger)
{
    m_debugger = debugger;
}

} // namespace postfx
} // namespace renderengine
