// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private header of the Xbox 360 render state implementation (rwgstates.cpp): the Xbox 360 objects
/// behind the public state classes of renderengine/states.h, as the PDB has them (renderengine::xbox2::*,
/// no member functions in the binary).
///
/// Holds what the generator put in source\core\target\xbox2\rwgstates.h (hp3, pre-final header placement): these
/// driver-side state objects are used only by rwgstates.cpp and rwgdevice.cpp of the renderengine_core bulk unit,
/// whose file list names include\xbox2\renderengine\statesinternal.h (no other module lists it, and nothing else in
/// the list is left to hold them) but no rwgstates.h; inferred, the PDB keeps no type source lines.

#ifndef RENDERENGINE_BASE_RENDERENGINE_STATESINTERNAL_H
#define RENDERENGINE_BASE_RENDERENGINE_STATESINTERNAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/states.h"

#include <d3d9.h>

namespace renderengine {

class ProgramBuffer;
class VertexDescriptor;

namespace xbox2 {

/// The object behind a renderengine::SamplerState: the LOD and anisotropy biases and the other sampler
/// states packed into bytes (SamplerState::Initialize converts the Parameters; Device::SetState copies
/// them into the texture fetch constant and the D3D sampler states).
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
        renderengine::xbox2::SamplerState::Packed packed;
        unsigned int dword[5];
    } packedstate;
    int refCount;
};

/// The object behind a renderengine::BlendState: the D3D blend and alpha test render state values.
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
};

/// The object behind a renderengine::DepthStencilState: the D3D depth, stencil and hierarchical stencil
/// render state values.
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
};

/// The object behind a renderengine::RasterizerState: the D3D rasterizer render state values.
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
};

/// The object behind a renderengine::VertexProgramState: the bound vertex shader's physical part, the
/// per-stream instance strides (Device::Draw of instanced parameters) and the original program and
/// vertex descriptor; the D3DVertexShader follows it in memory.
struct VertexProgramState : public renderengine::VertexProgramState
{
    void *physicalPart;
    unsigned int physicalPartSize;
    unsigned int cachedPartSize;
    unsigned int isEndianSwapped;
    unsigned char instanceStrides[16];
    const renderengine::VertexDescriptor *originalVertexDescriptor;
    const renderengine::ProgramBuffer *originalVertexProgram;
    int refCount;
};

/// The object behind a renderengine::RenderTargetState: the D3D surfaces to bind.
struct RenderTargetState : public renderengine::RenderTargetState
{
    _D3DSURFACES surfaces;
    int refCount;
};

} // namespace xbox2

} // namespace renderengine

#endif // RENDERENGINE_BASE_RENDERENGINE_STATESINTERNAL_H
