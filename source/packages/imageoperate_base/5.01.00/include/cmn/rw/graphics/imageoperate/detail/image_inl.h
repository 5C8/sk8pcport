// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inline members of rw::graphics::imageoperate::Image: the accessors of its buffers, descriptor
/// fields (per mipmap level where sizes shrink) and flags, and the Lock overloads for the active face.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGE_INL_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGE_INL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Gets the pixel buffer.
  \return  The pixels of all mipmap levels, faces and slices (NULL before the buffers are set).
*/
// 0x82EE5BA8
inline void *Image::GetPixelBuffer() const
{
    return mData.mPixelBuffer;
}

/**
  \brief Gets the palette buffer.
  \return  The palettes (NULL for an image without one).
*/
// 0x83445040
inline void *Image::GetPalette() const
{
    return mData.mPalette;
}

/**
  \brief Gets the image type.
  \return  NORMAL, CUBEMAP, VOLUME or ARRAY.
*/
// 0x8340BC00
inline Image::Type Image::GetType() const
{
    return mData.mDescriptor.GetType();
}

/**
  \brief Gets the byte order of the pixel data.
  \return  ENDIAN_BIG or ENDIAN_LITTLE.
*/
// 0x83445048
inline Image::Endianness Image::GetEndianness() const
{
    return mData.mDescriptor.GetEndianness();
}

/**
  \brief Tells whether the pixel data has a byte order.
  \param endianness  The order to test for (absolute, or relative to the host or target).
  \return            True when the data is in that order.
*/
// 0x8345BAB8
inline bool Image::QueryEndiannessIs(Image::Endianness endianness) const
{
    return mData.mDescriptor.QueryEndiannessIs(endianness);
}

/**
  \brief Gets the alignment of the image's surfaces.
  \return  The alignment in bytes.
*/
// 0x83445058
inline unsigned int Image::GetAlignment() const
{
    return mData.mDescriptor.GetAlignment();
}

/**
  \brief Gets the pitch of a mipmap level.
  \param mipmaplevel  The mipmap level.
  \return             The pitch in bytes.
*/
// 0x8346DF00
inline unsigned int Image::GetPitch(unsigned int mipmaplevel) const
{
    // The game's copy has Descriptor::GetPitch inlined (the library was built as one unit).
    return mData.mDescriptor.GetPitch(mipmaplevel);
}

/**
  \brief Gets the width of a mipmap level.
  \param mipmapLevel  The mipmap level.
  \return             The width in pixels (at least 1).
*/
// 0x82EF4D70
inline unsigned int Image::GetWidth(unsigned int mipmapLevel) const
{
    const unsigned int width = mData.mDescriptor.GetWidth() >> mipmapLevel;

    return (width > 1) ? width : 1;
}

/**
  \brief Gets the height of a mipmap level.
  \param mipmapLevel  The mipmap level.
  \return             The height in pixels (at least 1).
*/
// 0x82EF4D98
inline unsigned int Image::GetHeight(unsigned int mipmapLevel) const
{
    const unsigned int height = mData.mDescriptor.GetHeight() >> mipmapLevel;

    return (height > 1) ? height : 1;
}

/**
  \brief Gets the depth of a mipmap level: the slices of a volume halve with each level, any other
         type keeps its count.
  \param mipmapLevel  The mipmap level.
  \return             The number of volume slices (at least 1).
*/
// 0x8345BAC0
inline unsigned int Image::GetNumVolumeSlices(unsigned int mipmapLevel) const
{
    if (mData.mDescriptor.GetType() == VOLUME)
    {
        const unsigned int numVolumeSlices = mData.mDescriptor.GetNumVolumeSlices() >> mipmapLevel;

        return (numVolumeSlices > 1) ? numVolumeSlices : 1;
    }

    return mData.mDescriptor.GetNumVolumeSlices();
}

/**
  \brief Gets the number of cube faces (the same at every mipmap level).
  \return  6 for a cube map, 1 for any other type.
*/
// 0x83445060
inline unsigned int Image::GetNumCubeFaces(unsigned int /* mipmapLevel */) const
{
    return mData.mDescriptor.GetNumCubeFaces();
}

/**
  \brief Gets the number of mipmap levels.
  \return  The number of levels, the top level included.
*/
// 0x82EE5BB8
inline unsigned int Image::GetNumMipmapLevels() const
{
    return mData.mDescriptor.GetNumMipmapLevels();
}

/**
  \brief Gets the pixel format.
  \return  The format.
*/
// 0x82EE5BC8
inline Image::Format Image::GetFormat() const
{
    return mData.mDescriptor.GetFormat();
}

/**
  \brief Gets the number of entries in each palette.
  \return  The number of entries.
*/
// 0x83445078
inline unsigned int Image::GetNumPaletteEntries() const
{
    return mData.mDescriptor.GetNumPaletteEntries();
}

/**
  \brief Gets the format of the palette entries.
  \return  The format (FORMAT_NA for an image without a palette).
*/
// 0x83445080
inline Image::Format Image::GetPaletteFormat() const
{
    return mData.mDescriptor.GetPaletteFormat();
}

/**
  \brief Gets the number of palettes.
  \return  The number of palettes.
*/
// 0x83445088
inline unsigned int Image::GetNumPalettes() const
{
    return mData.mDescriptor.GetNumPalettes();
}

/**
  \brief Tells whether the image is locked for writing.
  \return  True while a write lock is held.
*/
// 0x83445090
inline bool Image::IsLockedForWrite() const
{
    return (mData.mFlags & ISWRITELOCKED) != 0;
}

/**
  \brief Tells whether the image owns its palette (and frees it).
  \return  True when the palette is owned.
*/
// 0x834450A0
inline bool Image::IsPaletteOwned() const
{
    return (mData.mFlags & ISPALETTEOWNED) != 0;
}

/**
  \brief Tells whether the image owns its pixel buffer (and frees it).
  \return  True when the pixel buffer is owned.
*/
// 0x834450B0
inline bool Image::IsPixelBufferOwned() const
{
    return (mData.mFlags & ISPIXELBUFOWNED) != 0;
}

/**
  \brief Tells whether the descriptor describes an image: a size and a format.
  \return  True when width, height and format are all set.
*/
// 0x834450C0
inline bool Image::IsDescriptorValid() const
{
    return (mData.mDescriptor.GetWidth() != 0) &&
           (mData.mDescriptor.GetHeight() != 0) &&
           (mData.mDescriptor.GetFormat() != FORMAT_NA);
}

/**
  \brief Sets or clears a state flag.
  \param flag   The flag.
  \param value  True to set it, false to clear it.
*/
// 0x834450F8
inline void Image::SetFlag(Image::Flags flag, bool value)
{
    if (value)
    {
        mData.mFlags |= flag;
    }
    else
    {
        mData.mFlags &= ~flag;
    }
}

/**
  \brief Gets the descriptor, for changing it.
  \return  The descriptor.
*/
// 0x82EE5BD8
inline Image::Descriptor &Image::GetImageDescriptor()
{
    return mData.mDescriptor;
}

/**
  \brief Gets the descriptor.
  \return  The descriptor.
*/
// 0x82EE5BE0
inline const Image::Descriptor &Image::GetImageDescriptor() const
{
    return mData.mDescriptor;
}

/**
  \brief Locks a mipmap level of the active cube face.
  \param lockFlags    LOCK_READ, LOCK_WRITE or LOCK_READWRITE, optionally with LOCK_NONCOHERENT.
  \param lockedImage  Receives the locked pixels and palette.
  \param mipmaplevel  The mipmap level.
  \return             The result of the four-parameter Lock.
*/
// 0x83486880
inline int Image::Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmaplevel)
{
    return Lock(lockFlags, lockedImage, mipmaplevel, static_cast<Image::CubeFaces>(mData.mActiveFace));
}

/**
  \brief Locks a mipmap level of the active cube face of a const image.
  \param lockFlags    LOCK_READ, LOCK_WRITE or LOCK_READWRITE, optionally with LOCK_NONCOHERENT.
  \param lockedImage  Receives the locked pixels and palette.
  \param mipmaplevel  The mipmap level.
  \return             The result of the four-parameter Lock.
*/
// 0x8340BC08
inline int Image::Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmaplevel) const
{
    return Lock(lockFlags, lockedImage, mipmaplevel, static_cast<Image::CubeFaces>(mData.mActiveFace));
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGE_INL_H
