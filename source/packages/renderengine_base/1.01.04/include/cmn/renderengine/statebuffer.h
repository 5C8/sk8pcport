// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::StateBuffer: a compiled stream of render states, resources and draw calls (command
/// tokens, each followed by its parameter block) that the device plays back.

#ifndef RENDERENGINE_STATEBUFFER_H
#define RENDERENGINE_STATEBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/datacontainer/batchiteratorwrite.h"
#include "renderengine/datacontainer/buffer.h"
#include "renderengine/device.h"
#include "renderengine/states.h"

namespace renderengine {

class IndexBuffer;
class VertexBuffer;

/// A compiled state stream: render states, resources and draw calls recorded (by StateCompilerDevice) as
/// a sequence of command tokens, each followed by its parameter block, and played back by the device's
/// Dispatch. The stream is the m_bufferSize bytes at m_buffer.
class StateBuffer : public rw::datacontainer::Buffer
{
    // Device::Dispatch plays the stream back with the protected stream walkers, and
    // StateCompilerDevice::BeginStateBuffer/EndStateBuffer set the protected m_buffer, m_bufferSize
    // and m_refCount of the buffer they build (the PDB records no friends; the binary inlines the
    // walkers into Dispatch).
    friend class Device;
    friend class StateCompilerDevice;

public:
    /// The commands of a state stream.
    enum CommandToken
    {
        COMMANDTOKEN_DONE = 0,
        COMMANDTOKEN_INDEXBUFFER = 1,
        COMMANDTOKEN_VERTEXBUFFER = 2,
        COMMANDTOKEN_RENDERTARGETSTATE = 3,
        COMMANDTOKEN_BLENDSTATE = 4,
        COMMANDTOKEN_DEPTHSTENCILSTATE = 5,
        COMMANDTOKEN_RASTERIZERSTATE = 6,
        COMMANDTOKEN_VERTEXPROGRAMSTATE = 7,
        COMMANDTOKEN_PIXELPROGRAM = 8,
        COMMANDTOKEN_VIEWPORTPARAMETERS = 9,
        COMMANDTOKEN_SCISSORRECTPARAMETERS = 10,
        COMMANDTOKEN_DRAWPARAMETERS = 11,
        COMMANDTOKEN_DRAWINDEXEDPARAMETERS = 12,
        COMMANDTOKEN_CLEARCOLORPARAMETERS = 13,
        COMMANDTOKEN_CLEARDEPTHSTENCILPARAMETERS = 14,
        COMMANDTOKEN_PROGRAMVARIABLEHANDLE = 15,
        COMMANDTOKEN_PROGRAMSTATES = 16,
        COMMANDTOKEN_TEXTURE = 17,
        COMMANDTOKEN_SAMPLERSTATE = 18,
        COMMANDTOKEN_DRAWINSTANCEDPARAMETERS = 19,
        COMMANDTOKEN_DRAWINDEXEDINSTANCEDPARAMETERS = 20,
        COMMANDTOKEN_MAX = 21,
        COMMANDTOKEN_FORCEENUMSIZEINT = 2147483647,
    };

    // Parameter blocks of the viewport, scissor rectangle and clear colour commands: the device
    // parameters plus the render target they are for.

    /// Parameter block of COMMANDTOKEN_VIEWPORTPARAMETERS.
    struct ViewportParameters
    {
        renderengine::ViewportParameters viewport;
        RenderTargetState::TargetID id;
    };

    /// Parameter block of COMMANDTOKEN_SCISSORRECTPARAMETERS.
    struct ScissorRectParameters
    {
        renderengine::ScissorRectParameters scissor;
        RenderTargetState::TargetID id;
    };

    /// Parameter block of COMMANDTOKEN_CLEARCOLORPARAMETERS.
    struct ClearColorParameters
    {
        renderengine::ClearColorParameters clear;
        RenderTargetState::TargetID id;
    };

    /// Parameter block of COMMANDTOKEN_SAMPLERSTATE: the sampler state and the program variable it is
    /// bound to.
    struct SamplerParameters
    {
        void *object;
        ProgramVariableHandle varHandle;
    };

    /// Parameter block of COMMANDTOKEN_INDEXBUFFER.
    struct IndexBufferParameters
    {
        IndexBuffer *indexBuffer;
        unsigned int id;
    };

    /// Parameter block of COMMANDTOKEN_VERTEXBUFFER: the vertex buffer, its stream and its offset.
    struct VertexBufferParameters
    {
        VertexBuffer *vertexBuffer;
        unsigned int id;
        unsigned int offset;
    };

    /// The header of an object in the stream: its command token and size.
    struct ObjectDescriptor
    {
        StateBuffer::CommandToken commandToken;
        unsigned int size;

        // 0x833F9E18
        void EndianSwap()
        {
        }
    };

protected:
    void *m_buffer;
    unsigned int m_bufferSize;
    int m_refCount;

public:
    unsigned int GetBufferSize() const;

    void Release();

    static void Destruct(StateBuffer *stateBuffer);

protected:
    void Unfix(rw::core::arena::SizeAndAlignment *offset);

public:
    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

protected:
    void Refix(rw::core::arena::ArenaIterator *iterator);

public:
    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

protected:
    void Fixup(rw::core::arena::ArenaIterator *iterator);

public:
    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    /// The command token of a parameter block type T (explicit specializations in rwgstatebuffer.cpp).
    template <typename T>
    static StateBuffer::CommandToken GetToken();

    /**
      \brief Lock the stream for writing: start the accessor at the beginning of the buffer.
      \param accessor        The batch writer to start.
      \param lockParameters  The lock parameters (the id of the writing job).
      \return                true.
    */
    // 0x83404AE8: Lock<rw::datacontainer::BatchIteratorWrite<StateBuffer, 0x80000000> >
    template <typename Accessor>
    bool Lock(Accessor &accessor, const rw::datacontainer::BufferLockParameters &lockParameters)
    {
        accessor.Initialize(this, lockParameters.GetJobId(), NULL);
        return true;
    }

    /**
      \brief Unlock the stream after writing; nothing to do.
      \param accessor  The batch writer it was locked with.
    */
    // 0x833FFE28: Unlock<rw::datacontainer::BatchIteratorWrite<StateBuffer, 0x80000000> >
    template <typename Accessor>
    void Unlock(const Accessor &accessor)
    {
    }

    // 0x833F9E08
    void *GetLowAddress() const
    {
        return m_buffer;
    }

    // 0x834001B0
    void *GetHighAddress() const
    {
        return static_cast<char *>(m_buffer) + m_bufferSize;
    }

protected:
    void *GetStreamBegin();

    void *const GetStreamBegin() const;

    static StateBuffer::ObjectDescriptor *GetNextObjectDescriptor(void *&currentPosition);

    static void *GetNextObject(void *&currentPosition, const unsigned int size, const unsigned int alignment);

    StateBuffer(const StateBuffer &);

    StateBuffer();

    ~StateBuffer();
};

/**
  \brief Byte-swap a command token for the other endianness; the stream already has the target's.
  \param commandToken  The command token.
*/
// 0x833F9E10
inline void EndianSwap(StateBuffer::CommandToken &commandToken)
{
}

} // namespace renderengine

#endif // RENDERENGINE_STATEBUFFER_H
