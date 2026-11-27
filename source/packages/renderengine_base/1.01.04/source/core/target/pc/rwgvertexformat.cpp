// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PC target (twin of target/xbox2/rwgvertexformat.cpp, unchanged code).
/// The number of components and the size in bytes of each renderengine::VertexFormat (the Xbox 360
/// D3DDECLTYPE vertex element formats).
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/device.h"

namespace renderengine {

/**
  \brief The number of components of a vertex element format; packed formats (colours, 10:10:10
  and 11:11:10 formats, four bytes) count as one.
  \param vertexFormat  The vertex element format.
  \return              The number of components, or 0 (after an assert) for an unknown format.
*/
// 0x833FD220
unsigned int VertexFormatGetNumComponents(VertexFormat vertexFormat)
{
    unsigned int numComponents;

    // One case per format, as the original wrote them (grouping the cases changes the compiled
    // decision tree).
    switch (vertexFormat)
    {
    case VERTEXFORMAT_FLOAT1:
        numComponents = 1;
        break;

    case VERTEXFORMAT_FLOAT2:
        numComponents = 2;
        break;

    case VERTEXFORMAT_FLOAT3:
        numComponents = 3;
        break;

    case VERTEXFORMAT_FLOAT4:
        numComponents = 4;
        break;

    case VERTEXFORMAT_INT1:
        numComponents = 1;
        break;

    case VERTEXFORMAT_INT2:
        numComponents = 2;
        break;

    case VERTEXFORMAT_INT4:
        numComponents = 4;
        break;

    case VERTEXFORMAT_UINT1:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UINT2:
        numComponents = 2;
        break;

    case VERTEXFORMAT_UINT4:
        numComponents = 4;
        break;

    case VERTEXFORMAT_INT1N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_INT2N:
        numComponents = 2;
        break;

    case VERTEXFORMAT_INT4N:
        numComponents = 4;
        break;

    case VERTEXFORMAT_UINT1N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UINT2N:
        numComponents = 2;
        break;

    case VERTEXFORMAT_UINT4N:
        numComponents = 4;
        break;

    case VERTEXFORMAT_D3DCOLOR:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UBYTE4:
        numComponents = 1;
        break;

    case VERTEXFORMAT_BYTE4:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UBYTE4N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_BYTE4N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_COLOR:
        numComponents = 1;
        break;

    case VERTEXFORMAT_SHORT2:
        numComponents = 2;
        break;

    case VERTEXFORMAT_SHORT4:
        numComponents = 4;
        break;

    case VERTEXFORMAT_USHORT2:
        numComponents = 2;
        break;

    case VERTEXFORMAT_USHORT4:
        numComponents = 4;
        break;

    case VERTEXFORMAT_SHORT2N:
        numComponents = 2;
        break;

    case VERTEXFORMAT_SHORT4N:
        numComponents = 4;
        break;

    case VERTEXFORMAT_USHORT2N:
        numComponents = 2;
        break;

    case VERTEXFORMAT_USHORT4N:
        numComponents = 4;
        break;

    case VERTEXFORMAT_UDEC3:
        numComponents = 1;
        break;

    case VERTEXFORMAT_DEC3:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UDEC3N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_DEC3N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UDEC4:
        numComponents = 1;
        break;

    case VERTEXFORMAT_DEC4:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UDEC4N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_DEC4N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UHEND3:
        numComponents = 1;
        break;

    case VERTEXFORMAT_HEND3:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UHEND3N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_HEND3N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UDHEN3:
        numComponents = 1;
        break;

    case VERTEXFORMAT_DHEN3:
        numComponents = 1;
        break;

    case VERTEXFORMAT_UDHEN3N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_DHEN3N:
        numComponents = 1;
        break;

    case VERTEXFORMAT_FLOAT16_2:
        numComponents = 2;
        break;

    case VERTEXFORMAT_FLOAT16_4:
        numComponents = 4;
        break;

    default:
#line 223
        rwASSERTM(0, ("Unknown element format!"));
        numComponents = 0;
        break;
    }

    return numComponents;
}

/**
  \brief The size in bytes of a vertex element format.
  \param vertexFormat  The vertex element format.
  \return              The size in bytes (4, 8, 12 or 16), or 0 (after an assert) for an unknown
                       format.
*/
// 0x833FD918
unsigned int VertexFormatGetStride(VertexFormat vertexFormat)
{
    unsigned int stride;

    switch (vertexFormat)
    {
    case VERTEXFORMAT_FLOAT1:
        stride = 4;
        break;

    case VERTEXFORMAT_FLOAT2:
        stride = 8;
        break;

    case VERTEXFORMAT_FLOAT3:
        stride = 12;
        break;

    case VERTEXFORMAT_FLOAT4:
        stride = 16;
        break;

    case VERTEXFORMAT_INT1:
        stride = 4;
        break;

    case VERTEXFORMAT_INT2:
        stride = 8;
        break;

    case VERTEXFORMAT_INT4:
        stride = 16;
        break;

    case VERTEXFORMAT_UINT1:
        stride = 4;
        break;

    case VERTEXFORMAT_UINT2:
        stride = 8;
        break;

    case VERTEXFORMAT_UINT4:
        stride = 16;
        break;

    case VERTEXFORMAT_INT1N:
        stride = 4;
        break;

    case VERTEXFORMAT_INT2N:
        stride = 8;
        break;

    case VERTEXFORMAT_INT4N:
        stride = 16;
        break;

    case VERTEXFORMAT_UINT1N:
        stride = 4;
        break;

    case VERTEXFORMAT_UINT2N:
        stride = 8;
        break;

    case VERTEXFORMAT_UINT4N:
        stride = 16;
        break;

    case VERTEXFORMAT_D3DCOLOR:
        stride = 4;
        break;

    case VERTEXFORMAT_UBYTE4:
        stride = 4;
        break;

    case VERTEXFORMAT_BYTE4:
        stride = 4;
        break;

    case VERTEXFORMAT_UBYTE4N:
        stride = 4;
        break;

    case VERTEXFORMAT_BYTE4N:
        stride = 4;
        break;

    case VERTEXFORMAT_COLOR:
        stride = 4;
        break;

    case VERTEXFORMAT_SHORT2:
        stride = 4;
        break;

    case VERTEXFORMAT_SHORT4:
        stride = 8;
        break;

    case VERTEXFORMAT_USHORT2:
        stride = 4;
        break;

    case VERTEXFORMAT_USHORT4:
        stride = 8;
        break;

    case VERTEXFORMAT_SHORT2N:
        stride = 4;
        break;

    case VERTEXFORMAT_SHORT4N:
        stride = 8;
        break;

    case VERTEXFORMAT_USHORT2N:
        stride = 4;
        break;

    case VERTEXFORMAT_USHORT4N:
        stride = 8;
        break;

    case VERTEXFORMAT_UDEC3:
        stride = 4;
        break;

    case VERTEXFORMAT_DEC3:
        stride = 4;
        break;

    case VERTEXFORMAT_UDEC3N:
        stride = 4;
        break;

    case VERTEXFORMAT_DEC3N:
        stride = 4;
        break;

    case VERTEXFORMAT_UDEC4:
        stride = 4;
        break;

    case VERTEXFORMAT_DEC4:
        stride = 4;
        break;

    case VERTEXFORMAT_UDEC4N:
        stride = 4;
        break;

    case VERTEXFORMAT_DEC4N:
        stride = 4;
        break;

    case VERTEXFORMAT_UHEND3:
        stride = 4;
        break;

    case VERTEXFORMAT_HEND3:
        stride = 4;
        break;

    case VERTEXFORMAT_UHEND3N:
        stride = 4;
        break;

    case VERTEXFORMAT_HEND3N:
        stride = 4;
        break;

    case VERTEXFORMAT_UDHEN3:
        stride = 4;
        break;

    case VERTEXFORMAT_DHEN3:
        stride = 4;
        break;

    case VERTEXFORMAT_UDHEN3N:
        stride = 4;
        break;

    case VERTEXFORMAT_DHEN3N:
        stride = 4;
        break;

    case VERTEXFORMAT_FLOAT16_2:
        stride = 4;
        break;

    case VERTEXFORMAT_FLOAT16_4:
        stride = 8;
        break;

    default:
#line 432
        rwASSERTM(false, ("Unknown element format! (%x)", vertexFormat));
        stride = 0;
        break;
    }

    return stride;
}

} // namespace renderengine
