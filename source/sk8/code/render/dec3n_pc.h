// PC port (no Xbox counterpart).

/// \file dec3n_pc.h
/// The PC encoding of the game's packed normals. The Xbox stores normals, binormals and tangents as
/// HEND3N (signed normalized 11:11:10, x bits 0-10, y 11-21, z 22-31). PC GPUs have no such vertex
/// type, so the asset converter re-encodes them in place as DEC3N (D3DDECLTYPE_DEC3N, signed
/// normalized 10:10:10:2: x bits 0-9, y 10-19, z 20-29, w bits 30-31 = 0, value = field / 511;
/// port/converter/src/renderengine_pc.cpp hend3n_to_dec3n, rw4w32_abi.h g_rw4DeclTypes), and every
/// CPU reader / writer of the format uses these helpers on PC. A vertex descriptor element built
/// with VERTEXFORMAT_HEND3N becomes D3DDECLTYPE_DEC3N on PC, so runtime-written data (skinning,
/// cloth, morphs) must be DEC3N as well.
///
/// Pack truncates toward zero like the console's PackHenDN3 (field = (int)(v * 511)); inputs are
/// expected in [-1, 1]. The converter rounds to nearest for asset data.

#ifndef RENDER_DEC3N_PC_H
#define RENDER_DEC3N_PC_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Render {

/// Packs x, y, z (each in [-1, 1]) into a DEC3N word, w = 0.
inline unsigned int PackDec3N(float fX, float fY, float fZ)
{
    const int x = (int)(fX * 511.0f);
    const int y = (int)(fY * 511.0f);
    const int z = (int)(fZ * 511.0f);
    return ((unsigned int)(z & 0x3FF) << 20) | ((unsigned int)(y & 0x3FF) << 10) | (unsigned int)(x & 0x3FF);
}

/// Sign-extends the 10-bit field of v at bit position shift.
inline int Dec3NField(unsigned int v, int shift)
{
    return (int)(v << (22 - shift)) >> 22;
}

/// Unpacks a DEC3N word into x, y, z (field / 511; w is ignored).
inline void UnpackDec3N(unsigned int v, float &fX, float &fY, float &fZ)
{
    fX = (float)Dec3NField(v, 0) * (1.0f / 511.0f);
    fY = (float)Dec3NField(v, 10) * (1.0f / 511.0f);
    fZ = (float)Dec3NField(v, 20) * (1.0f / 511.0f);
}

} // namespace Render
} // namespace Sk8

#endif // RENDER_DEC3N_PC_H
