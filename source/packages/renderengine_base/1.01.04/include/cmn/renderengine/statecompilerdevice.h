// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::StateCompilerDevice: records device commands (states, resources, draws, clears)
/// into a StateBuffer instead of sending them to the GPU.

#ifndef RENDERENGINE_STATECOMPILERDEVICE_H
#define RENDERENGINE_STATECOMPILERDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statebuffer.h"
#include "renderengine/datacontainer/iterator.h"

namespace renderengine {

struct ClearColorParameters;
struct ClearDepthStencilParameters;
struct DrawIndexedParameters;
struct DrawParameters;
class IndexBuffer;
class ProgramBuffer;
class ProgramVariableHandle;
struct ScissorRectParameters;
class Texture;
class VertexBuffer;
class VertexDescriptor;
struct ViewportParameters;

/// A device front end that compiles commands into a StateBuffer for later dispatch. Each command is a
/// StateBuffer::CommandToken, a size word and its parameter block, written through m_dataWriter in
/// batches of m_batchWriter; m_pSize points at the size word of the command being written.
class StateCompilerDevice
{
protected:
    rw::datacontainer::BatchIteratorWrite<StateBuffer,2147483648> m_batchWriter;
    IteratorWrite m_dataWriter;
    rw::Resource m_initialResource;
    rw::ResourceDescriptor m_initialResourceDescriptor;
    void *m_pSize;

public:
    StateCompilerDevice();

    ~StateCompilerDevice();

    static rw::ResourceDescriptor GetMinimumRequirements();

    bool BeginStateBuffer(rw::Resource &resource, const rw::ResourceDescriptor &usableResourceSpace);

    StateBuffer *EndStateBuffer(rw::ResourceDescriptor &usedResourceSpace);

    void SetState(const VertexDescriptor *vertexDescriptor, const ProgramBuffer *vertexProgram);

    void SetState(const VertexProgramState *vertexProgramState);

    void SetState(const ProgramVariableState *stateBlock);

    void SetState(const RasterizerState *stateBlock);

    void SetState(const DepthStencilState *stateBlock);

    void SetState(const BlendState *stateBlock);

    void SetState(const RenderTargetState *stateBlock);

    void SetState(const SamplerState *samplerState, unsigned int id);

    void SetState(const SamplerState *samplerState, const ProgramVariableHandle &varHandle);

    void SetPixelProgram(const ProgramBuffer *pixelProgram);

    void SetResource(Texture *texture, unsigned int id);

    void SetResource(Texture *texture, const ProgramVariableHandle &varHandle);

    void SetResource(VertexBuffer *vertexBuffer, unsigned int id, unsigned int offset);

    void SetResource(IndexBuffer *indexBuffer, unsigned int id);

    void SetViewport(const ViewportParameters &viewportParameters, RenderTargetState::TargetID id);

    void SetScissorRect(const ScissorRectParameters &scissorRectParameters, RenderTargetState::TargetID id);

    void Draw(const DrawIndexedInstancedParameters &paramBlock);

    void Draw(const DrawInstancedParameters &paramBlock);

    void Draw(const DrawIndexedParameters &paramBlock);

    void Draw(const DrawParameters &paramBlock);

    void Clear(const ClearColorParameters &colorParamBlock, const ClearDepthStencilParameters &depthStencilParamBlock, RenderTargetState::TargetID id);

    void Clear(const ClearDepthStencilParameters &paramBlock);

    void Clear(const ClearColorParameters &paramBlock, RenderTargetState::TargetID id);

protected:
    template <typename T>
    void CopyParameterBlockIntoBuffer(const T *paramBlock);

    void CopyParameterBlockIntoBuffer(const ClearColorParameters *paramBlock, RenderTargetState::TargetID id);

    template <typename T>
    void CopyStateBlockIntoBuffer(const T *stateBlock);

    template <typename Iterator>
    void BeginCommand(StateBuffer::CommandToken cmdId, Iterator &it);

    template <typename Iterator>
    void EndCommand(Iterator &it);
};

/**
  \brief Start a command: write its token and a size word to be filled in by EndCommand, and move to
  the next batch when that filled the current one.
  \param cmdId  The command.
  \param it     The iterator the command is written with.
*/
// 0x83407920: IteratorWrite
template <typename Iterator>
inline void StateCompilerDevice::BeginCommand(StateBuffer::CommandToken cmdId, Iterator &it)
{
    void *low;

    it.Write(cmdId);
    // The size word goes here; EndCommand fills it in.
    it.GetWriteAddresses(low, m_pSize);
    it.Write(0u);

    if (it.IsFull())
    {
        m_batchWriter.NextBatch(it);
    }
}

/**
  \brief End a command: store the size of its parameter block (what was written after the size word).
  \param it  The iterator the command was written with.
*/
// 0x83404AD0: IteratorWrite
template <typename Iterator>
inline void StateCompilerDevice::EndCommand(Iterator &it)
{
    void *low;
    void *current;

    it.GetWriteAddresses(low, current);
    *static_cast<unsigned int *>(m_pSize) = static_cast<char *>(current) - static_cast<char *>(m_pSize) - sizeof(unsigned int);
}

} // namespace renderengine

#endif // RENDERENGINE_STATECOMPILERDEVICE_H
