// (c) Electronic Arts. All Rights Reserved.
/// \file renderconversions.h
/// Packing and unpacking of compressed vertex elements: HEND3N normals, SHORT4N vectors and
/// 16-bit floats, and reading/writing a vertex element of any vertex format as a Vector4.

#ifndef RENDER_RENDERCONVERSIONS_H
#define RENDER_RENDERCONVERSIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RenderView.h"

#include <math.h>

#if !defined(EA_PLATFORM_XENON)
#include "render/dec3n_pc.h"
#endif

namespace Sk8 {
namespace Render {

void GetUncompressedVector(VFormat vFormat, char *pVB, rw::math::vpu::Vector4 &vOut);

void SetUncompressedVector(VFormat vFormat, char *pVB, rw::math::vpu::Vector4 &vIn);

/**
  \brief Packs a normalized vector into the HEND3N format: signed 11-bit x and y in bits 0-10 and
         11-21, signed 10-bit z in bits 22-31.
  \param puiV  The packed word to write.
  \param fX    The x component, in [-1, 1].
  \param fY    The y component, in [-1, 1].
  \param fZ    The z component, in [-1, 1].
*/
// 0x82EE20A8
inline void PackHenDN3(unsigned int *puiV, float fX, float fY, float fZ)
{
#if defined(EA_PLATFORM_XENON)
    const int x = (int)(fX * 1023.0f);
    const int y = (int)(fY * 1023.0f);
    const int z = (int)(fZ * 511.0f);
    *puiV = ((((z << 11) | (y & 0x7FF)) << 11) | (x & 0x7FF));
#else
    // PC: packed normals are DEC3N (render/dec3n_pc.h).
    *puiV = PackDec3N(fX, fY, fZ);
#endif
}

/**
  \brief Unpacks an HEND3N word (see PackHenDN3) into its three normalized components.
  \param uiV  The packed word.
  \param fX   Receives the x component.
  \param fY   Receives the y component.
  \param fZ   Receives the z component.
*/
// 0x82EE2120
inline void UnpackHenDN3(const unsigned int uiV, float &fX, float &fY, float &fZ)
{
#if !defined(EA_PLATFORM_XENON)
    // PC: packed normals are DEC3N (render/dec3n_pc.h).
    UnpackDec3N(uiV, fX, fY, fZ);
#else
    // The bits that sign-extend an 11-bit (x, y) or 10-bit (z) field, indexed by its sign bit.
    static const unsigned int SignExtendXY[] = {0x00000000, 0xFFFFF800};
    static const unsigned int SignExtendZ[] = {0x00000000, 0xFFFFFC00};

    unsigned int element = uiV & 0x7FF;
    fX = (float)(short)(element | SignExtendXY[element >> 10]) * (1.0f / 1023.0f);
    element = (uiV >> 11) & 0x7FF;
    fY = (float)(short)(element | SignExtendXY[element >> 10]) * (1.0f / 1023.0f);
    element = (uiV >> 22) & 0x3FF;
    fZ = (float)(short)(element | SignExtendZ[element >> 9]) * (1.0f / 511.0f);
#endif
}

/**
  \brief Unpacks a SHORT4N value: four signed 16-bit normalized components, x in the high half
         word (the first in memory) down to w in the low one.
  \param uiV  The packed value.
  \param fX   Receives the x component.
  \param fY   Receives the y component.
  \param fZ   Receives the z component.
  \param fW   Receives the w component.
*/
// 0x82EE21F8
inline void UnpackShort4N(const unsigned __int64 *uiV, float &fX, float &fY, float &fZ, float &fW)
{
#if defined(EA_PLATFORM_XENON)
    const __int64 *packed = (const __int64 *)uiV;
    fW = (float)(short)*packed * (1.0f / 32767.0f);
    fZ = (float)(short)(*packed >> 16) * (1.0f / 32767.0f);
    fY = (float)(short)(*packed >> 32) * (1.0f / 32767.0f);
    fX = (float)*(const short *)uiV * (1.0f / 32767.0f);
#else
    // PC: four little-endian shorts in element order (the 64-bit view would put x in the low bits).
    const short *packed = (const short *)uiV;
    fW = (float)packed[3] * (1.0f / 32767.0f);
    fZ = (float)packed[2] * (1.0f / 32767.0f);
    fY = (float)packed[1] * (1.0f / 32767.0f);
    fX = (float)packed[0] * (1.0f / 32767.0f);
#endif
}

/**
  \brief Packs four components into a SHORT4N value (see UnpackShort4N). x, y and z are scaled by
         32767 and rounded down; w is stored truncated and unscaled, as the binary does.
  \param uiV  The packed value to write.
  \param fX   The x component, in [-1, 1].
  \param fY   The y component, in [-1, 1].
  \param fZ   The z component, in [-1, 1].
  \param fW   The w component.
*/
// 0x82EE22B8
inline void PackShort4N(unsigned __int64 *uiV, const float fX, const float fY, const float fZ, const float fW)
{
    // The double floor: its result goes to the integer conversion without rounding to float.
    short *packed = (short *)uiV;
    packed[0] = (short)floor((double)(fX * 32767.0f));
    packed[1] = (short)floor((double)(fY * 32767.0f));
    packed[2] = (short)floor((double)(fZ * 32767.0f));
    packed[3] = (short)fW;
}

/**
  \brief Converts a 16-bit float to a 32-bit float. Zero and denormal halves give -0.0f; the
         exponent is rebiased without a check for infinity or NaN.
  \param f16  The 16-bit float.
  \return     The 32-bit float.
*/
// 0x82EE2390
inline float Float16to32(unsigned short f16)
{
    const unsigned int exponent = (f16 >> 10) & 0x1F;
    const unsigned int sign = f16 & 0x8000;
    if (exponent == 0)
        return -0.0f;

    const unsigned int mantissa = f16 & 0x3FF;

    // The mantissa lands in bits 13-22 and, as the binary has it, a second copy in bits 3-12.
    union { unsigned int u; float f; } bits;
    bits.u = (((((sign << 3) | mantissa) << 10) | mantissa) << 3) | ((exponent + (127 - 15)) << 23);
    return bits.f;
}

/**
  \brief Converts a 32-bit float to a 16-bit float, truncating the mantissa. Zero keeps its sign;
         values too small or too large for a normal half give 0.
  \param f  The 32-bit float.
  \return     The 16-bit float.
*/
// 0x82EE23F8
inline unsigned short Float32to16(float f)
{
    const unsigned int bits = *(const unsigned int *)&f;
    if ((bits & 0x7FFFFFFF) == 0)
        return (unsigned short)(bits >> 16);

    const unsigned int exponent = (bits >> 23) & 0xFF;
    if (exponent < 113 || exponent > 143)   // not a normal half: rebiased exponent outside 1-31
        return 0;

    return (unsigned short)(((exponent - (127 - 15)) << 10) | ((bits >> 13) & 0x3FF) | ((bits >> 16) & 0x8000));
}

} // namespace Render
} // namespace Sk8

#endif // RENDER_RENDERCONVERSIONS_H
