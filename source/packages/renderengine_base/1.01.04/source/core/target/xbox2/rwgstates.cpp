// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The render state objects on Xbox 360 (SamplerState, RenderTargetState, BlendState,
/// DepthStencilState, RasterizerState and VertexProgramState): creating the renderengine::xbox2 object
/// behind each one from its Parameters and back, their arena callbacks and reference counts. A vertex
/// program state holds its own copy of the vertex shader, without the constant table and bound to the
/// streams of its vertex descriptor.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/statesinternal.h"

#include "renderengine/device.h"
#include "renderengine/memorymanagement.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/programbuffer.h"
#include "renderengine/stateparams.h"
#include "renderengine/states.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourceallocatorregistry.h"

#include <d3d9.h>
#include <d3d9gpu.h>
#include <string.h>
#include <xgraphics.h>
#include <xtl.h>

namespace renderengine {

// Whether a direct draw (Device::BeginDirectDraw) and a batch in it (BeginBatch) are open; the
// DirectDraw members assert on them.
bool Device::DirectDraw::m_calledBegin;
bool Device::DirectDraw::m_calledBeginBatch;

/**
  \brief Describe the memory a sampler state needs: its xbox2::SamplerState.
  \param params  The creation parameters (unused, the size is fixed).
  \return        The resource descriptor to allocate the state's resource with.
*/
// 0x83405788
rw::ResourceDescriptor SamplerState::GetResourceDescriptor(const SamplerState::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(xbox2::SamplerState), 4);
}

/**
  \brief Make a sampler state in its resource: the two biases as floats, the other sampler states
  packed into bytes in the form of the texture fetch constant (Device::SetState copies them).
  \param resource  The memory of the state (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The sampler state, with a reference count of 1.
*/
// 0x83401DE8
SamplerState *SamplerState::Initialize(const rw::Resource &resource, const SamplerState::Parameters &params)
{
    xbox2::SamplerState *state = static_cast<xbox2::SamplerState *>(resource.GetMemoryResource());
    xbox2::SamplerState::Packed &packed = state->packedstate.packed;

    packed.addressU = static_cast<unsigned char>(params.addressU);
    packed.addressV = static_cast<unsigned char>(params.addressV);
    packed.addressW = static_cast<unsigned char>(params.addressW);
    // The D3D clamp policy is the one with point borders (as D3DSAMP_POINTBORDERENABLE sets it).
    packed.clamppolicy = static_cast<unsigned char>(params.pointborderenable ? GPUCLAMPPOLICY_D3D : GPUCLAMPPOLICY_OGL);
    packed.mipfilter = static_cast<unsigned char>(params.mipfilter);
    packed.hgradientexpbias = static_cast<signed char>(params.hgradientexpbias);
    packed.vgradientexpbias = static_cast<signed char>(params.vgradientexpbias);
    packed.bordercolor = static_cast<unsigned char>(params.bordercolorWhite ? GPUBORDERCOLOR_ABGR_WHITE : GPUBORDERCOLOR_ABGR_BLACK);
    packed.forcebcwtomax = static_cast<unsigned char>(params.whitebordercolorw ? TRUE : FALSE);
    packed.trilinearthreshold = static_cast<unsigned char>(params.trilinearthreshold);
    packed.magfilter = static_cast<unsigned char>(params.magfilter);
    packed.minfilter = static_cast<unsigned char>(params.minfilter);
    packed.magfilterz = static_cast<unsigned char>(params.magfilterz);
    packed.minfilterz = static_cast<unsigned char>(params.minfilterz);
    packed.minmiplevel = static_cast<unsigned char>(params.minmiplevel);
    packed.maxmiplevel = static_cast<unsigned char>(params.maxmiplevel);
    packed.maxanisotropy = static_cast<unsigned char>(params.maxanisotropy);
    state->mipmaplodbias = params.mipmaplodbias;
    state->anisotropybias = params.anisotropybias;
    packed.separatezfilterenable = static_cast<unsigned char>(params.separatezfilterenable ? TRUE : FALSE);

    const unsigned char srgbTexture = static_cast<unsigned char>(params.srgbtexture ? TRUE : FALSE);
    state->refCount = 1;
    packed.srgbtexture = srgbTexture;
    return state;
}

/**
  \brief The parameters to make a copy of the sampler state with.
  \param params  Receives the parameters.
*/
// 0x833FB350
void SamplerState::GetParameters(SamplerState::Parameters &params) const
{
    const xbox2::SamplerState *state = static_cast<const xbox2::SamplerState *>(this);
    const xbox2::SamplerState::Packed &packed = state->packedstate.packed;

    params.addressU = static_cast<D3DTEXTUREADDRESS>(packed.addressU);
    params.addressV = static_cast<D3DTEXTUREADDRESS>(packed.addressV);
    params.addressW = static_cast<D3DTEXTUREADDRESS>(packed.addressW);
    params.magfilter = static_cast<D3DTEXTUREFILTERTYPE>(packed.magfilter);
    params.minfilter = static_cast<D3DTEXTUREFILTERTYPE>(packed.minfilter);
    params.mipfilter = static_cast<D3DTEXTUREFILTERTYPE>(packed.mipfilter);
    params.magfilterz = static_cast<D3DTEXTUREFILTERTYPE>(packed.magfilterz);
    params.minfilterz = static_cast<D3DTEXTUREFILTERTYPE>(packed.minfilterz);
    params.minmiplevel = packed.minmiplevel;
    params.maxmiplevel = packed.maxmiplevel;
    params.maxanisotropy = packed.maxanisotropy;
    params.mipmaplodbias = state->mipmaplodbias;
    params.anisotropybias = state->anisotropybias;
    params.hgradientexpbias = packed.hgradientexpbias;
    params.vgradientexpbias = packed.vgradientexpbias;
    params.trilinearthreshold = static_cast<D3DTRILINEARTHRESHOLD>(packed.trilinearthreshold);
    params.bordercolorWhite = (packed.bordercolor == GPUBORDERCOLOR_ABGR_WHITE);
    params.separatezfilterenable = (packed.separatezfilterenable != FALSE);
    params.whitebordercolorw = (packed.forcebcwtomax != FALSE);
    params.pointborderenable = (packed.clamppolicy == GPUCLAMPPOLICY_D3D);
    params.srgbtexture = (packed.srgbtexture != FALSE);
}

/**
  \brief Arena unfix callback: a sampler state holds no pointers, so there is nothing to unfix.
  \param ptr     The sampler state.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83401ED8
rw::core::arena::SizeAndAlignment *SamplerState::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 195
    rwASSERT(ptr);
    return offset;
}

/**
  \brief Arena refix callback: a sampler state holds no pointers, so there is nothing to refix.
  \param ptr  The sampler state.
*/
// 0x83401F48
void SamplerState::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 209
    rwASSERT(ptr);
}

/**
  \brief Arena fixup callback: a sampler state read from an arena starts with one reference.
  \param ptr  The sampler state.
  \return     1.
*/
// 0x83401FA8
unsigned int SamplerState::Fixup(void *ptr, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 226
    rwASSERT(ptr);
    static_cast<xbox2::SamplerState *>(ptr)->refCount = 1;
    return 1;
}

/**
  \brief Endian-swaps the state before it is written out; nothing to do on Xbox 360.
*/
// 0x833FB440
void SamplerState::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the state after it is read in; nothing to do on Xbox 360.
*/
// 0x833FB448
void SamplerState::EndianSwapFixup()
{
}

/**
  \brief Describe the memory a render target state needs: its xbox2::RenderTargetState.
  \param params  The creation parameters (unused, the size is fixed).
  \return        The resource descriptor to allocate the state's resource with.
*/
// 0x834057C0
rw::ResourceDescriptor RenderTargetState::GetResourceDescriptor(const RenderTargetState::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(xbox2::RenderTargetState), 4);
}

/**
  \brief Make a render target state in its resource: the D3D surfaces of the colour targets and the
  depth/stencil target.
  \param resource  The memory of the state (see GetResourceDescriptor).
  \param params    The creation parameters (the pixel buffers to render to).
  \return          The render target state, with a reference count of 1.
*/
// 0x83402020
RenderTargetState *RenderTargetState::Initialize(const rw::Resource &resource, const RenderTargetState::Parameters &params)
{
    xbox2::RenderTargetState *state = static_cast<xbox2::RenderTargetState *>(resource.GetMemoryResource());

    memset(state, 0, sizeof(*state));

    for (unsigned int target = 0; target < MaxNumColorTargets; ++target)
    {
        state->surfaces.pRenderTarget[target] = params.renderTargets[target];
    }

    state->surfaces.pDepthStencilSurface = params.depthStencil;
    state->refCount = 1;
    return state;
}

/**
  \brief The parameters to make a copy of the render target state with.
  \param params  Receives the parameters.
*/
// 0x833FB450
void RenderTargetState::GetParameters(RenderTargetState::Parameters &params) const
{
    const xbox2::RenderTargetState *state = static_cast<const xbox2::RenderTargetState *>(this);

    for (unsigned int target = 0; target < MaxNumColorTargets; ++target)
    {
        params.renderTargets[target] = static_cast<PixelBuffer *>(state->surfaces.pRenderTarget[target]);
    }

    params.depthStencil = static_cast<PixelBuffer *>(state->surfaces.pDepthStencilSurface);
}

/**
  \brief Arena unfix callback: replaces the addresses of the surfaces with their arena object ids.
  \param ptr     The render target state.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834057F8
rw::core::arena::SizeAndAlignment *RenderTargetState::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 324
    rwASSERT(ptr);

    xbox2::RenderTargetState *state = static_cast<xbox2::RenderTargetState *>(ptr);
    rw::core::arena::Arena *arena = offset->iterator->GetArena();

    for (unsigned int target = 0; target < MaxNumColorTargets; ++target)
    {
        arena->ReplaceObjectWithId(state->surfaces.pRenderTarget[target]);
    }

    arena->ReplaceObjectWithId(state->surfaces.pDepthStencilSurface);
    return offset;
}

/**
  \brief Arena refix callback: puts the addresses of the surfaces back.
  \param ptr       The render target state.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
// 0x834058A0
void RenderTargetState::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator *iterator)
{
#line 349
    rwASSERT(ptr);

    xbox2::RenderTargetState *state = static_cast<xbox2::RenderTargetState *>(ptr);
    rw::core::arena::Arena *arena = iterator->GetArena();

    for (unsigned int target = 0; target < MaxNumColorTargets; ++target)
    {
        arena->ReplaceIdWithObject(state->surfaces.pRenderTarget[target]);
    }

    arena->ReplaceIdWithObject(state->surfaces.pDepthStencilSurface);
}

/**
  \brief Arena fixup callback: puts the addresses of the surfaces in place of their ids; the state
  starts with one reference.
  \param ptr       The render target state.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x83405940
unsigned int RenderTargetState::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 376
    rwASSERT(ptr);

    xbox2::RenderTargetState *state = static_cast<xbox2::RenderTargetState *>(ptr);
    rw::core::arena::Arena *arena = iterator->GetArena();

    for (unsigned int target = 0; target < MaxNumColorTargets; ++target)
    {
        arena->ReplaceIdWithObject(state->surfaces.pRenderTarget[target]);
    }

    arena->ReplaceIdWithObject(state->surfaces.pDepthStencilSurface);
    state->refCount = 1;
    return 1;
}

/**
  \brief Endian-swaps the state before it is written out; nothing to do on Xbox 360.
*/
// 0x833FB480
void RenderTargetState::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the state after it is read in; nothing to do on Xbox 360.
*/
// 0x833FB488
void RenderTargetState::EndianSwapFixup()
{
}

/**
  \brief Describe the memory a blend state needs: its xbox2::BlendState.
  \param params  The creation parameters (unused, the size is fixed).
  \return        The resource descriptor to allocate the state's resource with.
*/
// 0x834059F0
rw::ResourceDescriptor BlendState::GetResourceDescriptor(const BlendState::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(xbox2::BlendState), 4);
}

/**
  \brief Make a blend state in its resource: the D3D blend, colour write and alpha test render state
  values. With blending off, every target gets the blend that passes the source through (ONE, ADD,
  ZERO for colour and alpha), whatever the parameters' blends.
  \param resource  The memory of the state (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The blend state, with a reference count of 1.
*/
// 0x83402078
BlendState *BlendState::Initialize(const rw::Resource &resource, const BlendState::Parameters &params)
{
    xbox2::BlendState *state = static_cast<xbox2::BlendState *>(resource.GetMemoryResource());

    if (params.alphaBlendEnable)
    {
        for (unsigned int target = 0; target < RenderTargetState::MaxNumColorTargets; ++target)
        {
            state->blend[target] = params.blend[target];
        }
    }
    else
    {
        const D3DBLENDSTATE noBlend = { D3DBLEND_ONE, D3DBLENDOP_ADD, D3DBLEND_ZERO,
                                        D3DBLEND_ONE, D3DBLENDOP_ADD, D3DBLEND_ZERO };

        for (unsigned int target = 0; target < RenderTargetState::MaxNumColorTargets; ++target)
        {
            state->blend[target] = noBlend;
        }
    }

    state->colorWriteEnable = params.colorWriteEnable;
    state->colorWriteEnable1 = params.colorWriteEnable1;
    state->colorWriteEnable2 = params.colorWriteEnable2;
    state->colorWriteEnable3 = params.colorWriteEnable3;
    state->alphaToMaskOffsets = params.alphaToMaskOffsets;
    state->blendFactor = params.blendFactor;
    state->alphaToMaskEnable = params.alphaToMaskEnable;
    state->highPrecisionBlendEnable = params.highPrecisionBlendEnable;
    state->highPrecisionBlendEnable1 = params.highPrecisionBlendEnable1;
    state->highPrecisionBlendEnable2 = params.highPrecisionBlendEnable2;
    state->highPrecisionBlendEnable3 = params.highPrecisionBlendEnable3;
    state->alphafunc = params.alphafunc;
    state->alpharef = params.alpharef;
    state->alphatestenable = params.alphatestenable;
    state->refCount = 1;
    return state;
}

/**
  \brief The parameters to make a copy of the blend state with; blending counts as on when any
  target's blend differs from the pass-through blend Initialize uses for blending off.
  \param params  Receives the parameters.
*/
// 0x833FB490
void BlendState::GetParameters(BlendState::Parameters &params) const
{
    const xbox2::BlendState *state = static_cast<const xbox2::BlendState *>(this);
    const D3DBLENDSTATE noBlend = { D3DBLEND_ONE, D3DBLENDOP_ADD, D3DBLEND_ZERO,
                                    D3DBLEND_ONE, D3DBLENDOP_ADD, D3DBLEND_ZERO };

    params.alphaBlendEnable = false;

    for (unsigned int target = 0; target < RenderTargetState::MaxNumColorTargets; ++target)
    {
        params.blend[target] = state->blend[target];

        if (memcmp(&state->blend[target], &noBlend, sizeof(D3DBLENDSTATE)) != 0)
        {
            params.alphaBlendEnable = true;
        }
    }

    params.colorWriteEnable = state->colorWriteEnable;
    params.colorWriteEnable1 = state->colorWriteEnable1;
    params.colorWriteEnable2 = state->colorWriteEnable2;
    params.colorWriteEnable3 = state->colorWriteEnable3;
    params.alphaToMaskOffsets = state->alphaToMaskOffsets;
    params.blendFactor = state->blendFactor;
    params.alphaToMaskEnable = (state->alphaToMaskEnable != FALSE);
    params.highPrecisionBlendEnable = (state->highPrecisionBlendEnable != FALSE);
    params.highPrecisionBlendEnable1 = (state->highPrecisionBlendEnable1 != FALSE);
    params.highPrecisionBlendEnable2 = (state->highPrecisionBlendEnable2 != FALSE);
    params.highPrecisionBlendEnable3 = (state->highPrecisionBlendEnable3 != FALSE);
    params.alphafunc = static_cast<D3DCMPFUNC>(state->alphafunc);
    params.alpharef = state->alpharef;
    params.alphatestenable = (state->alphatestenable != FALSE);
}

/**
  \brief Arena unfix callback: a blend state holds no pointers, so there is nothing to unfix.
  \param ptr     The blend state.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83402140
rw::core::arena::SizeAndAlignment *BlendState::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 548
    rwASSERT(ptr);
    return offset;
}

/**
  \brief Arena refix callback: a blend state holds no pointers, so there is nothing to refix.
  \param ptr  The blend state.
*/
// 0x834021B0
void BlendState::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 562
    rwASSERT(ptr);
}

/**
  \brief Arena fixup callback: a blend state read from an arena starts with one reference.
  \param ptr  The blend state.
  \return     1.
*/
// 0x83402210
unsigned int BlendState::Fixup(void *ptr, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 578
    rwASSERT(ptr);
    static_cast<xbox2::BlendState *>(ptr)->refCount = 1;
    return 1;
}

/**
  \brief Endian-swaps the state before it is written out; nothing to do on Xbox 360.
*/
// 0x833FB5D0
void BlendState::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the state after it is read in; nothing to do on Xbox 360.
*/
// 0x833FB5D8
void BlendState::EndianSwapFixup()
{
}

/**
  \brief Describe the memory a depth/stencil state needs: its xbox2::DepthStencilState.
  \param params  The creation parameters (unused, the size is fixed).
  \return        The resource descriptor to allocate the state's resource with.
*/
// 0x83405A28
rw::ResourceDescriptor DepthStencilState::GetResourceDescriptor(const DepthStencilState::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(xbox2::DepthStencilState), 4);
}

/**
  \brief Make a depth/stencil state in its resource: the D3D depth, stencil and hierarchical stencil
  render state values.
  \param resource  The memory of the state (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The depth/stencil state, with a reference count of 1.
*/
// 0x83402288
DepthStencilState *DepthStencilState::Initialize(const rw::Resource &resource, const DepthStencilState::Parameters &params)
{
    xbox2::DepthStencilState *state = static_cast<xbox2::DepthStencilState *>(resource.GetMemoryResource());

    state->zfunc = params.zfunc;
    state->stencilfail = params.stencilfail;
    state->stencilzfail = params.stencilzfail;
    state->stencilpass = params.stencilpass;
    state->stencilfunc = params.stencilfunc;
    state->ccw_stencilfail = params.ccw_stencilfail;
    state->ccw_stencilzfail = params.ccw_stencilzfail;
    state->ccw_stencilpass = params.ccw_stencilpass;
    state->ccw_stencilfunc = params.ccw_stencilfunc;
    state->histencilfunc = params.histencilfunc;
    state->stencilref = params.stencilref;
    state->stencilmask = params.stencilmask;
    state->stencilwritemask = params.stencilwritemask;
    state->ccw_stencilref = params.ccw_stencilref;
    state->ccw_stencilmask = params.ccw_stencilmask;
    state->ccw_stencilwritemask = params.ccw_stencilwritemask;
    state->histencilref = params.histencilref;
    state->zenable = params.zenable;
    state->zwriteenable = params.zwriteenable;
    state->stencilenable = params.stencilenable;
    state->twosidedstencilmode = params.twosidedstencilmode;
    state->histencilenable = params.histencilenable;
    state->histencilwriteenable = params.histencilwriteenable;
    state->refCount = 1;
    return state;
}

/**
  \brief The parameters to make a copy of the depth/stencil state with.
  \param params  Receives the parameters.
*/
// 0x833FB5E0
void DepthStencilState::GetParameters(DepthStencilState::Parameters &params) const
{
    const xbox2::DepthStencilState *state = static_cast<const xbox2::DepthStencilState *>(this);

    params.zfunc = static_cast<D3DCMPFUNC>(state->zfunc);
    params.stencilfail = static_cast<D3DSTENCILOP>(state->stencilfail);
    params.stencilzfail = static_cast<D3DSTENCILOP>(state->stencilzfail);
    params.stencilpass = static_cast<D3DSTENCILOP>(state->stencilpass);
    params.stencilfunc = static_cast<D3DCMPFUNC>(state->stencilfunc);
    params.ccw_stencilfail = static_cast<D3DSTENCILOP>(state->ccw_stencilfail);
    params.ccw_stencilzfail = static_cast<D3DSTENCILOP>(state->ccw_stencilzfail);
    params.ccw_stencilpass = static_cast<D3DSTENCILOP>(state->ccw_stencilpass);
    params.ccw_stencilfunc = static_cast<D3DCMPFUNC>(state->ccw_stencilfunc);
    params.histencilfunc = static_cast<D3DHISTENCILCMPFUNC>(state->histencilfunc);
    params.stencilref = state->stencilref;
    params.stencilmask = state->stencilmask;
    params.stencilwritemask = state->stencilwritemask;
    params.ccw_stencilref = state->ccw_stencilref;
    params.ccw_stencilmask = state->ccw_stencilmask;
    params.ccw_stencilwritemask = state->ccw_stencilwritemask;
    params.histencilref = state->histencilref;
    params.zenable = (state->zenable != FALSE);
    params.zwriteenable = (state->zwriteenable != FALSE);
    params.stencilenable = (state->stencilenable != FALSE);
    params.twosidedstencilmode = (state->twosidedstencilmode != FALSE);
    params.histencilenable = (state->histencilenable != FALSE);
    params.histencilwriteenable = (state->histencilwriteenable != FALSE);
}

/**
  \brief Arena unfix callback: a depth/stencil state holds no pointers, so there is nothing to unfix.
  \param ptr     The depth/stencil state.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83402350
rw::core::arena::SizeAndAlignment *DepthStencilState::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 751
    rwASSERT(ptr);
    return offset;
}

/**
  \brief Arena refix callback: a depth/stencil state holds no pointers, so there is nothing to refix.
  \param ptr  The depth/stencil state.
*/
// 0x834023C0
void DepthStencilState::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 763
    rwASSERT(ptr);
}

/**
  \brief Arena fixup callback: a depth/stencil state read from an arena starts with one reference.
  \param ptr  The depth/stencil state.
  \return     1.
*/
// 0x83402420
unsigned int DepthStencilState::Fixup(void *ptr, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 779
    rwASSERT(ptr);
    static_cast<xbox2::DepthStencilState *>(ptr)->refCount = 1;
    return 1;
}

/**
  \brief Endian-swaps the state before it is written out; nothing to do on Xbox 360.
*/
// 0x833FB6E8
void DepthStencilState::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the state after it is read in; nothing to do on Xbox 360.
*/
// 0x833FB6F0
void DepthStencilState::EndianSwapFixup()
{
}

/**
  \brief Describe the memory a rasterizer state needs: its xbox2::RasterizerState.
  \param params  The creation parameters (unused, the size is fixed).
  \return        The resource descriptor to allocate the state's resource with.
*/
// 0x83405A60
rw::ResourceDescriptor RasterizerState::GetResourceDescriptor(const RasterizerState::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(xbox2::RasterizerState), 4);
}

/**
  \brief Make a rasterizer state in its resource: the D3D rasterizer render state values (the depth
  biases as the bits of their floats); srgbwriteenable is not set.
  \param resource  The memory of the state (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The rasterizer state, with a reference count of 1.
*/
// 0x83402498
RasterizerState *RasterizerState::Initialize(const rw::Resource &resource, const RasterizerState::Parameters &params)
{
    xbox2::RasterizerState *state = static_cast<xbox2::RasterizerState *>(resource.GetMemoryResource());

    state->fillmode = params.fillmode;
    state->cullmode = params.cullmode;
    state->depthbias = *reinterpret_cast<const unsigned int *>(&params.depthbias);
    state->slopescaledepthbias = *reinterpret_cast<const unsigned int *>(&params.slopescaledepthbias);
    state->multisamplemask = params.multisamplemask;
    state->primitiveResetIndex = params.primitiveResetIndex;
    state->scissortestenable = params.scissortestenable;
    state->multisampleantialias = params.multisampleantialias;
    state->viewportenable = params.viewportenable;
    state->halfpixeloffset = params.halfpixeloffset;
    state->primitiveResetEnable = params.primitiveResetEnable;
    state->refCount = 1;
    return state;
}

/**
  \brief The parameters to make a copy of the rasterizer state with.
  \param params  Receives the parameters.
*/
// 0x833FB6F8
void RasterizerState::GetParameters(RasterizerState::Parameters &params) const
{
    const xbox2::RasterizerState *state = static_cast<const xbox2::RasterizerState *>(this);

    params.fillmode = static_cast<D3DFILLMODE>(state->fillmode);
    params.cullmode = static_cast<GPUCULL>(state->cullmode);
    params.depthbias = *reinterpret_cast<const float *>(&state->depthbias);
    params.slopescaledepthbias = *reinterpret_cast<const float *>(&state->slopescaledepthbias);
    params.multisamplemask = state->multisamplemask;
    params.primitiveResetIndex = state->primitiveResetIndex;
    params.scissortestenable = (state->scissortestenable != FALSE);
    params.multisampleantialias = (state->multisampleantialias != FALSE);
    params.viewportenable = (state->viewportenable != FALSE);
    params.halfpixeloffset = (state->halfpixeloffset != FALSE);
    params.primitiveResetEnable = (state->primitiveResetEnable != FALSE);
}

/**
  \brief Arena unfix callback: a rasterizer state holds no pointers, so there is nothing to unfix.
  \param ptr     The rasterizer state.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83402500
rw::core::arena::SizeAndAlignment *RasterizerState::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 925
    rwASSERT(ptr);
    return offset;
}

/**
  \brief Arena refix callback: a rasterizer state holds no pointers, so there is nothing to refix.
  \param ptr  The rasterizer state.
*/
// 0x83402570
void RasterizerState::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 938
    rwASSERT(ptr);
}

/**
  \brief Arena fixup callback: a rasterizer state read from an arena starts with one reference.
  \param ptr  The rasterizer state.
  \return     1.
*/
// 0x834025D0
unsigned int RasterizerState::Fixup(void *ptr, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 954
    rwASSERT(ptr);
    static_cast<xbox2::RasterizerState *>(ptr)->refCount = 1;
    return 1;
}

/**
  \brief Endian-swaps the state before it is written out; nothing to do on Xbox 360.
*/
// 0x833FB790
void RasterizerState::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the state after it is read in; nothing to do on Xbox 360.
*/
// 0x833FB798
void RasterizerState::EndianSwapFixup()
{
}

/**
  \brief Describe the memory a vertex program state needs: the xbox2::VertexProgramState followed by
  the cached part of the vertex shader in main memory, and the shader's physical part (microcode) in
  physical memory. The parts are measured on a copy of the program's microcode with the constant
  table removed, as Initialize makes it.
  \param params  The creation parameters (the vertex program).
  \return        The resource descriptor to allocate the state's resource with.
*/
// 0x83405A98
rw::ResourceDescriptor VertexProgramState::GetResourceDescriptor(const VertexProgramState::Parameters &params)
{
    rw::IResourceAllocator *allocator = GetRenderEngineAllocator();

    // Copy the program's microcode.
    UINT functionSize;
    params.vertexProgram->GetD3DVertexShader()->GetFunction(NULL, &functionSize);
    void *function = allocator->AllocateMemoryResource(functionSize, 16);
    params.vertexProgram->GetD3DVertexShader()->GetFunction(function, &functionSize);

    // Measure the microcode without the constant table, then make that copy.
    DWORD updatedFunctionSize;
    HRESULT res = XGMicrocodeDeleteConstantTable(function, NULL, 0, &updatedFunctionSize);
#line 1038
    rwASSERT(res == S_OK);

    void *updatedFunction = allocator->AllocateMemoryResource(updatedFunctionSize, 16);
    DWORD updatedFunctionSize2;
    res = XGMicrocodeDeleteConstantTable(function, updatedFunction, updatedFunctionSize, &updatedFunctionSize2);
#line 1042
    rwASSERT(res == S_OK);
#line 1044
    rwASSERTM(updatedFunctionSize == updatedFunctionSize2, ("Inconsistent fucntion sizes returned by XGMicrocodeDeleteConstantTable.\n"));

    XGMICROCODESHADERPARTS parts;
    XGGetMicrocodeShaderParts(updatedFunction, &parts);

    rw::ResourceDescriptor resourceDescriptor(sizeof(xbox2::VertexProgramState) + parts.cbCachedPartSize, 16);
    resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() =
        rw::Xbox2PhysicalResourceDescriptor(parts.cbPhysicalPartSize, D3DSHADER_ALIGNMENT);

    allocator->FreeMemoryResource(updatedFunction);
    allocator->FreeMemoryResource(function);
    return resourceDescriptor;
}

/**
  \brief Make a vertex program state in its resource: the program's microcode without the constant
  table goes to the resource's physical memory, the vertex shader object follows the state and is
  bound to the vertex descriptor's streams; the instance stride of each instanced stream is kept for
  Device::Draw. The program and vertex descriptor are remembered unless the parameters discard them.
  \param resource  The memory of the state (see GetResourceDescriptor).
  \param params    The creation parameters: the vertex program and vertex descriptor.
  \return          The vertex program state, with a reference count of 1.
*/
// 0x83405D28
VertexProgramState *VertexProgramState::Initialize(const rw::Resource &resource, const VertexProgramState::Parameters &params)
{
    xbox2::VertexProgramState *state = static_cast<xbox2::VertexProgramState *>(resource.GetMemoryResource());
    rw::IResourceAllocator *allocator = GetRenderEngineAllocator();

    // Copy the program's microcode.
    UINT functionSize;
    params.vertexProgram->GetD3DVertexShader()->GetFunction(NULL, &functionSize);
    void *function = allocator->AllocateMemoryResource(functionSize, 16);
    params.vertexProgram->GetD3DVertexShader()->GetFunction(function, &functionSize);

    // Make a copy of it without the constant table.
    DWORD updatedFunctionSize;
    HRESULT res = XGMicrocodeDeleteConstantTable(function, NULL, 0, &updatedFunctionSize);
#line 1088
    rwASSERT(res == S_OK);

    void *updatedFunction = allocator->AllocateMemoryResource(updatedFunctionSize, 16);
    DWORD updatedFunctionSize2;
    res = XGMicrocodeDeleteConstantTable(function, updatedFunction, updatedFunctionSize, &updatedFunctionSize2);
#line 1092
    rwASSERT(res == S_OK);
#line 1094
    rwASSERTM(updatedFunctionSize == updatedFunctionSize2, ("Inconsistent function sizes returned by XGMicrocodeDeleteConstantTable.\n"));

    XGMICROCODESHADERPARTS parts;
    XGGetMicrocodeShaderParts(updatedFunction, &parts);
    allocator->FreeMemoryResource(function);

    D3DVertexShader *vertexShader = state->GetD3DVertexShader();
    void *physicalAddress = resource.Xbox2GetPhysicalResource();
#line 1107
    rwASSERT(physicalAddress);

    state->physicalPart = physicalAddress;
    state->physicalPartSize = parts.cbPhysicalPartSize;
    state->cachedPartSize = parts.cbCachedPartSize;
    state->isEndianSwapped = 0;
    state->originalVertexDescriptor = params.vertexDescriptor;
    state->originalVertexProgram = params.vertexProgram;

    // The microcode goes to physical memory, the shader object (cached part) follows the state.
    memcpy(physicalAddress, parts.pPhysicalPart, parts.cbPhysicalPartSize);
    XGSetVertexShaderHeader(vertexShader, parts.cbCachedPartSize, &parts);
    XGRegisterVertexShader(vertexShader, physicalAddress);
    state->Xbox2Bind();

    allocator->FreeMemoryResource(updatedFunction);

    if (params.discardVertexDescriptor)
    {
        state->originalVertexDescriptor = NULL;
    }

    if (params.discardVertexProgram)
    {
        state->originalVertexProgram = NULL;
    }

    for (unsigned short stream = 0; stream < Device::MaxNumVertexBuffers; ++stream)
    {
        if (params.vertexDescriptor->Xbox2IsInstanceStream(stream))
        {
            state->instanceStrides[stream] = params.vertexDescriptor->Xbox2GetStrides()[stream];
        }
        else
        {
            state->instanceStrides[stream] = 0;
        }
    }

    state->refCount = 1;
    return state;
}

/**
  \brief The parameters to make a copy of the vertex program state with: the program and vertex
  descriptor it was made from (NULL where they were discarded).
  \param params  Receives the parameters.
*/
// 0x833FB7A0
void VertexProgramState::GetParameters(VertexProgramState::Parameters &params) const
{
    const xbox2::VertexProgramState *state = static_cast<const xbox2::VertexProgramState *>(this);

    params.SetVertexProgram(state->originalVertexProgram);
    params.SetVertexDescriptor(state->originalVertexDescriptor);
}

/**
  \brief Bind the vertex shader to the vertex declaration and stream strides of the vertex descriptor
  the state was made from; nothing to do when it was discarded.
*/
// 0x83402648
void VertexProgramState::Xbox2Bind()
{
    const VertexDescriptor *vertexDescriptor = static_cast<xbox2::VertexProgramState *>(this)->originalVertexDescriptor;

    if (vertexDescriptor != NULL)
    {
        // The stride of the stream of each element; the streams after the last element's are 0.
        DWORD streamStrides[Device::MaxNumVertexBuffers];
        const unsigned int numElements = vertexDescriptor->GetNumElements();
        unsigned int stream = 0;

        for (unsigned int i = 0; i < numElements; ++i)
        {
            stream = vertexDescriptor->GetElements()[i].stream;
            streamStrides[stream] = vertexDescriptor->Xbox2GetStrides()[i];
        }

        for (++stream; stream < Device::MaxNumVertexBuffers; ++stream)
        {
            streamStrides[stream] = 0;
        }

        GetD3DVertexShader()->Bind(0, vertexDescriptor->GetD3DVertexDeclaration(), streamStrides, NULL);
    }
}

/**
  \brief Convert the shader to microcode; nothing to do, the state always holds microcode.
*/
// 0x833FB7E8
void VertexProgramState::Xbox2NativeToUCode()
{
}

/**
  \brief The vertex shader object, which follows the xbox2::VertexProgramState in memory.
  \return  The vertex shader.
*/
// 0x833FB7F0
D3DVertexShader *VertexProgramState::GetD3DVertexShader() const
{
    return reinterpret_cast<D3DVertexShader *>(const_cast<xbox2::VertexProgramState *>(static_cast<const xbox2::VertexProgramState *>(this)) + 1);
}

/**
  \brief Release the vertex program state: unbind its vertex shader from the device.
*/
// 0x83402720
void VertexProgramState::Release()
{
    Device::UnSetResource(this);
}

/**
  \brief Arena destruct callback: unbinds the state's vertex shader from the device.
  \param state  The vertex program state.
*/
// 0x83402770
void VertexProgramState::Destruct(VertexProgramState *vertexProgramState)
{
    Device::UnSetResource(vertexProgramState);
}

/**
  \brief Arena unfix callback: replaces the addresses of the microcode, the vertex descriptor and the
  program with their arena object ids.
  \param ptr     The vertex program state.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834060A8
rw::core::arena::SizeAndAlignment *VertexProgramState::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 1268
    rwASSERT(ptr);

    xbox2::VertexProgramState *state = static_cast<xbox2::VertexProgramState *>(ptr);
    rw::core::arena::Arena *arena = offset->iterator->GetArena();

    arena->ReplaceObjectWithId(state->physicalPart);
    arena->ReplaceObjectWithId(state->originalVertexDescriptor);
    arena->ReplaceObjectWithId(state->originalVertexProgram);
    return offset;
}

/**
  \brief Arena refix callback: puts the addresses of the microcode, the program and the vertex
  descriptor back.
  \param ptr       The vertex program state.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
// 0x83406150
void VertexProgramState::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator *iterator)
{
#line 1290
    rwASSERT(ptr);

    xbox2::VertexProgramState *state = static_cast<xbox2::VertexProgramState *>(ptr);
    rw::core::arena::Arena *arena = iterator->GetArena();

    arena->ReplaceIdWithObject(state->physicalPart);
    arena->ReplaceIdWithObject(state->originalVertexProgram);
    arena->ReplaceIdWithObject(state->originalVertexDescriptor);
}

/**
  \brief Arena fixup callback: puts the addresses of the microcode, the program and the vertex
  descriptor in place of their ids and registers the shader with its microcode; the state starts
  with one reference.
  \param ptr       The vertex program state.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x83406208
unsigned int VertexProgramState::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    xbox2::VertexProgramState *state = static_cast<xbox2::VertexProgramState *>(ptr);
    rw::core::arena::Arena *arena = iterator->GetArena();

    arena->ReplaceIdWithObject(state->physicalPart);
    arena->ReplaceIdWithObject(state->originalVertexProgram);
    arena->ReplaceIdWithObject(state->originalVertexDescriptor);
    XGRegisterVertexShader(state->GetD3DVertexShader(), state->physicalPart);
    state->refCount = 1;
    return 1;
}

/**
  \brief Endian-swaps the state before it is written out; nothing to do on Xbox 360.
*/
// 0x834027C0
void VertexProgramState::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the state after it is read in; nothing to do on Xbox 360.
*/
// 0x834027C8
void VertexProgramState::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading sampler states: fixup and destruct.
*/
// 0x834027D0
void SamplerState::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_SAMPLERSTATE);

    typeReg->fixupCB = &SamplerState::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&SamplerState::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing sampler states: unfix and refix.
*/
// 0x83402810
void SamplerState::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_SAMPLERSTATE);

    typeReg->unfixCB = &SamplerState::Unfix;
    typeReg->refixCB = &SamplerState::Refix;
}

/**
  \brief Registers the arena callbacks used when reading render target states: fixup and destruct.
*/
// 0x83406290
void RenderTargetState::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_RENDERTARGETSTATE);

    typeReg->fixupCB = &RenderTargetState::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&RenderTargetState::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing render target states: unfix and refix.
*/
// 0x834062D0
void RenderTargetState::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_RENDERTARGETSTATE);

    typeReg->unfixCB = &RenderTargetState::Unfix;
    typeReg->refixCB = &RenderTargetState::Refix;
}

/**
  \brief Registers the arena callbacks used when reading blend states: fixup and destruct.
*/
// 0x83402850
void BlendState::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_BLENDSTATE);

    typeReg->fixupCB = &BlendState::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&BlendState::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing blend states: unfix and refix.
*/
// 0x83402890
void BlendState::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_BLENDSTATE);

    typeReg->unfixCB = &BlendState::Unfix;
    typeReg->refixCB = &BlendState::Refix;
}

/**
  \brief Registers the arena callbacks used when reading depth/stencil states: fixup and destruct.
*/
// 0x834028D0
void DepthStencilState::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DEPTHSTENCILSTATE);

    typeReg->fixupCB = &DepthStencilState::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&DepthStencilState::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing depth/stencil states: unfix and refix.
*/
// 0x83402910
void DepthStencilState::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DEPTHSTENCILSTATE);

    typeReg->unfixCB = &DepthStencilState::Unfix;
    typeReg->refixCB = &DepthStencilState::Refix;
}

/**
  \brief Registers the arena callbacks used when reading rasterizer states: fixup and destruct.
*/
// 0x83402950
void RasterizerState::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_RASTERIZERSTATE);

    typeReg->fixupCB = &RasterizerState::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&RasterizerState::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing rasterizer states: unfix and refix.
*/
// 0x83402990
void RasterizerState::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_RASTERIZERSTATE);

    typeReg->unfixCB = &RasterizerState::Unfix;
    typeReg->refixCB = &RasterizerState::Refix;
}

/**
  \brief Registers the arena callbacks used when reading vertex program states: fixup and destruct.
*/
// 0x83406310
void VertexProgramState::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXPROGRAMSTATE);

    typeReg->fixupCB = &VertexProgramState::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&VertexProgramState::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing vertex program states: unfix and refix.
*/
// 0x83406350
void VertexProgramState::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_VERTEXPROGRAMSTATE);

    typeReg->unfixCB = &VertexProgramState::Unfix;
    typeReg->refixCB = &VertexProgramState::Refix;
}

/// Defines AddRef and RemoveRef of a state class: the reference count lives in the class's
/// renderengine::xbox2 object. Each expansion is one source line (the binary's RemoveRef asserts
/// carry the lines of the six uses below).
#define RWG_STATE_REFCOUNT(StateClass)                                                              \
    int StateClass::AddRef()                                                                        \
    {                                                                                               \
        xbox2::StateClass *ps = static_cast<xbox2::StateClass *>(this);                             \
        return ++ps->refCount;                                                                      \
    }                                                                                               \
                                                                                                    \
    int StateClass::RemoveRef()                                                                     \
    {                                                                                               \
        xbox2::StateClass *ps = static_cast<xbox2::StateClass *>(this);                             \
        rwASSERT(ps->refCount > 0);                                                                 \
        return --ps->refCount;                                                                      \
    }

// 0x833FB7F8: SamplerState::AddRef, 0x833FB810: SamplerState::RemoveRef
#line 1554
RWG_STATE_REFCOUNT(SamplerState)
// 0x833FB890: RenderTargetState::AddRef, 0x833FB8A8: RenderTargetState::RemoveRef
#line 1555
RWG_STATE_REFCOUNT(RenderTargetState)
// 0x833FB928: BlendState::AddRef, 0x833FB940: BlendState::RemoveRef
#line 1556
RWG_STATE_REFCOUNT(BlendState)
// 0x833FB9C0: DepthStencilState::AddRef, 0x833FB9D8: DepthStencilState::RemoveRef
#line 1557
RWG_STATE_REFCOUNT(DepthStencilState)
// 0x833FBA58: RasterizerState::AddRef, 0x833FBA70: RasterizerState::RemoveRef
#line 1558
RWG_STATE_REFCOUNT(RasterizerState)
// 0x833FBAF0: VertexProgramState::AddRef, 0x833FBB08: VertexProgramState::RemoveRef
#line 1559
RWG_STATE_REFCOUNT(VertexProgramState)

} // namespace renderengine
