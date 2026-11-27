// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::StateBuffer: walking the command stream (release, arena unfix/refix/fixup and the
/// arena callbacks), the command token of each parameter block type, and Device::Dispatch, which plays
/// a stream back on the device.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/indexbuffer.h"
#include "renderengine/programstates_imp.h"
#include "renderengine/statebuffer.h"
#include "renderengine/texture.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <string.h>
#include <windef.h>
#include <xtl.h>

namespace renderengine {

namespace {

/// Every object in a state stream, and the descriptor in front of it, starts on a 4-byte boundary.
enum { kObjectAlignment = 4 };

} // namespace

/**
  \brief The size of the stream.
  \return  The number of bytes at m_buffer.
*/
// 0x833FA138
unsigned int StateBuffer::GetBufferSize() const
{
    return m_bufferSize;
}

/**
  \brief Endian-swaps the stream before it is written out; nothing to do on Xbox 360.
*/
// 0x833FA140
void StateBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the stream after it is read in; nothing to do on Xbox 360.
*/
// 0x833FA148
void StateBuffer::EndianSwapFixup()
{
}

/**
  \brief Arena unfix callback: unfixes the state buffer at ptr.
  \param ptr     The state buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834083F0
rw::core::arena::SizeAndAlignment *StateBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    static_cast<StateBuffer *>(ptr)->Unfix(offset);
    return offset;
}

/**
  \brief Arena refix callback: refixes the state buffer at ptr.
  \param ptr       The state buffer.
  \param iterator  The arena iterator.
*/
// 0x83408420
void StateBuffer::Refix(void *ptr, void * /*formal*/, rw::core::arena::ArenaIterator *iterator)
{
    static_cast<StateBuffer *>(ptr)->Refix(iterator);
}

/**
  \brief Arena fixup callback: fixes up the state buffer at ptr after loading.
  \param ptr       The state buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x83408428
unsigned int StateBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    static_cast<StateBuffer *>(ptr)->Fixup(iterator);
    return 1;
}

/**
  \brief Registers the arena callbacks used when reading state buffers: fixup and destruct.
*/
// 0x83408450
void StateBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_STATEBUFFER);

    typeReg->fixupCB = &StateBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&StateBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing state buffers: unfix and refix.
*/
// 0x83408490
void StateBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_STATEBUFFER);

    typeReg->unfixCB = &StateBuffer::Unfix;
    typeReg->refixCB = &StateBuffer::Refix;
}

/**
  \brief Prepares the stream for writing out an arena: the arena objects the parameter blocks point
         at become ids, and the program variable states and handles in the stream are unfixed.
  \param offset  The arena unfix context.
*/
// 0x834072C0
void StateBuffer::Unfix(rw::core::arena::SizeAndAlignment *offset)
{
    // The objects embedded in the stream are unfixed against a copy of the context.
    rw::core::arena::SizeAndAlignment currentOffset = *offset;
    void *currentPosition = GetStreamBegin();
    CommandToken commandToken;

    do
    {
        const ObjectDescriptor *descriptor = GetNextObjectDescriptor(currentPosition);

        commandToken = descriptor->commandToken;
        switch (commandToken)
        {
        case COMMANDTOKEN_DONE:
            break;

        case COMMANDTOKEN_INDEXBUFFER:
        case COMMANDTOKEN_VERTEXBUFFER:
        case COMMANDTOKEN_RENDERTARGETSTATE:
        case COMMANDTOKEN_BLENDSTATE:
        case COMMANDTOKEN_DEPTHSTENCILSTATE:
        case COMMANDTOKEN_RASTERIZERSTATE:
        case COMMANDTOKEN_VERTEXPROGRAMSTATE:
        case COMMANDTOKEN_PIXELPROGRAM:
        {
            // These blocks start with the address of an arena object (buffer, state or program).
            void **object = static_cast<void **>(GetNextObject(currentPosition, descriptor->size, kObjectAlignment));

            offset->iterator->GetArena()->ReplaceObjectWithId(*object);
            break;
        }

        case COMMANDTOKEN_VIEWPORTPARAMETERS:
        case COMMANDTOKEN_SCISSORRECTPARAMETERS:
        case COMMANDTOKEN_DRAWPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDPARAMETERS:
        case COMMANDTOKEN_CLEARCOLORPARAMETERS:
        case COMMANDTOKEN_CLEARDEPTHSTENCILPARAMETERS:
        case COMMANDTOKEN_DRAWINSTANCEDPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDINSTANCEDPARAMETERS:
            // Plain values (the draw and clear parameters' own Unfix has nothing to do).
            GetNextObject(currentPosition, descriptor->size, kObjectAlignment);
            break;

        case COMMANDTOKEN_PROGRAMVARIABLEHANDLE:
            // A handle and the constants after it: no pointers.
            GetNextObject(currentPosition, descriptor->size, kObjectAlignment);
            break;

        case COMMANDTOKEN_PROGRAMSTATES:
            ProgramVariableState::Unfix(GetNextObject(currentPosition, descriptor->size, kObjectAlignment), &currentOffset);
            break;

        case COMMANDTOKEN_TEXTURE:
        case COMMANDTOKEN_SAMPLERSTATE:
        {
            SamplerParameters *parameters = static_cast<SamplerParameters *>(GetNextObject(currentPosition, descriptor->size, kObjectAlignment));

            offset->iterator->GetArena()->ReplaceObjectWithId(parameters->object);
            ProgramVariableHandle::Unfix(&parameters->varHandle, &currentOffset);
            break;
        }

        default:
#line 309
            rwASSERTM(false, ("Unknown command buffer id %d.", commandToken));
            break;
        }
    }
    while (commandToken != COMMANDTOKEN_DONE);

    // In the arena the stream follows the object; Refix and Fixup point m_buffer at it again.
    m_buffer = NULL;
}

/**
  \brief Restores the stream after writing out an arena: the ids in the parameter blocks become
         object addresses again and the program variable states and handles are refixed.
  \param iterator  The arena iterator.
*/
// 0x834074C8
void StateBuffer::Refix(rw::core::arena::ArenaIterator *iterator)
{
    // The stream directly follows the state buffer.
    m_buffer = this + 1;

    void *const offset = iterator->offset;
    void *currentPosition = GetStreamBegin();
    CommandToken commandToken;

    do
    {
        const ObjectDescriptor *descriptor = GetNextObjectDescriptor(currentPosition);

        commandToken = descriptor->commandToken;
        switch (commandToken)
        {
        case COMMANDTOKEN_DONE:
            break;

        case COMMANDTOKEN_INDEXBUFFER:
        case COMMANDTOKEN_VERTEXBUFFER:
        case COMMANDTOKEN_RENDERTARGETSTATE:
        case COMMANDTOKEN_BLENDSTATE:
        case COMMANDTOKEN_DEPTHSTENCILSTATE:
        case COMMANDTOKEN_RASTERIZERSTATE:
        case COMMANDTOKEN_VERTEXPROGRAMSTATE:
        case COMMANDTOKEN_PIXELPROGRAM:
        {
            // These blocks start with the id of an arena object (buffer, state or program).
            void **object = static_cast<void **>(GetNextObject(currentPosition, descriptor->size, kObjectAlignment));

            iterator->GetArena()->ReplaceIdWithObject(*object);
            break;
        }

        case COMMANDTOKEN_VIEWPORTPARAMETERS:
        case COMMANDTOKEN_SCISSORRECTPARAMETERS:
        case COMMANDTOKEN_CLEARCOLORPARAMETERS:
            GetNextObject(currentPosition, descriptor->size, kObjectAlignment);
            break;

        case COMMANDTOKEN_DRAWPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDPARAMETERS:
        case COMMANDTOKEN_CLEARDEPTHSTENCILPARAMETERS:
        case COMMANDTOKEN_DRAWINSTANCEDPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDINSTANCEDPARAMETERS:
        {
            // The iterator's offset moves by the block's distance from the state buffer, as for an
            // embedded object (the offsets add up until the end restores the original one); the
            // parameters' own Refix has nothing to do.
            void *object = GetNextObject(currentPosition, descriptor->size, kObjectAlignment);

            iterator->offset = static_cast<char *>(iterator->offset) + (static_cast<char *>(object) - reinterpret_cast<char *>(this));
            break;
        }

        case COMMANDTOKEN_PROGRAMVARIABLEHANDLE:
            // A handle and the constants after it: no pointers.
            GetNextObject(currentPosition, descriptor->size, kObjectAlignment);
            break;

        case COMMANDTOKEN_PROGRAMSTATES:
        {
            void *object = GetNextObject(currentPosition, descriptor->size, kObjectAlignment);

            iterator->offset = static_cast<char *>(iterator->offset) + (static_cast<char *>(object) - reinterpret_cast<char *>(this));
            ProgramVariableState::Refix(object, iterator->offset, iterator);
            break;
        }

        case COMMANDTOKEN_TEXTURE:
        case COMMANDTOKEN_SAMPLERSTATE:
        {
            SamplerParameters *parameters = static_cast<SamplerParameters *>(GetNextObject(currentPosition, descriptor->size, kObjectAlignment));

            iterator->GetArena()->ReplaceIdWithObject(parameters->object);
            iterator->offset = static_cast<char *>(iterator->offset) + (reinterpret_cast<char *>(&parameters->varHandle) - reinterpret_cast<char *>(this));
            ProgramVariableHandle::Refix(&parameters->varHandle, iterator->offset, iterator);
            break;
        }

        default:
#line 503
            rwASSERTM(false, ("Unknown command buffer id %d.", commandToken));
            break;
        }
    }
    while (commandToken != COMMANDTOKEN_DONE);

    iterator->offset = offset;
}

/**
  \brief Fixes up a state buffer loaded from an arena: one reference, the stream right after the
         object, the ids in the parameter blocks become object addresses and the program variable
         states and handles are fixed up.
  \param iterator  The arena iterator.
*/
// 0x83407700
void StateBuffer::Fixup(rw::core::arena::ArenaIterator *iterator)
{
    m_refCount = 1;
    // The stream directly follows the state buffer.
    m_buffer = this + 1;

    void *const offset = iterator->offset;
    void *currentPosition = GetStreamBegin();
    CommandToken commandToken;

    do
    {
        const ObjectDescriptor *descriptor = GetNextObjectDescriptor(currentPosition);

        commandToken = descriptor->commandToken;
        switch (commandToken)
        {
        case COMMANDTOKEN_DONE:
            break;

        case COMMANDTOKEN_INDEXBUFFER:
        case COMMANDTOKEN_VERTEXBUFFER:
        case COMMANDTOKEN_RENDERTARGETSTATE:
        case COMMANDTOKEN_BLENDSTATE:
        case COMMANDTOKEN_DEPTHSTENCILSTATE:
        case COMMANDTOKEN_RASTERIZERSTATE:
        case COMMANDTOKEN_VERTEXPROGRAMSTATE:
        case COMMANDTOKEN_PIXELPROGRAM:
        {
            // These blocks start with the id of an arena object (buffer, state or program).
            void **object = static_cast<void **>(GetNextObject(currentPosition, descriptor->size, kObjectAlignment));

            iterator->GetArena()->ReplaceIdWithObject(*object);
            break;
        }

        case COMMANDTOKEN_VIEWPORTPARAMETERS:
        case COMMANDTOKEN_SCISSORRECTPARAMETERS:
        case COMMANDTOKEN_CLEARCOLORPARAMETERS:
            GetNextObject(currentPosition, descriptor->size, kObjectAlignment);
            break;

        case COMMANDTOKEN_DRAWPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDPARAMETERS:
        case COMMANDTOKEN_CLEARDEPTHSTENCILPARAMETERS:
        case COMMANDTOKEN_DRAWINSTANCEDPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDINSTANCEDPARAMETERS:
        {
            // The iterator's offset moves by the block's distance from the state buffer, as in
            // Refix; the parameters' own Fixup has nothing to do.
            void *object = GetNextObject(currentPosition, descriptor->size, kObjectAlignment);

            iterator->offset = static_cast<char *>(iterator->offset) + (static_cast<char *>(object) - reinterpret_cast<char *>(this));
            break;
        }

        case COMMANDTOKEN_PROGRAMVARIABLEHANDLE:
            // A handle and the constants after it: no pointers.
            GetNextObject(currentPosition, descriptor->size, kObjectAlignment);
            break;

        case COMMANDTOKEN_PROGRAMSTATES:
        {
            void *object = GetNextObject(currentPosition, descriptor->size, kObjectAlignment);

            iterator->offset = static_cast<char *>(iterator->offset) + (static_cast<char *>(object) - reinterpret_cast<char *>(this));
            ProgramVariableState::Fixup(object, iterator);
            break;
        }

        case COMMANDTOKEN_TEXTURE:
        case COMMANDTOKEN_SAMPLERSTATE:
        {
            SamplerParameters *parameters = static_cast<SamplerParameters *>(GetNextObject(currentPosition, descriptor->size, kObjectAlignment));

            iterator->GetArena()->ReplaceIdWithObject(parameters->object);
            iterator->offset = static_cast<char *>(iterator->offset) + (reinterpret_cast<char *>(&parameters->varHandle) - reinterpret_cast<char *>(this));
            ProgramVariableHandle::Fixup(&parameters->varHandle, iterator);
            break;
        }

        default:
#line 699
            rwASSERTM(false, ("Unknown command buffer id %d.", commandToken));
            break;
        }
    }
    while (commandToken != COMMANDTOKEN_DONE);

    iterator->offset = offset;
}

/**
  \brief Releases what the stream holds: walks it, checking every command token (no block holds
         anything to release in this build).
*/
// 0x83404EF0
void StateBuffer::Release()
{
    void *currentPosition = GetStreamBegin();
    const ObjectDescriptor *descriptor = GetNextObjectDescriptor(currentPosition);

    while (descriptor->commandToken != COMMANDTOKEN_DONE)
    {
        switch (descriptor->commandToken)
        {
        case COMMANDTOKEN_INDEXBUFFER:
        case COMMANDTOKEN_VERTEXBUFFER:
        case COMMANDTOKEN_RENDERTARGETSTATE:
        case COMMANDTOKEN_BLENDSTATE:
        case COMMANDTOKEN_DEPTHSTENCILSTATE:
        case COMMANDTOKEN_RASTERIZERSTATE:
        case COMMANDTOKEN_VERTEXPROGRAMSTATE:
        case COMMANDTOKEN_PIXELPROGRAM:
        case COMMANDTOKEN_VIEWPORTPARAMETERS:
        case COMMANDTOKEN_SCISSORRECTPARAMETERS:
        case COMMANDTOKEN_DRAWPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDPARAMETERS:
        case COMMANDTOKEN_CLEARCOLORPARAMETERS:
        case COMMANDTOKEN_CLEARDEPTHSTENCILPARAMETERS:
        case COMMANDTOKEN_PROGRAMVARIABLEHANDLE:
        case COMMANDTOKEN_PROGRAMSTATES:
        case COMMANDTOKEN_TEXTURE:
        case COMMANDTOKEN_SAMPLERSTATE:
        case COMMANDTOKEN_DRAWINSTANCEDPARAMETERS:
        case COMMANDTOKEN_DRAWINDEXEDINSTANCEDPARAMETERS:
            GetNextObject(currentPosition, descriptor->size, kObjectAlignment);
            break;

        default:
            // The stream position stays: the next descriptor is looked for right after this one.
#line 806
            rwASSERTM(false, ("Unknown command buffer id %d.", descriptor->commandToken));
            break;
        }

        descriptor = GetNextObjectDescriptor(currentPosition);
    }
}

/**
  \brief Arena destruct callback: releases a state buffer.
  \param stateBuffer  The state buffer.
*/
// 0x83405010
void StateBuffer::Destruct(StateBuffer *stateBuffer)
{
    stateBuffer->Release();
}

/**
  \brief Adds a reference.
  \return  The new reference count.
*/
// 0x833FA150
int StateBuffer::AddRef()
{
    return ++m_refCount;
}

/**
  \brief Removes a reference.
  \return  The new reference count.
*/
// 0x833FA168
int StateBuffer::RemoveRef()
{
#line 841
    rwASSERT(m_refCount > 0);
    return --m_refCount;
}

/**
  \brief The start of the stream.
  \return  m_buffer.
*/
// 0x833FA1E8
void *const StateBuffer::GetStreamBegin() const
{
    return m_buffer;
}

/**
  \brief The start of the stream.
  \return  m_buffer.
*/
// 0x833FA1F0
void *StateBuffer::GetStreamBegin()
{
    return m_buffer;
}

/**
  \brief Reads the next object descriptor of a stream.
  \param currentPosition  The read position: advanced past the descriptor.
  \return                 The descriptor (at the read position, aligned).
*/
// 0x83400430
StateBuffer::ObjectDescriptor *StateBuffer::GetNextObjectDescriptor(void *&currentPosition)
{
    ObjectDescriptor *descriptor = static_cast<ObjectDescriptor *>(rw::MemAlign(currentPosition, kObjectAlignment));

    currentPosition = descriptor + 1;
    return descriptor;
}

/**
  \brief Reads the next object (the parameter block after a descriptor) of a stream.
  \param currentPosition  The read position: advanced past the object.
  \param size             The size of the object.
  \param alignment        The alignment of the object.
  \return                 The object (at the read position, aligned).
*/
// 0x83400450
void *StateBuffer::GetNextObject(void *&currentPosition, const unsigned int size, const unsigned int alignment)
{
    void *object = rw::MemAlign(currentPosition, alignment);

    currentPosition = static_cast<char *>(object) + size;
    return object;
}

/**
  \brief Plays a state buffer back: sets each resource and state, and issues each draw and clear,
         in stream order.
  \param stateBuffer  The state buffer.
*/
// 0x83400478
void Device::Dispatch(const StateBuffer *stateBuffer)
{
    void *currentPosition = stateBuffer->GetStreamBegin();
    const StateBuffer::ObjectDescriptor *descriptor = StateBuffer::GetNextObjectDescriptor(currentPosition);

    while (descriptor->commandToken != StateBuffer::COMMANDTOKEN_DONE)
    {
        const void *object = StateBuffer::GetNextObject(currentPosition, descriptor->size, kObjectAlignment);

        switch (descriptor->commandToken)
        {
        case StateBuffer::COMMANDTOKEN_INDEXBUFFER:
        {
            const StateBuffer::IndexBufferParameters *parameters = static_cast<const StateBuffer::IndexBufferParameters *>(object);

            SetResource(parameters->indexBuffer, parameters->id);
            break;
        }

        case StateBuffer::COMMANDTOKEN_VERTEXBUFFER:
        {
            const StateBuffer::VertexBufferParameters *parameters = static_cast<const StateBuffer::VertexBufferParameters *>(object);

            SetResource(parameters->vertexBuffer, parameters->id, parameters->offset);
            break;
        }

        case StateBuffer::COMMANDTOKEN_VERTEXPROGRAMSTATE:
            SetState(*static_cast<const VertexProgramState *const *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_PIXELPROGRAM:
            SetPixelProgram(*static_cast<const ProgramBuffer *const *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_RENDERTARGETSTATE:
            SetState(*static_cast<const RenderTargetState *const *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_BLENDSTATE:
            SetState(*static_cast<const BlendState *const *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_DEPTHSTENCILSTATE:
            SetState(*static_cast<const DepthStencilState *const *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_RASTERIZERSTATE:
            SetState(*static_cast<const RasterizerState *const *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_VIEWPORTPARAMETERS:
        {
            const StateBuffer::ViewportParameters *parameters = static_cast<const StateBuffer::ViewportParameters *>(object);

            SetViewport(parameters->viewport, parameters->id);
            break;
        }

        case StateBuffer::COMMANDTOKEN_SCISSORRECTPARAMETERS:
        {
            const StateBuffer::ScissorRectParameters *parameters = static_cast<const StateBuffer::ScissorRectParameters *>(object);

            SetScissorRect(parameters->scissor, parameters->id);
            break;
        }

        case StateBuffer::COMMANDTOKEN_DRAWPARAMETERS:
            Draw(*static_cast<const DrawParameters *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_DRAWINDEXEDPARAMETERS:
            Draw(*static_cast<const DrawIndexedParameters *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_DRAWINSTANCEDPARAMETERS:
            Draw(*static_cast<const DrawInstancedParameters *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_DRAWINDEXEDINSTANCEDPARAMETERS:
            Draw(*static_cast<const DrawIndexedInstancedParameters *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_CLEARDEPTHSTENCILPARAMETERS:
            Clear(*static_cast<const ClearDepthStencilParameters *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_PROGRAMVARIABLEHANDLE:
        {
            // The handle is followed by the values of its float constants, aligned for vector loads.
            const ProgramVariableHandle *handle = static_cast<const ProgramVariableHandle *>(object);
            FloatShaderStateIterator floatIterator;

            BeginShaderStates(*handle, floatIterator);
            floatIterator.Write(reinterpret_cast<const rw::math::vpu::Vector4 *>(rw::MemAlign(handle + 1, __alignof(rw::math::vpu::Vector4))),
                                handle->GetNumConstants());
            EndShaderStates(floatIterator);
            break;
        }

        case StateBuffer::COMMANDTOKEN_PROGRAMSTATES:
            SetState(static_cast<const ProgramVariableState *>(object));
            break;

        case StateBuffer::COMMANDTOKEN_TEXTURE:
        {
            const StateBuffer::SamplerParameters *parameters = static_cast<const StateBuffer::SamplerParameters *>(object);

            SetResource(static_cast<Texture *>(parameters->object), parameters->varHandle);
            break;
        }

        case StateBuffer::COMMANDTOKEN_SAMPLERSTATE:
        {
            const StateBuffer::SamplerParameters *parameters = static_cast<const StateBuffer::SamplerParameters *>(object);

            SetState(static_cast<const SamplerState *>(parameters->object), parameters->varHandle);
            break;
        }

        case StateBuffer::COMMANDTOKEN_CLEARCOLORPARAMETERS:
            // Always all colour targets: the block's render target id is not used.
            Clear(static_cast<const StateBuffer::ClearColorParameters *>(object)->clear, RenderTargetState::TARGETID_COLOR_ALL);
            break;

        default:
#line 1036
            rwASSERTM(false, ("Unknown command buffer id %d.", descriptor->commandToken));
            break;
        }

        descriptor = StateBuffer::GetNextObjectDescriptor(currentPosition);
    }
}

/**
  \brief The command token of each parameter block type (the explicit specializations of
         StateBuffer::GetToken).
  \return  The command token of the type.
*/
// 0x833FA1F8
template <>
StateBuffer::CommandToken StateBuffer::GetToken<StateBuffer::IndexBufferParameters>()
{
    return COMMANDTOKEN_INDEXBUFFER;
}

// 0x833FA200
template <>
StateBuffer::CommandToken StateBuffer::GetToken<StateBuffer::VertexBufferParameters>()
{
    return COMMANDTOKEN_VERTEXBUFFER;
}

// 0x833FA208
template <>
StateBuffer::CommandToken StateBuffer::GetToken<DepthStencilState>()
{
    return COMMANDTOKEN_DEPTHSTENCILSTATE;
}

// 0x833FA210
template <>
StateBuffer::CommandToken StateBuffer::GetToken<RenderTargetState>()
{
    return COMMANDTOKEN_RENDERTARGETSTATE;
}

// 0x833FA218
template <>
StateBuffer::CommandToken StateBuffer::GetToken<BlendState>()
{
    return COMMANDTOKEN_BLENDSTATE;
}

// 0x833FA220
template <>
StateBuffer::CommandToken StateBuffer::GetToken<RasterizerState>()
{
    return COMMANDTOKEN_RASTERIZERSTATE;
}

// 0x833FA228
template <>
StateBuffer::CommandToken StateBuffer::GetToken<ProgramVariableState>()
{
    return COMMANDTOKEN_PROGRAMSTATES;
}

// 0x833FA230
template <>
StateBuffer::CommandToken StateBuffer::GetToken<StateBuffer::ViewportParameters>()
{
    return COMMANDTOKEN_VIEWPORTPARAMETERS;
}

// 0x833FA238
template <>
StateBuffer::CommandToken StateBuffer::GetToken<StateBuffer::ScissorRectParameters>()
{
    return COMMANDTOKEN_SCISSORRECTPARAMETERS;
}

// 0x833FA240
template <>
StateBuffer::CommandToken StateBuffer::GetToken<DrawParameters>()
{
    return COMMANDTOKEN_DRAWPARAMETERS;
}

// 0x833FA248
template <>
StateBuffer::CommandToken StateBuffer::GetToken<DrawIndexedParameters>()
{
    return COMMANDTOKEN_DRAWINDEXEDPARAMETERS;
}

// 0x833FA250
template <>
StateBuffer::CommandToken StateBuffer::GetToken<DrawInstancedParameters>()
{
    return COMMANDTOKEN_DRAWINSTANCEDPARAMETERS;
}

// 0x833FA258
template <>
StateBuffer::CommandToken StateBuffer::GetToken<DrawIndexedInstancedParameters>()
{
    return COMMANDTOKEN_DRAWINDEXEDINSTANCEDPARAMETERS;
}

// 0x833FA260
template <>
StateBuffer::CommandToken StateBuffer::GetToken<ClearDepthStencilParameters>()
{
    return COMMANDTOKEN_CLEARDEPTHSTENCILPARAMETERS;
}

// 0x833FA268
template <>
StateBuffer::CommandToken StateBuffer::GetToken<renderengine::ClearColorParameters>()
{
    return COMMANDTOKEN_CLEARCOLORPARAMETERS;
}

// 0x833FA270
template <>
StateBuffer::CommandToken StateBuffer::GetToken<ProgramVariableHandle>()
{
    return COMMANDTOKEN_PROGRAMVARIABLEHANDLE;
}

} // namespace renderengine
