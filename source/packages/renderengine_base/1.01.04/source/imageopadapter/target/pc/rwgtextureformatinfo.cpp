// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::TextureFormatInfo, PC target (twin of target/xbox2/rwgtextureformatinfo.cpp): the table
/// that maps each imageoperate image format to its tiled and linear texture pixel formats (PIXELFORMAT_NA
/// where there is none), the conversions it answers, and the ISupportedFormats set of the image formats a
/// texture can be made from. Nothing is tiled on PC (docs/design_render_pc.md 2.2): the default variant
/// is the linear one, and the tiled values are accepted as synonyms (the PC device maps both to the
/// same host format).
///
/// The assert carries the line number it had in the original source (the binary's __LINE__ value); a
/// #line directive in front of it sets it.

#include "renderengine/pixelformat.h"
#include "renderengine/textureformatinfo.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/isupportedformats.h"

namespace renderengine {

using rw::graphics::imageoperate::Image;
using rw::graphics::imageoperate::ImageFormatInfo;

namespace {

/// Entry of the texture format table: the image format with its tiled and linear pixel formats.
struct TextureFormatInfoInternalData
{
    Image::Format imageFormat;
    PixelFormat pixelFormatTiled;
    PixelFormat pixelFormatLinear;
};

/// Every image format with its tiled and linear texture pixel format.
TextureFormatInfoInternalData gFormatInfoEntries[93] = {
    { Image::FORMAT_A16B16G16R16, PIXELFORMAT_A16B16G16R16, PIXELFORMAT_LIN_A16B16G16R16 },
    { Image::FORMAT_A16B16G16R16F, PIXELFORMAT_A16B16G16R16F, PIXELFORMAT_LIN_A16B16G16R16F },
    { Image::FORMAT_A16L16, PIXELFORMAT_A16L16, PIXELFORMAT_LIN_A16L16 },
    { Image::FORMAT_A16R16G16B16, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_A1B5G5R5, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_A1R5G5B5, PIXELFORMAT_A1R5G5B5, PIXELFORMAT_LIN_A1R5G5B5 },
    { Image::FORMAT_A2B10G10R10, PIXELFORMAT_A2B10G10R10, PIXELFORMAT_LIN_A2B10G10R10 },
    { Image::FORMAT_A2R10G10B10, PIXELFORMAT_A2R10G10B10, PIXELFORMAT_LIN_A2R10G10B10 },
    { Image::FORMAT_A2W10V10U10, PIXELFORMAT_A2W10V10U10, PIXELFORMAT_LIN_A2W10V10U10 },
    { Image::FORMAT_A32B32G32R32F, PIXELFORMAT_A32B32G32R32F, PIXELFORMAT_LIN_A32B32G32R32F },
    { Image::FORMAT_A32R32G32B32F, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_A4L4, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_A4R4G4B4, PIXELFORMAT_A4R4G4B4, PIXELFORMAT_LIN_A4R4G4B4 },
    { Image::FORMAT_A8, PIXELFORMAT_A8, PIXELFORMAT_LIN_A8 },
    { Image::FORMAT_A8B8G8R8, PIXELFORMAT_A8B8G8R8, PIXELFORMAT_LIN_A8B8G8R8 },
    { Image::FORMAT_A8L8, PIXELFORMAT_A8L8, PIXELFORMAT_LIN_A8L8 },
    { Image::FORMAT_A8P8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_A8R3G3B2, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_A8R8G8B8, PIXELFORMAT_A8R8G8B8, PIXELFORMAT_LIN_A8R8G8B8 },
    { Image::FORMAT_B8G8R8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_B8G8R8A8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_CTX1, PIXELFORMAT_CTX1, PIXELFORMAT_LIN_CTX1 },
    { Image::FORMAT_CxV8U8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_D15S1, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_D16, PIXELFORMAT_D16, PIXELFORMAT_LIN_D16 },
    { Image::FORMAT_D24FS8, PIXELFORMAT_D24FS8, PIXELFORMAT_LIN_D24FS8 },
    { Image::FORMAT_D24S8, PIXELFORMAT_D24S8, PIXELFORMAT_LIN_D24S8 },
    { Image::FORMAT_D24X4S4, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_D24X8, PIXELFORMAT_D24X8, PIXELFORMAT_LIN_D24X8 },
    { Image::FORMAT_D32, PIXELFORMAT_D32, PIXELFORMAT_LIN_D32 },
    { Image::FORMAT_DXN, PIXELFORMAT_DXN, PIXELFORMAT_LIN_DXN },
    { Image::FORMAT_DXT1, PIXELFORMAT_DXT1, PIXELFORMAT_LIN_DXT1 },
    { Image::FORMAT_DXT1_SWAPPED, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_DXT2_SWAPPED, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_DXT3, PIXELFORMAT_DXT2, PIXELFORMAT_LIN_DXT2 },
    { Image::FORMAT_DXT3_SWAPPED, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_DXT3A, PIXELFORMAT_DXT3A, PIXELFORMAT_LIN_DXT3A },
    { Image::FORMAT_DXT3A_1111, PIXELFORMAT_DXT3A_1111, PIXELFORMAT_LIN_DXT3A_1111 },
    { Image::FORMAT_DXT4_SWAPPED, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_DXT5, PIXELFORMAT_DXT4, PIXELFORMAT_LIN_DXT4 },
    { Image::FORMAT_DXT5_SWAPPED, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_DXT5A, PIXELFORMAT_DXT5A, PIXELFORMAT_LIN_DXT5A },
    { Image::FORMAT_F16, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_F24S8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_G16R16, PIXELFORMAT_G16R16, PIXELFORMAT_LIN_G16R16 },
    { Image::FORMAT_G16R16F, PIXELFORMAT_G16R16F, PIXELFORMAT_LIN_G16R16F },
    { Image::FORMAT_G32R32F, PIXELFORMAT_G32R32F, PIXELFORMAT_LIN_G32R32F },
    { Image::FORMAT_G8B8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_G8R8, PIXELFORMAT_G8R8, PIXELFORMAT_LIN_G8R8 },
    { Image::FORMAT_G8R8_G8B8, PIXELFORMAT_G8R8_G8B8, PIXELFORMAT_LIN_G8R8_G8B8 },
    { Image::FORMAT_INDEX16, PIXELFORMAT_NA, PIXELFORMAT_INDEX16 },
    { Image::FORMAT_INDEX32, PIXELFORMAT_NA, PIXELFORMAT_INDEX32 },
    { Image::FORMAT_L1, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_L16, PIXELFORMAT_L16, PIXELFORMAT_LIN_L16 },
    { Image::FORMAT_L4, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_L8, PIXELFORMAT_L8, PIXELFORMAT_LIN_L8 },
    { Image::FORMAT_MULTI2_ARGB8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_P4, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_P4HH, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_P4HL, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_P8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_P8H, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_Q16W16V16U16, PIXELFORMAT_Q16W16V16U16, PIXELFORMAT_LIN_Q16W16V16U16 },
    { Image::FORMAT_Q4W4V4U4, PIXELFORMAT_Q4W4V4U4, PIXELFORMAT_LIN_Q4W4V4U4 },
    { Image::FORMAT_R16F, PIXELFORMAT_R16F, PIXELFORMAT_LIN_R16F },
    { Image::FORMAT_R32F, PIXELFORMAT_R32F, PIXELFORMAT_LIN_R32F },
    { Image::FORMAT_R3G3B2, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_R4G4B4, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_R4G4B4A4, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_R5G5B5A1, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_R5G6B5, PIXELFORMAT_R5G6B5, PIXELFORMAT_LIN_R5G6B5 },
    { Image::FORMAT_R6G5B5, PIXELFORMAT_R6G5B5, PIXELFORMAT_LIN_R6G5B5 },
    { Image::FORMAT_R8B8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_R8G8_B8G8, PIXELFORMAT_R8G8_B8G8, PIXELFORMAT_LIN_R8G8_B8G8 },
    { Image::FORMAT_R8G8B8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_R8G8B8A8, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_UYVY, PIXELFORMAT_UYVY, PIXELFORMAT_LIN_UYVY },
    { Image::FORMAT_V16U16, PIXELFORMAT_V16U16, PIXELFORMAT_LIN_V16U16 },
    { Image::FORMAT_X1R5G5B5, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_X4R4G4B4, PIXELFORMAT_X4R4G4B4, PIXELFORMAT_LIN_X4R4G4B4 },
    { Image::FORMAT_X8B8G8R8, PIXELFORMAT_X8B8G8R8, PIXELFORMAT_LIN_X8B8G8R8 },
    { Image::FORMAT_X8R8G8B8, PIXELFORMAT_X8R8G8B8, PIXELFORMAT_LIN_X8R8G8B8 },
    { Image::FORMAT_YUY2, PIXELFORMAT_YUY2, PIXELFORMAT_LIN_YUY2 },
    { Image::FORMAT_YV12, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_Z16, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_Z24, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_Z32, PIXELFORMAT_NA, PIXELFORMAT_NA },
    { Image::FORMAT_DXT2, PIXELFORMAT_DXT2, PIXELFORMAT_LIN_DXT2 },
    { Image::FORMAT_DXT4, PIXELFORMAT_DXT4, PIXELFORMAT_LIN_DXT4 },
    { Image::FORMAT_L6V5U5, PIXELFORMAT_L6V5U5, PIXELFORMAT_LIN_L6V5U5 },
    { Image::FORMAT_Q8W8V8U8, PIXELFORMAT_Q8W8V8U8, PIXELFORMAT_LIN_Q8W8V8U8 },
    { Image::FORMAT_V8U8, PIXELFORMAT_V8U8, PIXELFORMAT_LIN_V8U8 },
    { Image::FORMAT_X8L8V8U8, PIXELFORMAT_X8L8V8U8, PIXELFORMAT_LIN_X8L8V8U8 }
};

/// The number of entries of gFormatInfoEntries.
#define NUM_FORMAT_INFO_ENTRIES (sizeof(gFormatInfoEntries) / sizeof(gFormatInfoEntries[0]))

TextureFormatInfo::TextureCompatibleSupportedFormats gTextureCompatibleSupportedFormats;

} // namespace

/**
  \brief The number of image types is counted on first use.
*/
// 0x8340C160
TextureFormatInfo::TextureCompatibleSupportedFormats::TextureCompatibleSupportedFormats()
: mNumImageTypes(-1)
{
}

// 0x8340BC70
TextureFormatInfo::TextureCompatibleSupportedFormats::~TextureCompatibleSupportedFormats()
{
}

/**
  \brief Whether a texture can be made from an image format.
  \param format  The image format.
  \return        True when the format has a tiled or linear texture pixel format.
*/
// 0x8340C1D8
bool TextureFormatInfo::TextureCompatibleSupportedFormats::IsSupported(const Image::Format &format) const
{
    return TextureFormatInfo::HasTargetTexturePixelFormat(format);
}

/**
  \brief The number of available image formats a texture can be made from (counted on the first call).
  \return  The number of formats.
*/
// 0x8340C1E0
int TextureFormatInfo::TextureCompatibleSupportedFormats::GetNumImageTypes() const
{
    if (mNumImageTypes < 0)
    {
        const unsigned int numAvailableFormats = ImageFormatInfo::GetNumAvailableImageFormats();

        mNumImageTypes = 0;
        for (unsigned int formatIndex = 0; formatIndex < numAvailableFormats; ++formatIndex)
        {
            if (HasTargetTexturePixelFormat(ImageFormatInfo::GetAvailableImageFormatByIndex(formatIndex)))
            {
                ++mNumImageTypes;
            }
        }
    }

    return mNumImageTypes;
}

/**
  \brief One of the available image formats a texture can be made from.
  \param index  The index (asserted below GetNumImageTypes()). As shipped the formats are counted from
                1 here: index 0 finds nothing and index n gives the n-th format.
  \return       The format, or FORMAT_NA.
*/
// 0x8340C2B0
Image::Format TextureFormatInfo::TextureCompatibleSupportedFormats::GetImageType(int index) const
{
#line 485
    rwASSERT(index >= 0 && index < GetNumImageTypes());

    const unsigned int numAvailableFormats = ImageFormatInfo::GetNumAvailableImageFormats();
    int numFound = 0;

    for (unsigned int formatIndex = 0; formatIndex < numAvailableFormats; ++formatIndex)
    {
        const Image::Format format = ImageFormatInfo::GetAvailableImageFormatByIndex(formatIndex);

        if (HasTargetTexturePixelFormat(format))
        {
            if (++numFound == index)
            {
                return format;
            }
        }
    }

    return Image::FORMAT_NA;
}

/**
  \brief The image formats a texture can be made from.
  \return  The file's TextureCompatibleSupportedFormats object.
*/
// 0x8340BC80
const rw::graphics::imageoperate::ISupportedFormats *TextureFormatInfo::GetTextureCompatibleFormats()
{
    return &gTextureCompatibleSupportedFormats;
}

/**
  \brief The image format of a texture pixel format (tiled or linear).
  \param format  The pixel format.
  \return        The image format, or FORMAT_NA when there is none.
*/
// 0x8340BC90
Image::Format TextureFormatInfo::ConvertTexturePixelFormatToImageFormat(PixelFormat format)
{
    if (format != PIXELFORMAT_NA)
    {
        const TextureFormatInfoInternalData *entry = gFormatInfoEntries;
        for (unsigned int entryIndex = 0; entryIndex < NUM_FORMAT_INFO_ENTRIES; ++entryIndex, ++entry)
        {
            if ((format == entry->pixelFormatLinear) || (format == entry->pixelFormatTiled))
            {
                return entry->imageFormat;
            }
        }
    }

    return Image::FORMAT_NA;
}

/**
  \brief The texture pixel format of an image format.
  \param format             The image format.
  \param textureFormatMode  TEXTUREFORMAT_TILED or TEXTUREFORMAT_LINEAR for that variant,
                            TEXTUREFORMAT_DEFAULT for the tiled one where it exists, else the linear one.
  \return                   The pixel format, or PIXELFORMAT_NA.
*/
// 0x8340BCE0
PixelFormat TextureFormatInfo::ConvertImageFormatToTexturePixelFormat(Image::Format format, TextureFormatInfo::TextureFormatMode textureFormatMode)
{
    if (format != Image::FORMAT_NA)
    {
        const TextureFormatInfoInternalData *entry = gFormatInfoEntries;
        for (unsigned int entryIndex = 0; entryIndex < NUM_FORMAT_INFO_ENTRIES; ++entryIndex, ++entry)
        {
            if (format == entry->imageFormat)
            {
                if (textureFormatMode == TEXTUREFORMAT_DEFAULT)
                {
                    // PC: linear first (the Xbox build prefers the tiled variant).
                    return (entry->pixelFormatLinear != PIXELFORMAT_NA) ? entry->pixelFormatLinear : entry->pixelFormatTiled;
                }
                else if (textureFormatMode == TEXTUREFORMAT_LINEAR)
                {
                    return entry->pixelFormatLinear;
                }
                else if (textureFormatMode == TEXTUREFORMAT_TILED)
                {
                    return entry->pixelFormatTiled;
                }

                break;
            }
        }
    }

    return PIXELFORMAT_NA;
}

/**
  \brief Whether an image format has a texture pixel format.
  \param format  The image format.
  \return        True when it has a linear or a tiled pixel format.
*/
// 0x8340BD58
bool TextureFormatInfo::HasTargetTexturePixelFormat(Image::Format format)
{
    if (format != Image::FORMAT_NA)
    {
        const TextureFormatInfoInternalData *entry = gFormatInfoEntries;
        for (unsigned int entryIndex = 0; entryIndex < NUM_FORMAT_INFO_ENTRIES; ++entryIndex, ++entry)
        {
            if (format == entry->imageFormat)
            {
                return (entry->pixelFormatLinear != PIXELFORMAT_NA) || (entry->pixelFormatTiled != PIXELFORMAT_NA);
            }
        }
    }

    return false;
}

} // namespace renderengine
