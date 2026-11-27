// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ProgramBufferHelper::SourceParameters, PC target (twin of
/// target/xbox2/native/rwgprogrambufferhelper.cpp). The Xbox compiles HLSL at run time with
/// D3DXCompileShader; the PC build has no shader compiler at run time (docs/design_render_pc.md 1.3 / 6.3:
/// RWSH containers are built offline by port/shaders). No shipping path uses it: CompileFromString
/// leaves the parameters empty and logs (an optional dev path through dxc can come later).

#include "renderengine/programbufferhelper.h"

#include "sk8pc/stub.h"

#include <d3dx9core.h>
#include <xtl.h>

namespace renderengine {

/**
  \brief No program and no compiled buffer.
*/
ProgramBufferHelper::SourceParameters::SourceParameters()
: m_binary(NULL)
{
}

/**
  \brief Nothing compiled to release.
*/
ProgramBufferHelper::SourceParameters::~SourceParameters()
{
    Free();
}

/**
  \brief Resets the parameters to no program.
*/
void ProgramBufferHelper::SourceParameters::Free()
{
    m_binary = NULL;
    m_buffer = NULL;
    m_size = 0;
    m_type = TYPE_NA;
}

/**
  \brief PC: no run-time shader compiler. The parameters stay empty (TYPE_NA, no buffer).
  \param source       The HLSL source (unused).
  \param entryPoint   The entry function (unused).
  \param programType  TYPE_VERTEX or TYPE_PIXEL (unused).
*/
void ProgramBufferHelper::SourceParameters::CompileFromString(const char * /*source*/, const char * /*entryPoint*/,
                                                              ProgramBuffer::Type /*programType*/)
{
    Free();
    SK8_STUB_MSG("ProgramBufferHelper::CompileFromString: no run-time HLSL compiler on PC (shaders are prebuilt RWSH)");
}

/**
  \brief Compiles on construction (PC: see CompileFromString).
*/
ProgramBufferHelper::FromSourceStringParameters::FromSourceStringParameters(const char *source, const char *entryPoint,
                                                                            ProgramBuffer::Type programType)
{
    CompileFromString(source, entryPoint, programType);
}

} // namespace renderengine
