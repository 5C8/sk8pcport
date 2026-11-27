// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::PixelBuffer on Xbox 360: render target and depth/stencil surfaces in EDRAM (with a
/// stack allocator for EDRAM and hierarchical Z tiles), resolving them into textures, arena callbacks.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/device.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/texture.h"
#include "rw/core/arena/arena.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <string.h>
#include <xgraphics.h>
#include <xtl.h>

/// D3DSURFACE_PARAMETERS::HierarchicalZBase of a depth/stencil surface without hierarchical Z memory.
#define RWG_NO_HIERARCHICAL_Z 0xFFFFFFFF

namespace {

/// First free EDRAM tile: EDRAM is handed out as a stack growing from tile 0.
unsigned int rwg_Xbox2BaseEDRAM;

/// First free hierarchical Z tile, handed out the same way.
unsigned int rwg_Xbox2BaseHierarchicalZ;

/**
  \brief Allocates EDRAM tiles on top of the EDRAM stack. When they do not fit, the stack starts over
  at tile 0, so the new surface shares EDRAM with the first ones.
  \param size  Number of EDRAM tiles.
  \return      The first tile of the allocation.
*/
// 0x833FA538
unsigned int rwg_Xbox2EDRAMAlloc(unsigned int size)
{
#line 64
    rwASSERT(size <= GPU_EDRAM_TILES);

    if (rwg_Xbox2BaseEDRAM + size > GPU_EDRAM_TILES)
    {
        rwg_Xbox2BaseEDRAM = 0;
    }
    unsigned int base = rwg_Xbox2BaseEDRAM;
    rwg_Xbox2BaseEDRAM += size;
    return base;
}

/**
  \brief Gives EDRAM tiles back; only the allocation on top of the stack is actually freed.
  \param base  The first tile of the allocation.
  \param size  Number of EDRAM tiles.
*/
// 0x833FA5C8
void rwg_Xbox2EDRAMFree(unsigned int base, unsigned int size)
{
#line 93
    rwASSERT(base <= GPU_EDRAM_TILES);
    rwASSERT(size <= GPU_EDRAM_TILES);

    if (base + size == rwg_Xbox2BaseEDRAM)
    {
        rwg_Xbox2BaseEDRAM = base;
    }
}

/**
  \brief Allocates hierarchical Z tiles on top of their stack, starting over at tile 0 when they do not
  fit.
  \param size  Number of hierarchical Z tiles.
  \return      The first tile of the allocation.
*/
// 0x833FA688
unsigned int rwg_Xbox2HierarchicalZAlloc(unsigned int size)
{
#line 119
    rwASSERT(size <= GPU_HIERARCHICAL_Z_TILES);

    if (rwg_Xbox2BaseHierarchicalZ + size > GPU_HIERARCHICAL_Z_TILES)
    {
        rwg_Xbox2BaseHierarchicalZ = 0;
    }
    unsigned int base = rwg_Xbox2BaseHierarchicalZ;
    rwg_Xbox2BaseHierarchicalZ += size;
    return base;
}

/**
  \brief Gives hierarchical Z tiles back; only the allocation on top of the stack is actually freed.
  \param base  The first tile of the allocation.
  \param size  Number of hierarchical Z tiles.
*/
// 0x833FA718
void rwg_Xbox2HierarchicalZFree(unsigned int base, unsigned int size)
{
#line 147
    rwASSERT(base <= GPU_HIERARCHICAL_Z_TILES);
    rwASSERT(size <= GPU_HIERARCHICAL_Z_TILES);

    if (base + size == rwg_Xbox2BaseHierarchicalZ)
    {
        rwg_Xbox2BaseHierarchicalZ = base;
    }
}

} // namespace

namespace renderengine {

/**
  \brief Creates a pixel buffer in its resource: sets up the D3DSurface header and, unless
  FLAG_DONTALLOCATE is set, allocates its EDRAM and, for a depth/stencil buffer, its hierarchical Z
  memory (none when the surface needs more than there is).
  \param resource  Memory for the pixel buffer (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The new pixel buffer.
*/
// 0x83400E88
PixelBuffer *PixelBuffer::Initialize(const rw::Resource &resource, const PixelBuffer::Parameters &params)
{
#line 179
    rwASSERT(resource != 0);

    PixelBuffer *pixelBuffer = static_cast<PixelBuffer *>(resource.GetMemoryResource());
    memset(pixelBuffer, 0, sizeof(PixelBuffer));

    D3DSURFACE_PARAMETERS surfaceParameters;
    surfaceParameters.Base = 0;
    surfaceParameters.HierarchicalZBase = 0;
    surfaceParameters.ColorExpBias = 0;

    UINT hierarchicalZSize;
    if ((params.flags & FLAG_DONTALLOCATE) == 0)
    {
        surfaceParameters.Base = rwg_Xbox2EDRAMAlloc(
            XGSurfaceSize(params.width, params.height, (D3DFORMAT)params.format, params.multiSampleType));

        if (params.type == TYPE_DEPTHSTENCIL)
        {
            hierarchicalZSize = XGHierarchicalZSize(params.width, params.height, params.multiSampleType);
            if (hierarchicalZSize <= GPU_HIERARCHICAL_Z_TILES)
            {
                surfaceParameters.HierarchicalZBase = rwg_Xbox2HierarchicalZAlloc(hierarchicalZSize);
            }
            else
            {
                surfaceParameters.HierarchicalZBase = RWG_NO_HIERARCHICAL_Z;
            }
        }
    }
    surfaceParameters.ColorExpBias = params.colorExpBias;

    XGSetSurfaceHeader(params.width, params.height, (D3DFORMAT)params.format, params.multiSampleType,
                       &surfaceParameters, pixelBuffer, &hierarchicalZSize);
    pixelBuffer->Fence = 0;
    pixelBuffer->BaseFlush = D3DFLUSH_INITIAL_VALUE;

    // Marks the EDRAM as ours, so that Release gives it back.
    if ((params.flags & FLAG_DONTALLOCATE) == 0)
    {
        pixelBuffer->Common |= D3DCOMMON_SURFACE_D3D_EDRAM_ALLOCATED;
    }
    pixelBuffer->m_type = params.type;
    return pixelBuffer;
}

/**
  \brief Places a pixel buffer created with FLAG_DONTALLOCATE in EDRAM.
  \param base  The first EDRAM tile of the surface.
*/
// 0x833FA7D8
void PixelBuffer::Xbox2SetBaseEDRAM(unsigned int base)
{
#line 252
    rwASSERT(base <= GPU_EDRAM_TILES);
    rwASSERT((Common & D3DCOMMON_SURFACE_D3D_EDRAM_ALLOCATED) == 0);

    if (m_type == TYPE_RENDERTARGET)
    {
        ColorInfo.ColorBase = base;
    }
    else if (m_type == TYPE_DEPTHSTENCIL)
    {
        DepthInfo.DepthBase = base;
    }
    else
    {
#line 265
        rwMESSAGE(("Invalid PixelBuffer type."));
    }
}

/**
  \brief The first EDRAM tile of the surface (DepthInfo.DepthBase and ColorInfo.ColorBase are the
  same bits).
*/
// 0x833FA8D8
unsigned int PixelBuffer::Xbox2GetBaseEDRAM() const
{
    return DepthInfo.DepthBase;
}

/**
  \brief Places the hierarchical Z data of a depth/stencil buffer created with FLAG_DONTALLOCATE.
  \param hierarchicalZBase  The first hierarchical Z tile.
*/
// 0x833FA8E8
void PixelBuffer::Xbox2SetBaseHierarchicalZ(unsigned int hierarchicalZBase)
{
#line 282
    rwASSERT(hierarchicalZBase <= GPU_HIERARCHICAL_Z_TILES);
    rwASSERT((Common & D3DCOMMON_SURFACE_D3D_EDRAM_ALLOCATED) == 0);

    HiControl.HiBaseAddr = hierarchicalZBase;
}

/**
  \brief The first hierarchical Z tile of the surface.
*/
// 0x833FA9A0
unsigned int PixelBuffer::Xbox2GetBaseHierarchicalZ() const
{
    return HiControl.HiBaseAddr;
}

/**
  \brief Copies the surface out of EDRAM into a texture (D3D Resolve), clearing the surface afterwards
  when the flags ask for it. The device's own back or depth/stencil buffer is resolved by EndTiling
  while predicated tiling is on.
  \param destTexture      Texture to resolve into.
  \param flags            D3DRESOLVE_ flags (D3DRESOLVE_DEPTHSTENCIL is added for a depth/stencil buffer).
  \param srcX             Left of the source rectangle.
  \param srcY             Top of the source rectangle.
  \param destLevel        Mip level of the texture.
  \param destSliceOrFace  Slice or cube face of the texture.
  \param clearColor       Colour to clear to (needed with D3DRESOLVE_CLEARRENDERTARGET).
  \param clearZ           Depth to clear to.
  \param clearStencil     Stencil value to clear to.
  \return                 true.
*/
// 0x83401030
bool PixelBuffer::Xbox2ResolveTo(Texture *destTexture, unsigned int flags, unsigned int srcX, unsigned int srcY,
                                 unsigned int destLevel, unsigned int destSliceOrFace, const RGBA32 *clearColor,
                                 float clearZ, unsigned int clearStencil)
{
#line 329
    rwASSERT(m_type == TYPE_RENDERTARGET || m_type == TYPE_DEPTHSTENCIL);
    rwASSERT(destTexture != NULL);

    D3DDevice *d3dDevice = Device::GetD3DDevice();

    // Bind the surface for the resolve; note whether it is the device's own buffer.
    bool isDeviceBuffer;
    if (m_type == TYPE_DEPTHSTENCIL)
    {
        D3DDevice_SetDepthStencilSurface(d3dDevice, this);
        flags |= D3DRESOLVE_DEPTHSTENCIL;
        isDeviceBuffer = (this == Device::GetDepthStencilBuffer());
    }
    else
    {
        D3DDevice_SetRenderTarget(d3dDevice, 0, this);
        isDeviceBuffer = (this == Device::GetBackBuffer());
    }

    if ((flags & D3DRESOLVE_CLEARRENDERTARGET) != 0)
    {
#line 352
        rwASSERT(clearColor != NULL);
    }

    if (isDeviceBuffer && Device::Xbox2IsTiling())
    {
        D3DDevice_EndTiling(d3dDevice, flags, NULL, destTexture, reinterpret_cast<const D3DVECTOR4 *>(clearColor),
                            clearZ, clearStencil, NULL);
        return true;
    }

    // Resolve no more than fits into the destination mip level.
    unsigned int destWidth = destTexture->GetWidth() >> destLevel;
    if (destWidth == 0)
    {
        destWidth = 1;
    }
    unsigned int destHeight = destTexture->GetHeight() >> destLevel;
    if (destHeight == 0)
    {
        destHeight = 1;
    }

    D3DRECT sourceRect;
    sourceRect.x1 = srcX;
    sourceRect.y1 = srcY;
    sourceRect.x2 = srcX + ((destWidth < GetWidth()) ? destWidth : GetWidth());
    sourceRect.y2 = srcY + ((destHeight < GetHeight()) ? destHeight : GetHeight());

    D3DDevice_Resolve(d3dDevice, flags, &sourceRect, destTexture, NULL, destLevel, destSliceOrFace,
                      reinterpret_cast<const D3DVECTOR4 *>(clearColor), clearZ, clearStencil, NULL);
    return true;
}

/**
  \brief Destroys a pixel buffer (see Release).
  \param pixelBuffer  The pixel buffer.
*/
// 0x83405298
void PixelBuffer::Destruct(PixelBuffer *pixelBuffer)
{
    pixelBuffer->Release();
}

/**
  \brief Releases the surface: unbinds it from the device, waits until the GPU is done with it, and gives
  back the D3D-created surface or the EDRAM and hierarchical Z tiles Initialize allocated.
*/
// 0x83401298
void PixelBuffer::Release()
{
    Device::UnSetResource(this);

    if (Fence != 0)
    {
        if (!D3DResource_IsSet(this, Device::GetD3DDevice()))
        {
            D3DResource_BlockUntilNotBusy(this);
            Fence = 0;
            ReadFence = 0;
        }
    }

    if ((Common & D3DCOMMON_D3DCREATED) != 0)
    {
        D3DResource_Release(this);
    }
    else if ((Common & D3DCOMMON_SURFACE_D3D_EDRAM_ALLOCATED) != 0)
    {
        XGTEXTURE_DESC desc;
        XGGetSurfaceDesc(this, &desc);

        unsigned int edramSize = XGSurfaceSize(desc.Width, desc.Height, desc.Format, desc.MultiSampleType);
        rwg_Xbox2EDRAMFree(DepthInfo.DepthBase, edramSize);

        if (m_type == TYPE_DEPTHSTENCIL)
        {
            rwg_Xbox2HierarchicalZFree(HiControl.HiBaseAddr,
                                       XGHierarchicalZSize(desc.Width, desc.Height, desc.MultiSampleType));
        }
    }

    Common = 0;
}

/**
  \brief Reads back the parameters the pixel buffer was created with.
  \param params  Receives the parameters.
*/
// 0x833FA9B0
void PixelBuffer::GetParameters(PixelBuffer::Parameters &params) const
{
    XGTEXTURE_DESC desc;
    XGGetSurfaceDesc(const_cast<PixelBuffer *>(this), &desc);

    params.type = m_type;
    // EDRAM that Initialize did not allocate was placed by the caller.
    params.flags = ((Common & D3DCOMMON_SURFACE_D3D_EDRAM_ALLOCATED) != 0) ? 0 : FLAG_DONTALLOCATE;
    params.width = desc.Width;
    params.height = desc.Height;
    params.format = (PixelFormat)desc.Format;
    params.multiSampleType = desc.MultiSampleType;
    params.colorExpBias = desc.ExpBias;
}

/**
  \brief Arena unfix callback: clears the GPU fences of the surface header.
  \param ptr     The pixel buffer.
  \param offset  Size and alignment, returned unchanged.
  \return        offset.
*/
// 0x834013B8
rw::core::arena::SizeAndAlignment *PixelBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 494
    rwASSERT(ptr);

    PixelBuffer *pixelBuffer = static_cast<PixelBuffer *>(ptr);
    pixelBuffer->Fence = 0;
    pixelBuffer->ReadFence = 0;
    pixelBuffer->BaseFlush = D3DFLUSH_INITIAL_VALUE;
    return offset;
}

/**
  \brief Arena refix callback: nothing to do.
  \param ptr  The pixel buffer.
*/
// 0x83401430
void PixelBuffer::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 512
    rwASSERT(ptr);
}

/**
  \brief Arena fixup callback: nothing to do.
  \param ptr  The pixel buffer.
  \return     1.
*/
// 0x83401490
unsigned int PixelBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 525
    rwASSERT(ptr);
    return 1;
}

/**
  \brief Endian-swaps the surface header before it is written out; nothing to do on Xbox 360.
*/
// 0x833FAA30
void PixelBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the surface header after it is read in; nothing to do on Xbox 360.
*/
// 0x833FAA38
void PixelBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena read callbacks; there are none.
*/
// 0x833FAA40
void PixelBuffer::RegisterArenaReadCallbacks()
{
}

/**
  \brief Registers the arena write callbacks; there are none.
*/
// 0x833FAA48
void PixelBuffer::RegisterArenaWriteCallbacks()
{
}

} // namespace renderengine
