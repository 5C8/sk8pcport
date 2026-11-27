// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PC target (twin of target/xbox2/rwgprogramstates.cpp, unchanged code: nothing in it touches D3D).
/// renderengine::ProgramVariableBuffer (a block of shader constant values) and
/// renderengine::ProgramVariableState (binds such a block to shader constant registers) on Xbox 360:
/// creation from their resources, the parameters to copy a state with, and their arena callbacks.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/programbuffer.h"

#include "renderengine/device.h"
#include "renderengine/programstates_imp.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"

namespace renderengine {

enum
{
    /// Padding the resource of a program variable buffer reserves after the 20-byte header: the
    /// resource is only 4-byte aligned, the constants start at the next 16-byte boundary.
    kProgramVariableBufferMaxPadding = 12
};

/**
  \brief The size of one shader constant of a data type in a program variable buffer.
  \param dataType  The constant data type; only DATATYPE_FLOAT is supported.
  \return          The size in bytes: 16 for a float constant register (four floats), 0 (after an
                   assert) for any other type.
*/
// 0x833FB240
unsigned int Xbox2ConstantSizeFromDataType(ProgramVariableHandle::DataType dataType)
{
    unsigned int size = 0;

    switch (dataType)
    {
    case ProgramVariableHandle::DATATYPE_FLOAT:
        size = 4 * sizeof(float);
        break;

    default:
#line 59
        rwASSERTM(0, ("Cannot put data of specified type into a buffer"));
        break;
    }

    return size;
}

/**
  \brief Describe the memory a program variable buffer needs: the header, padding to a 16-byte
  boundary and the constants.
  \param params  The creation parameters (data type and number of constants).
  \return        The resource descriptor to allocate the buffer's resource with.
*/
// 0x834054D8
rw::ResourceDescriptor ProgramVariableBuffer::GetResourceDescriptor(const ProgramVariableBuffer::Parameters &params)
{
    const unsigned int size = Xbox2ConstantSizeFromDataType(params.dataType) * params.numConstants +
                              sizeof(ProgramVariableBuffer) + kProgramVariableBufferMaxPadding;

    return rw::ResourceDescriptor(size, 4);
}

/**
  \brief Make a program variable buffer in its resource; the constants follow the header at the next
  16-byte boundary and are left uninitialized.
  \param resource  The memory of the buffer (see GetResourceDescriptor).
  \param params    The creation parameters: shader stage, data type and number of constants.
  \return          The program variable buffer (at the start of the resource's main memory).
*/
// 0x83401BD8
ProgramVariableBuffer *ProgramVariableBuffer::Initialize(rw::Resource &resource, const ProgramVariableBuffer::Parameters &params)
{
    ProgramVariableBuffer *programVariableBuffer = static_cast<ProgramVariableBuffer *>(resource.GetMemoryResource());

    programVariableBuffer->m_buffer =
        reinterpret_cast<void *>((reinterpret_cast<unsigned int>(programVariableBuffer + 1) + 15) & ~15u);
    programVariableBuffer->m_dataType = params.dataType;
    programVariableBuffer->m_numConstants = params.numConstants;
    programVariableBuffer->m_programType = params.programType;
    return programVariableBuffer;
}

/**
  \brief Release the program variable buffer; nothing to do, it owns no other resources.
*/
// 0x833FB2D8
void ProgramVariableBuffer::Release()
{
}

/**
  \brief Arena destruct callback; nothing to do, a program variable buffer owns no other resources.
  \param programVariableBuffer  The program variable buffer.
*/
// 0x833FB2E0
void ProgramVariableBuffer::Destruct(ProgramVariableBuffer * /*programVariableBuffer*/)
{
}

/**
  \brief Endian-swap the constant values. Only float constants are supported; the data is already in
  the Xbox 360's byte order, so only the check and the size computation are left.
*/
// 0x83401C08
void ProgramVariableBuffer::EndianSwapData()
{
#line 136
    rwASSERTM(m_dataType == ProgramVariableHandle::DATATYPE_FLOAT, ("EndianSwap not yet supported for datatypes other than FLOAT"));
    Xbox2ConstantSizeFromDataType(m_dataType);
}

/**
  \brief Endian-swaps the buffer before it is written out; nothing to do on Xbox 360.
*/
// 0x83401C98
void ProgramVariableBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the buffer after it is read in; nothing to do on Xbox 360.
*/
// 0x83401CA0
void ProgramVariableBuffer::EndianSwapFixup()
{
}

/**
  \brief Arena unfix callback: endian-swaps the constants and replaces the address of the constants
  with their arena object id.
  \param ptr     The program variable buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83405530
rw::core::arena::SizeAndAlignment *ProgramVariableBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    ProgramVariableBuffer *programVariableBuffer = static_cast<ProgramVariableBuffer *>(ptr);

    programVariableBuffer->EndianSwapData();
    offset->iterator->GetArena()->ReplaceObjectWithId(programVariableBuffer->m_buffer);
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the constants back and endian-swaps them.
  \param ptr       The program variable buffer.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
// 0x83401CA8
void ProgramVariableBuffer::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator *iterator)
{
    ProgramVariableBuffer *programVariableBuffer = static_cast<ProgramVariableBuffer *>(ptr);

    iterator->GetArena()->ReplaceIdWithObject(programVariableBuffer->m_buffer);
    programVariableBuffer->EndianSwapData();
}

/**
  \brief Arena fixup callback: puts the address of the constants in place of their id and
  endian-swaps them.
  \param ptr       The program variable buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x83401CF0
unsigned int ProgramVariableBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    ProgramVariableBuffer *programVariableBuffer = static_cast<ProgramVariableBuffer *>(ptr);

    iterator->GetArena()->ReplaceIdWithObject(programVariableBuffer->m_buffer);
    programVariableBuffer->EndianSwapData();
    return 1;
}

/**
  \brief Registers the arena callbacks used when reading program variable buffers: fixup and destruct.
*/
// 0x83401D38
void ProgramVariableBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATEBUFFER);

    typeReg->fixupCB = &ProgramVariableBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&ProgramVariableBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing program variable buffers: unfix and refix.
*/
// 0x83405588
void ProgramVariableBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATEBUFFER);

    typeReg->unfixCB = &ProgramVariableBuffer::Unfix;
    typeReg->refixCB = &ProgramVariableBuffer::Refix;
}

/**
  \brief Describe the memory a program variable state needs: just the state.
  \param params  The creation parameters (unused, the size is fixed).
  \return        The resource descriptor to allocate the state's resource with.
*/
// 0x834055C8
rw::ResourceDescriptor ProgramVariableState::GetResourceDescriptor(const ProgramVariableState::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(ProgramVariableState), 4);
}

/**
  \brief Make a program variable state in its resource. With an explicit register range the state
  covers that range of the program; otherwise it uploads all the buffer's constants from the register
  of the first variable handle on. m_programBuffer is not set.
  \param resource  The memory of the state (see GetResourceDescriptor).
  \param params    The creation parameters: the variable buffer and a register range or handles.
  \return          The program variable state (at the start of the resource's main memory).
*/
// 0x83401D78
ProgramVariableState *ProgramVariableState::Initialize(rw::Resource &resource, const ProgramVariableState::Parameters &params)
{
    ProgramVariableState *programVariableState = static_cast<ProgramVariableState *>(resource.GetMemoryResource());

    if (params.registerRangeNumRegisters != 0)
    {
        programVariableState->m_programVariableBuffer = params.programVariableBuffer;
        programVariableState->m_programType = params.programBuffer->GetType();
        programVariableState->m_index = static_cast<unsigned short>(params.registerRangeStart);
        programVariableState->m_numConstants = static_cast<unsigned short>(params.registerRangeNumRegisters);
    }
    else
    {
        programVariableState->m_programVariableBuffer = params.programVariableBuffer;
        programVariableState->m_programType = params.programVariableBuffer->GetProgramType();
        programVariableState->m_index = params.handles[0].m_index;
        programVariableState->m_numConstants = static_cast<unsigned short>(params.programVariableBuffer->GetNumConstants());
    }

    return programVariableState;
}

/**
  \brief Release the program variable state; nothing to do, it owns no other resources.
*/
// 0x833FB2E8
void ProgramVariableState::Release()
{
}

/**
  \brief Arena destruct callback; nothing to do, a program variable state owns no other resources.
  \param programVariableState  The program variable state.
*/
// 0x833FB2F0
void ProgramVariableState::Destruct(ProgramVariableState * /*programVariableState*/)
{
}

/**
  \brief The parameters to make a copy of the state with: its variable buffer and one handle for the
  constants it uploads (first register, data type, shader stage and count of the buffer).
  \param params  Receives the parameters (the handle is appended to those already there).
*/
// 0x833FB2F8
void ProgramVariableState::GetParameters(ProgramVariableState::Parameters &params) const
{
    ProgramVariableHandle stateHandle;
    stateHandle.SetProgramType(m_programVariableBuffer->GetProgramType());
    stateHandle.SetDataType(m_programVariableBuffer->GetDataType());
    stateHandle.SetNumConstants(m_programVariableBuffer->GetNumConstants());
    stateHandle.SetConstantIndex(m_index);

    params.SetProgramVariableBuffer(m_programVariableBuffer);
    params.AddProgramVariableHandle(stateHandle);
}

/**
  \brief Endian-swaps the state before it is written out; nothing to do on Xbox 360.
*/
// 0x83401DD8
void ProgramVariableState::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the state after it is read in; nothing to do on Xbox 360.
*/
// 0x83401DE0
void ProgramVariableState::EndianSwapFixup()
{
}

/**
  \brief Arena unfix callback: replaces the addresses of the program buffer and the variable buffer
  with their arena object ids.
  \param ptr     The program variable state.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83405600
rw::core::arena::SizeAndAlignment *ProgramVariableState::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    ProgramVariableState *programVariableState = static_cast<ProgramVariableState *>(ptr);
    rw::core::arena::Arena *arena = offset->iterator->GetArena();

    arena->ReplaceObjectWithId(programVariableState->m_programBuffer);
    arena->ReplaceObjectWithId(programVariableState->m_programVariableBuffer);
    return offset;
}

/**
  \brief Arena refix callback: puts the addresses of the program buffer and the variable buffer back.
  \param ptr       The program variable state.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
// 0x83405650
void ProgramVariableState::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator *iterator)
{
    ProgramVariableState *programVariableState = static_cast<ProgramVariableState *>(ptr);
    rw::core::arena::Arena *arena = iterator->GetArena();

    arena->ReplaceIdWithObject(programVariableState->m_programBuffer);
    arena->ReplaceIdWithObject(programVariableState->m_programVariableBuffer);
}

/**
  \brief Arena fixup callback: puts the addresses of the program buffer and the variable buffer in
  place of their ids.
  \param ptr       The program variable state.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x834056A8
unsigned int ProgramVariableState::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    ProgramVariableState *programVariableState = static_cast<ProgramVariableState *>(ptr);
    rw::core::arena::Arena *arena = iterator->GetArena();

    arena->ReplaceIdWithObject(programVariableState->m_programBuffer);
    arena->ReplaceIdWithObject(programVariableState->m_programVariableBuffer);
    return 1;
}

/**
  \brief Registers the arena callbacks used when reading program variable states: fixup and destruct.
*/
// 0x83405708
void ProgramVariableState::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATES);

    typeReg->fixupCB = &ProgramVariableState::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&ProgramVariableState::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing program variable states: unfix and refix.
*/
// 0x83405748
void ProgramVariableState::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATES);

    typeReg->unfixCB = &ProgramVariableState::Unfix;
    typeReg->refixCB = &ProgramVariableState::Refix;
}

} // namespace renderengine
