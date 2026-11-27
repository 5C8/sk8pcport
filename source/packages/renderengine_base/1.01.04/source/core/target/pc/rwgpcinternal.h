// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private helpers of the renderengine PC target (the target/pc sources of the renderengine_core bulk
/// unit): the device core interface and small utilities shared by the resource classes.

#ifndef RENDERENGINE_TARGET_PC_RWGPCINTERNAL_H
#define RENDERENGINE_TARGET_PC_RWGPCINTERNAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "re_pc_core.h"
#include "re_pc_format_tables.h"
#include "rw4w32_abi.h"
#include "sk8pc/stub.h"

#include <xtl.h>

namespace renderengine {
namespace pc {

/// Atomically sets bits of a resource header's flag word (Unlock and fixup run on any thread).
inline void SetFlags(uint32_t &flags, uint32_t bits)
{
    InterlockedOr(reinterpret_cast<volatile LONG *>(&flags), static_cast<LONG>(bits));
}

/// Atomically clears bits of a resource header's flag word.
inline void ClearFlags(uint32_t &flags, uint32_t bits)
{
    InterlockedAnd(reinterpret_cast<volatile LONG *>(&flags), ~static_cast<LONG>(bits));
}

/// The PC description of a renderengine::PixelFormat: the table row of the format, of its linear form
/// when the tiled bit is set, or of its tiled form (the generated table lists both forms for most
/// formats). Null when the format is unknown.
inline const RePcPixelFormatInfo *FindPixelFormat(uint32_t format)
{
    const RePcPixelFormatInfo *info = RePcFindPixelFormat(format);
    if (info == 0)
    {
        info = RePcFindPixelFormat(format ^ RE_XPF_TILED_MASK);
    }
    return info;
}

/// Bytes of one row of blocks and the number of block rows of a mip level of a DXGI format.
void DxgiRowInfo(uint32_t dxgiFormat, uint32_t width, uint32_t height, uint32_t *rowBytes, uint32_t *rowCount);

/// Bits per pixel of a DXGI format (block formats: per texel); 0 when unknown.
uint32_t DxgiBitsPerPixel(uint32_t dxgiFormat);

/// Whether a DXGI format is block compressed.
bool DxgiIsBlockCompressed(uint32_t dxgiFormat);

/// Size of a texture data object (rw4w32_abi.h: raw levels, D3D12 subresource order, no header, no padding),
/// and the offset of one subresource (mip of a face / slice) in it, with its tight row and slice pitches.
uint32_t TextureDataSize(uint32_t dxgiFormat, uint32_t type, uint32_t width, uint32_t height, uint32_t depth,
                         uint32_t mipLevels);
uint32_t TextureSubresourceOffset(uint32_t dxgiFormat, uint32_t type, uint32_t width, uint32_t height, uint32_t depth,
                                  uint32_t mipLevels, uint32_t mipLevel, uint32_t index, uint32_t *rowPitch,
                                  uint32_t *slicePitch);

} // namespace pc
} // namespace renderengine

#endif // RENDERENGINE_TARGET_PC_RWGPCINTERNAL_H
