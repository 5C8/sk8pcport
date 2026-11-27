// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::PixelBuffer, PC target (twin of target/xbox2/rwgpixelbuffer.cpp): a render target or
/// depth/stencil surface described by the Rw4PixelBuffer header; the PC device creates its RHI texture
/// on first use (docs/design_render_pc.md 4.1). There is no EDRAM: the EDRAM base the game places
/// FLAG_DONTALLOCATE surfaces at is kept as an alias key only (surfaces with the same base and
/// description share one texture), hierarchical Z bases are stored and ignored, and Xbox2ResolveTo is
/// a copy or multisample resolve into the texture's GPU resource (design 4.2).

#include "renderengine/device.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/texture.h"
#include "renderengine/types.h"
#include "rw/core/arena/typereg.h"

#include "rwgpcinternal.h"

#include <string.h>
#include <xtl.h>

namespace renderengine {

/**
  \brief Creates a pixel buffer in its resource: fills the header (size, format, sample count from the
  D3DMULTISAMPLE type). The RHI texture is made when the buffer is first rendered to.
  \param resource  Memory for the pixel buffer (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The new pixel buffer.
*/
PixelBuffer *PixelBuffer::Initialize(const rw::Resource &resource, const PixelBuffer::Parameters &params)
{
#line 179
    rwASSERT(resource != 0);

    PixelBuffer *pixelBuffer = static_cast<PixelBuffer *>(resource.GetMemoryResource());
    memset(pixelBuffer, 0, sizeof(PixelBuffer));

    pixelBuffer->common = RW4_COMMON_TYPE_SURFACE | RW4_COMMON_PC;
    pixelBuffer->referenceCount = 1;
    pixelBuffer->flags = params.flags;
    pixelBuffer->pixelFormat = static_cast<uint32_t>(params.format);
    pixelBuffer->width = static_cast<uint16_t>(params.width);
    pixelBuffer->height = static_cast<uint16_t>(params.height);
    pixelBuffer->sampleCount = params.multiSampleType == D3DMULTISAMPLE_4_SAMPLES   ? 4
                               : params.multiSampleType == D3DMULTISAMPLE_2_SAMPLES ? 2
                                                                                    : 1;
    pixelBuffer->colorExpBias = static_cast<int8_t>(params.colorExpBias);

    const RePcPixelFormatInfo *info = pc::FindPixelFormat(pixelBuffer->pixelFormat);
    pixelBuffer->dxgiFormat = info != NULL ? info->dxgi : 0;
    if (info == NULL || info->dxgi == 0)
    {
        SK8_STUB_MSG("PixelBuffer::Initialize: pixel format without a PC render target format");
    }

    pixelBuffer->type = params.type;
    return pixelBuffer;
}

/**
  \brief Places a pixel buffer created with FLAG_DONTALLOCATE in EDRAM: on PC the base is an alias key.
  \param base  The first EDRAM tile of the surface.
*/
void PixelBuffer::Xbox2SetBaseEDRAM(unsigned int base)
{
    edramBase = base;
}

/**
  \brief The EDRAM base the surface was given.
*/
unsigned int PixelBuffer::Xbox2GetBaseEDRAM() const
{
    return edramBase;
}

/**
  \brief Stores the hierarchical Z base (no hierarchical Z on PC).
  \param hierarchicalZBase  The first hierarchical Z tile.
*/
void PixelBuffer::Xbox2SetBaseHierarchicalZ(unsigned int hierarchicalZBase)
{
    hiZBase = hierarchicalZBase;
}

/**
  \brief The stored hierarchical Z base.
*/
unsigned int PixelBuffer::Xbox2GetBaseHierarchicalZ() const
{
    return hiZBase;
}

/**
  \brief Copies or resolves the surface into a texture, clearing the surface afterwards when the flags ask
  for it (copy first, clear second).
  \param destTexture      Texture to resolve into.
  \param flags            D3DRESOLVE_ flags (D3DRESOLVE_DEPTHSTENCIL is implied for a depth/stencil buffer).
  \param srcX             Left of the source rectangle.
  \param srcY             Top of the source rectangle.
  \param destLevel        Mip level of the texture.
  \param destSliceOrFace  Slice or cube face of the texture.
  \param clearColor       Colour to clear to (needed with D3DRESOLVE_CLEARRENDERTARGET).
  \param clearZ           Depth to clear to.
  \param clearStencil     Stencil value to clear to.
  \return                 true when the copy was recorded.
*/
bool PixelBuffer::Xbox2ResolveTo(Texture *destTexture, unsigned int flags, unsigned int srcX, unsigned int srcY,
                                 unsigned int destLevel, unsigned int destSliceOrFace, const RGBA32 *clearColor,
                                 float clearZ, unsigned int clearStencil)
{
#line 329
    rwASSERT(GetType() == TYPE_RENDERTARGET || GetType() == TYPE_DEPTHSTENCIL);
    rwASSERT(destTexture != NULL);

    const bool depth = GetType() == TYPE_DEPTHSTENCIL;
    if (depth)
    {
        flags |= D3DRESOLVE_DEPTHSTENCIL;
    }
    if ((flags & D3DRESOLVE_CLEARRENDERTARGET) != 0)
    {
#line 352
        rwASSERT(clearColor != NULL);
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

    re_pc::Rect sourceRect;
    sourceRect.x1 = static_cast<int32_t>(srcX);
    sourceRect.y1 = static_cast<int32_t>(srcY);
    sourceRect.x2 = static_cast<int32_t>(srcX + ((destWidth < GetWidth()) ? destWidth : GetWidth()));
    sourceRect.y2 = static_cast<int32_t>(srcY + ((destHeight < GetHeight()) ? destHeight : GetHeight()));

    return re_pc::Resolve(this, depth, &sourceRect, destTexture, 0, 0, destLevel, destSliceOrFace, flags,
                          clearColor != NULL ? reinterpret_cast<const float *>(clearColor) : NULL, clearZ, clearStencil);
}

/**
  \brief Destroys a pixel buffer (see Release).
  \param pixelBuffer  The pixel buffer.
*/
void PixelBuffer::Destruct(PixelBuffer *pixelBuffer)
{
    pixelBuffer->Release();
}

/**
  \brief Releases the surface: unbinds it from the device and retires its RHI texture.
*/
void PixelBuffer::Release()
{
    Device::UnSetResource(this);
    re_pc::PixelBufferDestroyed(this);
    gpuTexture.raw = 0;
    aliasOwner.raw = 0;
}

/**
  \brief The creation parameters of the pixel buffer.
  \param params  Receives the parameters.
*/
void PixelBuffer::GetParameters(PixelBuffer::Parameters &params) const
{
    params.type = GetType();
    params.flags = flags;
    params.width = width;
    params.height = height;
    params.format = static_cast<PixelFormat>(pixelFormat);
    params.multiSampleType = sampleCount >= 4 ? D3DMULTISAMPLE_4_SAMPLES
                             : sampleCount == 2 ? D3DMULTISAMPLE_2_SAMPLES
                                                : D3DMULTISAMPLE_NONE;
    params.colorExpBias = colorExpBias;
}

/**
  \brief The type of the surface (out-of-line form of the Parameters accessor).
*/
PixelBuffer::Type PixelBuffer::Parameters::GetType() const
{
    return type;
}

/**
  \brief The creation flags.
*/
unsigned int PixelBuffer::Parameters::GetFlags() const
{
    return flags;
}

/**
  \brief The D3DMULTISAMPLE_TYPE value.
*/
unsigned int PixelBuffer::Parameters::GetMultiSampleType() const
{
    return multiSampleType;
}

/**
  \brief The colour exponent bias.
*/
unsigned int PixelBuffer::Parameters::GetColorExpBias() const
{
    return static_cast<unsigned int>(colorExpBias);
}

/**
  \brief Arena unfix callback: a pixel buffer is never written to arenas; nothing to unfix.
*/
rw::core::arena::SizeAndAlignment *PixelBuffer::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: nothing to refix.
*/
void PixelBuffer::Refix(void * /*ptr*/, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: pixel buffers are run-time objects (the type is not registered).
  \return  1.
*/
unsigned int PixelBuffer::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Nothing to swap.
*/
void PixelBuffer::EndianSwapUnfix()
{
}

/**
  \brief Nothing to swap.
*/
void PixelBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading pixel buffers: fixup and destruct.
*/
void PixelBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PIXELBUFFER);

    typeReg->fixupCB = &PixelBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&PixelBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing pixel buffers: unfix and refix.
*/
void PixelBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PIXELBUFFER);

    typeReg->unfixCB = &PixelBuffer::Unfix;
    typeReg->refixCB = &PixelBuffer::Refix;
}

} // namespace renderengine
