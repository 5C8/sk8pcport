// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::StateCompilerDevice: records states, resources, draws and clears as commands of a
/// StateBuffer (a command token, a size word and the parameter block), for the device to dispatch
/// later.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/indexbuffer.h"
#include "renderengine/statecompilerdevice.h"
#include "renderengine/texture.h"

#include <string.h>

namespace renderengine {

/**
  \brief Record a command whose parameter block is a copy of a parameter block; the command token
  is the one of its type (StateBuffer::GetToken).
  \param paramBlock  The parameter block.
*/
// 0x83407CB0: StateBuffer::IndexBufferParameters
// 0x83407D70: StateBuffer::VertexBufferParameters
// 0x83407E40: StateBuffer::ViewportParameters
// 0x83407F10: StateBuffer::ScissorRectParameters
// 0x83407FE0: DrawParameters
// 0x834080B0: DrawIndexedParameters
// 0x83408180: DrawInstancedParameters
// 0x83408250: DrawIndexedInstancedParameters
// 0x83408320: ClearDepthStencilParameters
template <typename T>
void StateCompilerDevice::CopyParameterBlockIntoBuffer(const T *paramBlock)
{
    BeginCommand(StateBuffer::GetToken<T>(), m_dataWriter);
    m_dataWriter.Write(paramBlock, sizeof(T));
    EndCommand(m_dataWriter);
}

/**
  \brief Record a clear colour command: the clear parameters followed by the render target they are
  for (the layout of StateBuffer::ClearColorParameters).
  \param paramBlock  The clear parameters.
  \param id          The render target.
*/
// 0x834084D0
void StateCompilerDevice::CopyParameterBlockIntoBuffer(const ClearColorParameters *paramBlock, RenderTargetState::TargetID id)
{
    BeginCommand(StateBuffer::GetToken<ClearColorParameters>(), m_dataWriter);
    m_dataWriter.Write(paramBlock, sizeof(ClearColorParameters));
    m_dataWriter.Write(id);
    EndCommand(m_dataWriter);
}

/**
  \brief Record a state command: its parameter block is the pointer to the state block.
  \param stateBlock  The state block.
*/
// 0x83407990: RenderTargetState
// 0x83407A30: BlendState
// 0x83407AD0: DepthStencilState
// 0x83407B70: RasterizerState
// 0x83407C10: ProgramVariableState
template <typename T>
void StateCompilerDevice::CopyStateBlockIntoBuffer(const T *stateBlock)
{
    BeginCommand(StateBuffer::GetToken<T>(), m_dataWriter);
    m_dataWriter.Write(stateBlock);
    EndCommand(m_dataWriter);
}

/**
  \brief The memory a state compiler device needs: none (the state buffer comes from
  BeginStateBuffer).
  \return An empty resource descriptor.
*/
// 0x83405018
rw::ResourceDescriptor StateCompilerDevice::GetMinimumRequirements()
{
    return rw::ResourceDescriptor();
}

/**
  \brief Start recording a state buffer: create it at the start of the resource (its stream right
  after it) and start writing the stream.
  \param resource             Memory for the state buffer.
  \param usableResourceSpace  How much of that memory may be used.
  \return                     true.
*/
// 0x83405058
bool StateCompilerDevice::BeginStateBuffer(rw::Resource &resource, const rw::ResourceDescriptor &usableResourceSpace)
{
    m_initialResource = resource;
    m_initialResourceDescriptor = usableResourceSpace;

    StateBuffer *stateBuffer = static_cast<StateBuffer *>(m_initialResource.GetMemoryResource());
    stateBuffer->m_buffer = stateBuffer + 1;
    // 4 bytes short of the usable size (the StateBuffer in front of the stream is not taken off).
    stateBuffer->m_bufferSize = m_initialResourceDescriptor.GetMemoryResourceDescriptor().GetSize() - 4;
    stateBuffer->m_refCount = 0;

    stateBuffer->Lock(m_batchWriter, rw::datacontainer::BufferLockParameters(0));
    m_batchWriter.BeginBatch(m_dataWriter);

    return true;
}

/**
  \brief Finish recording: terminate the stream with a COMMANDTOKEN_DONE command and hand the state
  buffer out with one reference.
  \param usedResourceSpace  Receives the memory used: the state buffer and its stream.
  \return                   The state buffer.
*/
// 0x834085A0
StateBuffer *StateCompilerDevice::EndStateBuffer(rw::ResourceDescriptor &usedResourceSpace)
{
    StateBuffer *stateBuffer = static_cast<StateBuffer *>(m_initialResource.GetMemoryResource());

    BeginCommand(StateBuffer::COMMANDTOKEN_DONE, m_dataWriter);
    EndCommand(m_dataWriter);

    m_batchWriter.EndBatch(m_dataWriter);
    stateBuffer->Unlock(m_batchWriter);

    void *low;
    void *streamEnd;
    m_dataWriter.GetWriteAddresses(low, streamEnd);

    rw::MemoryResourceDescriptor &usedMemory = usedResourceSpace.GetMemoryResourceDescriptor();
    usedMemory.SetSize(sizeof(StateBuffer) + (static_cast<char *>(streamEnd) - static_cast<char *>(stateBuffer->GetLowAddress())));
    usedMemory.SetAlignment(16);

    stateBuffer->m_refCount = 1;

    return stateBuffer;
}

/**
  \brief Record a sampler state for a sampler variable of a shader.
  \param samplerState  The sampler state.
  \param varHandle     The sampler variable.
*/
// 0x83408660
void StateCompilerDevice::SetState(const SamplerState *samplerState, const ProgramVariableHandle &varHandle)
{
#line 170
    rwASSERT(varHandle.GetConstantIndex() < Device::MaxNumSamplerStates);
    rwASSERT(varHandle.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER);

    StateBuffer::SamplerParameters samplerParameters;
    samplerParameters.object = const_cast<SamplerState *>(samplerState);
    samplerParameters.varHandle = varHandle;

    BeginCommand(StateBuffer::COMMANDTOKEN_SAMPLERSTATE, m_dataWriter);
    m_dataWriter.Write(samplerParameters);
    EndCommand(m_dataWriter);
}

/**
  \brief Record a sampler state for a pixel shader sampler register.
  \param samplerState  The sampler state.
  \param id            The sampler register.
*/
// 0x834087B8
void StateCompilerDevice::SetState(const SamplerState *samplerState, unsigned int id)
{
    ProgramVariableHandle varHandle;
    varHandle.SetProgramType(ProgramBuffer::TYPE_PIXEL);
    varHandle.SetDataType(ProgramVariableHandle::DATATYPE_SAMPLER);
    varHandle.SetConstantIndex(id);

    SetState(samplerState, varHandle);
}

/**
  \brief Record a render target state.
  \param stateBlock  The state.
*/
// 0x834087F8
void StateCompilerDevice::SetState(const RenderTargetState *renderTargetState)
{
    CopyStateBlockIntoBuffer(renderTargetState);
}

/**
  \brief Record a blend state.
  \param stateBlock  The state.
*/
// 0x83408800
void StateCompilerDevice::SetState(const BlendState *blendState)
{
    CopyStateBlockIntoBuffer(blendState);
}

/**
  \brief Record a depth/stencil state.
  \param stateBlock  The state.
*/
// 0x83408808
void StateCompilerDevice::SetState(const DepthStencilState *depthStencilState)
{
    CopyStateBlockIntoBuffer(depthStencilState);
}

/**
  \brief Record a rasterizer state.
  \param stateBlock  The state.
*/
// 0x83408810
void StateCompilerDevice::SetState(const RasterizerState *rasterizerState)
{
    CopyStateBlockIntoBuffer(rasterizerState);
}

/**
  \brief Record a set of shader constant values.
  \param stateBlock  The program variable state.
*/
// 0x83408818
void StateCompilerDevice::SetState(const ProgramVariableState *programVariables)
{
    CopyStateBlockIntoBuffer(programVariables);
}

/**
  \brief Record a vertex program state (vertex shader and vertex declaration).
  \param vertexProgramState  The state.
*/
// 0x83408820
void StateCompilerDevice::SetState(const VertexProgramState *vertexProgramState)
{
    BeginCommand(StateBuffer::COMMANDTOKEN_VERTEXPROGRAMSTATE, m_dataWriter);
    m_dataWriter.Write(vertexProgramState);
    EndCommand(m_dataWriter);
}

/**
  \brief Record a pixel shader.
  \param pixelProgram  The pixel shader.
*/
// 0x834088C0
void StateCompilerDevice::SetPixelProgram(const ProgramBuffer *pixelProgram)
{
    BeginCommand(StateBuffer::COMMANDTOKEN_PIXELPROGRAM, m_dataWriter);
    m_dataWriter.Write(pixelProgram);
    EndCommand(m_dataWriter);
}

/**
  \brief Record an index buffer.
  \param indexBuffer  The index buffer.
  \param id           Its id.
*/
// 0x83408960
void StateCompilerDevice::SetResource(IndexBuffer *indexBuffer, unsigned int id)
{
    StateBuffer::IndexBufferParameters ibParams;
    ibParams.indexBuffer = indexBuffer;
    ibParams.id = id;

    CopyParameterBlockIntoBuffer(&ibParams);
}

/**
  \brief Record a vertex buffer.
  \param vertexBuffer  The vertex buffer.
  \param id            The vertex stream.
  \param offset        The offset of the first vertex in the buffer.
*/
// 0x83408990
void StateCompilerDevice::SetResource(VertexBuffer *vertexBuffer, unsigned int id, unsigned int offset)
{
    StateBuffer::VertexBufferParameters vbParams;
    vbParams.vertexBuffer = vertexBuffer;
    vbParams.id = id;
    vbParams.offset = offset;

    CopyParameterBlockIntoBuffer(&vbParams);
}

/**
  \brief Record a texture for a sampler variable of a shader.
  \param texture    The texture.
  \param varHandle  The sampler variable.
*/
// 0x834089C8
void StateCompilerDevice::SetResource(Texture *texture, const ProgramVariableHandle &varHandle)
{
#line 292
    rwASSERT(varHandle.GetConstantIndex() < Device::MaxNumSamplerStates);
    rwASSERT(varHandle.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER);

    StateBuffer::SamplerParameters samplerParameters;
    samplerParameters.object = texture;
    samplerParameters.varHandle = varHandle;

    BeginCommand(StateBuffer::COMMANDTOKEN_TEXTURE, m_dataWriter);
    m_dataWriter.Write(samplerParameters);
    EndCommand(m_dataWriter);
}

/**
  \brief Record a texture for a pixel shader sampler register.
  \param texture  The texture.
  \param id       The sampler register.
*/
// 0x83408B20
void StateCompilerDevice::SetResource(Texture *texture, unsigned int id)
{
    ProgramVariableHandle varHandle;
    varHandle.SetProgramType(ProgramBuffer::TYPE_PIXEL);
    varHandle.SetDataType(ProgramVariableHandle::DATATYPE_SAMPLER);
    varHandle.SetConstantIndex(id);

    SetResource(texture, varHandle);
}

/**
  \brief Record a viewport.
  \param viewportParameters  The viewport.
  \param id                  The render target it is for.
*/
// 0x83408B60
void StateCompilerDevice::SetViewport(const ViewportParameters &viewportParameters, RenderTargetState::TargetID id)
{
    StateBuffer::ViewportParameters sbViewportParameters;
    sbViewportParameters.id = id;
    sbViewportParameters.viewport = viewportParameters;

    CopyParameterBlockIntoBuffer(&sbViewportParameters);
}

/**
  \brief Record a scissor rectangle.
  \param scissorRectParameters  The scissor rectangle.
  \param id                     The render target it is for.
*/
// 0x83408BB0
void StateCompilerDevice::SetScissorRect(const ScissorRectParameters &scissorRectParameters, RenderTargetState::TargetID id)
{
    StateBuffer::ScissorRectParameters sbScissorRectParameters;
    sbScissorRectParameters.id = id;
    sbScissorRectParameters.scissor = scissorRectParameters;

    CopyParameterBlockIntoBuffer(&sbScissorRectParameters);
}

/**
  \brief Record a draw call.
  \param paramBlock  The draw parameters.
*/
// 0x83408C18
void StateCompilerDevice::Draw(const DrawParameters &drawParameters)
{
    CopyParameterBlockIntoBuffer(&drawParameters);
}

/**
  \brief Record an indexed draw call.
  \param paramBlock  The draw parameters.
*/
// 0x83408C20
void StateCompilerDevice::Draw(const DrawIndexedParameters &drawIndexedParameters)
{
    CopyParameterBlockIntoBuffer(&drawIndexedParameters);
}

/**
  \brief Record an instanced draw call.
  \param paramBlock  The draw parameters.
*/
// 0x83408C28
void StateCompilerDevice::Draw(const DrawInstancedParameters &drawInstancedParameters)
{
    CopyParameterBlockIntoBuffer(&drawInstancedParameters);
}

/**
  \brief Record an indexed instanced draw call.
  \param paramBlock  The draw parameters.
*/
// 0x83408C30
void StateCompilerDevice::Draw(const DrawIndexedInstancedParameters &drawIndexedInstancedParameters)
{
    CopyParameterBlockIntoBuffer(&drawIndexedInstancedParameters);
}

/**
  \brief Record a colour clear.
  \param paramBlock  The clear parameters.
  \param id          The render target to clear.
*/
// 0x83408C38
void StateCompilerDevice::Clear(const ClearColorParameters &clearParameters, RenderTargetState::TargetID id)
{
    CopyParameterBlockIntoBuffer(&clearParameters, id);
}

/**
  \brief Record a depth/stencil clear.
  \param paramBlock  The clear parameters.
*/
// 0x83408C40
void StateCompilerDevice::Clear(const ClearDepthStencilParameters &clearParameters)
{
    CopyParameterBlockIntoBuffer(&clearParameters);
}

} // namespace renderengine
