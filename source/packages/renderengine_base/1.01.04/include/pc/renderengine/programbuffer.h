// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ProgramBuffer, PC target (a vertex or pixel shader: an RWSH container with its constant
/// table, port/renderengine_pc/include/re_pc_shader_blob.h) and renderengine::ProgramVariableHandle (a
/// reference to a range of shader constant registers). Layout as on Xbox: the 20-byte header, then the
/// cached part (Rw4ProgramCachedPC instead of the D3D shader object), then the constant table; the
/// physical part is a copy of the RWSH container (docs/design_render_pc.md 5.4).
///
/// The asserts carry the line numbers they had in the original header (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#ifndef RENDERENGINE_PROGRAMBUFFER_H
#define RENDERENGINE_PROGRAMBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

#include "rw4w32_abi.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace renderengine {

class ProgramConstantHandle;
class ProgramVariableHandle;
class VertexDescriptor;

/// A compiled shader program: the ProgramBuffer header is followed in memory by the cached part
/// (Rw4ProgramCachedPC) and then the constant table; the RWSH container (physical part) lives in the
/// GPU-data resource.
class ProgramBuffer
{
public:
    /// Shader stage.
    enum Type
    {
        TYPE_NA = -1,
        TYPE_VERTEX = 0,
        TYPE_PIXEL = 1,
        TYPE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Where the parts of a shader were placed while it was created (cached part, physical part,
    /// constant table) and their sizes.
    struct _ShaderParts
    {
        void *pCachedPart;
        unsigned int cachedPartSize;
        void *pPhysicalPart;
        unsigned int physicalPartSize;
        ProgramConstantHandle *pConstantTable;
        unsigned int constantTableSize;
        unsigned int numParameters;
    };

    typedef ProgramBuffer::_ShaderParts ShaderParts;
    /// Creation parameters of a program buffer: the shader binary, its type and size.
    class Parameters
    {
        // GetResourceDescriptor, Initialize and GetParameters use the members directly (the asserts
        // name params.m_type and params.m_buffer; the PDB records no friends).
        friend class ProgramBuffer;

    protected:
        void *m_buffer;
        ProgramBuffer::Type m_type;
        unsigned int m_size;
        ProgramBuffer::_ShaderParts m_parts;

    public:
        // 0x82EE3288
        Parameters()
        : m_buffer(NULL),
          m_type(TYPE_NA),
          m_size(0)
        {
            m_parts.cachedPartSize = 0;
            m_parts.physicalPartSize = 0;
            m_parts.constantTableSize = 0;
            m_parts.numParameters = 0;
        }

        // 0x82EE32C0
        void SetType(ProgramBuffer::Type type)
        {
            m_type = type;
        }

        // 0x82EE32D0
        void SetBuffer(void *buffer)
        {
            m_buffer = buffer;
        }

        // 0x82EE32E0
        void SetSize(unsigned int size)
        {
            m_size = size;
        }

        ProgramBuffer::Type GetType() const;

        const void *GetBuffer() const;

        unsigned int GetSize() const;

        ProgramBuffer::_ShaderParts *GetShaderParts();
    };

protected:
    ProgramBuffer::Type m_type;
    unsigned short m_numParameters;
    unsigned short m_isEndianSwapped;
    unsigned int m_cachedPartSize;
    unsigned int m_physicalPartSize;
    void *m_physicalPart;

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const ProgramBuffer::Parameters &params);

    static ProgramBuffer *Initialize(const rw::Resource &resource, const ProgramBuffer::Parameters &params);

    static void Destruct(ProgramBuffer *programBuffer);

    void Release();

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    // 0x82EE32F0
    ProgramBuffer::Type GetType() const
    {
        return m_type;
    }

    // 0x82EE3300
    unsigned int GetNumStates() const
    {
        return m_numParameters;
    }

    void GetVariableHandleByRegister(unsigned int dataType, unsigned int registerIdx, unsigned int registerCount, ProgramVariableHandle &stateHandle) const;

    bool GetVariableHandleByName(const char *name, ProgramVariableHandle &stateHandle) const;

    const char *GetStateNameByIndex(unsigned int index) const;

    void GetParameters(ProgramBuffer::Parameters &params) const;

    /**
    \brief PC: the cached part, which directly follows the ProgramBuffer (RHI shader, reflection, float
    register count, sampler mask, dense shader id); replaces GetD3DVertexShader / GetD3DPixelShader.
    */
    Rw4ProgramCachedPC *PCGetCachedPart() const
    {
        return (Rw4ProgramCachedPC *)(this + 1);
    }

    /**
    \brief The constant table, which follows the cached part (the shader object).
    */
    // 0x833F9A98
    ProgramConstantHandle *Xbox2GetConstantTable() const
    {
        return (ProgramConstantHandle *)((const char *)(this + 1) + m_cachedPartSize);
    }

    // 0x833F9A78
    unsigned int Xbox2GetCachedPartSize() const
    {
        return m_cachedPartSize;
    }

    // 0x833F9A80
    const void *Xbox2GetCachedPartAddress() const
    {
        return this + 1;
    }

    // 0x833F9A88
    unsigned int Xbox2GetPhysicalPartSize() const
    {
        return m_physicalPartSize;
    }

    // 0x833F9A90
    const void *Xbox2GetPhysicalPartAddress() const
    {
        return m_physicalPart;
    }

    void Xbox2Bind(VertexDescriptor *vertexDescriptor, ProgramBuffer *pixelShader);

    void Xbox2NativeToUCode();

    static unsigned int Xbox2CreateConstantTable(const void *byteCode, ProgramConstantHandle *constantTable, unsigned int *outSize);

    static void Xbox2UnfixConstantTable(ProgramConstantHandle *constantTable, unsigned int numParameters);

    static void Xbox2FixupConstantTable(ProgramConstantHandle *constantTable, unsigned int numParameters);

    unsigned int Xbox2ComputeConstantTableSize() const;
};

/// Handle to a shader variable: its first constant register, data type, shader stage and register
/// count, packed into four bytes.
class ProgramVariableHandle
{
public:
    /// Kind of constant register the variable lives in.
    enum DataType
    {
        DATATYPE_BOOL = 0,
        DATATYPE_INT = 1,
        DATATYPE_FLOAT = 2,
        DATATYPE_SAMPLER = 3,
        DATATYPE_NA = 4,
        DATATYPE_FORCEENUMSIZEINT = 2147483647,
    };

    unsigned char m_index;
    unsigned char m_dataType;
    unsigned char m_programType;
    unsigned char m_numConstants;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    // 0x833F9AB0
    void SetProgramType(ProgramBuffer::Type programType)
    {
        m_programType = programType;
    }

    // 0x833F9AB8
    void SetDataType(ProgramVariableHandle::DataType dataType)
    {
        m_dataType = dataType;
    }

    // 0x82BE9AF8
    void SetNumConstants(unsigned int numConstants)
    {
        m_numConstants = numConstants;
    }

    // 0x833F9AC0
    void SetConstantIndex(unsigned int constantIndex)
    {
        m_index = constantIndex;
    }

    // 0x82EE33B0
    ProgramBuffer::Type GetProgramType() const
    {
        return (ProgramBuffer::Type)m_programType;
    }

    // 0x82EE33C0
    ProgramVariableHandle::DataType GetDataType() const
    {
        return (ProgramVariableHandle::DataType)m_dataType;
    }

    // 0x828BD868
    unsigned int GetNumConstants() const
    {
        return m_numConstants;
    }

    // 0x82EE33D0
    unsigned int GetConstantIndex() const
    {
        return m_index;
    }
};

/**
  \brief Endian-swaps a shader type in place; nothing to do in this build.
*/
// 0x833F9AA8
inline void EndianSwap(ProgramBuffer::Type & /*type*/)
{
}

/**
  \brief Endian-swaps a variable data type in place; nothing to do in this build.
*/
// 0x833F9AC8
inline void EndianSwap(ProgramVariableHandle::DataType & /*dataType*/)
{
}

} // namespace renderengine

#endif // RENDERENGINE_PROGRAMBUFFER_H
