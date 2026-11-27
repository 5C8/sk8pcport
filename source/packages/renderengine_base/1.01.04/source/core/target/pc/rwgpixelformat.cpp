// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pixel format queries, PC target (twin of target/xbox2/rwgpixelformat.cpp). A renderengine::PixelFormat keeps
/// its Xbox D3DFORMAT value (docs/design_render_pc.md 2.1); the PC answers come from the host format the
/// generated table (re_pc_format_tables.h) maps it to, which is also what the texture data of RW4w32 arenas
/// hold. Also the DXGI / texture data layout helpers of the PC target (rwgpcinternal.h).

#include "renderengine/pixelformat.h"
#include "renderengine/texture.h"

#include "rwgpcinternal.h"

#include <string.h>

namespace renderengine {

namespace pc {

bool DxgiIsBlockCompressed(uint32_t dxgiFormat)
{
    return (dxgiFormat >= 70 && dxgiFormat <= 84) || (dxgiFormat >= 94 && dxgiFormat <= 99);
}

uint32_t DxgiBitsPerPixel(uint32_t dxgiFormat)
{
    switch (dxgiFormat)
    {
    case 2: case 3: case 4:                 // R32G32B32A32 FLOAT / UINT / SINT
        return 128;
    case 6: case 7: case 8:                 // R32G32B32
        return 96;
    case 10: case 11: case 12: case 13: case 14:  // R16G16B16A16 FLOAT / UNORM / UINT / SNORM / SINT
    case 16: case 17: case 18:              // R32G32
    case 19: case 20: case 21: case 22:     // R32G8X24 depth family
        return 64;
    case 23: case 24: case 25:              // R10G10B10A2
    case 26:                                // R11G11B10_FLOAT
    case 27: case 28: case 29: case 30: case 31: case 32:  // R8G8B8A8
    case 33: case 34: case 35: case 36: case 37: case 38:  // R16G16
    case 39: case 40: case 41: case 42: case 43:           // R32
    case 44: case 45: case 46: case 47:     // R24G8 depth family
    case 87: case 88: case 90: case 91: case 92: case 93:  // B8G8R8A8 / X8
        return 32;
    case 48: case 49: case 50: case 51: case 52:  // R8G8
    case 53: case 54: case 55: case 56: case 57: case 58: case 59:  // R16
    case 85: case 86: case 115:             // B5G6R5, B5G5R5A1, B4G4R4A4
        return 16;
    case 60: case 61: case 62: case 63: case 64: case 65:  // R8, A8
        return 8;
    case 70: case 71: case 72: case 79: case 80: case 81:  // BC1, BC4
        return 4;
    case 73: case 74: case 75: case 76: case 77: case 78:  // BC2, BC3
    case 82: case 83: case 84:              // BC5
    case 97: case 98: case 99:              // BC7
        return 8;
    default:
        return 0;
    }
}

void DxgiRowInfo(uint32_t dxgiFormat, uint32_t width, uint32_t height, uint32_t *rowBytes, uint32_t *rowCount)
{
    if (width == 0)
    {
        width = 1;
    }
    if (height == 0)
    {
        height = 1;
    }

    if (DxgiIsBlockCompressed(dxgiFormat))
    {
        const uint32_t blockBytes = DxgiBitsPerPixel(dxgiFormat) * 2;  // 4 bpp -> 8 bytes per 4x4 block
        *rowBytes = ((width + 3) / 4) * blockBytes;
        *rowCount = (height + 3) / 4;
    }
    else
    {
        *rowBytes = (width * DxgiBitsPerPixel(dxgiFormat) + 7) / 8;
        *rowCount = height;
    }
}

namespace {

uint32_t MipDim(uint32_t size, uint32_t level)
{
    const uint32_t d = size >> level;
    return d != 0 ? d : 1;
}

uint32_t FaceCount(uint32_t type, uint32_t depth)
{
    if (type == RW4_TEXTURE_CUBE)
    {
        return 6;
    }
    if (type == RW4_TEXTURE_2D_ARRAY)
    {
        return depth != 0 ? depth : 1;
    }
    return 1;
}

uint32_t MipBytes(uint32_t dxgiFormat, uint32_t type, uint32_t width, uint32_t height, uint32_t depth, uint32_t level,
                  uint32_t *rowPitch, uint32_t *slicePitch)
{
    uint32_t rowBytes;
    uint32_t rowCount;
    DxgiRowInfo(dxgiFormat, MipDim(width, level), MipDim(height, level), &rowBytes, &rowCount);
    const uint32_t slice = rowBytes * rowCount;
    const uint32_t slices = type == RW4_TEXTURE_3D ? MipDim(depth, level) : 1;
    if (rowPitch != 0)
    {
        *rowPitch = rowBytes;
    }
    if (slicePitch != 0)
    {
        *slicePitch = slice;
    }
    return slice * slices;
}

} // namespace

uint32_t TextureDataSize(uint32_t dxgiFormat, uint32_t type, uint32_t width, uint32_t height, uint32_t depth, uint32_t mipLevels)
{
    uint32_t perFace = 0;
    for (uint32_t level = 0; level < mipLevels; ++level)
    {
        perFace += MipBytes(dxgiFormat, type, width, height, depth, level, 0, 0);
    }
    return perFace * FaceCount(type, depth);
}

uint32_t TextureSubresourceOffset(uint32_t dxgiFormat, uint32_t type, uint32_t width, uint32_t height, uint32_t depth,
                              uint32_t mipLevels, uint32_t mipLevel, uint32_t index, uint32_t *rowPitch,
                              uint32_t *slicePitch)
{
    uint32_t perFace = 0;
    uint32_t inFace = 0;
    for (uint32_t level = 0; level < mipLevels; ++level)
    {
        const uint32_t bytes = MipBytes(dxgiFormat, type, width, height, depth, level,
                                        level == mipLevel ? rowPitch : 0, level == mipLevel ? slicePitch : 0);
        if (level < mipLevel)
        {
            inFace += bytes;
        }
        perFace += bytes;
    }
    return perFace * index + inFace;
}

} // namespace pc

/**
  \brief Whether a pixel format is block compressed.
  \param format  The pixel format.
  \return        true for the DXT / DXN / CTX1 / DXT3A / DXT5A families (by the Xbox GPU texture format,
                 as XGIsCompressedFormat answers).
*/
bool PixelFormatIsCompressed(PixelFormat format)
{
    switch (RE_XPF_TEXFMT(format))
    {
    case 18: case 19: case 20:  // DXT1, DXT2/3, DXT4/5
    case 49:                    // DXN
    case 58: case 59: case 60: case 61:  // DXT3A, DXT5A, CTX1, DXT3A_1111
        return true;
    default:
        return false;
    }
}

/**
  \brief Bits per pixel of a pixel format, as stored on PC.
  \param format  The pixel format.
  \return        The bits per pixel of its host format (block formats: per texel), 0 when unknown.
*/
unsigned char PixelFormatGetDepth(PixelFormat format)
{
    const RePcPixelFormatInfo *info = pc::FindPixelFormat(static_cast<uint32_t>(format));
    return static_cast<unsigned char>(info != NULL ? pc::DxgiBitsPerPixel(info->dxgi) : 0);
}

} // namespace renderengine
