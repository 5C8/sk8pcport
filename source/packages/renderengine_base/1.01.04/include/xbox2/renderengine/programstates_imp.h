// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ProgramVariableBuffer (a block of shader constant values) and
/// renderengine::ProgramVariableState (binds such a block to a range of a shader's constant registers).
///
/// The assert carries the line number it had in the original header (the binary's __LINE__ value);
/// a #line directive in front of it sets it.

#ifndef RENDERENGINE_PROGRAMSTATES_IMP_H
#define RENDERENGINE_PROGRAMSTATES_IMP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "programbuffer.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

#include <xobjbase.h>

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace renderengine {

/// A block of numConstants shader constants of one data type for the vertex or pixel stage; the values
/// live at m_buffer (m_bufferOffset while the buffer is unfixed in an arena).
class ProgramVariableBuffer
{
    // Device::SetState reads the protected m_buffer directly (the PDB records no friends).
    friend class Device;

public:
    /// Creation parameters: shader stage, constant data type and number of constants.
    class Parameters
    {
    public:
        ProgramBuffer::Type programType;
        ProgramVariableHandle::DataType dataType;
        unsigned int numConstants;

        Parameters();

        void SetProgramType(ProgramBuffer::Type);

        ProgramBuffer::Type GetProgramType() const;

        void SetDataType(ProgramVariableHandle::DataType);

        ProgramVariableHandle::DataType GetDataType() const;

        void SetNumConstants(unsigned int);

        unsigned int GetNumConstants() const;
    };

    static const unsigned int LOCK_READ = 1;
    static const unsigned int LOCK_WRITE = 2;
protected:
    ProgramVariableHandle::DataType m_dataType;
    unsigned int m_numConstants;
    ProgramBuffer::Type m_programType;
    unsigned int m_bufferOffset;
    void *m_buffer;

public:
    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    void EndianSwapData();

    static rw::ResourceDescriptor GetResourceDescriptor(const ProgramVariableBuffer::Parameters &params);

    static ProgramVariableBuffer *Initialize(rw::Resource &resource, const ProgramVariableBuffer::Parameters &params);

    void Release();

    static void Destruct(ProgramVariableBuffer *programVariableBuffer);

    // 0x833F9AD0
    ProgramVariableHandle::DataType GetDataType() const
    {
        return m_dataType;
    }

    // 0x833F9AD8
    ProgramBuffer::Type GetProgramType() const
    {
        return m_programType;
    }

    // 0x833F9AE0
    unsigned int GetNumConstants() const
    {
        return m_numConstants;
    }

protected:
    ProgramVariableBuffer();

    ProgramVariableBuffer(const ProgramVariableBuffer &);

    ~ProgramVariableBuffer();
};

/// Binds a ProgramVariableBuffer to a shader stage's constant registers: Device::SetState copies the
/// buffer's m_numConstants constants to the vertex or pixel shader registers from m_index on.
class ProgramVariableState
{
    // Device::SetState reads the protected m_programVariableBuffer, m_index and m_numConstants directly
    // (the PDB records no friends).
    friend class Device;

public:
    /// Creation parameters: the variable buffer, and either an explicit register range of a program
    /// (SetRegisterRange) or the handles of the program variables it feeds.
    class Parameters
    {
        friend class ProgramVariableState;
    public:
        static const unsigned int MaxVariableHandles = 256;
    protected:
        const ProgramVariableBuffer *programVariableBuffer;
        unsigned int registerRangeStart;
        unsigned int registerRangeNumRegisters;
        const ProgramBuffer *programBuffer;
        unsigned int numUsedHandles;
        ProgramVariableHandle handles[256];

    public:
        Parameters();

        void SetProgramVariableBuffer(const ProgramVariableBuffer *stateBuffer);

        void AddProgramVariableHandle(const ProgramVariableHandle &stateHandle);

        void SetRegisterRange(const ProgramBuffer *buffer, unsigned int startRegister, unsigned int numRegisters);
    };

protected:
    const ProgramBuffer *m_programBuffer;
    const ProgramVariableBuffer *m_programVariableBuffer;
    ProgramBuffer::Type m_programType;
    unsigned short m_index;
    unsigned short m_numConstants;

public:
    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    static rw::ResourceDescriptor GetResourceDescriptor(const ProgramVariableState::Parameters &params);

    static ProgramVariableState *Initialize(rw::Resource &resource, const ProgramVariableState::Parameters &params);

    void Release();

    static void Destruct(ProgramVariableState *programVariableState);

    void GetParameters(ProgramVariableState::Parameters &params) const;

protected:
    static void CheckHandles(const ProgramVariableState::Parameters &params);

    ProgramVariableState();

    ProgramVariableState(const ProgramVariableState &);

    ~ProgramVariableState();
};

/**
  \brief Sets the buffer whose values the state uploads.
  \param stateBuffer  The program variable buffer.
*/
// 0x833F9AE8
inline void ProgramVariableState::Parameters::SetProgramVariableBuffer(const ProgramVariableBuffer *stateBuffer)
{
    programVariableBuffer = stateBuffer;
}

/**
  \brief Appends a handle of a program variable the buffer feeds (at most MaxVariableHandles).
  \param stateHandle  The variable's handle, copied into the parameters.
*/
// 0x833F9AF0
inline void ProgramVariableState::Parameters::AddProgramVariableHandle(const ProgramVariableHandle &stateHandle)
{
#line 145
    rwASSERTM(numUsedHandles < MaxVariableHandles, ("Too many handles"));
    handles[numUsedHandles] = stateHandle;
    ++numUsedHandles;
}

} // namespace renderengine

#endif // RENDERENGINE_PROGRAMSTATES_IMP_H
