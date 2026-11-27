// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::postfx::RenderTargetDebugger: shows a render target texture on a screen quad for debugging.

#ifndef RENDER_RPOSTFX_RWGPFXRENDERTARGETDEBUGGER_H
#define RENDER_RPOSTFX_RWGPFXRENDERTARGETDEBUGGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

namespace renderengine {

class ProgramBuffer;
class SamplerState;
class Texture;
class VertexDescriptor;
class VertexProgramState;

namespace postfx {

/// Debug view of the post-effect render targets: Render draws a texture on a screen quad (placed by the slot
/// index) with its own quad vertex descriptor, vertex program and pixel program; Release is empty.
class RenderTargetDebugger
{
    renderengine::VertexDescriptor *m_quadVertexDescriptor;
    renderengine::ProgramBuffer *m_quadVertexProgram;
    renderengine::ProgramBuffer *m_quadPixelProgram;
    renderengine::VertexProgramState *m_quadVertexProgramState;

public:
    static rw::ResourceDescriptor GetResourceDescriptor();

    static RenderTargetDebugger *Initialize(const rw::Resource &resource);

    void Release();

    void Render(renderengine::Texture *texture, renderengine::SamplerState *samplerState, unsigned int idx);

protected:
    RenderTargetDebugger();
};

} // namespace postfx
} // namespace renderengine

#endif // RENDER_RPOSTFX_RWGPFXRENDERTARGETDEBUGGER_H
