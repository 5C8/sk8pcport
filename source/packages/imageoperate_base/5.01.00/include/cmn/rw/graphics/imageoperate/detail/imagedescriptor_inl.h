// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inline members of rw::graphics::imageoperate::Image::Descriptor: construction, copying and the
/// accessors of format, size, layout and palette.
///
/// The descriptor packs its fields: width, height, volume slices, palette entries and palette count
/// are 16 bits, type and mipmap level count 8 bits, so the setters assert that a value fits. Bit 0 of
/// mFlags (INTERNALFLAG_ISBIGENDIAN) records the byte order of the pixel data.
///
/// The asserts pass __LINE__: every function sits on its line of the original header (the PDB's), so
/// the line numbers are the ones the game passes.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGEDESCRIPTOR_INL_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGEDESCRIPTOR_INL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/image.h"

namespace rw {
namespace graphics {
namespace imageoperate {














/**
  \brief Constructs the descriptor of an empty image: no format, 0 x 0 pixels, a plain image of one
         volume slice and one mipmap level, one palette of no entries, 128-byte surface alignment,
         the default pitch (0: computed from format and width) and the host's byte order.
*/
// 0x82EE55B8
inline Image::Descriptor::Descriptor()
: mFormat(FORMAT_NA),
  mPaletteFormat(FORMAT_NA),
  mSurfaceAlignment(128),
  mPitch(0),
  mWidth(0),
  mHeight(0),
  mNumVolumeSlices(1),
  mNumPaletteEntries(0),
  mNumPalettes(1),
  mReserved0(0),
  mType(NORMAL),
  mNumMipmapLevels(1),
  mFlags(0),
  mReserved1(0)
{
    SetEndianness(ENDIAN_HOST);
}






























// Not defined here: Descriptor(unsigned int, unsigned int, Image::Format), GetNumArraySlices,
// SetNumArraySlices, GetZDepth, SetZDepth, GetNumMipmaps, SetNumMipmaps, GetPaletteStart and
// SetPaletteStart are declared in image.h, but the game has no code for them; the comparison
// operators, GetPitch, QueryEndiannessIs, SetEndianness, IsPaletted and IsDefaultPitch are in
// source/imagedescriptor.cpp.

/**
  \brief Copies a descriptor, reserved fields included (unlike operator=).
  \param other  The descriptor to copy.
*/
// 0x82EE5650
inline Image::Descriptor::Descriptor(const Image::Descriptor &other)
: mFormat(other.mFormat),
  mPaletteFormat(other.mPaletteFormat),
  mSurfaceAlignment(other.mSurfaceAlignment),
  mPitch(other.mPitch),
  mWidth(other.mWidth),
  mHeight(other.mHeight),
  mNumVolumeSlices(other.mNumVolumeSlices),
  mNumPaletteEntries(other.mNumPaletteEntries),
  mNumPalettes(other.mNumPalettes),
  mReserved0(other.mReserved0),
  mType(other.mType),
  mNumMipmapLevels(other.mNumMipmapLevels),
  mFlags(other.mFlags),
  mReserved1(other.mReserved1)
{
}




/**
  \brief Destroys the descriptor (nothing to release).
*/
// 0x82EE56E8
inline Image::Descriptor::~Descriptor()
{
}




/**
  \brief Assigns another descriptor's fields, all but the reserved ones.
  \param other  The descriptor to copy.
  \return       This descriptor.
*/
// 0x82EE56F0
inline Image::Descriptor &Image::Descriptor::operator=(const Image::Descriptor &other)
{
    if (this != &other)
    {
        // mReserved0 and mReserved1 keep their values (the copy constructor copies them).
        mFormat = other.mFormat;
        mPaletteFormat = other.mPaletteFormat;
        mSurfaceAlignment = other.mSurfaceAlignment;
        mPitch = other.mPitch;
        mWidth = other.mWidth;
        mHeight = other.mHeight;
        mNumVolumeSlices = other.mNumVolumeSlices;
        mNumPaletteEntries = other.mNumPaletteEntries;
        mNumPalettes = other.mNumPalettes;
        mType = other.mType;
        mNumMipmapLevels = other.mNumMipmapLevels;
        mFlags = other.mFlags;
    }

    return *this;
}







/**
  \brief Gets the image type.
  \return  NORMAL, CUBEMAP, VOLUME or ARRAY.
*/
// 0x8340BBF8
inline Image::Type Image::Descriptor::GetType() const
{
    return static_cast<Image::Type>(mType);
}









/**
  \brief Gets the byte order of the pixel data, as an absolute order.
  \return  ENDIAN_BIG when INTERNALFLAG_ISBIGENDIAN is set, otherwise ENDIAN_LITTLE (never one of
           the host or target values).
*/
// 0x83444C00
inline Image::Endianness Image::Descriptor::GetEndianness() const
{
    return (mFlags & INTERNALFLAG_ISBIGENDIAN) ? ENDIAN_BIG : ENDIAN_LITTLE;
}






/**
  \brief Gets the alignment of the image's surfaces.
  \return  The alignment in bytes.
*/
// 0x83444C10
inline unsigned int Image::Descriptor::GetAlignment() const
{
    return mSurfaceAlignment;
}



/**
  \brief Gets the width of the top mipmap level.
  \return  The width in pixels.
*/
// 0x82EE5778
inline unsigned int Image::Descriptor::GetWidth() const
{
    return mWidth;
}



/**
  \brief Gets the height of the top mipmap level.
  \return  The height in pixels.
*/
// 0x82EE5788
inline unsigned int Image::Descriptor::GetHeight() const
{
    return mHeight;
}



/**
  \brief Gets the depth of a volume image.
  \return  The number of volume slices (1 for an image that is not a volume).
*/
// 0x83444C18
inline unsigned int Image::Descriptor::GetNumVolumeSlices() const
{
    return mNumVolumeSlices;
}















/**
  \brief Gets the number of cube faces.
  \return  6 for a cube map, 1 for any other type.
*/
// 0x83444C20
inline unsigned int Image::Descriptor::GetNumCubeFaces() const
{
    return (mType == CUBEMAP) ? 6 : 1;
}






/**
  \brief Gets the number of mipmap levels.
  \return  The number of levels, the top level included (1 to 15).
*/
// 0x82EE5798
inline unsigned int Image::Descriptor::GetNumMipmapLevels() const
{
    return mNumMipmapLevels;
}







/**
  \brief Gets the pixel format.
  \return  The format (FORMAT_NA when not set).
*/
// 0x82EE57A8
inline Image::Format Image::Descriptor::GetFormat() const
{
    return mFormat;
}



/**
  \brief Gets the number of entries in each palette.
  \return  The number of entries (0 for an image without a palette).
*/
// 0x83444C38
inline unsigned int Image::Descriptor::GetNumPaletteEntries() const
{
    return mNumPaletteEntries;
}



/**
  \brief Gets the format of the palette entries.
  \return  The format (FORMAT_NA for an image without a palette).
*/
// 0x83444C40
inline Image::Format Image::Descriptor::GetPaletteFormat() const
{
    return mPaletteFormat;
}



/**
  \brief Gets the number of palettes.
  \return  The number of palettes.
*/
// 0x83444C48
inline unsigned int Image::Descriptor::GetNumPalettes() const
{
    return mNumPalettes;
}


/**
  \brief Sets the image type, without checking it against the other fields.
  \param type  NORMAL, CUBEMAP, VOLUME or ARRAY.
  \see SetNumVolumeSlices, SetNumCubeFaces
*/
// 0x83444C50
inline void Image::Descriptor::SetType(Image::Type type)
{
    mType = static_cast<unsigned char>(type);
}









/**
  \brief Sets the alignment of the image's surfaces.
  \param alignment  The alignment in bytes.
*/
// 0x83444C58
inline void Image::Descriptor::SetAlignment(unsigned int alignment)
{
    mSurfaceAlignment = alignment;
}







/**
  \brief Sets the pitch of the top mipmap level.
  \param pitch  The pitch in bytes, or 0 for the default pitch of the format and width.
*/
// 0x82EE57B8
inline void Image::Descriptor::SetPitch(unsigned int pitch)
{
    mPitch = pitch;
}



/**
  \brief Sets the width of the top mipmap level.
  \param width  The width in pixels, 1 to 65535.
*/
// 0x82EE57C8
inline void Image::Descriptor::SetWidth(unsigned int width)
{
    // mWidth is 16 bits.
    rwASSERTM((width & 0xFFFF) != 0, ("Image::Descriptor::SetWidth: Width must be greater than 0"));
    rwASSERTM((width & 0xFFFF0000) == 0, ("Image::Descriptor::SetWidth: Width overflow"));
    mWidth = static_cast<unsigned short>(width);
}


/**
  \brief Sets the height of the top mipmap level.
  \param height  The height in pixels, 1 to 65535.
*/
// 0x82EE58E0
inline void Image::Descriptor::SetHeight(unsigned int height)
{
    // mHeight is 16 bits.
    rwASSERTM((height & 0xFFFF) != 0, ("Image::Descriptor::SetHeight: Height must be greater than 0"));
    rwASSERTM((height & 0xFFFF0000) == 0, ("Image::Descriptor::SetHeight: Height overflow"));
    mHeight = static_cast<unsigned short>(height);
}
































/**
  \brief Sets the depth of a volume image. More than one slice makes a plain image a volume, a
         single slice makes a volume a plain image again; other types assert (and are changed
         all the same).
  \param numVolumeSlices  The number of volume slices, 1 to 65535.
*/
// 0x83444C60
inline void Image::Descriptor::SetNumVolumeSlices(unsigned int numVolumeSlices)
{
    // mNumVolumeSlices is 16 bits.
    rwASSERTM((numVolumeSlices & 0xFFFF) != 0, ("Image::Descriptor::SetNumVolumeSlices: Z-axis depth must be greater than 0"));
    rwASSERTM((numVolumeSlices & 0xFFFF0000) == 0, ("Image::Descriptor::SetNumVolumeSlices: Z-axis depth overflow"));
    if ((numVolumeSlices > 1) && (GetType() != Image::VOLUME))
    {
        rwASSERTM(GetType() == Image::NORMAL, ("Image::Descriptor::SetNumVolumeSlices: image must be of type Image::VOLUME"));
        SetType(Image::VOLUME);
    }
    if ((numVolumeSlices == 1) && (GetType() != Image::NORMAL))
    {
        rwASSERTM(GetType() == Image::VOLUME, ("Image::Descriptor::SetNumVolumeSlices: image must be of type Image::NORMAL"));
        SetType(Image::NORMAL);
    }

    mNumVolumeSlices = static_cast<unsigned short>(numVolumeSlices);
}








/**
  \brief Sets the number of cube faces: 6 makes the image a cube map, 1 a plain image. Only a plain
         image or a cube map may change (another type asserts and is changed all the same); any
         other count asserts and changes nothing.
  \param numCubeMapFaces  1 or 6.
*/
// 0x83444E18
inline void Image::Descriptor::SetNumCubeFaces(unsigned int numCubeMapFaces)
{
    switch (numCubeMapFaces)
    {
    case 6:
        // (The messages of the two cases name the type the image becomes.)
        rwASSERTM((GetType() == Image::NORMAL) || (GetType() == Image::CUBEMAP), ("Image::Descriptor::SetNumCubeFaces: image must be of type Image::CUBEMAP"));
        SetType(Image::CUBEMAP);
        break;
    case 1:
        rwASSERTM((GetType() == Image::CUBEMAP) || (GetType() == Image::NORMAL), ("Image::Descriptor::SetNumCubeFaces: image must be of type Image::NORMAL"));
        SetType(Image::NORMAL);
        break;
    default:
        // Always fails here (the expression, as written in the original, tests for 1 twice).
        rwASSERTM((numCubeMapFaces == 1) || (numCubeMapFaces == 1), ("Image::Descriptor::SetNumCubeFaces: num faces must be 1 or 6"));
        break;
    }
}





/**
  \brief Sets the number of mipmap levels.
  \param numMipmapLevels  The number of levels, the top level included: 1 to 15.
*/
// 0x82EE59F8
inline void Image::Descriptor::SetNumMipmapLevels(unsigned int numMipmapLevels)
{
    // mNumMipmapLevels is 8 bits; 15 levels take a 16384 x 16384 image
    // down to 1 x 1.
    rwASSERTM((numMipmapLevels >= 1) && (numMipmapLevels <= 15), ("Image::Descriptor::SetNumMipmapLevels: invalid number of mipmaps, min = 1, max = 15"));
    mNumMipmapLevels = static_cast<unsigned char>(numMipmapLevels);
}




/**
  \brief Sets the pixel format.
  \param format  The format.
*/
// 0x82EE5AC0
inline void Image::Descriptor::SetFormat(Image::Format format)
{
    mFormat = format;
}






/**
  \brief Sets the number of entries in each palette.
  \param numEntries  The number of entries, 0 to 65535.
*/
// 0x82EE5AD0
inline void Image::Descriptor::SetNumPaletteEntries(unsigned int numEntries)
{
    // mNumPaletteEntries is 16 bits.
    rwASSERTM((numEntries & 0xFFFF0000) == 0, ("Invalid palette size, out of range"));
    mNumPaletteEntries = static_cast<unsigned short>(numEntries);
}



/**
  \brief Sets the format of the palette entries.
  \param format  The format (FORMAT_NA for an image without a palette).
*/
// 0x82EE5B98
inline void Image::Descriptor::SetPaletteFormat(Image::Format format)
{
    mPaletteFormat = format;
}




/**
  \brief Sets the number of palettes.
  \param numPalettes  The number of palettes, 0 to 65535.
*/
// 0x83444FA0
inline void Image::Descriptor::SetNumPalettes(unsigned int numPalettes)
{
    // mNumPalettes is 16 bits.
    rwASSERTM((numPalettes & 0xFFFF0000) == 0, ("Invalid number of palettes, out of range"));
    mNumPalettes = static_cast<unsigned short>(numPalettes);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGEDESCRIPTOR_INL_H
