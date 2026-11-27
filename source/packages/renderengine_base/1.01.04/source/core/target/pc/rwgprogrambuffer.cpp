// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ProgramBuffer and ProgramVariableHandle, PC target (twin of target/xbox2/rwgprogrambuffer.cpp).
///
/// A program buffer is made from an RWSH container (port/renderengine_pc/include/re_pc_shader_blob.h:
/// DXIL + SPIR-V + the CTAB-equivalent constant table, built offline from the Xbox CTAB register map,
/// docs/design_render_pc.md 5.4) instead of Xenos microcode. The memory layout is the Xbox one: the
/// 20-byte header, the cached part (Rw4ProgramCachedPC instead of the D3D shader object), then the
/// ProgramConstantHandle table with its names; the physical part is a copy of the container. The RHI
/// shader is created by the device on first use, on the render thread. Name and register lookups work
/// exactly as on Xbox (the same table shape and the same names / registers).

#include "renderengine/device.h"
#include "renderengine/programbuffer.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"

#include "re_pc_shader_blob.h"
#include "rwgpcinternal.h"

#include <string.h>
#include <xtl.h>

namespace renderengine {

namespace {

/// The RWSH container in a creation buffer, or NULL when the buffer is something else (for example
/// the Xbox microcode of a post-FX program that has no PC build yet).
const RePcShaderHeader *GetContainer(const void *buffer, unsigned int size, ProgramBuffer::Type type)
{
    if (buffer == NULL)
    {
        return NULL;
    }

    const RePcShaderHeader *header = static_cast<const RePcShaderHeader *>(buffer);
    if (header->magic != RE_PC_SHADER_MAGIC || header->version != RE_PC_SHADER_VERSION)
    {
        return NULL;
    }
    if (size != 0 && header->totalSize > size)
    {
        return NULL;
    }
    if (static_cast<int>(header->stage) != static_cast<int>(type))
    {
        return NULL;
    }
    return header;
}

/// Size of the constant table (handles and names) the container's constants make.
unsigned int ConstantTableSize(const RePcShaderHeader *header)
{
    if (header == NULL)
    {
        return 0;
    }

    const char *base = reinterpret_cast<const char *>(header);
    const RePcShaderConstant *constants = reinterpret_cast<const RePcShaderConstant *>(base + header->constantsOffset);
    const char *strings = base + header->stringsOffset;

    unsigned int size = header->numConstants * sizeof(ProgramConstantHandle);
    for (unsigned int i = 0; i < header->numConstants; ++i)
    {
        size += static_cast<unsigned int>(strlen(strings + constants[i].nameOffset)) + 1;
    }
    return size;
}

/// Fills the constant table from the container: one ProgramConstantHandle per constant, names after the
/// handles (the shape Xbox2CreateConstantTable built from the D3DX table).
unsigned int BuildConstantTable(const RePcShaderHeader *header, ProgramConstantHandle *constantTable)
{
    const char *base = reinterpret_cast<const char *>(header);
    const RePcShaderConstant *constants = reinterpret_cast<const RePcShaderConstant *>(base + header->constantsOffset);
    const char *strings = base + header->stringsOffset;

    char *names = reinterpret_cast<char *>(constantTable + header->numConstants);
    for (unsigned int i = 0; i < header->numConstants; ++i)
    {
        const char *name = strings + constants[i].nameOffset;
        const size_t length = strlen(name);

        constantTable[i].m_index = constants[i].registerIndex;
        constantTable[i].m_dataType = constants[i].registerSet;
        constantTable[i].m_numConstants = constants[i].registerCount;
        constantTable[i].m_name = names;
        memcpy(names, name, length + 1);
        names += length + 1;
    }
    return header->numConstants;
}

} // namespace

/**
  \brief PC: there is no D3DX constant table. Measures / builds the constant table of an RWSH container.
  \param byteCode       The RWSH container.
  \param constantTable  Where to build the table, or NULL to only measure it.
  \param outSize        Receives the size of the table in bytes (handles and names), or NULL.
  \return               The number of constants (0 when byteCode is not an RWSH container).
*/
unsigned int ProgramBuffer::Xbox2CreateConstantTable(const void *byteCode, ProgramConstantHandle *constantTable, unsigned int *outSize)
{
    const RePcShaderHeader *header = static_cast<const RePcShaderHeader *>(byteCode);
    if (header == NULL || header->magic != RE_PC_SHADER_MAGIC)
    {
        if (outSize != NULL)
        {
            *outSize = 0;
        }
        return 0;
    }

    if (outSize != NULL)
    {
        *outSize = ConstantTableSize(header);
    }
    return constantTable != NULL ? BuildConstantTable(header, constantTable) : header->numConstants;
}

/**
  \brief Describe the memory a program buffer needs: the header, the PC cached part and the constant
  table in main memory, the RWSH container in the GPU-data resource.
  \param params  The creation parameters (the container, or the parts of an existing program buffer).
  \return        The resource descriptor to allocate the program buffer's resource with.
*/
rw::ResourceDescriptor ProgramBuffer::GetResourceDescriptor(const ProgramBuffer::Parameters &params)
{
#line 137
    rwASSERTM((params.m_type == TYPE_VERTEX) || (params.m_type == TYPE_PIXEL), ("Invalid ProgramType."));

    unsigned int constantTableSize = 0;
    unsigned int physicalSize = 16;
    if (params.m_buffer != NULL)
    {
        const RePcShaderHeader *header = GetContainer(params.m_buffer, params.m_size, params.m_type);
        if (header != NULL)
        {
            constantTableSize = ConstantTableSize(header);
            physicalSize = header->totalSize;
        }
    }
    else
    {
        constantTableSize = params.m_parts.constantTableSize;
        physicalSize = params.m_parts.physicalPartSize != 0 ? params.m_parts.physicalPartSize : 16;
    }

    rw::ResourceDescriptor resourceDescriptor(sizeof(ProgramBuffer) + sizeof(Rw4ProgramCachedPC) + constantTableSize, 16);
    resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() = rw::Xbox2PhysicalResourceDescriptor(physicalSize, 16);
    return resourceDescriptor;
}

/**
  \brief Make a program buffer in its resource: copy the container to the GPU-data resource, fill the
  cached part (reflection, register count, sampler mask, shader id) and build or copy the constant table.
  A buffer that is not an RWSH container makes a program without code or constants (logged): its draws
  are skipped by the device.
  \param resource  The memory of the program buffer (see GetResourceDescriptor).
  \param params    The creation parameters: the container, or the parts of a program buffer
                   (GetParameters).
  \return          The program buffer (in the resource's main memory).
*/
ProgramBuffer *ProgramBuffer::Initialize(const rw::Resource &resource, const ProgramBuffer::Parameters &params)
{
#line 171
    rwASSERTM((params.m_type == TYPE_VERTEX) || (params.m_type == TYPE_PIXEL), ("Invalid ProgramType."));

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(resource.GetMemoryResource());
#line 185
    rwASSERT(programBuffer);
    void *physicalAddress = resource.Xbox2GetPhysicalResource();
#line 188
    rwASSERT(physicalAddress);

    memset(programBuffer, 0, sizeof(ProgramBuffer) + sizeof(Rw4ProgramCachedPC));
    programBuffer->m_type = params.m_type;
    programBuffer->m_cachedPartSize = sizeof(Rw4ProgramCachedPC);
    programBuffer->m_physicalPart = physicalAddress;
    programBuffer->m_isEndianSwapped = 0;

    const void *source = NULL;
    unsigned int sourceSize = 0;
    if (params.m_buffer != NULL)
    {
        const RePcShaderHeader *header = GetContainer(params.m_buffer, params.m_size, params.m_type);
        if (header != NULL)
        {
            source = header;
            sourceSize = header->totalSize;
        }
        else
        {
            SK8_STUB_MSG("ProgramBuffer::Initialize: not an RWSH container (Xbox microcode?); program has no PC code");
        }
    }
    else if (params.m_parts.pPhysicalPart != NULL)
    {
        source = params.m_parts.pPhysicalPart;
        sourceSize = params.m_parts.physicalPartSize;
    }

    if (source != NULL)
    {
        memcpy(physicalAddress, source, sourceSize);
        programBuffer->m_physicalPartSize = sourceSize;
        re_pc::ProgramInit(params.m_type, programBuffer->PCGetCachedPart(), physicalAddress, sourceSize);
    }

    if (params.m_buffer == NULL && params.m_parts.constantTableSize != 0)
    {
        memcpy(programBuffer->Xbox2GetConstantTable(), params.m_parts.pConstantTable, params.m_parts.constantTableSize);
        programBuffer->m_numParameters = static_cast<unsigned short>(params.m_parts.numParameters);

        // The names were copied with the table: point them at the copy.
        ProgramConstantHandle *table = programBuffer->Xbox2GetConstantTable();
        const char *oldBase = reinterpret_cast<const char *>(params.m_parts.pConstantTable);
        for (unsigned int i = 0; i < programBuffer->m_numParameters; ++i)
        {
            table[i].m_name = reinterpret_cast<const char *>(table) + (table[i].m_name - oldBase);
        }
    }
    else if (source != NULL)
    {
        programBuffer->m_numParameters = static_cast<unsigned short>(
            BuildConstantTable(static_cast<const RePcShaderHeader *>(physicalAddress), programBuffer->Xbox2GetConstantTable()));
    }

    return programBuffer;
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the shader and retires its RHI object.
  \param programBuffer  The program buffer.
*/
void ProgramBuffer::Destruct(ProgramBuffer *programBuffer)
{
    Device::UnSetResource(programBuffer);
    re_pc::ProgramDestroyed(programBuffer->PCGetCachedPart());
}

/**
  \brief Release the program buffer: unbind it from the device and mark it as having no type.
*/
void ProgramBuffer::Release()
{
    Destruct(this);
    m_type = TYPE_NA;
}

/**
  \brief Nothing to convert: the program buffer holds an RWSH container.
*/
void ProgramBuffer::Xbox2NativeToUCode()
{
}

/**
  \brief Arena unfix callback: replaces the address of the container with its arena object id and the
  name pointers of the constant table with offsets.
  \param ptr     The program buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
rw::core::arena::SizeAndAlignment *ProgramBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 332
    rwASSERT(ptr);

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(ptr);
    memset(programBuffer->PCGetCachedPart(), 0, sizeof(Rw4ProgramCachedPC));
    offset->iterator->GetArena()->ReplaceObjectWithId(programBuffer->m_physicalPart);
    Xbox2UnfixConstantTable(programBuffer->Xbox2GetConstantTable(), programBuffer->m_numParameters);
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the container and the name pointers back.
  \param ptr       The program buffer.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
void ProgramBuffer::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator *iterator)
{
#line 355
    rwASSERT(ptr);

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(ptr);
    iterator->GetArena()->ReplaceIdWithObject(programBuffer->m_physicalPart);
    Xbox2FixupConstantTable(programBuffer->Xbox2GetConstantTable(), programBuffer->m_numParameters);
}

/**
  \brief Arena fixup callback: puts the address of the container and the name pointers of the constant
  table in place of the ids and offsets, and fills the cached part. No shipped arena holds a program
  buffer (shaders are separate assets), but the path is the same as Initialize's.
  \param ptr       The program buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
unsigned int ProgramBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 377
    rwASSERT(ptr);

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(ptr);
    iterator->GetArena()->ReplaceIdWithObject(programBuffer->m_physicalPart);
    Xbox2FixupConstantTable(programBuffer->Xbox2GetConstantTable(), programBuffer->m_numParameters);
    re_pc::ProgramInit(programBuffer->m_type, programBuffer->PCGetCachedPart(), programBuffer->m_physicalPart,
                       programBuffer->m_physicalPartSize);
    return 1;
}

/**
  \brief Replace the name pointers of a constant table with their offsets from the start of the table.
  \param constantTable  The constant table.
  \param numParameters  The number of constants in it.
*/
void ProgramBuffer::Xbox2UnfixConstantTable(ProgramConstantHandle *constantTable, unsigned int numParameters)
{
    for (unsigned int i = 0; i < numParameters; ++i)
    {
        constantTable[i].m_name -= reinterpret_cast<uintptr_t>(constantTable);
    }
}

/**
  \brief Replace the name offsets of a constant table with pointers.
  \param constantTable  The constant table.
  \param numParameters  The number of constants in it.
*/
void ProgramBuffer::Xbox2FixupConstantTable(ProgramConstantHandle *constantTable, unsigned int numParameters)
{
    for (unsigned int i = 0; i < numParameters; ++i)
    {
        constantTable[i].m_name += reinterpret_cast<uintptr_t>(constantTable);
    }
}

/**
  \brief The size of the constant table: the handles and the names.
  \return  The size in bytes.
*/
unsigned int ProgramBuffer::Xbox2ComputeConstantTableSize() const
{
    const ProgramConstantHandle *constantTable = Xbox2GetConstantTable();
    unsigned int size = m_numParameters * sizeof(ProgramConstantHandle);

    for (unsigned int i = 0; i < m_numParameters; ++i)
    {
        size += static_cast<unsigned int>(strlen(constantTable[i].m_name)) + 1;
    }
    return size;
}

/**
  \brief The parameters to make a copy of the program buffer with: its parts and constant table (no
  creation buffer).
  \param params  Receives the parameters.
*/
void ProgramBuffer::GetParameters(ProgramBuffer::Parameters &params) const
{
    params.m_type = m_type;
    params.m_buffer = NULL;
    params.m_size = 0;
    params.m_parts.pCachedPart = const_cast<void *>(Xbox2GetCachedPartAddress());
    params.m_parts.cachedPartSize = m_cachedPartSize;
    params.m_parts.pPhysicalPart = m_physicalPart;
    params.m_parts.physicalPartSize = m_physicalPartSize;
    params.m_parts.pConstantTable = Xbox2GetConstantTable();
    params.m_parts.numParameters = m_numParameters;
    params.m_parts.constantTableSize = Xbox2ComputeConstantTableSize();
}

/**
  \brief Endian-swaps the program buffer before it is written out; nothing to do (little-endian).
*/
void ProgramBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the program buffer after it is read in; nothing to do (little-endian).
*/
void ProgramBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading program buffers: fixup and destruct.
*/
void ProgramBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMBUFFER);

    typeReg->fixupCB = &ProgramBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&ProgramBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing program buffers: unfix and refix.
*/
void ProgramBuffer::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMBUFFER);

    typeReg->unfixCB = &ProgramBuffer::Unfix;
    typeReg->refixCB = &ProgramBuffer::Refix;
}

/**
  \brief Make a handle for a register range of the shader, asserting that the constant table has a
  variable starting at that register.
  \param dataType       The register set (a ProgramVariableHandle::DataType).
  \param registerIdx    The first register.
  \param registerCount  The number of registers.
  \param stateHandle    Receives the handle.
*/
void ProgramBuffer::GetVariableHandleByRegister(unsigned int dataType, unsigned int registerIdx, unsigned int registerCount, ProgramVariableHandle &stateHandle) const
{
    stateHandle.m_index = static_cast<unsigned char>(registerIdx);
    stateHandle.m_dataType = static_cast<unsigned char>(dataType);
    stateHandle.m_programType = static_cast<unsigned char>(m_type);
    stateHandle.m_numConstants = static_cast<unsigned char>(registerCount);

    const ProgramConstantHandle *constantTable = Xbox2GetConstantTable();
    bool found = false;
    for (unsigned int i = 0; i < m_numParameters; ++i)
    {
        if (constantTable[i].m_index == registerIdx && constantTable[i].m_dataType == dataType)
        {
            found = true;
            break;
        }
    }

    if (!found)
    {
#line 566
        rwASSERTM(0, ("register was not found in the constant table, check datatype or registerIdx"));
    }
}

/**
  \brief Make a handle for a variable of the shader by name.
  \param name         The variable name.
  \param stateHandle  Receives the handle; samplers of a vertex shader get the Xbox vertex sampler index
                      (D3DVERTEXTEXTURESAMPLER0 + n = 16 + n, which the PC device maps to the vertex
                      texture table). Its register count is set to 0 if there is no such variable.
  \return             true if the variable was found.
*/
bool ProgramBuffer::GetVariableHandleByName(const char *name, ProgramVariableHandle &stateHandle) const
{
    const ProgramConstantHandle *constantTable = Xbox2GetConstantTable();

    for (unsigned int i = 0; i < m_numParameters; ++i)
    {
        const ProgramConstantHandle &constantHandle = constantTable[i];
        if (strcmp(constantHandle.m_name, name) == 0)
        {
            stateHandle.m_index = constantHandle.m_index;
            stateHandle.m_dataType = constantHandle.m_dataType;
            stateHandle.m_programType = static_cast<unsigned char>(m_type);
            stateHandle.m_numConstants = constantHandle.m_numConstants;

            if (stateHandle.m_dataType == ProgramVariableHandle::DATATYPE_SAMPLER && stateHandle.m_programType == TYPE_VERTEX)
            {
#line 592
                rwASSERTM(stateHandle.m_index < 4, ("Invalid stage index for vertex texture, %d", stateHandle.m_index));
                stateHandle.m_index += D3DVERTEXTEXTURESAMPLER0;
            }
            return true;
        }
    }

    stateHandle.m_numConstants = 0;
    return false;
}

/**
  \brief The name of a variable of the shader.
  \param index  The index of the variable in the constant table.
  \return       Its name.
*/
const char *ProgramBuffer::GetStateNameByIndex(unsigned int index) const
{
#line 608
    rwASSERT(index < m_numParameters);
    return Xbox2GetConstantTable()[index].m_name;
}

/**
  \brief PC: binding a vertex shader to a vertex descriptor is the VertexProgramState's input binding
  (re_pc::BindVertexInputs, design 5.5); nothing to patch in the program itself.
*/
void ProgramBuffer::Xbox2Bind(VertexDescriptor * /*vertexDescriptor*/, ProgramBuffer * /*pixelShader*/)
{
}

/**
  \brief Arena unfix callback: a variable handle holds no pointers.
*/
rw::core::arena::SizeAndAlignment *ProgramVariableHandle::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: a variable handle holds no pointers.
*/
void ProgramVariableHandle::Refix(void * /*ptr*/, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: a variable handle holds no pointers.
  \return  1.
*/
unsigned int ProgramVariableHandle::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Endian-swaps the handle before it is written out; four bytes, nothing to swap.
*/
void ProgramVariableHandle::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the handle after it is read in; four bytes, nothing to swap.
*/
void ProgramVariableHandle::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callback used when reading variable handles: fixup.
*/
void ProgramVariableHandle::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATEHANDLE)->fixupCB = &ProgramVariableHandle::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing variable handles: unfix and refix.
*/
void ProgramVariableHandle::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATEHANDLE);

    typeReg->unfixCB = &ProgramVariableHandle::Unfix;
    typeReg->refixCB = &ProgramVariableHandle::Refix;
}

} // namespace renderengine
