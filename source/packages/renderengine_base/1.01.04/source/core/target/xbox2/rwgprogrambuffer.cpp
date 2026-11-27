// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ProgramBuffer on Xbox 360: a vertex or pixel shader made from shader microcode (or from
/// shader parts made earlier), laid out as the ProgramBuffer header, the D3D shader object (cached part)
/// and the constant table, with the microcode (physical part) in physical memory; its arena callbacks,
/// the constant table lookups and the binding of a vertex shader to a vertex declaration. Also the arena
/// callbacks of renderengine::ProgramVariableHandle.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/device.h"
#include "renderengine/programbuffer.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"

#include <xtl.h>
#include <d3d9.h>
#include <d3dx9shader.h>
#include <string.h>
#include <xgraphics.h>

namespace renderengine {

/**
  \brief Build the constant table of a shader from the D3DX constant table in its microcode: one
  ProgramConstantHandle per constant (first register, register set, register count), followed by the
  names.
  \param byteCode       The shader microcode.
  \param constantTable  Where to build the table, or NULL to only measure it.
  \param outSize        Receives the size of the table in bytes (handles and names), or NULL.
  \return               The number of constants.
*/
// 0x833FAB70
unsigned int ProgramBuffer::Xbox2CreateConstantTable(const void *byteCode, ProgramConstantHandle *constantTable, unsigned int *outSize)
{
    unsigned int size = 0;
    unsigned int numConstants = 0;
    const D3DXSHADER_CONSTANTTABLE *d3dxConstantTable = NULL;
    DWORD d3dxConstantTableSize = 0;

    if (XGMicrocodeGetConstantTable(byteCode, &d3dxConstantTable, &d3dxConstantTableSize) >= 0 &&
        d3dxConstantTable != NULL && d3dxConstantTable->Constants != 0)
    {
        numConstants = d3dxConstantTable->Constants;
        size = numConstants * sizeof(ProgramConstantHandle);

        // The offsets in the D3DX table (constant infos, names) are from its start.
        const D3DXSHADER_CONSTANTINFO *constantInfo = reinterpret_cast<const D3DXSHADER_CONSTANTINFO *>(
            reinterpret_cast<const char *>(d3dxConstantTable) + d3dxConstantTable->ConstantInfo);

        // The names follow the handles, each right after the previous one.
        char *names = reinterpret_cast<char *>(constantTable) + size;

        for (unsigned int i = 0; i < numConstants; ++i)
        {
            const char *name = reinterpret_cast<const char *>(d3dxConstantTable) + constantInfo[i].Name;
            const unsigned int nameLength = strlen(name);

            if (constantTable != NULL)
            {
                const unsigned char registerSet = static_cast<unsigned char>(constantInfo[i].RegisterSet);
                const unsigned char registerCount = static_cast<unsigned char>(constantInfo[i].RegisterCount);
                const unsigned char registerIndex = static_cast<unsigned char>(constantInfo[i].RegisterIndex);

                constantTable[i].m_index = registerIndex;
                constantTable[i].m_dataType = registerSet;
                constantTable[i].m_numConstants = registerCount;
                constantTable[i].m_name = names;
                memcpy(names, name, nameLength + 1);
            }

            size += nameLength + 1;
            names = reinterpret_cast<char *>(constantTable) + size;
        }
    }

    if (outSize != NULL)
    {
        *outSize = size;
    }

    return numConstants;
}

/**
  \brief Describe the memory a program buffer needs: the header, the shader object and the constant
  table in main memory, the microcode in physical memory.
  \param params  The creation parameters (the shader microcode, or the shader parts and constant table).
  \return        The resource descriptor to allocate the program buffer's resource with.
*/
// 0x834052A0
rw::ResourceDescriptor ProgramBuffer::GetResourceDescriptor(const ProgramBuffer::Parameters &params)
{
#line 137
    rwASSERTM((params.m_type == TYPE_VERTEX) || (params.m_type == TYPE_PIXEL), ("Invalid ProgramType."));

    unsigned int constantTableSize = 0;
    XGMICROCODESHADERPARTS parts;

    if (params.m_buffer != NULL)
    {
        XGGetMicrocodeShaderParts(params.m_buffer, &parts);
        Xbox2CreateConstantTable(params.m_buffer, NULL, &constantTableSize);
    }
    else
    {
        // The first members of the shader parts are an XGMICROCODESHADERPARTS.
        parts = *reinterpret_cast<const XGMICROCODESHADERPARTS *>(&params.m_parts);
        constantTableSize = params.m_parts.constantTableSize;
    }

    rw::ResourceDescriptor resourceDescriptor(sizeof(ProgramBuffer) + parts.cbCachedPartSize + constantTableSize, 16);
    resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() =
        rw::Xbox2PhysicalResourceDescriptor(parts.cbPhysicalPartSize, D3DSHADER_ALIGNMENT);
    return resourceDescriptor;
}

/**
  \brief Make a program buffer in its resource: copy the microcode to physical memory, set up the D3D
  shader object and register it with the microcode, and copy or build the constant table.
  \param resource  The memory of the program buffer (see GetResourceDescriptor).
  \param params    The creation parameters: the shader microcode, or the shader parts and constant table
                   of a program buffer (GetParameters).
  \return          The program buffer (in the resource's main memory).
*/
// 0x834014F8
ProgramBuffer *ProgramBuffer::Initialize(const rw::Resource &resource, const ProgramBuffer::Parameters &params)
{
#line 171
    rwASSERTM((params.m_type == TYPE_VERTEX) || (params.m_type == TYPE_PIXEL), ("Invalid ProgramType."));

    XGMICROCODESHADERPARTS parts;

    if (params.m_buffer != NULL)
    {
        XGGetMicrocodeShaderParts(params.m_buffer, &parts);
    }
    else
    {
        parts = *reinterpret_cast<const XGMICROCODESHADERPARTS *>(&params.m_parts);
    }

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(resource.GetMemoryResource());
#line 185
    rwASSERT(programBuffer);

    void *physicalAddress = resource.Xbox2GetPhysicalResource();
#line 188
    rwASSERT(physicalAddress);

    memset(programBuffer, 0, sizeof(ProgramBuffer));
    programBuffer->m_type = params.m_type;
    programBuffer->m_cachedPartSize = parts.cbCachedPartSize;
    programBuffer->m_physicalPartSize = parts.cbPhysicalPartSize;
    programBuffer->m_physicalPart = physicalAddress;
    programBuffer->m_isEndianSwapped = 0;
    memcpy(physicalAddress, parts.pPhysicalPart, parts.cbPhysicalPartSize);

    // The D3D shader object follows the header: made from the microcode, or copied from the parts.
    if (params.m_type == TYPE_VERTEX)
    {
        D3DVertexShader *vertexShader = reinterpret_cast<D3DVertexShader *>(programBuffer + 1);

        if (params.m_buffer != NULL)
        {
            XGSetVertexShaderHeader(vertexShader, parts.cbCachedPartSize, &parts);
        }
        else
        {
            XMemCpy(vertexShader, parts.pCachedPart, parts.cbCachedPartSize);
        }

        XGRegisterVertexShader(vertexShader, physicalAddress);
    }
    else
    {
        D3DPixelShader *pixelShader = reinterpret_cast<D3DPixelShader *>(programBuffer + 1);

        if (params.m_buffer != NULL)
        {
            XGSetPixelShaderHeader(pixelShader, parts.cbCachedPartSize, &parts);
        }
        else
        {
            XMemCpy(pixelShader, parts.pCachedPart, parts.cbCachedPartSize);
        }

        XGRegisterPixelShader(pixelShader, physicalAddress);
    }

    if (params.m_parts.constantTableSize != 0)
    {
        memcpy(programBuffer->Xbox2GetConstantTable(), params.m_parts.pConstantTable, params.m_parts.constantTableSize);
        programBuffer->m_numParameters = static_cast<unsigned short>(params.m_parts.numParameters);
    }
    else
    {
#line 261
        rwASSERT(params.m_buffer);

        unsigned int constantTableSize;

        XGGetMicrocodeShaderParts(params.m_buffer, &parts);
        programBuffer->m_numParameters = static_cast<unsigned short>(
            Xbox2CreateConstantTable(params.m_buffer, programBuffer->Xbox2GetConstantTable(), &constantTableSize));
    }

    return programBuffer;
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the shader from the device.
  \param programBuffer  The program buffer.
*/
// 0x834017C0
void ProgramBuffer::Destruct(ProgramBuffer *programBuffer)
{
    Device::UnSetResource(programBuffer);
}

/**
  \brief Release the program buffer: unbind it from the device and mark it as having no type.
*/
// 0x834017C8
void ProgramBuffer::Release()
{
    Destruct(this);
    m_type = TYPE_NA;
}

/**
  \brief Convert the shader to microcode; nothing to do, the program buffer always holds microcode.
*/
// 0x833FAC80
void ProgramBuffer::Xbox2NativeToUCode()
{
}

/**
  \brief Arena unfix callback: replaces the address of the microcode with its arena object id and the
  name pointers of the constant table with offsets.
  \param ptr     The program buffer.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834053D0
rw::core::arena::SizeAndAlignment *ProgramBuffer::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 332
    rwASSERT(ptr);

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(ptr);

    offset->iterator->GetArena()->ReplaceObjectWithId(programBuffer->m_physicalPart);
    Xbox2UnfixConstantTable(programBuffer->Xbox2GetConstantTable(), programBuffer->m_numParameters);
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the microcode and the name pointers of the constant
  table back.
  \param ptr       The program buffer.
  \param offset    Unused.
  \param iterator  The arena iterator.
*/
// 0x83401800
void ProgramBuffer::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator *iterator)
{
#line 355
    rwASSERT(ptr);

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(ptr);

    iterator->GetArena()->ReplaceIdWithObject(programBuffer->m_physicalPart);
    Xbox2FixupConstantTable(programBuffer->Xbox2GetConstantTable(), programBuffer->m_numParameters);
}

/**
  \brief Arena fixup callback: puts the address of the microcode and the name pointers of the constant
  table in place of the ids and offsets, and registers the shader with its microcode.
  \param ptr       The program buffer.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x834018C0
unsigned int ProgramBuffer::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 377
    rwASSERT(ptr);

    ProgramBuffer *programBuffer = static_cast<ProgramBuffer *>(ptr);

    iterator->GetArena()->ReplaceIdWithObject(programBuffer->m_physicalPart);
    Xbox2FixupConstantTable(programBuffer->Xbox2GetConstantTable(), programBuffer->m_numParameters);

    if (programBuffer->m_type == TYPE_VERTEX)
    {
        XGRegisterVertexShader(reinterpret_cast<D3DVertexShader *>(programBuffer + 1), programBuffer->m_physicalPart);
    }
    else
    {
#line 397
        rwASSERT(programBuffer->m_type == TYPE_PIXEL);
        XGRegisterPixelShader(reinterpret_cast<D3DPixelShader *>(programBuffer + 1), programBuffer->m_physicalPart);
    }

    return 1;
}

/**
  \brief Replace the name pointers of a constant table with their offsets from the start of the table.
  \param constantTable  The constant table.
  \param numParameters  The number of constants in it.
*/
// 0x833FAC88
void ProgramBuffer::Xbox2UnfixConstantTable(ProgramConstantHandle *constantTable, unsigned int numParameters)
{
    for (unsigned int i = 0; i < numParameters; ++i)
    {
        constantTable[i].m_name -= reinterpret_cast<unsigned int>(constantTable);
    }
}

/**
  \brief Replace the name offsets of a constant table with pointers.
  \param constantTable  The constant table.
  \param numParameters  The number of constants in it.
*/
// 0x833FACB8
void ProgramBuffer::Xbox2FixupConstantTable(ProgramConstantHandle *constantTable, unsigned int numParameters)
{
    for (unsigned int i = 0; i < numParameters; ++i)
    {
        constantTable[i].m_name += reinterpret_cast<unsigned int>(constantTable);
    }
}

/**
  \brief The size of the constant table: the handles and the names.
  \return  The size in bytes.
*/
// 0x833FACE8
unsigned int ProgramBuffer::Xbox2ComputeConstantTableSize() const
{
    const ProgramConstantHandle *constantTable = Xbox2GetConstantTable();
    unsigned int size = m_numParameters * sizeof(ProgramConstantHandle);

    for (unsigned int i = 0; i < m_numParameters; ++i)
    {
        size += strlen(constantTable[i].m_name) + 1;
    }

    return size;
}

/**
  \brief The parameters to make a copy of the program buffer with: its shader parts and constant table
  (no microcode buffer).
  \param params  Receives the parameters.
*/
// 0x833FAD48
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
  \brief Endian-swaps the program buffer before it is written out; nothing to do on Xbox 360.
*/
// 0x833FADB8
void ProgramBuffer::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the program buffer after it is read in; nothing to do on Xbox 360.
*/
// 0x833FADC0
void ProgramBuffer::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading program buffers: fixup and destruct.
*/
// 0x834019E0
void ProgramBuffer::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMBUFFER);

    typeReg->fixupCB = &ProgramBuffer::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&ProgramBuffer::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing program buffers: unfix and refix.
*/
// 0x83405498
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
// 0x833FADC8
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
  \param stateHandle  Receives the handle; samplers of a vertex shader get the D3D vertex sampler index.
                      Its register count is set to 0 if there is no such variable.
  \return             true if the variable was found.
*/
// 0x833FAEA0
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

            // Vertex shader samplers (vertex texture fetch) are D3D samplers D3DVERTEXTEXTURESAMPLER0..3.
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
// 0x833FAFF0
const char *ProgramBuffer::GetStateNameByIndex(unsigned int index) const
{
#line 608
    rwASSERT(index < m_numParameters);
    return Xbox2GetConstantTable()[index].m_name;
}

/**
  \brief Bind the vertex shader to a vertex declaration (and the pixel shader it is used with).
  \param vertexDescriptor  The vertex descriptor: the vertex declaration and the stream strides.
  \param pixelShader       The pixel shader, or NULL.
*/
// 0x833FB080
void ProgramBuffer::Xbox2Bind(VertexDescriptor *vertexDescriptor, ProgramBuffer *pixelShader)
{
#line 620
    rwASSERT(vertexDescriptor != 0);

    // The stride of the stream of each element; the entries from the number of elements on are 0.
    DWORD streamStrides[Device::MaxNumVertexBuffers];
    const unsigned int numElements = vertexDescriptor->GetNumElements();
    const unsigned char *strides = vertexDescriptor->Xbox2GetStrides();
    unsigned int i;

    for (i = 0; i < numElements; ++i)
    {
        streamStrides[vertexDescriptor->GetElements()[i].stream] = strides[i];
    }

    for (; i < Device::MaxNumVertexBuffers; ++i)
    {
        streamStrides[i] = 0;
    }

    GetD3DVertexShader()->Bind(0, vertexDescriptor->GetD3DVertexDeclaration(), streamStrides,
                               pixelShader != NULL ? pixelShader->GetD3DPixelShader() : NULL);
}

/**
  \brief Arena unfix callback: a handle holds no pointers, so there is nothing to unfix.
  \param ptr     The handle.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83401A20
rw::core::arena::SizeAndAlignment *ProgramVariableHandle::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 656
    rwASSERT(ptr);
    return offset;
}

/**
  \brief Arena refix callback: a handle holds no pointers, so there is nothing to refix.
  \param ptr  The handle.
*/
// 0x83401A90
void ProgramVariableHandle::Refix(void *ptr, void * /*offset*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 669
    rwASSERT(ptr);
}

/**
  \brief Arena fixup callback: a handle holds no pointers, so there is nothing to fix up.
  \param ptr  The handle.
  \return     1.
*/
// 0x83401AF0
unsigned int ProgramVariableHandle::Fixup(void *ptr, rw::core::arena::ArenaIterator * /*iterator*/)
{
#line 683
    rwASSERT(ptr);
    return 1;
}

/**
  \brief Endian-swaps the handle before it is written out; nothing to do on Xbox 360.
*/
// 0x833FB230
void ProgramVariableHandle::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the handle after it is read in; nothing to do on Xbox 360.
*/
// 0x833FB238
void ProgramVariableHandle::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading handles: fixup only (a handle owns nothing to
  destruct).
*/
// 0x83401B58
void ProgramVariableHandle::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATEHANDLE);

    typeReg->destructCB = NULL;
    typeReg->fixupCB = &ProgramVariableHandle::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing handles: unfix and refix.
*/
// 0x83401B98
void ProgramVariableHandle::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_PROGRAMSTATEHANDLE);

    typeReg->unfixCB = &ProgramVariableHandle::Unfix;
    typeReg->refixCB = &ProgramVariableHandle::Refix;
}

} // namespace renderengine
