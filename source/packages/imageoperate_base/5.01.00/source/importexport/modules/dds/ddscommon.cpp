// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DDS module's format table: the DDS pixel format (flags, FourCC code or bit count and masks) of
/// each image format the DDS reader and writer support, and the lookups between the two.
///
/// DDS_GetImageType's assert passes __LINE__: the functions sit on their lines of the original source
/// (the PDB's; #line after the table).

#include "rw/graphics/imageoperate/image.h"
#include "private_ddscommon.h"

#include "rw/core/debug/debug.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Describes a format stored under a FourCC code.
  \param _format  The image format.
  \param _fourCC  Its FourCC code.
*/
// 0x834534A0









inline ImageFormatDDSData::ImageFormatDDSData(Image::Format _format, unsigned int _fourCC)
    : format(_format), flags(DDPF_FOURCC), fourCC(_fourCC), bitcount(0), r(0), g(0), b(0), a(0)
{
}

/**
  \brief Describes a format stored with a bit count and channel masks.
  \param _format    The image format.
  \param _flags     DDPF_* flags.
  \param _bitcount  Bits per pixel.
  \param _r         Red (or luminance, or u) mask.
  \param _g         Green (or v) mask.
  \param _b         Blue (or w) mask.
  \param _a         Alpha mask.
*/
// 0x834534D0


inline ImageFormatDDSData::ImageFormatDDSData(Image::Format _format, unsigned int _flags, unsigned int _bitcount,
                                              unsigned int _r, unsigned int _g, unsigned int _b, unsigned int _a)
    : format(_format),
      flags(_flags),
      fourCC(0),
      bitcount(_bitcount),
      r(_r),
      g(_g),
      b(_b),
      a(_a)
{
}

/// The supported formats, by name. The A2B10G10R10 and A2R10G10B10 masks are swapped against the format
/// names (the D3DX convention for DDS files).
static const ImageFormatDDSData gImageFormatDDSData[] = {
    ImageFormatDDSData(Image::FORMAT_A16B16G16R16, DDS_D3DFMT_A16B16G16R16),
    ImageFormatDDSData(Image::FORMAT_A16B16G16R16F, DDS_D3DFMT_A16B16G16R16F),
    ImageFormatDDSData(Image::FORMAT_A1R5G5B5, DDPF_RGB | DDPF_ALPHAPIXELS, 16,
                       0x00007C00, 0x000003E0, 0x0000001F, 0x00008000),
    ImageFormatDDSData(Image::FORMAT_A2B10G10R10, DDPF_RGB | DDPF_ALPHAPIXELS, 32,
                       0x3FF00000, 0x000FFC00, 0x000003FF, 0xC0000000),
    ImageFormatDDSData(Image::FORMAT_A2R10G10B10, DDPF_RGB | DDPF_ALPHAPIXELS, 32,
                       0x000003FF, 0x000FFC00, 0x3FF00000, 0xC0000000),
    ImageFormatDDSData(Image::FORMAT_A2W10V10U10, DDPF_BUMPDUDV | DDPF_ALPHAPIXELS, 32,
                       0x3FF00000, 0x000FFC00, 0x000003FF, 0xC0000000),
    ImageFormatDDSData(Image::FORMAT_A32B32G32R32F, DDS_D3DFMT_A32B32G32R32F),
    ImageFormatDDSData(Image::FORMAT_A32R32G32B32F, DDS_D3DFMT_A32B32G32R32F),
    ImageFormatDDSData(Image::FORMAT_A4L4, DDPF_LUMINANCE | DDPF_ALPHAPIXELS, 8,
                       0x0000000F, 0x00000000, 0x00000000, 0x000000F0),
    ImageFormatDDSData(Image::FORMAT_A4R4G4B4, DDPF_RGB | DDPF_ALPHAPIXELS, 16,
                       0x00000F00, 0x000000F0, 0x0000000F, 0x0000F000),
    ImageFormatDDSData(Image::FORMAT_A8, DDPF_ALPHA, 8,
                       0x00000000, 0x00000000, 0x00000000, 0x000000FF),
    ImageFormatDDSData(Image::FORMAT_A8B8G8R8, DDPF_RGB | DDPF_ALPHAPIXELS, 32,
                       0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000),
    ImageFormatDDSData(Image::FORMAT_A8L8, DDPF_LUMINANCE | DDPF_ALPHAPIXELS, 16,
                       0x000000FF, 0x00000000, 0x00000000, 0x0000FF00),
    ImageFormatDDSData(Image::FORMAT_A8R3G3B2, DDPF_RGB | DDPF_ALPHAPIXELS, 16,
                       0x000000E0, 0x0000001C, 0x00000003, 0x0000FF00),
    ImageFormatDDSData(Image::FORMAT_A8R8G8B8, DDPF_RGB | DDPF_ALPHAPIXELS, 32,
                       0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000),
    ImageFormatDDSData(Image::FORMAT_CxV8U8, DDS_D3DFMT_CxV8U8),
    ImageFormatDDSData(Image::FORMAT_DXT1, DDS_MAKEFOURCC('D', 'X', 'T', '1')),
    ImageFormatDDSData(Image::FORMAT_DXT2, DDS_MAKEFOURCC('D', 'X', 'T', '2')),
    ImageFormatDDSData(Image::FORMAT_DXT3, DDS_MAKEFOURCC('D', 'X', 'T', '3')),
    ImageFormatDDSData(Image::FORMAT_DXT4, DDS_MAKEFOURCC('D', 'X', 'T', '4')),
    ImageFormatDDSData(Image::FORMAT_DXT5, DDS_MAKEFOURCC('D', 'X', 'T', '5')),
    ImageFormatDDSData(Image::FORMAT_G16R16, DDPF_RGB, 32,
                       0x0000FFFF, 0xFFFF0000, 0x00000000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_G16R16F, DDS_D3DFMT_G16R16F),
    ImageFormatDDSData(Image::FORMAT_G32R32F, DDS_D3DFMT_G32R32F),
    ImageFormatDDSData(Image::FORMAT_G8R8_G8B8, DDS_MAKEFOURCC('G', 'R', 'G', 'B')),
    ImageFormatDDSData(Image::FORMAT_L16, DDPF_LUMINANCE, 16,
                       0x0000FFFF, 0x00000000, 0x00000000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_L6V5U5, DDPF_BUMPLUMINANCE, 16,
                       0x0000001F, 0x000003E0, 0x0000FC00, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_L8, DDPF_LUMINANCE, 8,
                       0x000000FF, 0x00000000, 0x00000000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_P8, DDPF_PALETTEINDEXED8, 8,
                       0x00000000, 0x00000000, 0x00000000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_Q16W16V16U16, DDS_D3DFMT_Q16W16V16U16),
    ImageFormatDDSData(Image::FORMAT_Q8W8V8U8, DDPF_BUMPDUDV, 32,
                       0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000),
    ImageFormatDDSData(Image::FORMAT_R16F, DDS_D3DFMT_R16F),
    ImageFormatDDSData(Image::FORMAT_R32F, DDS_D3DFMT_R32F),
    ImageFormatDDSData(Image::FORMAT_R3G3B2, DDPF_RGB, 8,
                       0x000000E0, 0x0000001C, 0x00000003, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_R5G6B5, DDPF_RGB, 16,
                       0x0000F800, 0x000007E0, 0x0000001F, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_R8G8_B8G8, DDS_MAKEFOURCC('R', 'G', 'B', 'G')),
    ImageFormatDDSData(Image::FORMAT_R8G8B8, DDPF_RGB, 24,
                       0x00FF0000, 0x0000FF00, 0x000000FF, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_UYVY, DDS_MAKEFOURCC('U', 'Y', 'V', 'Y')),
    ImageFormatDDSData(Image::FORMAT_V16U16, DDPF_BUMPDUDV, 32,
                       0x0000FFFF, 0xFFFF0000, 0x00000000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_V8U8, DDPF_BUMPDUDV, 16,
                       0x000000FF, 0x0000FF00, 0x00000000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_X1R5G5B5, DDPF_RGB, 16,
                       0x00007C00, 0x000003E0, 0x0000001F, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_X4R4G4B4, DDPF_RGB, 16,
                       0x00000F00, 0x000000F0, 0x0000000F, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_X8B8G8R8, DDPF_RGB, 32,
                       0x000000FF, 0x0000FF00, 0x00FF0000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_X8L8V8U8, DDPF_BUMPLUMINANCE, 32,
                       0x000000FF, 0x0000FF00, 0x00FF0000, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_X8R8G8B8, DDPF_RGB, 32,
                       0x00FF0000, 0x0000FF00, 0x000000FF, 0x00000000),
    ImageFormatDDSData(Image::FORMAT_YUY2, DDS_MAKEFOURCC('Y', 'U', 'Y', '2'))
};

/// Number of entries in gImageFormatDDSData (named so in the binary's assert text).
static const unsigned int gImageFormatDDSDataSize = sizeof(gImageFormatDDSData) / sizeof(gImageFormatDDSData[0]);

/**
  \brief Tells whether the DDS module supports an image format.
  \param type  The image format.
  \return      True when the format is in the table.
*/
// 0x834534F8
#line 411
bool DDS_IsSupported(const Image::Format &type)
{
    for (unsigned int i = 0; i < gImageFormatDDSDataSize; ++i)
    {
        if (gImageFormatDDSData[i].format == type)
            return true;
    }
    return false;
}

/**
  \brief Returns the number of image formats the DDS module supports.
  \return  The number of table entries.
*/
// 0x83453538
#line 428
int DDS_GetNumImageTypes()
{
    return gImageFormatDDSDataSize;
}

/**
  \brief Returns a supported image format.
  \param index  Table index, 0 to DDS_GetNumImageTypes() - 1.
  \return       The format.
*/
// 0x83453540
#line 437
Image::Format DDS_GetImageType(int index)
{

    rwASSERT(index >= 0 && index < static_cast<int>(gImageFormatDDSDataSize));
    return gImageFormatDDSData[index].format;
}

/**
  \brief Gets the DDS pixel format of an image format.
  \param flags     Receives the DDPF_* flags.
  \param fourCC    Receives the FourCC code (0 for formats with masks).
  \param bitcount  Receives the bits per pixel.
  \param a         Receives the alpha mask.
  \param r         Receives the red mask.
  \param g         Receives the green mask.
  \param b         Receives the blue mask.
  \param format    The image format; when it is not in the table nothing is written.
*/
// 0x834535C0
#line 454
void DDSHeaderFromImageFormat(unsigned int &flags, unsigned int &fourCC, unsigned int &bitcount, unsigned int &a,
                              unsigned int &r, unsigned int &g, unsigned int &b, const Image::Format &format)
{
    for (int i = 0; i < static_cast<int>(gImageFormatDDSDataSize); ++i)
    {
        if (gImageFormatDDSData[i].format == format)
        {
            flags = gImageFormatDDSData[i].flags;
            fourCC = gImageFormatDDSData[i].fourCC;
            bitcount = gImageFormatDDSData[i].bitcount;
            a = gImageFormatDDSData[i].a;
            r = gImageFormatDDSData[i].r;
            g = gImageFormatDDSData[i].g;
            b = gImageFormatDDSData[i].b;
            return;
        }
    }
}

/**
  \brief Finds the image format of a DDS pixel format: by FourCC code when the flags have DDPF_FOURCC,
         else by flags, FourCC, bit count and all four masks.
  \param format    Receives the image format; left alone when no entry matches.
  \param flags     DDPF_* flags.
  \param fourCC    FourCC code.
  \param bitcount  Bits per pixel.
  \param a         Alpha mask.
  \param r         Red mask.
  \param g         Green mask.
  \param b         Blue mask.
*/
// 0x83453658
#line 486
void ImageFormatFromDDSHeader(Image::Format &format, unsigned int flags, unsigned int fourCC, unsigned int bitcount,
                              unsigned int a, unsigned int r, unsigned int g, unsigned int b)
{
    for (int i = 0; i < static_cast<int>(gImageFormatDDSDataSize); ++i)
    {
        const ImageFormatDDSData &entry = gImageFormatDDSData[i];
        // A DDPF_FOURCC header whose code does not match this entry still gets the full compare.
        if ((((flags & DDPF_FOURCC) == DDPF_FOURCC) && (fourCC == entry.fourCC)) ||
            ((flags == entry.flags) && (fourCC == entry.fourCC) && (bitcount == entry.bitcount) && (a == entry.a) &&
             (r == entry.r) && (g == entry.g) && (b == entry.b)))
        {
            format = entry.format;
            return;
        }
    }
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
