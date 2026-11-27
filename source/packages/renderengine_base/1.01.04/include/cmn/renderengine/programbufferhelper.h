// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ProgramBufferHelper: program buffer creation parameters built by compiling HLSL source
/// with D3DX (Xbox 360).

#ifndef RENDERENGINE_PROGRAMBUFFERHELPER_H
#define RENDERENGINE_PROGRAMBUFFERHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/programbuffer.h"

#include <d3dx9core.h>

namespace renderengine {

/// Helpers that build ProgramBuffer creation parameters; adds no members to ProgramBuffer.
class ProgramBufferHelper : public ProgramBuffer
{
public:
    /// ProgramBuffer::Parameters that cannot be copied or changed from outside: derived classes fill
    /// them, users only read them through GetParameters.
    class ConstNonCopyParameters : protected ProgramBuffer::Parameters
    {
    protected:
        ConstNonCopyParameters(const ConstNonCopyParameters &);

    public:
        // 0x8340A608
        // The inlined ProgramBuffer::Parameters() is the whole body: no buffer, TYPE_NA, sizes zero.
        ConstNonCopyParameters()
        {
        }

        const ProgramBuffer::Parameters &GetParameters() const;

    protected:
        ConstNonCopyParameters &operator=(const ConstNonCopyParameters &);
    };

    /// Parameters of a program compiled from HLSL source: m_binary is the D3DX buffer holding the
    /// compiled shader that m_buffer points into (released by Free and the destructor).
    class SourceParameters : public ProgramBufferHelper::ConstNonCopyParameters
    {
        ID3DXBuffer *m_binary;

    public:
        SourceParameters();

        ~SourceParameters();

        void CompileFromString(const char *source, const char *entryPoint, ProgramBuffer::Type programType);

        void Free();
    };

    /// SourceParameters compiled on construction from a source string.
    class FromSourceStringParameters : public ProgramBufferHelper::SourceParameters
    {
    public:
        FromSourceStringParameters(const char *source, const char *entryPoint, ProgramBuffer::Type programType);
    };

};

} // namespace renderengine

#endif // RENDERENGINE_PROGRAMBUFFERHELPER_H
