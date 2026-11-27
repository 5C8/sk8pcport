// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private dds common header of imageoperate_base (5.01.00\source\importexport\modules\dds): the DDS (DirectDraw
/// Surface) file format constants of the DDS module (pixel format flags, FourCC codes), and the module's
/// pixel format table entry ImageFormatDDSData with the table queries of ddscommon.cpp.
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (BB_runtime.imageoperatebase.obj), but
/// no function or line record of the binary comes from it, so no code from it survives. The constants are the
/// values the module's format table (ddscommon.cpp) uses; their names are the DirectX ones (render40).
/// render41: ImageFormatDDSData and the queries moved here from the generator-made ddscommon.h.

#ifndef IMAGEOPERATE_BASE_DDS_PRIVATE_DDSCOMMON_H
#define IMAGEOPERATE_BASE_DDS_PRIVATE_DDSCOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/image.h"

/// A FourCC code as a DDS file stores it (little endian: the first character in the low byte).
#define DDS_MAKEFOURCC(c0, c1, c2, c3) \
    ((unsigned int)(unsigned char)(c0) | ((unsigned int)(unsigned char)(c1) << 8) | \
     ((unsigned int)(unsigned char)(c2) << 16) | ((unsigned int)(unsigned char)(c3) << 24))

namespace rw {
namespace graphics {
namespace imageoperate {

namespace {

/// DDS_PIXELFORMAT flags (DirectDraw DDPF_*).
enum
{
    DDPF_ALPHAPIXELS = 0x00000001,      ///< The alpha mask is valid.
    DDPF_ALPHA = 0x00000002,            ///< Alpha only.
    DDPF_FOURCC = 0x00000004,           ///< The FourCC code is valid (no masks).
    DDPF_PALETTEINDEXED8 = 0x00000020,  ///< 8 bit palette indices.
    DDPF_RGB = 0x00000040,              ///< The bit count and the RGB masks are valid.
    DDPF_LUMINANCE = 0x00020000,        ///< Luminance (in the red mask).
    DDPF_BUMPLUMINANCE = 0x00040000,    ///< Bump map with luminance.
    DDPF_BUMPDUDV = 0x00080000          ///< Signed bump map (du, dv).
};

/// DDS_HEADER::dwHeaderFlags (DirectDraw DDSD_*).
enum
{
    DDSD_CAPS = 0x00000001,
    DDSD_HEIGHT = 0x00000002,
    DDSD_WIDTH = 0x00000004,
    DDSD_PITCH = 0x00000008,
    DDSD_PIXELFORMAT = 0x00001000,
    DDSD_MIPMAPCOUNT = 0x00020000,
    DDSD_LINEARSIZE = 0x00080000,
    DDSD_DEPTH = 0x00800000
};

/// DDS_HEADER::dwSurfaceFlags (DDSCAPS_*) and dwCubemapFlags (DDSCAPS2_*); a face flag of a cube map is
/// tested together with DDSCAPS2_CUBEMAP (the DDS_CUBEMAP_* combinations).
enum
{
    DDSCAPS_ALPHA = 0x00000002,
    DDSCAPS_COMPLEX = 0x00000008,
    DDSCAPS_TEXTURE = 0x00001000,
    DDSCAPS_MIPMAP = 0x00400000,

    DDSCAPS2_CUBEMAP = 0x00000200,
    DDSCAPS2_CUBEMAP_POSITIVEX = 0x00000400,
    DDSCAPS2_CUBEMAP_NEGATIVEX = 0x00000800,
    DDSCAPS2_CUBEMAP_POSITIVEY = 0x00001000,
    DDSCAPS2_CUBEMAP_NEGATIVEY = 0x00002000,
    DDSCAPS2_CUBEMAP_POSITIVEZ = 0x00004000,
    DDSCAPS2_CUBEMAP_NEGATIVEZ = 0x00008000,
    DDSCAPS2_VOLUME = 0x00200000,

    DDS_CUBEMAP_POSITIVEX = DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_POSITIVEX,
    DDS_CUBEMAP_NEGATIVEX = DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_NEGATIVEX,
    DDS_CUBEMAP_POSITIVEY = DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_POSITIVEY,
    DDS_CUBEMAP_NEGATIVEY = DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_NEGATIVEY,
    DDS_CUBEMAP_POSITIVEZ = DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_POSITIVEZ,
    DDS_CUBEMAP_NEGATIVEZ = DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_NEGATIVEZ,
    DDS_CUBEMAP_ALLFACES = DDS_CUBEMAP_POSITIVEX | DDS_CUBEMAP_NEGATIVEX | DDS_CUBEMAP_POSITIVEY |
                           DDS_CUBEMAP_NEGATIVEY | DDS_CUBEMAP_POSITIVEZ | DDS_CUBEMAP_NEGATIVEZ
};

/// The Direct3D 9 format numbers DDS files store as FourCC codes for formats without a character code
/// (D3DFMT_* of the PC: Xbox 360 D3DFORMAT values are encoded differently).
enum
{
    DDS_D3DFMT_A16B16G16R16 = 36,
    DDS_D3DFMT_Q16W16V16U16 = 110,
    DDS_D3DFMT_R16F = 111,
    DDS_D3DFMT_G16R16F = 112,
    DDS_D3DFMT_A16B16G16R16F = 113,
    DDS_D3DFMT_R32F = 114,
    DDS_D3DFMT_G32R32F = 115,
    DDS_D3DFMT_A32B32G32R32F = 116,
    DDS_D3DFMT_CxV8U8 = 117
};

} // namespace

/// An entry of the table gImageFormatDDSData (46 image formats, searched by DDSHeaderFromImageFormat): the DDS pixel format of
/// an Image::Format. Formats stored under a FourCC code use the second constructor (flags 4 = DDPF_FOURCC, no bit count or
/// masks); the others the first one (flags, bit count and the red, green, blue and alpha masks).
struct ImageFormatDDSData
{
    Image::Format format;
    unsigned int flags;
    unsigned int fourCC;
    unsigned int bitcount;
    unsigned int r;
    unsigned int g;
    unsigned int b;
    unsigned int a;

    ImageFormatDDSData(Image::Format format, unsigned int flags, unsigned int bitcount, unsigned int r, unsigned int g, unsigned int b, unsigned int a);

    ImageFormatDDSData(Image::Format format, unsigned int fourCC);
};

// The format table queries (ddscommon.cpp), used by the DDS reader and writer.
bool DDS_IsSupported(const Image::Format &type);

int DDS_GetNumImageTypes();

Image::Format DDS_GetImageType(int index);

void DDSHeaderFromImageFormat(unsigned int &flags, unsigned int &fourCC, unsigned int &bitcount, unsigned int &a,
                              unsigned int &r, unsigned int &g, unsigned int &b, const Image::Format &format);

void ImageFormatFromDDSHeader(Image::Format &format, unsigned int flags, unsigned int fourCC, unsigned int bitcount,
                              unsigned int a, unsigned int r, unsigned int g, unsigned int b);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_DDS_PRIVATE_DDSCOMMON_H
