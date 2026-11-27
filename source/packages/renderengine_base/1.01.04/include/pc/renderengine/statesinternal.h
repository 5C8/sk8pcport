// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private header of the PC render state implementation (target/pc/rwgstates.cpp and rwgdevice.cpp): the
/// objects behind the public state classes of renderengine/states.h.
///
/// PC twin of include/xbox2/renderengine/statesinternal.h. The objects keep the Xbox field names and
/// layout (renderengine::xbox2::* there, renderengine::pc::* here); they are the RW4w32 structs of
/// rw4w32_abi.h field for field, which the static_asserts below check, so the PC device core
/// (port/renderengine_pc) reads them as Rw4BlendState etc. Values stay the Xbox D3D9 enum values
/// (docs/design_render_pc.md 2.4 / 3.2).

#ifndef RENDERENGINE_BASE_RENDERENGINE_STATESINTERNAL_H
#define RENDERENGINE_BASE_RENDERENGINE_STATESINTERNAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/states.h"
#include "rw4w32_abi.h"

#include <stddef.h>
#include <d3d9types.h>

namespace renderengine {

class PixelBuffer;
class ProgramBuffer;
class VertexDescriptor;

namespace pc {

/// The object behind a renderengine::SamplerState (Rw4SamplerState).
struct SamplerState : public renderengine::SamplerState
{
    /// The sampler states other than the two biases, one byte each.
    struct Packed
    {
        unsigned char addressU;
        unsigned char addressV;
        unsigned char addressW;
        unsigned char clamppolicy;
        unsigned char mipfilter;
        signed char hgradientexpbias;
        signed char vgradientexpbias;
        unsigned char bordercolor;
        unsigned char forcebcwtomax;
        unsigned char trilinearthreshold;
        unsigned char minfilter;
        unsigned char minfilterz;
        unsigned char magfilter;
        unsigned char magfilterz;
        unsigned char separatezfilterenable;
        unsigned char maxanisotropy;
        unsigned char maxmiplevel;
        unsigned char minmiplevel;
        unsigned char srgbtexture;
        unsigned char pad;

        static const unsigned int NUMDWORDS = 5;
    };

    float mipmaplodbias;
    float anisotropybias;
    union
    {
        Packed packed;
        unsigned int dword[5];
    } packedstate;
    int refCount;

    const Rw4SamplerState *Rw4() const
    {
        return reinterpret_cast<const Rw4SamplerState *>(this);
    }
};

/// The object behind a renderengine::BlendState (Rw4BlendState).
struct BlendState : public renderengine::BlendState
{
    _D3DBLENDSTATE blend[4];
    unsigned int colorWriteEnable;
    unsigned int colorWriteEnable1;
    unsigned int colorWriteEnable2;
    unsigned int colorWriteEnable3;
    unsigned int alphaToMaskOffsets;
    unsigned int blendFactor;
    unsigned int alphaToMaskEnable;
    unsigned int highPrecisionBlendEnable;
    unsigned int highPrecisionBlendEnable1;
    unsigned int highPrecisionBlendEnable2;
    unsigned int highPrecisionBlendEnable3;
    unsigned int alphafunc;
    unsigned int alphatestenable;
    unsigned int alpharef;
    int refCount;

    const Rw4BlendState *Rw4() const
    {
        return reinterpret_cast<const Rw4BlendState *>(this);
    }
};

/// The object behind a renderengine::DepthStencilState (Rw4DepthStencilState).
struct DepthStencilState : public renderengine::DepthStencilState
{
    unsigned int zfunc;
    unsigned int stencilfail;
    unsigned int stencilzfail;
    unsigned int stencilpass;
    unsigned int stencilfunc;
    unsigned int ccw_stencilfail;
    unsigned int ccw_stencilzfail;
    unsigned int ccw_stencilpass;
    unsigned int ccw_stencilfunc;
    unsigned int histencilfunc;
    unsigned int stencilref;
    unsigned int stencilmask;
    unsigned int stencilwritemask;
    unsigned int ccw_stencilref;
    unsigned int ccw_stencilmask;
    unsigned int ccw_stencilwritemask;
    unsigned int histencilref;
    unsigned int zenable;
    unsigned int zwriteenable;
    unsigned int stencilenable;
    unsigned int twosidedstencilmode;
    unsigned int histencilenable;
    unsigned int histencilwriteenable;
    int refCount;

    const Rw4DepthStencilState *Rw4() const
    {
        return reinterpret_cast<const Rw4DepthStencilState *>(this);
    }
};

/// The object behind a renderengine::RasterizerState (Rw4RasterizerState).
struct RasterizerState : public renderengine::RasterizerState
{
    unsigned int fillmode;
    unsigned int cullmode;
    unsigned int depthbias;
    unsigned int slopescaledepthbias;
    unsigned int multisamplemask;
    unsigned int scissortestenable;
    unsigned int multisampleantialias;
    unsigned int srgbwriteenable;
    unsigned int viewportenable;
    unsigned int halfpixeloffset;
    unsigned int primitiveResetEnable;
    unsigned int primitiveResetIndex;
    int refCount;

    const Rw4RasterizerState *Rw4() const
    {
        return reinterpret_cast<const Rw4RasterizerState *>(this);
    }
};

/// The pixel buffers of a render target state (the Xbox D3DSURFACES order: depth first).
struct Surfaces
{
    renderengine::PixelBuffer *pDepthStencilSurface;
    renderengine::PixelBuffer *pRenderTarget[4];
};

/// The object behind a renderengine::RenderTargetState (Rw4RenderTargetState).
struct RenderTargetState : public renderengine::RenderTargetState
{
    Surfaces surfaces;
    int refCount;
};

/// The cached part of a PC vertex program state, the counterpart of the patched D3DVertexShader copy the
/// Xbox state carries (design 5.5): the input binding, the state's own vertex shader (made from its copy
/// of the program's RWSH container, the physical part, so the program may be discarded as on Xbox) and
/// the stream strides of its vertex descriptor.
struct VertexProgramStateCached
{
    Rw4VertexBindingPC binding;
    Rw4ProgramCachedPC shader;
    unsigned char streamStrides[16];
    unsigned int instanceStreams;
};

/// The object behind a renderengine::VertexProgramState: the Rw4VertexProgramState header followed by its
/// VertexProgramStateCached; the physical part is the copy of the vertex program's RWSH container.
struct VertexProgramState : public renderengine::VertexProgramState
{
    void *physicalPart;
    unsigned int physicalPartSize;
    unsigned int cachedPartSize;
    unsigned char instanceStrides[16];
    const renderengine::VertexDescriptor *originalVertexDescriptor;
    const renderengine::ProgramBuffer *originalVertexProgram;
    int refCount;

    VertexProgramStateCached *GetCached()
    {
        return reinterpret_cast<VertexProgramStateCached *>(this + 1);
    }

    const VertexProgramStateCached *GetCached() const
    {
        return reinterpret_cast<const VertexProgramStateCached *>(this + 1);
    }
};

// The objects are the RW4w32 structs (empty public base, Xbox field order).
static_assert(sizeof(SamplerState) == sizeof(Rw4SamplerState), "pc::SamplerState = Rw4SamplerState");
static_assert(offsetof(SamplerState, packedstate) == offsetof(Rw4SamplerState, addressU), "sampler layout");
static_assert(offsetof(SamplerState, refCount) == offsetof(Rw4SamplerState, refCount), "sampler layout");
static_assert(sizeof(BlendState) == sizeof(Rw4BlendState), "pc::BlendState = Rw4BlendState");
static_assert(offsetof(BlendState, alphafunc) == offsetof(Rw4BlendState, alphaFunc), "blend layout");
static_assert(sizeof(DepthStencilState) == sizeof(Rw4DepthStencilState), "pc::DepthStencilState = Rw4DepthStencilState");
static_assert(offsetof(DepthStencilState, zenable) == offsetof(Rw4DepthStencilState, zEnable), "depth layout");
static_assert(sizeof(RasterizerState) == sizeof(Rw4RasterizerState), "pc::RasterizerState = Rw4RasterizerState");
static_assert(offsetof(RasterizerState, primitiveResetIndex) == offsetof(Rw4RasterizerState, primitiveResetIndex), "raster layout");
static_assert(sizeof(RenderTargetState) == sizeof(Rw4RenderTargetState), "pc::RenderTargetState = Rw4RenderTargetState");
static_assert(sizeof(VertexProgramState) == sizeof(Rw4VertexProgramState), "pc::VertexProgramState = Rw4VertexProgramState");
static_assert(offsetof(VertexProgramState, originalVertexDescriptor) == offsetof(Rw4VertexProgramState, originalVertexDescriptor), "vps layout");

} // namespace pc

} // namespace renderengine

#endif // RENDERENGINE_BASE_RENDERENGINE_STATESINTERNAL_H
