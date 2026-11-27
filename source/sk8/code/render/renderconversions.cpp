// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render: reading and writing one vertex element of any VFormat as a Vector4.

#include "renderconversions.h"

#include <math.h>
#include <string.h>

namespace Sk8 {
namespace Render {

/**
  \brief Reads one vertex element as a Vector4. Components the format lacks are 0 (FLOAT3, 11_11_10:
         w; SHORT2: z and w); SHORT4N's w is its raw unsigned low half word, not normalized.
         VF_UNKNOWN leaves vOut unchanged.
  \param vFormat  Format of the element.
  \param pVB      The element in the vertex buffer.
  \param vOut     Receives the element.
*/
// 0x82F05930
void GetUncompressedVector(VFormat vFormat, char *pVB, rw::math::vpu::Vector4 &vOut)
{
    switch (vFormat)
    {
    case VF_FLOAT16_4:
    {
        const unsigned short *halves = reinterpret_cast<const unsigned short *>(pVB);
        vOut.X() = Float16to32(halves[0]);
        vOut.Y() = Float16to32(halves[1]);
        vOut.Z() = Float16to32(halves[2]);
        vOut.W() = Float16to32(halves[3]);
        break;
    }

    case VF_11_11_10:
    {
        float x;
        float y;
        float z;
        UnpackHenDN3(*reinterpret_cast<const unsigned int *>(pVB), x, y, z);
        vOut.X() = x;
        vOut.Y() = y;
        vOut.Z() = z;
        vOut.W() = 0.0f;
        break;
    }

    case VF_FLOAT3:
    {
        float values[3];
        memcpy(values, pVB, sizeof(values));
        vOut.X() = values[0];
        vOut.Y() = values[1];
        vOut.Z() = values[2];
        vOut.W() = 0.0f;
        break;
    }

    case VF_FLOAT4:
    {
        float values[4];
        memcpy(values, pVB, sizeof(values));
        vOut.X() = values[0];
        vOut.Y() = values[1];
        vOut.Z() = values[2];
        vOut.W() = values[3];
        break;
    }

    case VF_SHORT2:
    {
        short values[2];
        memcpy(values, pVB, sizeof(values));
        vOut.X() = (float)values[0];
        vOut.Y() = (float)values[1];
        vOut.Z() = 0.0f;
        vOut.W() = 0.0f;
        break;
    }

    case VF_UBYTE4:
    {
        const unsigned char *bytes = reinterpret_cast<const unsigned char *>(pVB);
        vOut.X() = (float)bytes[0];
        vOut.Y() = (float)bytes[1];
        vOut.Z() = (float)bytes[2];
        vOut.W() = (float)bytes[3];
        break;
    }

    case VF_SHORT4N:
    {
        float x;
        float y;
        float z;
        float w;
        UnpackShort4N(reinterpret_cast<const unsigned __int64 *>(pVB), x, y, z, w);
        vOut.X() = x;
        vOut.Y() = y;
        vOut.Z() = z;
        // w is not the normalized value UnpackShort4N gives, but the low half word as it is.
#if defined(EA_PLATFORM_XENON)
        vOut.W() = (float)(unsigned short)*reinterpret_cast<const unsigned __int64 *>(pVB);
#else
        // PC: element 3 is the fourth little-endian short.
        vOut.W() = (float)reinterpret_cast<const unsigned short *>(pVB)[3];
#endif
        break;
    }

    default:
        break;
    }
}

/**
  \brief Writes a Vector4 as one vertex element (the components the format has; SHORT4N's w is stored
         truncated, unscaled). VF_SHORT2, VF_UBYTE4 and VF_UNKNOWN write nothing.
  \param vFormat  Format of the element.
  \param pVB      The element in the vertex buffer.
  \param vIn      The value.
*/
// 0x82F06300
void SetUncompressedVector(VFormat vFormat, char *pVB, rw::math::vpu::Vector4 &vIn)
{
    switch (vFormat)
    {
    case VF_FLOAT16_4:
    {
        unsigned short *halves = reinterpret_cast<unsigned short *>(pVB);
        halves[0] = Float32to16(vIn.X());
        halves[1] = Float32to16(vIn.Y());
        halves[2] = Float32to16(vIn.Z());
        halves[3] = Float32to16(vIn.W());
        break;
    }

    case VF_11_11_10:
        PackHenDN3(reinterpret_cast<unsigned int *>(pVB), vIn.X(), vIn.Y(), vIn.Z());
        break;

    case VF_FLOAT3:
    {
        const float values[3] = { vIn.X(), vIn.Y(), vIn.Z() };
        memcpy(pVB, values, sizeof(values));
        break;
    }

    case VF_FLOAT4:
    {
        const float values[4] = { vIn.X(), vIn.Y(), vIn.Z(), vIn.W() };
        memcpy(pVB, values, sizeof(values));
        break;
    }

    case VF_SHORT4N:
        PackShort4N(reinterpret_cast<unsigned __int64 *>(pVB), vIn.X(), vIn.Y(), vIn.Z(), vIn.W());
        break;

    default:
        break;
    }
}

} // namespace Render
} // namespace Sk8
