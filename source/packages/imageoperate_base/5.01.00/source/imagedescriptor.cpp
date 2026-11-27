// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The out-of-line members of rw::graphics::imageoperate::Image::Descriptor: comparison, the pitch
/// of a mipmap level, the byte order of the pixel data (query and set), and two descriptor tests.
///
/// The asserts pass __LINE__: the functions that have them sit on their lines of the original
/// source (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"

namespace rw {
namespace graphics {
namespace imageoperate {



























/**
  \brief Compares two descriptors by size and format: the other fields (pitch, alignment, type,
         mipmap levels, palette, byte order) are not compared.
  \param other  The descriptor to compare with.
  \return       True for the same descriptor, or the same width, height and format.
*/
// 0x83447E10
bool Image::Descriptor::operator==(const Image::Descriptor &other)
{
    if (this == &other)
    {
        return true;
    }

    return (mWidth == other.mWidth) && (mHeight == other.mHeight) && (mFormat == other.mFormat);
}
/**
  \brief The negation of operator==: a different width, height or format.
  \param other  The descriptor to compare with.
  \return       True when the width, height or format differ.
*/
// 0x83447E68
bool Image::Descriptor::operator!=(const Image::Descriptor &other)
{
    if (this == &other)
    {
        return false;
    }

    return (mWidth != other.mWidth) || (mHeight != other.mHeight) || (mFormat != other.mFormat);
}




/**
  \brief Gets the pitch of a mipmap level: the descriptor's pitch for the top level when one is
         set, otherwise the format's default pitch for the level's width.
  \param mipmapLevel  The mipmap level.
  \return             The pitch in bytes.
*/
// 0x8345D270
unsigned int Image::Descriptor::GetPitch(unsigned int mipmapLevel) const
{
    // A pitch that is set applies to the top level only.
    if ((mPitch == 0) || (mipmapLevel != 0))
    {
        return ImageFormatInfo::GetPitch(mFormat, mWidth, mipmapLevel);
    }

    return mPitch;
}












/**
  \brief Tells whether the pixel data is in a byte order: the host and target orders are
         big-endian (the Xbox 360 CPU and GPU), ENDIAN_FORCE never matches.
  \param endianness  The byte order to test for.
  \return            True when the pixel data is in that order.
*/
// 0x83447EC0
bool Image::Descriptor::QueryEndiannessIs(Image::Endianness endianness) const
{
    // The order the pixel data is in now: big-endian when INTERNALFLAG_ISBIGENDIAN is set.
    const Image::Endianness currentEndianness = GetEndianness();

    switch (endianness)
    {
    case ENDIAN_HOST:
    case ENDIAN_HOST_GPU:
    case ENDIAN_TARGET:
    case ENDIAN_TARGET_GPU:
        // Host and target are big-endian.
        return currentEndianness == ENDIAN_BIG;

    case ENDIAN_LITTLE:
    case ENDIAN_BIG:
        return currentEndianness == endianness;

    case ENDIAN_FORCE:
        // ENDIAN_FORCE asks SetEndianness to swap the order; it is not an order the data can
        // be in.
        break;

    default:
        // Any other value is not an Image::Endianness (a cast or uninitialized value in the
        // caller).
        rwASSERTM(0, ("Endianness parameter is invalid"));
        break;
    }

    return false;
}










/**
  \brief Sets the byte order of the pixel data (only the descriptor's flag: the pixels are not
         swapped). The host and target orders set big-endian, ENDIAN_FORCE the opposite of the
         current order; an invalid value asserts and sets big-endian.
  \param endianness  The byte order.
*/
// 0x83447FA8
void Image::Descriptor::SetEndianness(Image::Endianness endianness)
{
    // The absolute order to set (the Xbox 360 CPU and GPU are big-endian).
    Image::Endianness realEndianness;

    switch (endianness)
    {
    case ENDIAN_HOST:
    case ENDIAN_HOST_GPU:
    case ENDIAN_TARGET:
    case ENDIAN_TARGET_GPU:
        realEndianness = ENDIAN_BIG;
        break;

    case ENDIAN_LITTLE:
    case ENDIAN_BIG:
        realEndianness = endianness;
        break;

    case ENDIAN_FORCE:
        realEndianness = (GetEndianness() == ENDIAN_BIG) ? ENDIAN_LITTLE : ENDIAN_BIG;
        break;

    default:
        rwASSERTM(0, ("Endianness parameter is invalid"));
        realEndianness = ENDIAN_BIG;
        break;
    }

    if (realEndianness == ENDIAN_BIG)
    {
        mFlags |= INTERNALFLAG_ISBIGENDIAN;
    }
    else
    {
        rwASSERT(realEndianness == Image::ENDIAN_LITTLE);
        mFlags &= ~INTERNALFLAG_ISBIGENDIAN;
    }
}












/**
  \brief Tells whether the image has a palette format.
  \return  True when the palette format is not FORMAT_NA.
*/
// 0x834480F0
bool Image::Descriptor::IsPaletted() const
{
    return mPaletteFormat != FORMAT_NA;
}










/**
  \brief Tells whether the pitch is the format's default (no pitch set).
  \return  True when the pitch is 0.
*/
// 0x83448108
bool Image::Descriptor::IsDefaultPitch() const
{
    return mPitch == 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
