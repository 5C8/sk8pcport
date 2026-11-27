// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::postfx::RenderTargetDebugger: draws a render target texture on a quarter-screen quad
/// for debugging the post effects.

#include "rwgpfxrendertargetdebugger.h"

#include "rwgpfxhelper.h"
// The post-FX programs: Xbox 360 microcode arrays; on PC the re-authored RWSH containers under the same
// symbol names (port/shaders/tools/build_shaders.py -> port/shaders/out/postfx, design 5.7).
#if defined(SK8_PC) && __has_include("postfx/quad_vs.h")
#include "postfx/quad_vs.h"
#else
#include "shaders/xbox360/quad_vs.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/quad_ps.h")
#include "postfx/quad_ps.h"
#else
#include "shaders/xbox360/quad_ps.h"
#endif
#include "renderengine/stateparams.h"
#include "renderengine/states.h"
#include "renderengine/texture.h"
#include "renderengine/vertexdescriptor.h"
#include "renderengine/vertexiterator.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/math/math.h"

#include <d3d9.h>
#include <new>
#include <xtl.h>

namespace renderengine {
namespace postfx {

/**
  \brief Memory the debugger needs.
  \return  A main memory descriptor of sizeof(RenderTargetDebugger), 16 byte aligned.
*/
// 0x82F171C0
rw::ResourceDescriptor RenderTargetDebugger::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(sizeof(RenderTargetDebugger), 16);
}

/**
  \brief Constructs a debugger in the resource's memory (see GetResourceDescriptor).
  \param resource  Memory allocated for the descriptor.
  \return          The debugger, or NULL when the resource has no memory.
*/
// 0x82F26648
RenderTargetDebugger *RenderTargetDebugger::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) RenderTargetDebugger();
}

/**
  \brief Creates the quad vertex descriptor (position xyz, texture uv), the quad vertex and pixel
         programs and their vertex program state, all from the PfxHelper allocator.
*/
// 0x82F17208
RenderTargetDebugger::RenderTargetDebugger()
{
    renderengine::VertexDescriptor::Parameters vertexDescriptorParams;
    vertexDescriptorParams.SetElementStream(0, 0);
    vertexDescriptorParams.SetElementFormat(0, renderengine::VERTEXFORMAT_FLOAT3);
    vertexDescriptorParams.SetElementType(0, renderengine::VertexDescriptor::ELEMENTTYPE_XYZ);
    vertexDescriptorParams.SetElementStream(1, 0);
    vertexDescriptorParams.SetElementFormat(1, renderengine::VERTEXFORMAT_FLOAT2);
    vertexDescriptorParams.SetElementType(1, renderengine::VertexDescriptor::ELEMENTTYPE_TEX0);

    rw::ResourceDescriptor vertexDescriptorResDesc = renderengine::VertexDescriptor::GetResourceDescriptor(vertexDescriptorParams);
    rw::Resource vertexDescriptorResource = PfxHelper::GetInstance()->GetAllocator()->Allocate(vertexDescriptorResDesc);
    m_quadVertexDescriptor = renderengine::VertexDescriptor::Initialize(vertexDescriptorResource, vertexDescriptorParams);

    m_quadVertexProgram = PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_VERTEX, (void *)quad_VS, sizeof(quad_VS), NULL);
    m_quadPixelProgram = PfxHelper::CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)quad_PS, sizeof(quad_PS), NULL);

    rw::ResourceDescriptor vpsResDesc;
    renderengine::VertexProgramState::Parameters vpsParams;
    vpsParams.SetVertexDescriptor(m_quadVertexDescriptor);
    vpsParams.SetVertexProgram(m_quadVertexProgram);
    vpsResDesc = renderengine::VertexProgramState::GetResourceDescriptor(vpsParams);
    m_quadVertexProgramState = renderengine::VertexProgramState::Initialize(PfxHelper::GetInstance()->GetAllocator()->Allocate(vpsResDesc), vpsParams);
}

/**
  \brief Does nothing (the debugger's objects are not released).
*/
// 0x82EE2D78
void RenderTargetDebugger::Release()
{
}

/// Corners of the debug quad in clip space: the lower left quarter of the screen (strip order).
static const rw::math::vpu::Vector3 debugVertex[4] =
{
    rw::math::vpu::Vector3(-1.0f, -1.0f, 0.0f),
    rw::math::vpu::Vector3(-0.0f, -1.0f, 0.0f),
    rw::math::vpu::Vector3(-1.0f, -0.0f, 0.0f),
    rw::math::vpu::Vector3(-0.0f, -0.0f, 0.0f),
};

/// Offset of the debug quad for each slot index: lower left, lower right, upper left screen quarter.
/// Slot 3 repeats slot 2 in the binary (the upper right quarter would be 1, 1); kept.
static const rw::math::vpu::Vector3 shiftVertex[4] =
{
    rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
    rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
};

/**
  \brief Draws a texture on the debug quad of a screen quarter, opaque, with the quad programs.
  \param texture       The texture to show.
  \param samplerState  How it is sampled.
  \param idx           Screen quarter (index into shiftVertex, 0-3).
*/
// 0x82F08410
void RenderTargetDebugger::Render(renderengine::Texture *texture, renderengine::SamplerState *samplerState, unsigned int idx)
{
    PfxHelper *helper = PfxHelper::GetInstance();

    renderengine::Device::SetState(m_quadVertexProgramState);
    renderengine::Device::SetPixelProgram(m_quadPixelProgram);
    renderengine::Device::SetState(samplerState, 0);
    renderengine::Device::SetResource(texture, 0);
    renderengine::Device::SetState(helper->GetOpaqueBlendState());

    renderengine::Device::DirectDraw::Parameters directDrawParams;
    directDrawParams.SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLESTRIPS);
    renderengine::Device::DirectDraw::BatchIterator directDrawBatchIterator;
    renderengine::Device::BeginDirectDraw(directDrawParams, directDrawBatchIterator);

    renderengine::VertexIterator2<renderengine::VertexTypeFloat3, renderengine::VertexTypeFloat2> iterator;
    if (directDrawBatchIterator.BeginBatch(4, iterator))
    {
        const rw::math::vpu::Vector3 &shift = shiftVertex[idx];
        iterator.Write(debugVertex[0] + shift, rw::math::vpu::Vector2(0.0f, 1.0f));
        iterator.Write(debugVertex[1] + shift, rw::math::vpu::Vector2(1.0f, 1.0f));
        iterator.Write(debugVertex[2] + shift, rw::math::vpu::Vector2(0.0f, 0.0f));
        iterator.Write(debugVertex[3] + shift, rw::math::vpu::Vector2(1.0f, 0.0f));

        directDrawBatchIterator.EndBatch(iterator);
    }

    renderengine::Device::EndDirectDraw(directDrawBatchIterator);
}

} // namespace postfx
} // namespace renderengine
