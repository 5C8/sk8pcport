// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Device on Xbox 360: creating and resetting the D3D device and the global surfaces
/// (back buffer and depth/stencil in EDRAM, predicated tiling when they do not fit, front buffer
/// textures), presenting, fences, binding the render states and clearing and drawing.
///
/// The asserts and messages carry the line numbers they had in the original source (the binary's
/// __LINE__ values); a #line directive in front of each one sets them.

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

#include <d3d9.h>
#include <d3d9gpu.h>
#include <d3d9types.h>
#include <new>
#include <string.h>
#include <winnt.h>
#include <xbox.h>
#include <xgraphics.h>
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
Direct3D *Device::m_object;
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

/**
  \brief Set the defaults for a display mode: 32-bit back and front buffers of the mode's size, a
  24-bit depth/stencil buffer created with the device, no multisampling, one vertical sync per
  present, the default ring buffer sizes and no video scaling.
  \param displayType  The display mode (DISPLAYTYPE_DEFAULT: the size of the current video mode).
*/
// 0x833FE000
void Device::Parameters::Initialize(Device::Parameters::DisplayType displayType)
{
    backBufferFormat = PIXELFORMAT_A8R8G8B8;
    frontBufferFormat = PIXELFORMAT_LE_X8R8G8B8;
    behaviorFlags = D3DCREATE_BUFFER_2_FRAMES;
    multiSampleType = D3DMULTISAMPLE_NONE;
    swapEffect = D3DSWAPEFFECT_DISCARD;
    depthStencilFormat = PIXELFORMAT_D24S8;
    depthStencilAutoCreate = true;
    presentationInterval = D3DPRESENT_INTERVAL_ONE;
    flags = 0;
    colorSpace = D3DCOLORSPACE_RGB;
    // 0: FixD3DDefaults picks the D3D defaults.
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
        backBufferWidth = 720;
        backBufferHeight = 480;
        frontBufferWidth = 720;
        frontBufferHeight = 480;
        refreshRateInHz = 60;
        break;

    case DISPLAYTYPE_NTSC:
    case DISPLAYTYPE_PAL_60:
        backBufferWidth = 640;
        backBufferHeight = 480;
        frontBufferWidth = 640;
        frontBufferHeight = 480;
        refreshRateInHz = 60;
        break;

    case DISPLAYTYPE_PAL_50:
        backBufferWidth = 640;
        backBufferHeight = 576;
        frontBufferWidth = 640;
        frontBufferHeight = 576;
        refreshRateInHz = 50;
        break;

    case DISPLAYTYPE_HDTV_720P:
        backBufferWidth = 1280;
        backBufferHeight = 720;
        frontBufferWidth = 1280;
        frontBufferHeight = 720;
        refreshRateInHz = 60;
        break;

    case DISPLAYTYPE_HDTV_1080i:
        backBufferWidth = 1920;
        backBufferHeight = 1080;
        frontBufferWidth = 1920;
        frontBufferHeight = 1080;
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
  \brief Check the parameters: a front buffer format the display can scan out, a back buffer format
  that can be rendered to, and a front buffer of at least 320x200.
  \return true when they are valid (otherwise a message says what is wrong).
*/
// 0x833FE220
bool Device::Parameters::Validate() const
{
    if (frontBufferFormat != PIXELFORMAT_LE_X8R8G8B8
        && frontBufferFormat != PIXELFORMAT_LE_A8R8G8B8
        && frontBufferFormat != PIXELFORMAT_LE_X2R10G10B10
        && frontBufferFormat != PIXELFORMAT_LE_A2R10G10B10)
    {
#line 180
        rwMESSAGE(("Frontbuffer pixel format is invalid."));
        return false;
    }

    if (backBufferFormat != PIXELFORMAT_A8R8G8B8
        && backBufferFormat != PIXELFORMAT_X8R8G8B8
        && backBufferFormat != PIXELFORMAT_A2R10G10B10
        && backBufferFormat != PIXELFORMAT_X2R10G10B10
        && backBufferFormat != PIXELFORMAT_A2B10G10R10F_EDRAM
        && backBufferFormat != PIXELFORMAT_G16R16
        && backBufferFormat != PIXELFORMAT_G16R16F
        && backBufferFormat != PIXELFORMAT_G16R16_EDRAM
        && backBufferFormat != PIXELFORMAT_A16B16G16R16_EDRAM
        && backBufferFormat != PIXELFORMAT_R32F
        && backBufferFormat != PIXELFORMAT_A16B16G16R16
        && backBufferFormat != PIXELFORMAT_A16B16G16R16F
        && backBufferFormat != PIXELFORMAT_G32R32F)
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
  \brief Replace the ring buffer sizes left 0 with the D3D defaults: a 32KB primary and a 2MB
  secondary ring buffer in 32 segments (more for a secondary buffer over 16MB).
*/
// 0x833FE3F8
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
        if (secondarySize > 16 * 1024 * 1024)
        {
            // As the binary computes it: the secondary size in 512-byte units, times 1024.
            segmentCount = (secondarySize / 512) * 1024;
        }
    }
}

/**
  \brief First initialization: no D3D device yet, every global cleared and the parameters set to
  the defaults of the current video mode.
  \return true.
*/
// 0x833FE458
bool Device::Initialize()
{
#line 260
    rwASSERT(m_state == STATE_COLD);

    m_object = Direct3DCreate9(D3D_SDK_VERSION);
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
  \brief Fill the D3D presentation parameters from device parameters. RenderEngine creates the back,
  depth/stencil and front buffers itself (InitializeGlobalBuffers), so D3D creates none of them.
  \param present     Receives the presentation parameters.
  \param parameters  The device parameters.
*/
// 0x833FE670
void Device::InitPresentParameters(_D3DPRESENT_PARAMETERS_ &present, const Device::Parameters &parameters)
{
    memset(&present, 0, sizeof(present));

    present.SwapEffect = parameters.swapEffect;
    present.EnableAutoDepthStencil = FALSE;
    present.BackBufferWidth = parameters.backBufferWidth;
    present.BackBufferHeight = parameters.backBufferHeight;
    present.BackBufferFormat = static_cast<D3DFORMAT>(parameters.backBufferFormat);
    present.BackBufferCount = 1;
    present.AutoDepthStencilFormat = static_cast<D3DFORMAT>(parameters.depthStencilFormat);
    present.MultiSampleType = parameters.multiSampleType;
    present.FullScreen_RefreshRateInHz = parameters.refreshRateInHz;
    present.Flags = parameters.flags;
    present.PresentationInterval = parameters.presentationInterval;
    present.DisableAutoBackBuffer = TRUE;
    present.DisableAutoFrontBuffer = TRUE;
    present.FrontBufferFormat = static_cast<D3DFORMAT>(parameters.frontBufferFormat);
    present.FrontBufferColorSpace = static_cast<D3DCOLORSPACE>(parameters.colorSpace);
    present.RingBufferParameters.Flags = 0;
    present.RingBufferParameters.PrimarySize = parameters.primarySize;
    present.RingBufferParameters.pPrimary = NULL;
    present.RingBufferParameters.SecondarySize = parameters.secondarySize;
    present.RingBufferParameters.pSecondary = NULL;
    present.RingBufferParameters.SegmentCount = parameters.segmentCount;
    present.VideoScalerParameters = parameters.scaler;
}

/**
  \brief Bind the global back buffer and depth/stencil buffer as the only render targets.
*/
// 0x833FE768
void Device::EnsureDefaultRenderTarget()
{
    D3DSURFACES surfaces;
    surfaces.pDepthStencilSurface = m_depthStencilSurface;
    surfaces.pRenderTarget[0] = m_renderSurface;
    surfaces.pRenderTarget[1] = NULL;
    surfaces.pRenderTarget[2] = NULL;
    surfaces.pRenderTarget[3] = NULL;

    m_device->SetSurfaces(&surfaces, 0);
}

/**
  \brief Create the global surfaces for the current parameters: the back buffer and (when asked
  for) the depth/stencil buffer in EDRAM, split into horizontal tiles for predicated tiling when
  both do not fit, and the front buffer texture (two of them while tiling) to resolve into.
*/
// 0x834068B8
void Device::InitializeGlobalBuffers()
{
    const unsigned int backBufferHeight = m_parameters.backBufferHeight;
    const unsigned int width = m_parameters.backBufferWidth;
    const _D3DMULTISAMPLE_TYPE multiSampleType = m_parameters.multiSampleType;
    unsigned int height = backBufferHeight;
    const PixelFormat backBufferFormat = m_parameters.backBufferFormat;
    const bool depthStencilAutoCreate = m_parameters.depthStencilAutoCreate;

    unsigned int edramSize = XGSurfaceSize(width, height, static_cast<D3DFORMAT>(backBufferFormat), multiSampleType);
    const PixelFormat depthStencilFormat = m_parameters.depthStencilFormat;
    if (depthStencilAutoCreate)
    {
        edramSize += XGSurfaceSize(width, height, static_cast<D3DFORMAT>(depthStencilFormat), multiSampleType);
    }

    if (edramSize > GPU_EDRAM_TILES)
    {
        // Predicated tiling: split the screen into the fewest horizontal tiles whose surfaces fit.
        unsigned int numTiles = 1;
        do
        {
            ++numTiles;
            height = backBufferHeight / numTiles;

            // Whole EDRAM tiles, then whole texture tiles (the tiles are resolved into the front
            // buffer).
            if (multiSampleType == D3DMULTISAMPLE_2_SAMPLES)
            {
                height = XGNextMultiple(height, GPU_EDRAM_TILE_HEIGHT_2X);
            }
            else if (multiSampleType == D3DMULTISAMPLE_4_SAMPLES)
            {
                height = XGNextMultiple(height, GPU_EDRAM_TILE_HEIGHT_4X);
            }
            else
            {
                height = XGNextMultiple(height, GPU_EDRAM_TILE_HEIGHT_1X);
            }
            height = XGNextMultiple(height, GPU_TEXTURE_TILE_DIMENSION);

            edramSize = XGSurfaceSize(width, height, static_cast<D3DFORMAT>(backBufferFormat), multiSampleType);
            if (depthStencilAutoCreate)
            {
                edramSize += XGSurfaceSize(width, height, static_cast<D3DFORMAT>(depthStencilFormat), multiSampleType);
            }
        }
        while (edramSize > GPU_EDRAM_TILES);

        m_numTiles = numTiles;

        m_tileRects[0].x1 = 0;
        m_tileRects[0].y1 = 0;
        m_tileRects[0].x2 = width;
        m_tileRects[0].y2 = height;
        for (unsigned int tile = 1; tile < numTiles; ++tile)
        {
            m_tileRects[tile].x1 = 0;
            m_tileRects[tile].y1 = m_tileRects[tile - 1].y2;
            m_tileRects[tile].x2 = width;
            m_tileRects[tile].y2 = m_tileRects[tile].y1 + height;
        }

        // The last tile ends at the bottom of the screen.
        if (static_cast<unsigned int>(m_tileRects[numTiles - 1].y2) > backBufferHeight)
        {
            m_tileRects[numTiles - 1].y2 = backBufferHeight;
        }
    }
    else
    {
        m_numTiles = 0;
    }

    // The back buffer (one tile high while tiling) and the depth/stencil buffer, in the global
    // surface objects.
    PixelBuffer::Parameters pixelBufferParams;
    pixelBufferParams.SetFlags(0);
    pixelBufferParams.SetType(PixelBuffer::TYPE_RENDERTARGET);
    pixelBufferParams.SetWidth(width);
    pixelBufferParams.SetHeight(height);
    pixelBufferParams.SetFormat(backBufferFormat);
    pixelBufferParams.SetMultiSampleType(multiSampleType);
    pixelBufferParams.SetColorExpBias(0);
    m_renderSurface = PixelBuffer::Initialize(rw::Resource(m_backBufferObj), pixelBufferParams);

    if (depthStencilAutoCreate)
    {
        pixelBufferParams.SetType(PixelBuffer::TYPE_DEPTHSTENCIL);
        pixelBufferParams.SetWidth(width);
        pixelBufferParams.SetHeight(height);
        pixelBufferParams.SetColorExpBias(0);
        pixelBufferParams.SetFormat(m_parameters.depthStencilFormat);
        pixelBufferParams.SetMultiSampleType(m_parameters.multiSampleType);
        m_depthStencilSurface = PixelBuffer::Initialize(rw::Resource(m_depthStencilBufferObj), pixelBufferParams);
    }
    else
    {
        m_depthStencilSurface = NULL;
    }

    // The front buffer textures live in the global objects; only their pixel data is allocated.
    const unsigned int frontBufferWidth = m_parameters.frontBufferWidth;
    const unsigned int frontBufferHeight = m_parameters.frontBufferHeight;
    const PixelFormat frontBufferFormat = m_parameters.frontBufferFormat;

    Texture2D::Parameters textureParams;
    textureParams.SetFlags(0);
    textureParams.SetMipLevels(1);
    textureParams.SetWidth(frontBufferWidth);
    textureParams.SetHeight(frontBufferHeight);
    textureParams.SetFormat(frontBufferFormat);

    rw::ResourceDescriptor textureResDesc(sizeof(Texture2D), 4);
    textureResDesc.Xbox2GetPhysicalResourceDescriptor() =
        rw::Xbox2PhysicalResourceDescriptor(Texture2D::Xbox2GetPhysicalMemorySize(textureParams), GPU_TEXTURE_ALIGNMENT);
#line 513
    rwASSERT(sizeof(rw::uint128_t) * Device::TexturePadding >= textureResDesc.GetMemoryResourceDescriptor().GetSize());
    textureResDesc.GetMemoryResourceDescriptor() = rw::MemoryResourceDescriptor();

    rw::Resource frontBufferResource = GetRenderEngineAllocator()->Allocate(textureResDesc, RW_DEFAULT_NAMESTR);
    frontBufferResource.GetMemoryResource() = m_frontBuffersObj[0];
    m_frontBuffer = Texture2D::Initialize(frontBufferResource, textureParams);

    if (m_numTiles != 0)
    {
        // While tiling, frames alternate between two front buffers (see ShowPixelBuffer).
        frontBufferResource = GetRenderEngineAllocator()->Allocate(textureResDesc, RW_DEFAULT_NAMESTR);
        frontBufferResource.GetMemoryResource() = m_frontBuffersObj[1];
        Texture2D::Initialize(frontBufferResource, textureParams);
    }

    m_tiling = 0;
    m_currentFrontBuffer = 0;
    m_numFrontBuffers = (m_numTiles != 0) ? 2 : 1;

    EnsureDefaultRenderTarget();
}

/**
  \brief Start the device: create the D3D device and the global surfaces, and the default render
  target state.
  \param parameters  The device parameters.
  \return true when the device was created; false when the parameters are invalid or D3D fails.
*/
// 0x83406DE8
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

    D3DPRESENT_PARAMETERS present;
    InitPresentParameters(present, parameters);
    if (m_object->CreateDevice(0, D3DDEVTYPE_HAL, NULL, parameters.behaviorFlags, &present, &m_device) != D3D_OK)
    {
        return false;
    }

    m_previousFramesFences[0] = 0;
    m_previousFramesFences[1] = 0;

    InitializeGlobalBuffers();
    m_device->SetVertexDeclaration(NULL);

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
  \brief Release the global surfaces and the pixel data of the front buffers.
*/
// 0x83404370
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

    m_device->BlockUntilIdle();

    Texture *frontBuffer0 = reinterpret_cast<Texture *>(m_frontBuffersObj[0]);
    Texture *frontBuffer1 = reinterpret_cast<Texture *>(m_frontBuffersObj[1]);

    rw::Resource freeResource;
    if (m_numTiles != 0)
    {
        freeResource.Xbox2GetPhysicalResource() = reinterpret_cast<void *>(frontBuffer1->Xbox2GetAddress());
        GetRenderEngineAllocator()->Free(freeResource);
        frontBuffer1->Release();
    }

    freeResource.Xbox2GetPhysicalResource() = reinterpret_cast<void *>(frontBuffer0->Xbox2GetAddress());
    GetRenderEngineAllocator()->Free(freeResource);
    frontBuffer0->Release();
}

/**
  \brief Reset the device for new parameters (recreating the global surfaces).
  \param parameters  The new device parameters.
  \return true when D3D reset the device.
*/
// 0x83407048
bool Device::Reset(const Device::Parameters &parameters)
{
#line 651
    rwASSERT(STATE_START == m_state);
    rwASSERT(parameters.Validate());

    ReleaseGlobalBuffers();

    D3DPRESENT_PARAMETERS present;
    InitPresentParameters(present, parameters);
    if (m_device->Reset(&present) != D3D_OK)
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
  \brief Stop the device: free the default render target state and the global surfaces, unbind
  everything and release the D3D device.
*/
// 0x83404510
void Device::Stop()
{
#line 682
    rwASSERT(m_state == STATE_START);
    rwASSERT(m_device != NULL);

    GetRenderEngineAllocator()->Free(rw::Resource(const_cast<RenderTargetState *>(m_defaultRenderTargetState)));
    ReleaseGlobalBuffers();

    D3DDevice *device = m_device;
    device->SetVertexDeclaration(NULL);
    device->SetIndices(NULL);
    device->SetVertexShader(NULL);
    device->SetPixelShader(NULL);
    for (unsigned int stream = 0; stream < MaxNumVertexBuffers; ++stream)
    {
        device->SetStreamSource(stream, NULL, 0, 0);
    }
    for (unsigned int sampler = 0; sampler < MaxNumTextures; ++sampler)
    {
        device->SetTexture(sampler, NULL);
    }
    device->Release();

    m_device = NULL;
    m_state = STATE_INITIALIZE;
}

/**
  \brief Final release, after Stop.
*/
// 0x833FE7C0
void Device::Release()
{
#line 718
    rwASSERT(m_state == STATE_INITIALIZE);
    rwASSERT(m_object != NULL);

    m_object = NULL;
    m_state = STATE_COLD;
}

/**
  \brief Whether the global back buffer or depth/stencil buffer is bound (the case in which clears
  start predicated tiling).
  \return true when one of them is set on the device.
*/
// 0x833FE878
bool Device::UsingGlobalRasters()
{
    D3DDevice *device = m_device;

    if (m_depthStencilSurface == NULL)
    {
        return 0 != m_renderSurface->IsSet(device);
    }

    return 0 != m_renderSurface->IsSet(device) || 0 != m_depthStencilSurface->IsSet(device);
}

/**
  \brief Present a pixel buffer: resolve it into the next front buffer and swap to that.
  \param pixelBuffer  The pixel buffer to show (normally the back buffer).
*/
// 0x834046E0
void Device::ShowPixelBuffer(PixelBuffer *pixelBuffer)
{
#line 759
    rwASSERT(pixelBuffer != NULL);

    D3DDevice *device = m_device;
    m_frontBuffer = reinterpret_cast<Texture *>(m_frontBuffersObj[m_currentFrontBuffer]);

    // With a single front buffer, wait for the previous frame's swap before resolving into it.
    if (m_numFrontBuffers == 1)
    {
        device->SynchronizeToPresentationInterval();
    }

    pixelBuffer->Xbox2ResolveTo(m_frontBuffer, 0, 0, 0, 0, 0, NULL, 1.0f, 0);

    m_currentFrontBuffer = (m_currentFrontBuffer + 1) % m_numFrontBuffers;
    m_tiling = 0;
    m_previousFramesFences[1] = m_previousFramesFences[0];
    m_previousFramesFences[0] = device->InsertFence();

    if (m_numFrontBuffers != 1)
    {
        device->SynchronizeToPresentationInterval();
    }

    device->Swap(m_frontBuffer, &m_parameters.scaler);
}

/**
  \brief Lock the front buffer for reading, once the GPU is idle.
  \param locked  Receives the pixels, format, pitch and size (NULL pixels and PIXELFORMAT_NA when
                 the lock fails).
  \return true when the front buffer was locked.
*/
// 0x83404828
bool Device::LockFrontBuffer(Device::LockedFrontBuffer &locked)
{
    BlockUntilIdle();

    Texture::Locked textureLocked;
    if (m_frontBuffer->Lock(Texture::LOCK_READ, 0, 0, textureLocked))
    {
        locked.pixelData = textureLocked.pixelData;
        locked.format = m_frontBuffer->GetFormat();
        locked.pitch = textureLocked.stride;
        locked.width = textureLocked.width;
        locked.height = textureLocked.height;
        return true;
    }

    locked.pixelData = NULL;
    locked.format = PIXELFORMAT_NA;
    locked.pitch = 0;
    locked.width = 0;
    locked.height = 0;
    return false;
}

/**
  \brief Unlock the front buffer locked with LockFrontBuffer.
  \param locked  The lock LockFrontBuffer returned.
*/
// 0x83404958
void Device::UnlockFrontBuffer(Device::LockedFrontBuffer &locked)
{
    Texture::Locked textureLocked;
    textureLocked.pixelData = const_cast<void *>(locked.pixelData);
    textureLocked.texture = m_frontBuffer;
    textureLocked.stride = locked.pitch;
    textureLocked.width = locked.width;
    textureLocked.height = locked.height;
    textureLocked.mipLevel = 0;
    textureLocked.index = 0;

    m_frontBuffer->Unlock(textureLocked);
}

/**
  \brief Send the pending commands to the GPU; nothing to do on Xbox 360.
*/
// 0x833FE910
void Device::Flush()
{
}

/**
  \brief Whether the GPU has finished a frame: the frames before the last two are finished, those
  two when their end-of-frame fences have passed.
  \param frameIndex  The frame (see GetCurrentFrameIndex).
  \return true when the frame is finished.
*/
// 0x833FE918
bool Device::IsFrameFinished(unsigned int frameIndex)
{
    if (frameIndex < m_frameIndex)
    {
        if (frameIndex == m_frameIndex - 1)
        {
            return !m_device->IsFencePending(m_previousFramesFences[0]);
        }
        return !m_device->IsFencePending(m_previousFramesFences[1]);
    }

    return false;
}

/**
  \brief D3D callback of SetTimeStamp: read the time base into the time stamp.
  \param lpPerformanceCount  The Device::TimeStamp to fill (its LARGE_INTEGER).
*/
// 0x833FE9A0
void Device::TimeStampCallBack(unsigned long context)
{
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(context));
}

/**
  \brief Bind a render target state's surfaces.
  \param renderTargetState  The render target state.
*/
// 0x833FE9A8
void Device::SetState(const RenderTargetState *renderTargetState)
{
    m_device->SetSurfaces(&static_cast<const xbox2::RenderTargetState *>(renderTargetState)->surfaces, 0);
}

/**
  \brief Set a sampler state on a sampler: the states D3D has no sampler state for go straight
  into the texture fetch constant, the others through SetSamplerState.
  \param samplerState  The sampler state.
  \param id            The sampler.
*/
// 0x833FE9C0
void Device::SetState(const SamplerState *samplerState, unsigned int id)
{
    const xbox2::SamplerState *state = static_cast<const xbox2::SamplerState *>(samplerState);
    D3DDevice *device = m_device;

    D3DTagCollection_Set(&device->m_Pending, D3DTag_Index(D3DTAG_TEXTUREFETCHCONSTANTS), D3DTag_SamplerMask(id));
    GPUTEXTURE_FETCH_CONSTANT &fetchConstant = device->m_Constants.TextureFetch[id];
    fetchConstant.ClampX = state->packedstate.packed.addressU;
    fetchConstant.ClampY = state->packedstate.packed.addressV;
    fetchConstant.ClampZ = state->packedstate.packed.addressW;
    fetchConstant.ClampPolicy = state->packedstate.packed.clamppolicy;
    fetchConstant.MipFilter = state->packedstate.packed.mipfilter;
    fetchConstant.GradExpAdjustH = state->packedstate.packed.hgradientexpbias;
    fetchConstant.GradExpAdjustV = state->packedstate.packed.vgradientexpbias;
    fetchConstant.BorderColor = state->packedstate.packed.bordercolor;
    fetchConstant.ForceBCWToMax = state->packedstate.packed.forcebcwtomax;
    fetchConstant.TriClamp = state->packedstate.packed.trilinearthreshold;

    D3DDevice_SetSamplerState_MipFilter(device, id, state->packedstate.packed.mipfilter);
    D3DDevice_SetSamplerState_AddressU(device, id, state->packedstate.packed.addressU);
    D3DDevice_SetSamplerState_AddressV(device, id, state->packedstate.packed.addressV);
    D3DDevice_SetSamplerState_AddressW(device, id, state->packedstate.packed.addressW);
    D3DDevice_SetSamplerState_BorderColor(device, id, state->packedstate.packed.bordercolor);
    D3DDevice_SetSamplerState_MinFilter(device, id, state->packedstate.packed.minfilter);
    D3DDevice_SetSamplerState_MinFilterZ(device, id, state->packedstate.packed.minfilterz);
    D3DDevice_SetSamplerState_MagFilter(device, id, state->packedstate.packed.magfilter);
    D3DDevice_SetSamplerState_MagFilterZ(device, id, state->packedstate.packed.magfilterz);
    D3DDevice_SetSamplerState_SeparateZFilterEnable(device, id, state->packedstate.packed.separatezfilterenable);
    D3DDevice_SetSamplerState_MaxAnisotropy(device, id, state->packedstate.packed.maxanisotropy);
    // The float states go through as their bits.
    D3DDevice_SetSamplerState_AnisotropyBias(device, id, *reinterpret_cast<const DWORD *>(&state->anisotropybias));
    D3DDevice_SetSamplerState_MipMapLodBias(device, id, *reinterpret_cast<const DWORD *>(&state->mipmaplodbias));
    D3DDevice_SetSamplerState_MaxMipLevel(device, id, state->packedstate.packed.maxmiplevel);
    D3DDevice_SetSamplerState_MinMipLevel(device, id, state->packedstate.packed.minmiplevel);
}

/**
  \brief Set a blend state: the blend of each render target, the colour write masks, blend
  factor, alpha to mask, high precision blending and the alpha test.
  \param blendState  The blend state.
*/
// 0x833FEBA8
void Device::SetState(const BlendState *blendState)
{
    const xbox2::BlendState *state = static_cast<const xbox2::BlendState *>(blendState);
    D3DDevice *device = m_device;

    m_blendStateDisabled = false;

    D3DDevice_SetBlendState(device, 0, state->blend[0]);
    D3DDevice_SetBlendState(device, 1, state->blend[1]);
    D3DDevice_SetBlendState(device, 2, state->blend[2]);
    D3DDevice_SetBlendState(device, 3, state->blend[3]);
    D3DDevice_SetRenderState_ColorWriteEnable(device, state->colorWriteEnable);
    D3DDevice_SetRenderState_ColorWriteEnable1(device, state->colorWriteEnable1);
    D3DDevice_SetRenderState_ColorWriteEnable2(device, state->colorWriteEnable2);
    D3DDevice_SetRenderState_ColorWriteEnable3(device, state->colorWriteEnable3);
    D3DDevice_SetRenderState_BlendFactor(device, state->blendFactor);
    D3DDevice_SetRenderState_AlphaToMaskEnable(device, state->alphaToMaskEnable);
    D3DDevice_SetRenderState_AlphaToMaskOffsets(device, state->alphaToMaskOffsets);
    D3DDevice_SetRenderState_HighPrecisionBlendEnable(device, state->highPrecisionBlendEnable);
    D3DDevice_SetRenderState_HighPrecisionBlendEnable1(device, state->highPrecisionBlendEnable1);
    D3DDevice_SetRenderState_HighPrecisionBlendEnable2(device, state->highPrecisionBlendEnable2);
    D3DDevice_SetRenderState_HighPrecisionBlendEnable3(device, state->highPrecisionBlendEnable3);
    D3DDevice_SetRenderState_AlphaTestEnable(device, state->alphatestenable);
    D3DDevice_SetRenderState_AlphaRef(device, state->alpharef);
    D3DDevice_SetRenderState_AlphaFunc(device, state->alphafunc);
}

/**
  \brief Set a depth/stencil state with a given stencil reference value.
  \param depthStencilState  The depth/stencil state.
  \param stencilRef         The stencil reference value (instead of the state's own).
*/
// 0x833FECD8
void Device::SetState(const DepthStencilState *depthStencilState, unsigned int stencilRef)
{
    const xbox2::DepthStencilState *state = static_cast<const xbox2::DepthStencilState *>(depthStencilState);
    D3DDevice *device = m_device;

    m_depthStencilStateDisabled = false;

    D3DDevice_SetRenderState_ZEnable(device, state->zenable);
    D3DDevice_SetRenderState_ZWriteEnable(device, state->zwriteenable);
    D3DDevice_SetRenderState_ZFunc(device, state->zfunc);
    D3DDevice_SetRenderState_StencilEnable(device, state->stencilenable);
    D3DDevice_SetRenderState_TwoSidedStencilMode(device, state->twosidedstencilmode);
    D3DDevice_SetRenderState_StencilFunc(device, state->stencilfunc);
    D3DDevice_SetRenderState_StencilFail(device, state->stencilfail);
    D3DDevice_SetRenderState_StencilZFail(device, state->stencilzfail);
    D3DDevice_SetRenderState_StencilPass(device, state->stencilpass);
    D3DDevice_SetRenderState_CCWStencilFunc(device, state->ccw_stencilfunc);
    D3DDevice_SetRenderState_CCWStencilFail(device, state->ccw_stencilfail);
    D3DDevice_SetRenderState_CCWStencilZFail(device, state->ccw_stencilzfail);
    D3DDevice_SetRenderState_CCWStencilPass(device, state->ccw_stencilpass);
    D3DDevice_SetRenderState_StencilRef(device, stencilRef);
    D3DDevice_SetRenderState_StencilMask(device, state->stencilmask);
    D3DDevice_SetRenderState_StencilWriteMask(device, state->stencilwritemask);
    D3DDevice_SetRenderState_CCWStencilRef(device, state->ccw_stencilref);
    D3DDevice_SetRenderState_CCWStencilMask(device, state->ccw_stencilmask);
    D3DDevice_SetRenderState_CCWStencilWriteMask(device, state->ccw_stencilwritemask);
    D3DDevice_SetRenderState_HiStencilEnable(device, state->histencilenable);
    D3DDevice_SetRenderState_HiStencilWriteEnable(device, state->histencilwriteenable);
    D3DDevice_SetRenderState_HiStencilFunc(device, state->histencilfunc);
    D3DDevice_SetRenderState_HiStencilRef(device, state->histencilref);
}

/**
  \brief Set a depth/stencil state with its own stencil reference value.
  \param depthStencilState  The depth/stencil state.
*/
// 0x833FEE20
void Device::SetState(const DepthStencilState *depthStencilState)
{
    SetState(depthStencilState, static_cast<const xbox2::DepthStencilState *>(depthStencilState)->stencilref);
}

/**
  \brief Set a rasterizer state.
  \param rasterizerState  The rasterizer state.
*/
// 0x833FEE28
void Device::SetState(const RasterizerState *rasterizerState)
{
    const xbox2::RasterizerState *state = static_cast<const xbox2::RasterizerState *>(rasterizerState);
    D3DDevice *device = m_device;

    m_rasterizerStateDisabled = false;

    D3DDevice_SetRenderState_CullMode(device, state->cullmode);
    D3DDevice_SetRenderState_FillMode(device, state->fillmode);
    D3DDevice_SetRenderState_ScissorTestEnable(device, state->scissortestenable);
    D3DDevice_SetRenderState_SlopeScaleDepthBias(device, state->slopescaledepthbias);
    D3DDevice_SetRenderState_DepthBias(device, state->depthbias);
    D3DDevice_SetRenderState_MultiSampleAntiAlias(device, state->multisampleantialias);
    D3DDevice_SetRenderState_MultiSampleMask(device, state->multisamplemask);
    D3DDevice_SetRenderState_ViewportEnable(device, state->viewportenable);
    D3DDevice_SetRenderState_HalfPixelOffset(device, state->halfpixeloffset);
    D3DDevice_SetRenderState_PrimitiveResetEnable(device, state->primitiveResetEnable);
    if (state->primitiveResetEnable)
    {
        D3DDevice_SetRenderState_PrimitiveResetIndex(device, state->primitiveResetIndex);
    }
}

/**
  \brief Set shader constants: copy a program variable state's float constants into the vertex or
  pixel shader constant shadow and mark them pending.
  \param programVariables  The program variable state.
*/
// 0x833FEF00
void Device::SetState(const ProgramVariableState *programVariables)
{
#line 1112
    rwASSERTM(programVariables != 0, ("NULL ProgramVariableState"));

    const unsigned int numConstants = programVariables->m_numConstants;
    const ProgramVariableBuffer *programVariableBuffer = programVariables->m_programVariableBuffer;
    const unsigned int index = programVariables->m_index;
    D3DDevice *device = m_device;

#line 1121
    rwASSERT(numConstants > 0);

    const ProgramBuffer::Type programType = programVariableBuffer->GetProgramType();
    const void *buffer = programVariableBuffer->m_buffer;

    D3DVECTOR4 *constants;
    if (programType == ProgramBuffer::TYPE_VERTEX)
    {
        D3DDevice_BeginVertexShaderConstantF1(device, index, &constants, numConstants);
    }
    else
    {
#line 1135
        rwASSERT(ProgramBuffer::TYPE_PIXEL == programVariableBuffer->GetProgramType());
        D3DDevice_BeginPixelShaderConstantF1(device, index, &constants, numConstants);
    }

    XMemCpy(constants, buffer, numConstants * sizeof(D3DVECTOR4));
    D3DDevice_EndShaderConstantF1(device);
}

/**
  \brief Unbind the texture of a sampler.
  \param samplerId  The sampler.
*/
// 0x833FF0D8
void Device::DisableSamplerState(unsigned int samplerId)
{
#line 1158
    rwASSERT(samplerId < GetNumAvailableSamplers());
    m_device->SetTexture(samplerId, NULL);
}

/**
  \brief Unbind every render target and the depth/stencil surface.
*/
// 0x833FF170
void Device::DisableRenderTargetState()
{
    D3DDevice *device = m_device;

    for (unsigned int target = 0; target < RenderTargetState::MaxNumColorTargets; ++target)
    {
        device->SetRenderTarget(target, NULL);
    }
    device->SetDepthStencilSurface(NULL);
}

/**
  \brief Mark the blend state disabled (drawing asserts that a blend state is set).
*/
// 0x833FF1D0
void Device::DisableBlendState()
{
    m_blendStateDisabled = true;
}

/**
  \brief Mark the depth/stencil state disabled (drawing asserts that one is set).
*/
// 0x833FF1E0
void Device::DisableDepthStencilState()
{
    m_depthStencilStateDisabled = true;
}

/**
  \brief Mark the rasterizer state disabled (drawing asserts that one is set).
*/
// 0x833FF1F0
void Device::DisableRasterizerState()
{
    m_rasterizerStateDisabled = true;
}

/**
  \brief Unbind the vertex shader and mark the vertex program state disabled.
*/
// 0x833FF200
void Device::DisableVertexProgramState()
{
    m_device->SetVertexShader(NULL);
    m_vertexProgramStateDisabled = true;
}

/**
  \brief Clear colour targets. The first clear of the global surfaces in a frame that needs tiling
  starts predicated tiling instead (clearing every tile as it goes, depth 1, stencil 0).
  \param clearParameters  The clear colour.
  \param id               The colour target(s) to clear.
*/
// 0x833FF238
void Device::Clear(const ClearColorParameters &clearParameters, RenderTargetState::TargetID id)
{
    if (m_numTiles != 0 && m_tiling == 0 && UsingGlobalRasters())
    {
        m_device->BeginTiling(0, m_numTiles, m_tileRects, reinterpret_cast<const D3DVECTOR4 *>(&clearParameters.color), 1.0f, 0);
        m_tiling = 1;
        return;
    }

    DWORD flags = 0;
    if (id == RenderTargetState::TARGETID_COLOR_ALL)
    {
        flags = D3DCLEAR_ALLTARGETS;
    }
    else if (id == RenderTargetState::TARGETID_COLOR0)
    {
        flags = D3DCLEAR_TARGET0;
    }
    else if (id == RenderTargetState::TARGETID_COLOR1)
    {
        flags = D3DCLEAR_TARGET1;
    }
    else if (id == RenderTargetState::TARGETID_COLOR2)
    {
        flags = D3DCLEAR_TARGET2;
    }
    else if (id == RenderTargetState::TARGETID_COLOR3)
    {
        flags = D3DCLEAR_TARGET3;
    }

    m_device->ClearF(flags, NULL, reinterpret_cast<const D3DVECTOR4 *>(&clearParameters.color), 1.0f, 0);
}

/**
  \brief Clear the depth/stencil surface (or start predicated tiling, as the colour clear does).
  \param clearParameters  The clear flags, depth and stencil values.
*/
// 0x833FF330
void Device::Clear(const ClearDepthStencilParameters &clearParameters)
{
    if (m_numTiles != 0 && m_tiling == 0 && UsingGlobalRasters())
    {
        m_device->BeginTiling(0, m_numTiles, m_tileRects, NULL, clearParameters.depthValue, clearParameters.stencilValue);
        m_tiling = 1;
        return;
    }

    m_device->Clear(0, NULL, clearParameters.flags, 0, clearParameters.depthValue, clearParameters.stencilValue);
}

/**
  \brief Clear colour targets and the depth/stencil surface together (or start predicated tiling,
  as the colour clear does).
  \param clearColorParameters         The clear colour.
  \param clearDepthStencilParameters  The clear flags, depth and stencil values.
  \param id                           The colour target(s) to clear.
*/
// 0x833FF3D8
void Device::Clear(const ClearColorParameters &clearColorParameters, const ClearDepthStencilParameters &clearDepthStencilParameters, RenderTargetState::TargetID id)
{
    if (m_numTiles != 0 && m_tiling == 0 && UsingGlobalRasters())
    {
        m_device->BeginTiling(0, m_numTiles, m_tileRects, reinterpret_cast<const D3DVECTOR4 *>(&clearColorParameters.color),
                              clearDepthStencilParameters.depthValue, clearDepthStencilParameters.stencilValue);
        m_tiling = 1;
        return;
    }

    DWORD flags = clearDepthStencilParameters.flags;
    if (id == RenderTargetState::TARGETID_COLOR_ALL)
    {
        flags |= D3DCLEAR_ALLTARGETS;
    }
    else if (id == RenderTargetState::TARGETID_COLOR0)
    {
        flags |= D3DCLEAR_TARGET0;
    }
    else if (id == RenderTargetState::TARGETID_COLOR1)
    {
        flags |= D3DCLEAR_TARGET1;
    }
    else if (id == RenderTargetState::TARGETID_COLOR2)
    {
        flags |= D3DCLEAR_TARGET2;
    }
    else if (id == RenderTargetState::TARGETID_COLOR3)
    {
        flags |= D3DCLEAR_TARGET3;
    }

    m_device->ClearF(flags, NULL, reinterpret_cast<const D3DVECTOR4 *>(&clearColorParameters.color),
                     clearDepthStencilParameters.depthValue, clearDepthStencilParameters.stencilValue);
}

/**
  \brief Draw instances of non-indexed geometry. Instances after the first: the streams the vertex
  program state marks as per instance are moved to the start instance for the draw and back.
  \param drawInstancedParameters  The draw parameters.
*/
// 0x833FF4D0
void Device::Draw(const DrawInstancedParameters &drawInstancedParameters)
{
#line 1398
    rwASSERT(m_blendStateDisabled == false);
    rwASSERT(m_depthStencilStateDisabled == false);
    rwASSERT(m_rasterizerStateDisabled == false);

    if (drawInstancedParameters.m_startInstance != 0)
    {
        const xbox2::VertexProgramState *internalVertexProgramState = static_cast<const xbox2::VertexProgramState *>(m_currentVertexProgramState);
#line 1405
        rwASSERT(internalVertexProgramState != NULL);

        /// A vertex stream as bound before the draw.
        struct StreamSource
        {
            D3DVertexBuffer *vertexBuffer;
            unsigned int offset;
            unsigned int stride;
        };
        StreamSource streamSources[MaxNumVertexBuffers];
        const unsigned char *instanceStrides = internalVertexProgramState->instanceStrides;

        for (unsigned short stream = 0; stream < MaxNumVertexBuffers; ++stream)
        {
            if (instanceStrides[stream] != 0)
            {
                m_device->GetStreamSource(stream, &streamSources[stream].vertexBuffer, &streamSources[stream].offset, &streamSources[stream].stride);
                m_device->SetStreamSource(stream, streamSources[stream].vertexBuffer,
                                          streamSources[stream].offset + instanceStrides[stream] * drawInstancedParameters.m_startInstance,
                                          streamSources[stream].stride);
            }
        }

        m_device->DrawVertices(drawInstancedParameters.m_primitiveType, drawInstancedParameters.m_startVertex,
                               drawInstancedParameters.m_instanceCount * drawInstancedParameters.m_instanceVertexCount);

        for (unsigned short stream = 0; stream < MaxNumVertexBuffers; ++stream)
        {
            if (instanceStrides[stream] != 0)
            {
                m_device->SetStreamSource(stream, streamSources[stream].vertexBuffer, streamSources[stream].offset, streamSources[stream].stride);
            }
        }
    }
    else
    {
        m_device->DrawVertices(drawInstancedParameters.m_primitiveType, drawInstancedParameters.m_startVertex,
                               drawInstancedParameters.m_instanceCount * drawInstancedParameters.m_instanceVertexCount);
    }
}

/**
  \brief Draw instances of indexed geometry (instances after the first as for non-indexed
  geometry).
  \param drawIndexedInstancedParameters  The draw parameters.
*/
// 0x833FF788
void Device::Draw(const DrawIndexedInstancedParameters &drawIndexedInstancedParameters)
{
#line 1483
    rwASSERT(m_blendStateDisabled == false);
    rwASSERT(m_depthStencilStateDisabled == false);
    rwASSERT(m_rasterizerStateDisabled == false);

    if (drawIndexedInstancedParameters.m_startInstance != 0)
    {
        const xbox2::VertexProgramState *internalVertexProgramState = static_cast<const xbox2::VertexProgramState *>(m_currentVertexProgramState);
#line 1490
        rwASSERT(internalVertexProgramState != NULL);

        /// A vertex stream as bound before the draw.
        struct StreamSource
        {
            D3DVertexBuffer *vertexBuffer;
            unsigned int offset;
            unsigned int stride;
        };
        StreamSource streamSources[MaxNumVertexBuffers];
        const unsigned char *instanceStrides = internalVertexProgramState->instanceStrides;

        for (unsigned short stream = 0; stream < MaxNumVertexBuffers; ++stream)
        {
            if (instanceStrides[stream] != 0)
            {
                m_device->GetStreamSource(stream, &streamSources[stream].vertexBuffer, &streamSources[stream].offset, &streamSources[stream].stride);
                m_device->SetStreamSource(stream, streamSources[stream].vertexBuffer,
                                          streamSources[stream].offset + instanceStrides[stream] * drawIndexedInstancedParameters.m_startInstance,
                                          streamSources[stream].stride);
            }
        }

        m_device->DrawIndexedVertices(drawIndexedInstancedParameters.m_primitiveType, drawIndexedInstancedParameters.m_baseVertexIndex,
                                      drawIndexedInstancedParameters.m_startIndex,
                                      drawIndexedInstancedParameters.m_instanceCount * drawIndexedInstancedParameters.m_instanceIndexCount);

        for (unsigned short stream = 0; stream < MaxNumVertexBuffers; ++stream)
        {
            if (instanceStrides[stream] != 0)
            {
                m_device->SetStreamSource(stream, streamSources[stream].vertexBuffer, streamSources[stream].offset, streamSources[stream].stride);
            }
        }
    }
    else
    {
        m_device->DrawIndexedVertices(drawIndexedInstancedParameters.m_primitiveType, drawIndexedInstancedParameters.m_baseVertexIndex,
                                      drawIndexedInstancedParameters.m_startIndex,
                                      drawIndexedInstancedParameters.m_instanceCount * drawIndexedInstancedParameters.m_instanceIndexCount);
    }
}

/**
  \brief Unbind a pixel buffer wherever it is bound (render target or depth/stencil surface).
  \param pixelBuffer  The pixel buffer.
*/
// 0x833FFA48
void Device::UnSetResource(PixelBuffer *pixelBuffer)
{
    D3DDevice *device = m_device;

    if (!pixelBuffer->IsSet(device))
    {
        return;
    }

    const PixelBuffer::Type type = pixelBuffer->GetType();
    if (type == PixelBuffer::TYPE_RENDERTARGET)
    {
        for (unsigned int target = 0; target < RenderTargetState::MaxNumColorTargets; ++target)
        {
            D3DSurface *renderTarget;
            device->GetRenderTarget(target, &renderTarget);
            if (renderTarget != NULL)
            {
                // GetRenderTarget added a reference.
                renderTarget->Release();
                if (renderTarget == pixelBuffer)
                {
                    device->SetRenderTarget(target, NULL);
                }
            }
        }
    }
    else if (type == PixelBuffer::TYPE_DEPTHSTENCIL)
    {
        device->SetDepthStencilSurface(NULL);
    }
}

/**
  \brief Unbind a texture from every sampler it is set on.
  \param texture  The texture.
*/
// 0x833FFAE8
void Device::UnSetResource(Texture *texture)
{
    D3DDevice *device = m_device;

    if (!texture->IsSet(device))
    {
        return;
    }

    for (unsigned int sampler = 0; sampler < MaxNumTextures; ++sampler)
    {
        D3DBaseTexture *boundTexture;
        device->GetTexture(sampler, &boundTexture);
        if (boundTexture != NULL)
        {
            // GetTexture added a reference.
            boundTexture->Release();
            if (boundTexture == texture)
            {
                device->SetTexture(sampler, NULL);
            }
        }
    }
}

/**
  \brief Unbind a vertex descriptor's vertex declaration.
  \param vertexDescriptor  The vertex descriptor.
*/
// 0x833FFB70
void Device::UnSetResource(VertexDescriptor *vertexDescriptor)
{
    D3DDevice *device = m_device;

    if (vertexDescriptor->GetD3DVertexDeclaration()->IsSet(device))
    {
        device->SetVertexDeclaration(NULL);
    }
}

/**
  \brief Unbind a vertex buffer from every stream it is set on.
  \param vertexBuffer  The vertex buffer.
*/
// 0x833FFBC0
void Device::UnSetResource(VertexBuffer *vertexBuffer)
{
    D3DDevice *device = m_device;

    if (!vertexBuffer->IsSet(device))
    {
        return;
    }

    for (unsigned int stream = 0; stream < MaxNumVertexBuffers; ++stream)
    {
        D3DVertexBuffer *boundBuffer;
        unsigned int offsetInBytes;
        unsigned int stride;
        device->GetStreamSource(stream, &boundBuffer, &offsetInBytes, &stride);
        if (boundBuffer != NULL)
        {
            // GetStreamSource added a reference.
            boundBuffer->Release();
            if (boundBuffer == vertexBuffer)
            {
                device->SetStreamSource(stream, NULL, 0, 0);
            }
        }
    }
}

/**
  \brief Unbind an index buffer.
  \param indexBuffer  The index buffer.
*/
// 0x833FFC68
void Device::UnSetResource(IndexBuffer *indexBuffer)
{
    D3DDevice *device = m_device;

    if (indexBuffer->IsSet(device))
    {
        device->SetIndices(NULL);
    }
}

/**
  \brief Unbind a program buffer's vertex or pixel shader.
  \param programBuffer  The program buffer.
*/
// 0x833FFCB0
void Device::UnSetResource(ProgramBuffer *programBuffer)
{
    D3DDevice *device = m_device;

    if (programBuffer->GetType() == ProgramBuffer::TYPE_VERTEX)
    {
        if (programBuffer->GetD3DVertexShader()->IsSet(device))
        {
            device->SetVertexShader(NULL);
        }
    }
    else
    {
        if (programBuffer->GetD3DPixelShader()->IsSet(device))
        {
            device->SetPixelShader(NULL);
        }
    }
}

/**
  \brief Unbind a vertex program state's vertex shader.
  \param vertexProgramState  The vertex program state.
*/
// 0x833FFD40
void Device::UnSetResource(VertexProgramState *vertexProgramState)
{
    D3DDevice *device = m_device;

    if (vertexProgramState->GetD3DVertexShader()->IsSet(device))
    {
        device->SetVertexShader(NULL);
    }
}

} // namespace renderengine
