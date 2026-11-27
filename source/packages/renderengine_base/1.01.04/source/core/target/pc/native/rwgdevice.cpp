// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Device, PC target (twin of target/xbox2/native/rwgdevice.cpp): starting the PC device core
/// (port/renderengine_pc: sk8rhi D3D12 / Vulkan device and swap chain) and the global surfaces (the back
/// buffer and depth/stencil buffer are ordinary pixel buffers of the render size), presenting through the
/// final pass, fences on the RHI submission counter, binding the render states and clearing and drawing
/// (docs/design_render_pc.md sections 1 and 4).
///
/// Also the D3DDevice shim (re_pc_d3d9_compat.h, design 1.6) that GetD3DDevice() returns: the methods game
/// code calls on the Xbox D3D device, mapped onto the same core.
///
/// There is no EDRAM and no predicated tiling on PC: Clear never starts tiling, BeginTiling only clears,
/// EndTiling and predication are no-ops.

#include "renderengine/indexbuffer.h"
#include "renderengine/memorymanagement.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/programstates_imp.h"
#include "renderengine/stateparams.h"
#include "renderengine/states.h"
#include "renderengine/texture2d.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/debug/channel.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourceallocatorregistry.h"

#include "renderengine/statesinternal.h"

#include "../rwgpcinternal.h"
#include "sk8pc/options.h"
#include "sk8pc/window.h"

#include <d3d9types.h>
#include <new>
#include <string.h>
#include <xbox.h>
#include <xtl.h>

namespace renderengine {

rw::uint128_t Device::m_backBufferObj[4];
rw::uint128_t Device::m_depthStencilBufferObj[4];
unsigned int Device::m_temporaryConstantTable[256];
rw::uint128_t Device::m_frontBuffersObj[2][4];

namespace internal {

rw::IResourceAllocator *g_renderEngineAllocator;
bool g_renderEngineAllocatorLocked;

} // namespace internal

bool Device::m_blendStateDisabled;
Device::State Device::m_state;
D3DDevice *Device::m_device;
PixelBuffer *Device::m_renderSurface;
PixelBuffer *Device::m_depthStencilSurface;
const RenderTargetState *Device::m_defaultRenderTargetState = NULL;
Texture *Device::m_frontBuffer;
unsigned int Device::m_tiling;
unsigned int Device::m_numTiles;
unsigned int Device::m_frameIndex;
_D3DRECT Device::m_tileRects[8];
unsigned int Device::m_previousFramesFences[2];
__int64 Device::m_timeSinceStart;
unsigned int Device::m_currentFrontBuffer;
unsigned int Device::m_numFrontBuffers;
const VertexProgramState *Device::m_currentVertexProgramState = NULL;
bool Device::m_rasterizerStateDisabled;
bool Device::m_depthStencilStateDisabled;
bool Device::m_vertexProgramStateDisabled;

namespace {

/// The game window's client size, readable from the render thread (sk8pc/window.h).
void GameWindowSize(uint32_t *width, uint32_t *height)
{
    unsigned w = 0, h = 0;
    sk8pc::GetGameWindowSize(&w, &h, NULL);
    *width = w;
    *height = h;
}

/// The video settings the core applies (sk8pc/options.h; docs/video_settings.md).
void ApplyVideoSettings(re_pc::StartParams &startParams)
{
    const sk8pc::Options &o = sk8pc::GetOptions();
    startParams.msaaSamples = o.msaa > 0 ? static_cast<uint32_t>(o.msaa) : 0u;
    startParams.anisotropy = o.anisotropy;
    startParams.fpsCap = o.fpsCap;
}

unsigned int SyncIntervalOf(unsigned int presentationInterval);

/// The game's last presentation interval (the vsync setting overrides it unless "game").
unsigned int g_presentationInterval = D3DPRESENT_INTERVAL_ONE;

/// sk8pc::SetVideoSetting changed a live video setting (the options screens): the core takes them at its next present.
void OnVideoSettingsChanged()
{
    re_pc::StartParams p;
    memset(&p, 0, sizeof(p));
    ApplyVideoSettings(p);
    re_pc::SetLiveVideoSettings(p.msaaSamples, p.anisotropy, p.fpsCap, SyncIntervalOf(g_presentationInterval));
}

/// The one shim object GetD3DDevice() hands out (it has no state of its own).
pc::D3DDeviceShim g_d3dDeviceShim;

/// The sync interval of a D3DPRESENT_INTERVAL value (the vsync video setting overrides the game's).
unsigned int SyncIntervalOf(unsigned int presentationInterval)
{
    const int vsync = sk8pc::GetOptions().vsync;
    if (vsync >= 0)
        return vsync != 0 ? 1u : 0u;
    switch (presentationInterval)
    {
    case D3DPRESENT_INTERVAL_IMMEDIATE:
        return 0;
    case D3DPRESENT_INTERVAL_TWO:
        return 2;
    case D3DPRESENT_INTERVAL_THREE:
        return 3;
    case D3DPRESENT_INTERVAL_FOUR:
        return 4;
    default:
        return 1;
    }
}

/// D3DCLEAR target bits of a render target id.
DWORD ClearTargetFlags(RenderTargetState::TargetID id)
{
    switch (id)
    {
    case RenderTargetState::TARGETID_COLOR_ALL:
        return D3DCLEAR_ALLTARGETS;
    case RenderTargetState::TARGETID_COLOR0:
        return D3DCLEAR_TARGET0;
    case RenderTargetState::TARGETID_COLOR1:
        return D3DCLEAR_TARGET1;
    case RenderTargetState::TARGETID_COLOR2:
        return D3DCLEAR_TARGET2;
    case RenderTargetState::TARGETID_COLOR3:
        return D3DCLEAR_TARGET3;
    default:
        return 0;
    }
}

/// The renderengine render targets of a render target state as core arguments.
void BindRenderTargetState(const RenderTargetState *renderTargetState)
{
    const pc::RenderTargetState *state = static_cast<const pc::RenderTargetState *>(renderTargetState);
    Rw4PixelBuffer *colors[4];
    for (unsigned int target = 0; target < RenderTargetState::MaxNumColorTargets; ++target)
    {
        colors[target] = state->surfaces.pRenderTarget[target];
    }
    re_pc::SetRenderTargets(colors, state->surfaces.pDepthStencilSurface);
}

} // namespace

/**
  \brief Set the defaults for a display mode: 32-bit back and front buffers of the mode's size, a 24-bit
  depth/stencil buffer created with the device, no multisampling, one vertical sync per present, no video
  scaling. (The ring buffer sizes mean nothing on PC and stay 0.)
  \param displayType  The display mode (DISPLAYTYPE_DEFAULT: the size of the current video mode, i.e. the
                      PC render size).
*/
void Device::Parameters::Initialize(Device::Parameters::DisplayType displayType)
{
    backBufferFormat = PIXELFORMAT_A8R8G8B8;
    frontBufferFormat = PIXELFORMAT_LE_X8R8G8B8;
    behaviorFlags = 0;
    multiSampleType = D3DMULTISAMPLE_NONE;
    swapEffect = D3DSWAPEFFECT_DISCARD;
    depthStencilFormat = PIXELFORMAT_D24S8;
    depthStencilAutoCreate = true;
    presentationInterval = D3DPRESENT_INTERVAL_ONE;
    flags = 0;
    colorSpace = 0;
    primarySize = 0;
    secondarySize = 0;
    segmentCount = 0;

    switch (displayType)
    {
    case DISPLAYTYPE_DEFAULT:
    {
        XVIDEO_MODE mode;
        memset(&mode, 0, sizeof(mode));
        XGetVideoMode(&mode);

        backBufferWidth = mode.dwDisplayWidth;
        backBufferHeight = mode.dwDisplayHeight;
        frontBufferWidth = mode.dwDisplayWidth;
        frontBufferHeight = mode.dwDisplayHeight;
        refreshRateInHz = 60;
        break;
    }

    case DISPLAYTYPE_HDTV_480P:
        backBufferWidth = frontBufferWidth = 720;
        backBufferHeight = frontBufferHeight = 480;
        refreshRateInHz = 60;
        break;

    case DISPLAYTYPE_NTSC:
    case DISPLAYTYPE_PAL_60:
        backBufferWidth = frontBufferWidth = 640;
        backBufferHeight = frontBufferHeight = 480;
        refreshRateInHz = 60;
        break;

    case DISPLAYTYPE_PAL_50:
        backBufferWidth = frontBufferWidth = 640;
        backBufferHeight = frontBufferHeight = 576;
        refreshRateInHz = 50;
        break;

    case DISPLAYTYPE_HDTV_720P:
        backBufferWidth = frontBufferWidth = 1280;
        backBufferHeight = frontBufferHeight = 720;
        refreshRateInHz = 60;
        break;

    case DISPLAYTYPE_HDTV_1080i:
        backBufferWidth = frontBufferWidth = 1920;
        backBufferHeight = frontBufferHeight = 1080;
        refreshRateInHz = 60;
        break;

    default:
#line 153
        rwASSERTM(0, ("Invalid display type"));
        break;
    }

    scaler.ScalerSourceRect.x1 = 0;
    scaler.ScalerSourceRect.y1 = 0;
    scaler.ScalerSourceRect.x2 = 0;
    scaler.ScalerSourceRect.y2 = 0;
    scaler.ScaledOutputWidth = 0;
    scaler.ScaledOutputHeight = 0;
    scaler.FilterProfile = 0;
}

/**
  \brief Check the parameters: a back buffer format the PC can render to and a front buffer of at least
  320x200 (the front buffer format is the swap chain's on PC).
  \return true when they are valid (otherwise a message says what is wrong).
*/
bool Device::Parameters::Validate() const
{
    const RePcPixelFormatInfo *info = pc::FindPixelFormat(static_cast<uint32_t>(backBufferFormat));
    if (info == NULL || info->dxgi == 0 || info->handling == RE_PF_DEPTH || info->handling == RE_PF_UNSUPPORTED)
    {
#line 210
        rwMESSAGE(("Backbuffer pixel format is invalid."));
        return false;
    }

    if (frontBufferWidth < 320 || frontBufferHeight < 200)
    {
#line 218
        rwMESSAGE(("Frontbuffer dimensions are invalid."));
        return false;
    }

    return true;
}

/**
  \brief Ring buffer sizes are meaningless on PC (the RHI frame ring grows by pages); kept as on Xbox.
*/
void Device::Parameters::FixD3DDefaults()
{
    if (primarySize == 0)
    {
        primarySize = 32 * 1024;
    }

    if (secondarySize == 0)
    {
        secondarySize = 2 * 1024 * 1024;
    }

    if (segmentCount == 0)
    {
        segmentCount = 32;
    }
}

/**
  \brief Set how many frames may be queued (the RHI keeps MaxFramesToBuffer in flight).
*/
void Device::Parameters::SetNumFramesToBuffer(unsigned int)
{
}

/**
  \brief First initialization: no device yet, every global cleared and the parameters set to the defaults
  of the current video mode.
  \return true.
*/
bool Device::Initialize()
{
#line 260
    rwASSERT(m_state == STATE_COLD);

    m_device = NULL;
    m_renderSurface = NULL;
    m_depthStencilSurface = NULL;
    m_frontBuffer = NULL;
    m_tiling = 0;
    m_numTiles = 0;
    memset(m_tileRects, 0, sizeof(m_tileRects));
    m_frameIndex = 0;
    m_previousFramesFences[0] = 0;
    m_previousFramesFences[1] = 0;
    m_timeSinceStart = 0;
    m_currentFrontBuffer = 0;
    m_numFrontBuffers = 0;
    memset(m_backBufferObj, 0, sizeof(m_backBufferObj));
    memset(m_depthStencilBufferObj, 0, sizeof(m_depthStencilBufferObj));
    memset(m_frontBuffersObj, 0, sizeof(m_frontBuffersObj));
    new (&m_parameters) Parameters(Parameters::DISPLAYTYPE_DEFAULT);

    m_state = STATE_INITIALIZE;
    return true;
}

/**
  \brief Bind the back buffer and depth/stencil buffer.
*/
void Device::EnsureDefaultRenderTarget()
{
    Rw4PixelBuffer *colors[4] = {m_renderSurface, NULL, NULL, NULL};
    re_pc::SetRenderTargets(colors, m_depthStencilSurface);
}

/**
  \brief Create the global surfaces for the current parameters: the back buffer and (when asked for) the
  depth/stencil buffer, render-size pixel buffers in the global objects. There is no front buffer texture
  on PC (the swap chain is the front buffer) and no tiling.
*/
void Device::InitializeGlobalBuffers()
{
    static_assert(sizeof(m_backBufferObj) >= sizeof(PixelBuffer), "back buffer object too small");

    PixelBuffer::Parameters pixelBufferParams;
    pixelBufferParams.SetFlags(0);
    pixelBufferParams.SetType(PixelBuffer::TYPE_RENDERTARGET);
    pixelBufferParams.SetWidth(m_parameters.backBufferWidth);
    pixelBufferParams.SetHeight(m_parameters.backBufferHeight);
    pixelBufferParams.SetFormat(m_parameters.backBufferFormat);
    pixelBufferParams.SetMultiSampleType(m_parameters.multiSampleType);
    pixelBufferParams.SetColorExpBias(0);
    m_renderSurface = PixelBuffer::Initialize(rw::Resource(m_backBufferObj), pixelBufferParams);

    if (m_parameters.depthStencilAutoCreate)
    {
        pixelBufferParams.SetType(PixelBuffer::TYPE_DEPTHSTENCIL);
        pixelBufferParams.SetFormat(m_parameters.depthStencilFormat);
        m_depthStencilSurface = PixelBuffer::Initialize(rw::Resource(m_depthStencilBufferObj), pixelBufferParams);
    }
    else
    {
        m_depthStencilSurface = NULL;
    }

    m_numTiles = 0;
    m_tiling = 0;
    m_currentFrontBuffer = 0;
    m_numFrontBuffers = 1;
    m_frontBuffer = NULL;

    EnsureDefaultRenderTarget();
}

/**
  \brief Start the device: create the PC device core (RHI device, swap chain on the game window) and the
  global surfaces, and the default render target state.
  \param parameters  The device parameters.
  \return true when the device was created; false when the parameters are invalid or no RHI device could be
          made.
*/
bool Device::Start(const Device::Parameters &parameters)
{
#line 544
    rwASSERT(m_state == STATE_INITIALIZE);

    if (!parameters.Validate())
    {
#line 549
        rwMESSAGE(("Device parameters are invalid."));
        return false;
    }

    m_parameters = parameters;
    m_parameters.FixD3DDefaults();

    re_pc::StartParams startParams;
    memset(&startParams, 0, sizeof(startParams));
    startParams.renderWidth = m_parameters.backBufferWidth;
    startParams.renderHeight = m_parameters.backBufferHeight;
    startParams.backBufferFormat = static_cast<uint32_t>(m_parameters.backBufferFormat);
    startParams.depthStencilFormat = m_parameters.depthStencilAutoCreate ? static_cast<uint32_t>(m_parameters.depthStencilFormat) : 0;
    startParams.syncInterval = SyncIntervalOf(m_parameters.presentationInterval);
    g_presentationInterval = m_parameters.presentationInterval;
    sk8pc::SetVideoSettingsListener(&OnVideoSettingsChanged);
    startParams.window = sk8pc::GetGameWindow();
    startParams.windowSize = startParams.window != NULL ? &GameWindowSize : NULL;
    ApplyVideoSettings(startParams);
    if (!re_pc::Start(startParams))
    {
        return false;
    }

    m_device = &g_d3dDeviceShim;
    m_previousFramesFences[0] = 0;
    m_previousFramesFences[1] = 0;

    InitializeGlobalBuffers();

    RenderTargetState::Parameters rsParams;
    rsParams.SetTarget(RenderTargetState::TARGETID_COLOR0, m_renderSurface);
    rsParams.SetTarget(RenderTargetState::TARGETID_DEPTHSTENCIL, m_depthStencilSurface);
    rw::ResourceDescriptor resDesc = RenderTargetState::GetResourceDescriptor(rsParams);
    m_defaultRenderTargetState = RenderTargetState::Initialize(GetRenderEngineAllocator()->Allocate(resDesc, RW_DEFAULT_NAMESTR), rsParams);

    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&m_timeSinceStart));
    m_currentVertexProgramState = NULL;

    m_state = STATE_START;
    return true;
}

/**
  \brief Release the global surfaces.
*/
void Device::ReleaseGlobalBuffers()
{
    if (m_depthStencilSurface != NULL)
    {
        m_depthStencilSurface->Release();
        m_depthStencilSurface = NULL;
        memset(m_depthStencilBufferObj, 0, sizeof(m_depthStencilBufferObj));
    }

    if (m_renderSurface != NULL)
    {
        m_renderSurface->Release();
        m_renderSurface = NULL;
        memset(m_backBufferObj, 0, sizeof(m_backBufferObj));
    }

    re_pc::BlockUntilIdle();
}

/**
  \brief Reset the device for new parameters (a new render size: the swap chain and the global surfaces are
  made again; game-owned targets are the game's to recreate, design 4.6).
  \param parameters  The new device parameters.
  \return true when the core accepted the new parameters.
*/
bool Device::Reset(const Device::Parameters &parameters)
{
#line 651
    rwASSERT(STATE_START == m_state);
    rwASSERT(parameters.Validate());

    ReleaseGlobalBuffers();

    re_pc::StartParams startParams;
    memset(&startParams, 0, sizeof(startParams));
    startParams.renderWidth = parameters.backBufferWidth;
    startParams.renderHeight = parameters.backBufferHeight;
    startParams.backBufferFormat = static_cast<uint32_t>(parameters.backBufferFormat);
    startParams.depthStencilFormat = parameters.depthStencilAutoCreate ? static_cast<uint32_t>(parameters.depthStencilFormat) : 0;
    startParams.syncInterval = SyncIntervalOf(parameters.presentationInterval);
    g_presentationInterval = parameters.presentationInterval;
    startParams.window = sk8pc::GetGameWindow();
    startParams.windowSize = startParams.window != NULL ? &GameWindowSize : NULL;
    ApplyVideoSettings(startParams);
    if (!re_pc::Reset(startParams))
    {
        return false;
    }

    m_parameters = parameters;
    m_parameters.FixD3DDefaults();

    InitializeGlobalBuffers();
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&m_timeSinceStart));
    return true;
}

/**
  \brief Stop the device: free the default render target state and the global surfaces, unbind everything
  and stop the core.
*/
void Device::Stop()
{
#line 682
    rwASSERT(m_state == STATE_START);
    rwASSERT(m_device != NULL);

    GetRenderEngineAllocator()->Free(rw::Resource(const_cast<RenderTargetState *>(m_defaultRenderTargetState)));
    m_defaultRenderTargetState = NULL;
    ReleaseGlobalBuffers();

    re_pc::Stop();

    m_device = NULL;
    m_state = STATE_INITIALIZE;
}

/**
  \brief Final release, after Stop.
*/
void Device::Release()
{
#line 718
    rwASSERT(m_state == STATE_INITIALIZE);

    m_state = STATE_COLD;
}

/**
  \brief Whether the global back buffer or depth/stencil buffer is bound (Xbox: the case in which clears
  start tiling; never needed on PC).
*/
bool Device::UsingGlobalRasters()
{
    return re_pc::GetRenderTarget(0) == m_renderSurface ||
           (m_depthStencilSurface != NULL && re_pc::GetDepthTarget() == m_depthStencilSurface);
}

/**
  \brief Present a pixel buffer: the final pass copies (and later scales and gamma-corrects) it into the swap
  chain, presents, and the next frame starts.
  \param pixelBuffer  The pixel buffer to show (normally the back buffer).
*/
void Device::ShowPixelBuffer(PixelBuffer *pixelBuffer)
{
#line 759
    rwASSERT(pixelBuffer != NULL);

    m_tiling = 0;
    m_previousFramesFences[1] = m_previousFramesFences[0];
    m_previousFramesFences[0] = re_pc::InsertFence();

    re_pc::Present(pixelBuffer);
}

/**
  \brief Lock the front buffer for reading (read-back of the last presented image). Not written yet.
  \param locked  Receives NULL pixels and PIXELFORMAT_NA.
  \return false.
*/
bool Device::LockFrontBuffer(Device::LockedFrontBuffer &locked)
{
    SK8_STUB_MSG("Device::LockFrontBuffer: front buffer read-back (design 4.7) not written");
    locked.pixelData = NULL;
    locked.format = PIXELFORMAT_NA;
    locked.pitch = 0;
    locked.width = 0;
    locked.height = 0;
    return false;
}

/**
  \brief Unlock the front buffer locked by LockFrontBuffer.
*/
void Device::UnlockFrontBuffer(Device::LockedFrontBuffer & /*locked*/)
{
}

/**
  \brief Submit what was recorded so far (the GPU starts on it), keep recording.
*/
void Device::Flush()
{
    re_pc::Flush();
}

/**
  \brief Whether the GPU finished a frame: only the last two frames can be pending.
  \param frameIndex  The frame (GetCurrentFrameIndex at the time).
  \return true when that frame's end-of-frame fence has passed.
*/
bool Device::IsFrameFinished(unsigned int frameIndex)
{
    if (frameIndex < m_frameIndex)
    {
        if (frameIndex == m_frameIndex - 1)
        {
            return !re_pc::IsFencePending(m_previousFramesFences[0]);
        }
        return !re_pc::IsFencePending(m_previousFramesFences[1]);
    }
    return false;
}

/**
  \brief Whether the GPU has not yet passed a fence.
  \param fence  The fence, from InsertFence.
*/
bool Device::IsFencePending(unsigned int fence)
{
    return re_pc::IsFencePending(fence);
}

/**
  \brief The highest number of fences that can be pending.
*/
unsigned int Device::GetMaxNumPendingFences()
{
    return MaxNumPendingFences;
}

/**
  \brief The index of the frame being recorded.
*/
unsigned int Device::GetCurrentFrameIndex()
{
    return m_frameIndex;
}

/**
  \brief The GPU time stamp callback: records the CPU time when the command stream reaches the stamp (on PC
  the callback runs when it is recorded, design 1.5 #14).
  \param context  The address of the time stamp's value.
*/
void Device::TimeStampCallBack(unsigned long context)
{
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(context));
}

/**
  \brief Device::TimeStamp starts at 0.
*/
Device::TimeStamp::TimeStamp()
{
    mValue.QuadPart = 0;
}

/**
  \brief Bind the render targets of a render target state.
  \param renderTargetState  The render target state.
*/
void Device::SetState(const RenderTargetState *renderTargetState)
{
    BindRenderTargetState(renderTargetState);
}

/**
  \brief Set the sampler state of a sampler.
  \param samplerState  The sampler state.
  \param id            The sampler (below MaxNumSamplerStates; 16..19 are also the vertex samplers).
*/
void Device::SetState(const SamplerState *samplerState, unsigned int id)
{
#line 1060
    rwASSERT(id < MaxNumSamplerStates);
    re_pc::SetSampler(id, static_cast<const pc::SamplerState *>(samplerState)->Rw4());
}

/**
  \brief Set the blend state: per-target blending and colour write masks, blend factor, alpha to mask and
  the alpha test (high precision blending has no PC meaning).
  \param blendState  The blend state.
*/
void Device::SetState(const BlendState *blendState)
{
    m_blendStateDisabled = false;
    re_pc::SetBlendState(static_cast<const pc::BlendState *>(blendState)->Rw4());
}

/**
  \brief Set the depth/stencil state with an explicit stencil reference.
  \param depthStencilState  The depth/stencil state.
  \param stencilRef         The stencil reference value.
*/
void Device::SetState(const DepthStencilState *depthStencilState, unsigned int stencilRef)
{
    m_depthStencilStateDisabled = false;
    re_pc::SetDepthStencilState(static_cast<const pc::DepthStencilState *>(depthStencilState)->Rw4());
    re_pc::SetStencilRef(stencilRef);
}

/**
  \brief Set the depth/stencil state with its own stencil reference.
  \param depthStencilState  The depth/stencil state.
*/
void Device::SetState(const DepthStencilState *depthStencilState)
{
    SetState(depthStencilState, static_cast<const pc::DepthStencilState *>(depthStencilState)->stencilref);
}

/**
  \brief Set the rasterizer state.
  \param rasterizerState  The rasterizer state.
*/
void Device::SetState(const RasterizerState *rasterizerState)
{
    m_rasterizerStateDisabled = false;
    re_pc::SetRasterizerState(static_cast<const pc::RasterizerState *>(rasterizerState)->Rw4());
}

/**
  \brief Copy the values of a program variable state's buffer into the vertex or pixel register file.
  \param programVariables  The program variable state.
*/
void Device::SetState(const ProgramVariableState *programVariables)
{
#line 1112
    rwASSERTM(programVariables != 0, ("NULL ProgramVariableState"));

    const unsigned int numConstants = programVariables->m_numConstants;
    const ProgramVariableBuffer *programVariableBuffer = programVariables->m_programVariableBuffer;
    const unsigned int index = programVariables->m_index;

#line 1121
    rwASSERT(numConstants > 0);

    const ProgramBuffer::Type programType = programVariableBuffer->GetProgramType();
    const void *buffer = programVariableBuffer->m_buffer;

    switch (programVariableBuffer->GetDataType())
    {
    case ProgramVariableHandle::DATATYPE_FLOAT:
        re_pc::SetFloatConstants(programType, index, static_cast<const float *>(buffer), numConstants);
        break;
    case ProgramVariableHandle::DATATYPE_INT:
        re_pc::SetIntConstants(programType, index, static_cast<const int32_t *>(buffer), numConstants);
        break;
    case ProgramVariableHandle::DATATYPE_BOOL:
        re_pc::SetBoolConstants(programType, index, static_cast<const uint32_t *>(buffer), numConstants);
        break;
    default:
        break;
    }
}

/**
  \brief Unbind the texture of a sampler.
  \param samplerId  The sampler.
*/
void Device::DisableSamplerState(unsigned int samplerId)
{
#line 1158
    rwASSERT(samplerId < GetNumAvailableSamplers());
    re_pc::SetTexture(samplerId, NULL);
}

/**
  \brief Unbind every render target and the depth/stencil target.
*/
void Device::DisableRenderTargetState()
{
    Rw4PixelBuffer *colors[4] = {NULL, NULL, NULL, NULL};
    re_pc::SetRenderTargets(colors, NULL);
}

/**
  \brief Mark the blend state disabled (a draw asserts on it); the device keeps the last one.
*/
void Device::DisableBlendState()
{
    m_blendStateDisabled = true;
}

/**
  \brief Mark the depth/stencil state disabled (a draw asserts on it).
*/
void Device::DisableDepthStencilState()
{
    m_depthStencilStateDisabled = true;
}

/**
  \brief Mark the rasterizer state disabled (a draw asserts on it).
*/
void Device::DisableRasterizerState()
{
    m_rasterizerStateDisabled = true;
}

/**
  \brief Unbind the vertex program.
*/
void Device::DisableVertexProgramState()
{
    re_pc::SetVertexProgram(NULL, NULL, NULL, 0);
    m_currentVertexProgramState = NULL;
    m_vertexProgramStateDisabled = true;
}

/**
  \brief Clear colour targets of the bound render targets.
  \param clearParameters  The colour.
  \param id               TARGETID_COLOR0..3 or TARGETID_COLOR_ALL.
*/
void Device::Clear(const ClearColorParameters &clearParameters, RenderTargetState::TargetID id)
{
    re_pc::Clear(ClearTargetFlags(id), reinterpret_cast<const float *>(&clearParameters.color), 1.0f, 0, NULL);
}

/**
  \brief Clear the depth and / or stencil of the bound depth target.
  \param clearParameters  Which (D3DCLEAR_ZBUFFER / STENCIL) and the values.
*/
void Device::Clear(const ClearDepthStencilParameters &clearParameters)
{
    re_pc::Clear(clearParameters.flags & (D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL), NULL, clearParameters.depthValue,
                 clearParameters.stencilValue, NULL);
}

/**
  \brief Clear colour targets and the depth / stencil in one go.
*/
void Device::Clear(const ClearColorParameters &clearColorParameters, const ClearDepthStencilParameters &clearDepthStencilParameters, RenderTargetState::TargetID id)
{
    re_pc::Clear((clearDepthStencilParameters.flags & (D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL)) | ClearTargetFlags(id),
                 reinterpret_cast<const float *>(&clearColorParameters.color), clearDepthStencilParameters.depthValue,
                 clearDepthStencilParameters.stencilValue, NULL);
}

/**
  \brief Draw instanced primitives (from the bound vertex streams).
*/
void Device::Draw(const DrawInstancedParameters &drawInstancedParameters)
{
#line 1398
    rwASSERT(m_blendStateDisabled == false);
    rwASSERT(m_depthStencilStateDisabled == false);
    rwASSERT(m_rasterizerStateDisabled == false);

    re_pc::DrawInstanced(drawInstancedParameters.m_primitiveType, drawInstancedParameters.m_startVertex,
                         drawInstancedParameters.m_instanceVertexCount, drawInstancedParameters.m_startInstance,
                         drawInstancedParameters.m_instanceCount);
}

/**
  \brief Draw instanced indexed primitives.
*/
void Device::Draw(const DrawIndexedInstancedParameters &drawIndexedInstancedParameters)
{
#line 1483
    rwASSERT(m_blendStateDisabled == false);
    rwASSERT(m_depthStencilStateDisabled == false);
    rwASSERT(m_rasterizerStateDisabled == false);

    re_pc::DrawIndexedInstanced(drawIndexedInstancedParameters.m_primitiveType,
                                static_cast<int32_t>(drawIndexedInstancedParameters.m_baseVertexIndex),
                                drawIndexedInstancedParameters.m_startIndex, drawIndexedInstancedParameters.m_instanceIndexCount,
                                drawIndexedInstancedParameters.m_startInstance, drawIndexedInstancedParameters.m_instanceCount);
}

/**
  \brief Forget the pixel buffer wherever it is bound.
*/
void Device::UnSetResource(PixelBuffer *pixelBuffer)
{
    re_pc::UnbindObject(pixelBuffer);
}

/**
  \brief Forget the texture wherever it is bound.
*/
void Device::UnSetResource(Texture *texture)
{
    re_pc::UnbindObject(texture);
}

/**
  \brief Forget the vertex descriptor (the PC binds inputs per vertex program state; nothing to do).
*/
void Device::UnSetResource(VertexDescriptor * /*vertexDescriptor*/)
{
}

/**
  \brief Forget the vertex buffer wherever it is bound.
*/
void Device::UnSetResource(VertexBuffer *vertexBuffer)
{
    re_pc::UnbindObject(vertexBuffer);
}

/**
  \brief Forget the index buffer.
*/
void Device::UnSetResource(IndexBuffer *indexBuffer)
{
    re_pc::UnbindObject(indexBuffer);
}

/**
  \brief Forget the program (as the pixel program, or as the shader of the bound vertex program state).
*/
void Device::UnSetResource(ProgramBuffer *programBuffer)
{
    re_pc::UnbindObject(programBuffer->PCGetCachedPart());
}

/**
  \brief Forget the vertex program state.
*/
void Device::UnSetResource(VertexProgramState *vertexProgramState)
{
    if (m_currentVertexProgramState == vertexProgramState)
    {
        m_currentVertexProgramState = NULL;
    }
    re_pc::UnbindObject(&static_cast<pc::VertexProgramState *>(vertexProgramState)->GetCached()->shader);
}

/**
  \brief No front buffer texture on PC (the swap chain is the front buffer).
  \return NULL.
*/
Texture *Device::Xbox2GetFrontBuffer()
{
    SK8_STUB_MSG("Device::Xbox2GetFrontBuffer: no front buffer texture on PC");
    return NULL;
}

/**
  \brief The presentation interval is the swap interval on PC.
  \param interval  A D3DPRESENT_INTERVAL value.
*/
void Device::Xbox2SetPresentationInterval(unsigned int interval)
{
    m_parameters.presentationInterval = interval;
    g_presentationInterval = interval;
    re_pc::SetSyncInterval(SyncIntervalOf(interval));
}

/**
  \brief No immediate-present threshold on PC (accepted, ignored).
*/
void Device::Xbox2SetPresentationImmediateThreshold(unsigned int)
{
}

/**
  \brief No video scaler on PC: the final pass scales to the window (accepted, ignored).
*/
void Device::Xbox2SetVideoScalarParameters(const _D3DVIDEO_SCALER_PARAMETERS &scaler)
{
    m_parameters.scaler = scaler;
}

/**
  \brief The device parameters.
  \param parameters  Receives them.
*/
void Device::GetParameters(Device::Parameters &parameters)
{
    parameters = m_parameters;
}

// ---- out-of-line halves of the inline binding and draw calls (device.h) -------------------------------

void Device::PCSetTexture(Texture *texture, unsigned int id)
{
    re_pc::SetTexture(id, texture);
}

void Device::PCSetStreamSource(VertexBuffer *vertexBuffer, unsigned int id, unsigned int offset)
{
    re_pc::SetVertexBuffer(id, vertexBuffer, offset);
}

void Device::PCSetIndices(IndexBuffer *indexBuffer)
{
    re_pc::SetIndexBuffer(indexBuffer);
}

void Device::PCSetVertexProgramState(const VertexProgramState *vertexProgramState)
{
    pc::VertexProgramState *state = const_cast<pc::VertexProgramState *>(static_cast<const pc::VertexProgramState *>(vertexProgramState));
    pc::VertexProgramStateCached *cached = state->GetCached();
    m_vertexProgramStateDisabled = false;
    re_pc::SetVertexProgram(&cached->shader, &cached->binding, cached->streamStrides, cached->instanceStreams);
}

void Device::PCSetPixelProgram(const ProgramBuffer *pixelProgram)
{
    re_pc::SetPixelProgram(pixelProgram != NULL ? pixelProgram->PCGetCachedPart() : NULL);
}

void Device::PCSetViewport(const _D3DVIEWPORTF9 &viewport)
{
    re_pc::SetViewport(viewport.X, viewport.Y, viewport.Width, viewport.Height, viewport.MinZ, viewport.MaxZ);
}

void Device::PCSetScissorRect(const tagRECT &rect)
{
    re_pc::SetScissor(rect.left, rect.top, rect.right, rect.bottom);
}

void Device::PCDraw(_D3DPRIMITIVETYPE primType, unsigned int startVertex, unsigned int vertexCount)
{
    re_pc::Draw(primType, startVertex, vertexCount);
}

void Device::PCDrawIndexed(_D3DPRIMITIVETYPE primType, int baseVertexIndex, unsigned int startIndex, unsigned int indexCount)
{
    re_pc::DrawIndexed(primType, baseVertexIndex, startIndex, indexCount);
}

float *Device::PCBeginFloatConstants(ProgramBuffer::Type programType, unsigned int firstRegister, unsigned int count)
{
    return re_pc::BeginFloatConstants(programType, firstRegister, count);
}

void Device::PCEndFloatConstants(ProgramBuffer::Type programType, unsigned int firstRegister, unsigned int count)
{
    re_pc::EndFloatConstants(programType, firstRegister, count);
}

// ---- int / bool shader constant iterators ------------------------------------------------------------

void Device::EndShaderStates(IntShaderStateIterator &)
{
    SK8_STUB_MSG("Device::EndShaderStates(IntShaderStateIterator): int register writes are not wired (no user found)");
}

void Device::EndShaderStates(BoolShaderStateIterator &)
{
    SK8_STUB_MSG("Device::EndShaderStates(BoolShaderStateIterator): bool register writes are not wired (no user found)");
}

// ---- the D3DDevice shim (design 1.6) ---------------------------------------------------------------

namespace pc {

void D3DDeviceShim::BeginTiling(DWORD /*flags*/, DWORD /*count*/, const D3DRECT * /*rects*/, const D3DVECTOR4 *clearColor,
                                float z, DWORD stencil)
{
    // No tiling on PC; what remains is the clear BeginTiling implies (colour when given, depth, stencil).
    re_pc::Clear((clearColor != NULL ? D3DCLEAR_ALLTARGETS : 0) | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL,
                 clearColor != NULL ? &clearColor->x : NULL, z, stencil, NULL);
}

HRESULT D3DDeviceShim::EndTiling(DWORD resolveFlags, const D3DRECT *resolveRects, renderengine::Texture *destTexture,
                                 const D3DVECTOR4 *clearColor, float z, DWORD stencil, const D3DRESOLVE_PARAMETERS * /*params*/)
{
    // EndTiling resolves when given a texture; the tile loop itself does not exist on PC.
    if (destTexture != NULL)
    {
        const bool depth = (resolveFlags & D3DRESOLVE_DEPTHSTENCIL) != 0;
        re_pc::Resolve(NULL, depth, reinterpret_cast<const re_pc::Rect *>(resolveRects), destTexture, 0, 0, 0, 0,
                       resolveFlags, clearColor != NULL ? &clearColor->x : NULL, z, stencil);
    }
    return S_OK;
}

void D3DDeviceShim::ClearF(DWORD flags, const D3DRECT *rect, const D3DVECTOR4 *color, float z, DWORD stencil)
{
    re_pc::Clear(flags, color != NULL ? &color->x : NULL, z, stencil, reinterpret_cast<const re_pc::Rect *>(rect));
}

void D3DDeviceShim::SetPredication(DWORD /*mask*/)
{
    // Predication selects tiles; there are none on PC.
}

void D3DDeviceShim::Resolve(DWORD flags, const D3DRECT *srcRect, renderengine::Texture *destTexture, const D3DPOINT *destPoint,
                            UINT destLevel, UINT destSliceOrFace, const D3DVECTOR4 *clearColor, float z, DWORD stencil,
                            const D3DRESOLVE_PARAMETERS * /*params*/)
{
    const bool depth = (flags & D3DRESOLVE_DEPTHSTENCIL) != 0;
    re_pc::Resolve(NULL, depth, reinterpret_cast<const re_pc::Rect *>(srcRect), destTexture,
                   destPoint != NULL ? static_cast<uint32_t>(destPoint->x) : 0, destPoint != NULL ? static_cast<uint32_t>(destPoint->y) : 0,
                   destLevel, destSliceOrFace, flags, clearColor != NULL ? &clearColor->x : NULL, z, stencil);
}

void D3DDeviceShim::SetShaderGPRAllocation(DWORD /*flags*/, DWORD /*vertexShaderCount*/, DWORD /*pixelShaderCount*/)
{
    // No unified-shader register split on PC.
}

void D3DDeviceShim::InsertCallback(D3DCALLBACKTYPE /*type*/, void (*callback)(DWORD), DWORD context)
{
    // The command stream "reaches" the callback when it is recorded on PC (design 1.5 #14/15).
    if (callback != NULL)
    {
        callback(context);
    }
}

void D3DDeviceShim::SetGammaRamp(DWORD /*reserved*/, DWORD /*flags*/, const D3DGAMMARAMP *ramp)
{
    if (ramp != NULL)
    {
        re_pc::SetGammaRamp(ramp->red);
    }
}

HRESULT D3DDeviceShim::BeginIndexedVertices(D3DPRIMITIVETYPE primitiveType, INT baseVertexIndex, UINT numVertices,
                                            UINT indexCount, D3DFORMAT indexDataFormat, UINT vertexStreamZeroStride,
                                            void **indexData, void **vertexData)
{
    const bool ok = re_pc::BeginIndexedVertices(primitiveType, baseVertexIndex, numVertices, indexCount,
                                                indexDataFormat == D3DFMT_INDEX32, vertexStreamZeroStride, indexData,
                                                vertexData);
    return ok ? S_OK : E_FAIL;
}

void D3DDeviceShim::EndIndexedVertices()
{
    re_pc::EndIndexedVertices();
}

void *D3DDeviceShim::BeginVertices(D3DPRIMITIVETYPE primitiveType, UINT vertexCount, UINT vertexStreamZeroStride)
{
    return re_pc::BeginVertices(primitiveType, vertexCount, vertexStreamZeroStride);
}

void D3DDeviceShim::EndVertices()
{
    re_pc::EndVertices();
}

void D3DDeviceShim::AcquireThreadOwnership()
{
    re_pc::AcquireThreadOwnership();
}

void D3DDeviceShim::ReleaseThreadOwnership()
{
    re_pc::ReleaseThreadOwnership();
}

DWORD D3DDeviceShim::InsertFence()
{
    return re_pc::InsertFence();
}

void D3DDeviceShim::BlockOnFence(DWORD fence)
{
    re_pc::BlockOnFence(fence);
}

BOOL D3DDeviceShim::IsFencePending(DWORD fence)
{
    return re_pc::IsFencePending(fence) ? TRUE : FALSE;
}

void D3DDeviceShim::BlockUntilIdle()
{
    re_pc::BlockUntilIdle();
}

} // namespace pc

} // namespace renderengine
