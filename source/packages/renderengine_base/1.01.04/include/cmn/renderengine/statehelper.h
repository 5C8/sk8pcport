// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::StateHelper: shared default render states (blend states by type, default depth/stencil
/// and rasterizer states, viewport and scissor rectangle) and vertex program state creation.

#ifndef RENDERENGINE_STATEHELPER_H
#define RENDERENGINE_STATEHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/device.h"
#include "rw/core/resource/resourceallocator.h"

namespace renderengine {

class ProgramBuffer;
class VertexDescriptor;

/// Owns the default render states that Initialize creates and Release frees; the getters hand them out.
class StateHelper
{
public:
    /// The predefined blend states (GetBlendState).
    enum BlendStateType
    {
        BLENDSTATE_OPAQUE = 0,
        BLENDSTATE_ADDITIVE = 1,
        BLENDSTATE_DECAL = 2,
        BLENDSTATE_INVDESTCOLOR_ADD_ONE = 3,
        BLENDSTATE_MAX = 4,
        BLENDSTATE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    static DepthStencilState *m_defaultDepthStencilState;
    static RasterizerState *m_defaultRasterizerState;
    static BlendState *m_blendStates[4];
    static ViewportParameters m_defaultViewportParams;
    static ScissorRectParameters m_defaultScissorRectParams;

public:
    static const BlendState *GetBlendState(StateHelper::BlendStateType);

    static const DepthStencilState *GetDefaultDepthStencilState();

    static const RasterizerState *GetDefaultRasterizerState();

    static const ViewportParameters &GetDefaultViewportParameters();

    static const ScissorRectParameters &GetDefaultScissorRectParameters();

    static void ResizeDefaultScissorRectAndViewportParameters();

    static const VertexProgramState *CreateVertexProgramState(const VertexDescriptor *, const ProgramBuffer *, rw::IResourceAllocator *, rw::Resource *);

    static bool Initialize();

    static void Release();
};

} // namespace renderengine

#endif // RENDERENGINE_STATEHELPER_H
