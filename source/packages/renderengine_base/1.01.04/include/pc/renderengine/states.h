// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine state objects, PC target: sampler, render target, blend, depth/stencil, rasterizer and
/// vertex program states, each with its creation Parameters. The public classes are the Xbox ones; the
/// objects behind them (statesinternal.h) are the RW4w32 structs, values kept Xbox-encoded
/// (docs/design_render_pc.md 2.4).

#ifndef RENDERENGINE_STATES_H
#define RENDERENGINE_STATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/types.h"
#include "rw/core/resource/resourcetarget.h"

#include <d3d9types.h>

struct Rw4VertexBindingPC;

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace renderengine {

class PixelBuffer;
class ProgramBuffer;
class VertexDescriptor;

/// Texture sampler state object (addressing, filtering, mip range and LOD bias, border colour, Xbox 360
/// gradient and trilinear controls), created in a resource from Parameters and bound per sampler.
class SamplerState
{
public:
    /// Texture addressing mode (Xbox 360 D3DTADDRESS value).
    enum AddressingMode
    {
        ADDRESSINGMODE_WRAP = 0,
        ADDRESSINGMODE_MIRROR = 1,
        ADDRESSINGMODE_CLAMP = 2,
        ADDRESSINGMODE_MIRRORONCE = 3,
        ADDRESSINGMODE_BORDER = 6,
        ADDRESSINGMODE_BORDER_HALF = 4,
        ADDRESSINGMODE_MIRRORONCE_BORDER_HALF = 5,
        ADDRESSINGMODE_MIRRORONCE_BORDER = 7,
        ADDRESSINGMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Texture filter (Xbox 360 D3DTEXF value).
    enum FilterMode
    {
        FILTERMODE_NA = 2,
        FILTERMODE_NONE = 2,
        FILTERMODE_NEAREST = 0,
        FILTERMODE_LINEAR = 1,
        FILTERMODE_ANISOTROPIC = 4,
        FILTERMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Creation parameters of a SamplerState (filled by the constructor with the defaults).
    struct Parameters; // defined in renderengine/stateparams.h

    static rw::ResourceDescriptor GetResourceDescriptor(const SamplerState::Parameters &params);

    static SamplerState *Initialize(const rw::Resource &resource, const SamplerState::Parameters &params);

    // 0x833F9CE8
    static void Destruct(SamplerState * /*state*/)
    {
        // Nothing to destroy: the state lives in its resource.
    }

    // 0x82EE3A48
    void Release()
    {
    }

    void GetParameters(SamplerState::Parameters &params) const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

protected:
    SamplerState();

    SamplerState(const SamplerState &);

    ~SamplerState();
};

/// Render target state object: up to MaxNumColorTargets colour surfaces and a depth/stencil surface.
class RenderTargetState
{
public:
    /// Render target slot: a colour target, all colour targets or the depth/stencil target.
    enum TargetID
    {
        TARGETID_NA = -1,
        TARGETID_COLOR0 = 0,
        TARGETID_COLOR1 = 1,
        TARGETID_COLOR2 = 2,
        TARGETID_COLOR3 = 3,
        TARGETID_COLOR_ALL = 4,
        TARGETID_DEPTHSTENCIL = 5,
        TARGETID_FORCEENUMSIZEINT = 2147483647,
    };

    /// Creation parameters of a RenderTargetState (filled by the constructor with the defaults).
    struct Parameters; // defined in renderengine/stateparams.h

    static const unsigned int MaxNumColorTargets = 4;

    static rw::ResourceDescriptor GetResourceDescriptor(const RenderTargetState::Parameters &params);

    static RenderTargetState *Initialize(const rw::Resource &resource, const RenderTargetState::Parameters &params);

    // 0x833F9CF0
    static void Destruct(RenderTargetState * /*state*/)
    {
        // Nothing to destroy: the state lives in its resource.
    }

    // 0x82EE3A50
    void Release()
    {
    }

    void GetParameters(RenderTargetState::Parameters &params) const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

protected:
    RenderTargetState();

    RenderTargetState(const RenderTargetState &);

    ~RenderTargetState();
};

/**
  \brief Endian-swaps a render target ID in place; nothing to do in this build.
*/
// 0x833F9CF8
inline void EndianSwap(RenderTargetState::TargetID & /*targetID*/)
{
}

/// Blend state object: per-target blend equations and colour write masks, blend factor, alpha test,
/// alpha-to-mask and the Xbox 360 high precision blend switches.
class BlendState
{
public:
    /// Blend factor (Xbox 360 D3DBLEND value).
    enum Input
    {
        INPUT_ZERO = 0,
        INPUT_ONE = 1,
        INPUT_SRCCOLOR = 4,
        INPUT_INVSRCCOLOR = 5,
        INPUT_SRCALPHA = 6,
        INPUT_INVSRCALPHA = 7,
        INPUT_DESTCOLOR = 8,
        INPUT_INVDESTCOLOR = 9,
        INPUT_DESTALPHA = 10,
        INPUT_INVDESTALPHA = 11,
        INPUT_BLENDFACTOR = 12,
        INPUT_INVBLENDFACTOR = 13,
        INPUT_CONSTANTALPHA = 14,
        INPUT_INVCONSTANTALPHA = 15,
        INPUT_SRCALPHASAT = 16,
        INPUT_FORCEENUMSIZEINT = 2147483647,
    };

    /// Blend operation (Xbox 360 D3DBLENDOP value).
    enum Operation
    {
        OPERATION_ADD = 0,
        OPERATION_SUBTRACT = 1,
        OPERATION_MIN = 2,
        OPERATION_MAX = 3,
        OPERATION_REVSUBTRACT = 4,
        OPERATION_FORCEENUMSIZEINT = 2147483647,
    };

    /// Alpha test comparison (D3DCMPFUNC value).
    enum Function
    {
        FUNCTION_NEVER = 0,
        FUNCTION_LESS = 1,
        FUNCTION_EQUAL = 2,
        FUNCTION_LESSEQUAL = 3,
        FUNCTION_GREATER = 4,
        FUNCTION_NOTEQUAL = 5,
        FUNCTION_GREATEREQUAL = 6,
        FUNCTION_ALWAYS = 7,
        FUNCTION_FORCEENUMSIZEINT = 2147483647,
    };

    /// Creation parameters of a BlendState (filled by the constructor with the defaults).
    struct Parameters; // defined in renderengine/stateparams.h

    static rw::ResourceDescriptor GetResourceDescriptor(const BlendState::Parameters &params);

    static BlendState *Initialize(const rw::Resource &resource, const BlendState::Parameters &params);

    // 0x833F9D00
    static void Destruct(BlendState * /*state*/)
    {
        // Nothing to destroy: the state lives in its resource.
    }

    // 0x82EE3A58
    void Release()
    {
    }

    void GetParameters(BlendState::Parameters &params) const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

protected:
    BlendState();

    BlendState(const BlendState &);

    ~BlendState();
};

/// Depth/stencil state object: depth test and write, two-sided stencil and the Xbox 360 hierarchical
/// stencil.
class DepthStencilState
{
public:
    /// Depth and stencil test comparison (D3DCMPFUNC value).
    enum Function
    {
        FUNCTION_NEVER = 0,
        FUNCTION_LESS = 1,
        FUNCTION_EQUAL = 2,
        FUNCTION_LESSEQUAL = 3,
        FUNCTION_GREATER = 4,
        FUNCTION_NOTEQUAL = 5,
        FUNCTION_GREATEREQUAL = 6,
        FUNCTION_ALWAYS = 7,
        FUNCTION_FORCEENUMSIZEINT = 2147483647,
    };

    /// Stencil buffer operation (D3DSTENCILOP value).
    enum StencilOperation
    {
        STENCILOPERATION_KEEP = 0,
        STENCILOPERATION_ZERO = 1,
        STENCILOPERATION_REPLACE = 2,
        STENCILOPERATION_INCRSAT = 3,
        STENCILOPERATION_DECRSAT = 4,
        STENCILOPERATION_INVERT = 5,
        STENCILOPERATION_INCR = 6,
        STENCILOPERATION_DECR = 7,
        STENCILOPERATION_FORCEENUMSIZEINT = 2147483647,
    };

    /// Creation parameters of a DepthStencilState (filled by the constructor with the defaults).
    struct Parameters; // defined in renderengine/stateparams.h

    static rw::ResourceDescriptor GetResourceDescriptor(const DepthStencilState::Parameters &params);

    static DepthStencilState *Initialize(const rw::Resource &resource, const DepthStencilState::Parameters &params);

    // 0x833F9D08
    static void Destruct(DepthStencilState * /*state*/)
    {
        // Nothing to destroy: the state lives in its resource.
    }

    // 0x82EE3A60
    void Release()
    {
    }

    void GetParameters(DepthStencilState::Parameters &params) const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

protected:
    DepthStencilState();

    DepthStencilState(const DepthStencilState &);

    ~DepthStencilState();
};

/// Rasterizer state object: fill and cull mode, depth bias, scissor test, multisampling, viewport and
/// half pixel offset switches, primitive reset index.
class RasterizerState
{
public:
    /// Polygon fill mode (Xbox 360 D3DFILLMODE value).
    enum FillMode
    {
        FILLMODE_POINT = 1,
        FILLMODE_WIREFRAME = 37,
        FILLMODE_SOLID = 0,
        FILLMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Face culling (GPUCULL value).
    enum CullMode
    {
        CULLMODE_NONE = 0,
        CULLMODE_FRONT = 1,
        CULLMODE_BACK = 2,
        CULLMODE_MASK = 3,
        CULLMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Winding order of front faces (GPU front face bit).
    enum FrontFace
    {
        FRONTFACE_CCW = 0,
        FRONTFACE_CW = 4,
        FRONTFACE_MASK = 4,
        FRONTFACE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Creation parameters of a RasterizerState (filled by the constructor with the defaults).
    struct Parameters; // defined in renderengine/stateparams.h

    static rw::ResourceDescriptor GetResourceDescriptor(const RasterizerState::Parameters &params);

    static RasterizerState *Initialize(const rw::Resource &resource, const RasterizerState::Parameters &params);

    // 0x833F9D10
    static void Destruct(RasterizerState * /*state*/)
    {
        // Nothing to destroy: the state lives in its resource.
    }

    // 0x82EE3A68
    void Release()
    {
    }

    void GetParameters(RasterizerState::Parameters &params) const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

protected:
    RasterizerState();

    RasterizerState(const RasterizerState &);

    ~RasterizerState();
};

/// Vertex program state object: a vertex program (ProgramBuffer of TYPE_VERTEX) bound to a vertex
/// descriptor. The PC object (pc::VertexProgramState, statesinternal.h) is followed in memory by its
/// Rw4VertexBindingPC (PCGetBinding): which stream, offset and fetch code feed each shader input.
class VertexProgramState
{
public:
    /// Creation parameters of a VertexProgramState: the program, the vertex descriptor and whether
    /// either may be discarded after creation.
    struct Parameters; // defined in renderengine/stateparams.h

    static rw::ResourceDescriptor GetResourceDescriptor(const VertexProgramState::Parameters &params);

    static VertexProgramState *Initialize(const rw::Resource &resource, const VertexProgramState::Parameters &params);

    static void Destruct(VertexProgramState *state);

    void Release();

    void GetParameters(VertexProgramState::Parameters &params) const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    /// PC: the input binding of design 5.5 (replaces the Xbox GetD3DVertexShader).
    const Rw4VertexBindingPC *PCGetBinding() const;

protected:
    void Xbox2NativeToUCode();

    void Xbox2Bind();

    VertexProgramState();

    VertexProgramState(const VertexProgramState &);

    ~VertexProgramState();
};

} // namespace renderengine

#endif // RENDERENGINE_STATES_H
