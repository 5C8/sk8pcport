// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ProgramBufferHelper::SourceParameters (Xbox 360): ProgramBuffer creation parameters
/// made by compiling HLSL source with D3DXCompileShader (vs_3_0 or ps_3_0).
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/programbufferhelper.h"

#include <d3dx9core.h>
#include <d3dx9shader.h>
#include <xtl.h>

namespace renderengine {
namespace {

/**
  \brief Whether a program type can be compiled here.
  \param type  The program type.
  \return      True for TYPE_VERTEX and TYPE_PIXEL.
*/
// 0x8340A630
bool IsLegalProgramType(ProgramBuffer::Type type)
{
    return type == ProgramBuffer::TYPE_VERTEX || type == ProgramBuffer::TYPE_PIXEL;
}

} // namespace

/**
  \brief No program and no compiled buffer.
*/
// 0x8340A650
ProgramBufferHelper::SourceParameters::SourceParameters()
: m_binary(NULL)
{
}

/**
  \brief Releases the compiled buffer.
*/
// 0x8340AD08
ProgramBufferHelper::SourceParameters::~SourceParameters()
{
    Free();
}

/**
  \brief Releases the compiled buffer and resets the parameters to no program.
*/
// 0x8340A680
void ProgramBufferHelper::SourceParameters::Free()
{
    if (m_binary != NULL)
    {
        m_binary->Release();
        m_binary = NULL;
    }

    m_buffer = NULL;
    m_size = 0;
    m_type = TYPE_NA;
}

/**
  \brief Compiles HLSL source into the parameters (the previous program is freed first). The source is
         compiled with rwgDEVICE_XBOX2 defined and row-major matrix packing.
  \param source       The HLSL source, NUL-terminated.
  \param entryPoint   The entry function; NULL for "main".
  \param programType  TYPE_VERTEX (compiled as vs_3_0) or TYPE_PIXEL (ps_3_0).
*/
// 0x8340A6E8
void ProgramBufferHelper::SourceParameters::CompileFromString(const char *source, const char *entryPoint, ProgramBuffer::Type programType)
{
#line 81
    rwASSERT(IsLegalProgramType(programType));
    Free();

    D3DXMACRO macros[] =
    {
        { "rwgDEVICE_XBOX2", "" },
        { NULL, NULL }
    };

    if (entryPoint == NULL)
    {
        entryPoint = "main";
    }

    HRESULT hr;

    if (programType == TYPE_VERTEX)
    {
        hr = D3DXCompileShader(source, strlen(source), macros, NULL, entryPoint, "vs_3_0",
                               D3DXSHADER_PACKMATRIX_ROWMAJOR, &m_binary, NULL, NULL);
    }
    else
    {
        hr = D3DXCompileShader(source, strlen(source), macros, NULL, entryPoint, "ps_3_0",
                               D3DXSHADER_PACKMATRIX_ROWMAJOR, &m_binary, NULL, NULL);
    }

#line 115
    rwASSERT(D3D_OK == hr);
    rwASSERT(NULL != m_binary);

    m_buffer = m_binary->GetBufferPointer();
    m_size = m_binary->GetBufferSize();
    m_type = programType;
}

} // namespace renderengine
