// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The INDEX32 pixel and image movers: 32 bit palette indices to A8R8G8B8 and A32R32G32B32F
/// (through the A8R8G8B8 palette, as image movers) and to the smaller index formats.

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/argb.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/result.h"
#include "rw/math/fpu/scalar.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An A8R8G8B8 texel: alpha, red, green and blue bytes in memory.
typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

/// An A32R32G32B32F texel: blue, green, red and alpha floats in memory.
typedef ArgbTemplate<float, rw::int128_t, 1> ArgbReal;

/// The result of the INDEX32 image movers when the two images differ in size.
enum
{
    kResultDimensionMismatch = -2015
};

/**
  \brief Converts an INDEX32 image to A8R8G8B8 through its A8R8G8B8 palette.
  \param out  The output image (the input's size and mipmap levels); it gets FORMAT_A8R8G8B8 and
              no palette.
  \param in   The input image (INDEX32 with an A8R8G8B8 palette).
  \return     0, kResultDimensionMismatch when the images differ in size, or the Lock error.
*/
// 0x834808A8
int ImageMover_INDEX32_to_A8R8G8B8(const rw::Resource &, Image &out, const Image &in)
{
    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // The resource (the conversion's work memory) is not used.

    if (out.GetWidth() != in.GetWidth() || out.GetHeight() != in.GetHeight())
    {











        rwCHANNELPRINTF(NULL, ("Image dimensions must be identical."));
        return kResultDimensionMismatch;
    }
    rwASSERT(in.GetFormat() == Image::FORMAT_INDEX32);
    rwASSERT(in.GetPaletteFormat() == Image::FORMAT_A8R8G8B8);
    rwASSERT(in.GetNumPaletteEntries() > 0);
    rwASSERT(in.GetNumMipmapLevels() == out.GetNumMipmapLevels());
    out.GetImageDescriptor().SetFormat(Image::FORMAT_A8R8G8B8);
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.GetImageDescriptor().SetNumPaletteEntries(0);
    out.SetPalette(NULL);

    for (unsigned int mipLevel = 0; mipLevel < in.GetNumMipmapLevels(); ++mipLevel)
    {
        result = in.Lock(Image::LOCK_READ, inLock, mipLevel, Image::CUBEFACES_FIRST);
        if (RW_FAILED(result))
        {
            return result;
        }
        result = out.Lock(Image::LOCK_WRITE, outLock, mipLevel, Image::CUBEFACES_FIRST);
        if (RW_FAILED(result))
        {
            in.Unlock(inLock);
            return result;
        }
        const unsigned int width = rw::math::fpu::Max(in.GetWidth(0) >> mipLevel, 1u);
        const unsigned int height = rw::math::fpu::Max(in.GetHeight(0) >> mipLevel, 1u);
        const unsigned int numVolumeSlices = inLock.volumeDepth;
        const Argb *palette = static_cast<const Argb *>(in.GetPalette());
        const unsigned int numPaletteEntries = in.GetNumPaletteEntries();
        uint8_t *outSlice = static_cast<uint8_t *>(outLock.pixels);
        const uint8_t *inSlice = static_cast<const uint8_t *>(inLock.pixels);
        const unsigned int inPitch = inLock.pitch;
        const unsigned int outPitch = outLock.pitch;
        for (unsigned int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
        {
            const uint8_t *inRow = inSlice;
            uint8_t *outRow = outSlice;
            for (unsigned int y = 0; y < height; ++y)
            {
                const uint32_t *indices = reinterpret_cast<const uint32_t *>(inRow);
                Argb *dest = reinterpret_cast<Argb *>(outRow);
                for (unsigned int x = 0; x < width; ++x)
                {
                    const uint32_t index = indices[x];
                    if (index < numPaletteEntries)
                    {
                        dest[x] = palette[index];
                    }
                    else
                    {

                        rwCHANNELPRINTF(NULL, ("Image contains invalid index at [x=%u,y=%u]", x, y));
                        dest[x] = Argb(0u);
                    }
                }

                inRow += inPitch;
                outRow += outPitch;
            }

            inSlice += inLock.sliceOffset;
            outSlice += outLock.sliceOffset;
        }

        in.Unlock(inLock);
        out.Unlock(outLock);
    }
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.GetImageDescriptor().SetNumPaletteEntries(0);
    out.SetPalette(NULL);
    return 0;
}

/// Converts an INDEX32 image to A32R32G32B32F through its A8R8G8B8 palette, like
/// ImageMover_INDEX32_to_A8R8G8B8; returns 0, kResultDimensionMismatch or the Lock error.
// 0x83480CD0
int ImageMover_INDEX32_to_A32R32G32B32F(const rw::Resource &, Image &out, const Image &in)




{
    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // The resource (the conversion's work memory) is not used.

    if (out.GetWidth() != in.GetWidth() || out.GetHeight() != in.GetHeight())
    {












        rwCHANNELPRINTF(NULL, ("Image dimensions must be identical."));
        return kResultDimensionMismatch;
    }
    rwASSERT(in.GetFormat() == Image::FORMAT_INDEX32);
    rwASSERT(in.GetPaletteFormat() == Image::FORMAT_A8R8G8B8);
    rwASSERT(in.GetNumPaletteEntries() > 0);
    rwASSERT(in.GetNumMipmapLevels() == out.GetNumMipmapLevels());
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.GetImageDescriptor().SetFormat(Image::FORMAT_A32R32G32B32F);
    out.GetImageDescriptor().SetNumPaletteEntries(0);
    out.SetPalette(NULL);

    for (unsigned int mipLevel = 0; mipLevel < in.GetNumMipmapLevels(); ++mipLevel)
    {
        result = in.Lock(Image::LOCK_READ, inLock, mipLevel, Image::CUBEFACES_FIRST);
        if (RW_FAILED(result))
        {
            return result;
        }
        result = out.Lock(Image::LOCK_WRITE, outLock, mipLevel, Image::CUBEFACES_FIRST);
        if (RW_FAILED(result))
        {
            in.Unlock(inLock);
            return result;
        }
        const unsigned int width = rw::math::fpu::Max(in.GetWidth(0) >> mipLevel, 1u);
        const unsigned int height = rw::math::fpu::Max(in.GetHeight(0) >> mipLevel, 1u);
        const unsigned int numVolumeSlices = inLock.volumeDepth;
        const Argb *palette = static_cast<const Argb *>(in.GetPalette());
        const unsigned int numPaletteEntries = in.GetNumPaletteEntries();
        const unsigned int outPitch = outLock.pitch;
        uint8_t *outSlice = static_cast<uint8_t *>(outLock.pixels) + (height - 1) * outPitch;
        const unsigned int inPitch = inLock.pitch;
        const uint8_t *inSlice = static_cast<const uint8_t *>(inLock.pixels) + (height - 1) * inPitch;
        for (unsigned int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
        {
            // The texels grow from 4 to 16 bytes and the output may share the input's memory, so
            // every slice is converted from its last texel backwards.
            const uint8_t *inRow = inSlice;
            uint8_t *outRow = outSlice;
            for (unsigned int y = 0; y < height; ++y)
            {
                const uint32_t *index = reinterpret_cast<const uint32_t *>(inRow) + width - 1;
                ArgbReal *dest = reinterpret_cast<ArgbReal *>(outRow) + width - 1;

                for (unsigned int x = 0; x < width; ++x)
                {
                    if (*index < numPaletteEntries)
                    {
                        dest->FromRGBAReal(palette[*index].AsRGBAReal());
                    }
                    else
                    {
                        rwCHANNELPRINTF(NULL, ("Image contains invalid index at [x=%u,y=%u]", x, y));
                        dest->Set(0.0f, 0.0f, 0.0f, 0.0f);
                    }

                    --index;
                    --dest;
                }

                inRow -= inPitch;
                outRow -= outPitch;
            }

            inSlice += inLock.sliceOffset;
            outSlice += outLock.sliceOffset;
        }

        in.Unlock(inLock);
        out.Unlock(outLock);
    }
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.GetImageDescriptor().SetNumPaletteEntries(0);
    out.SetPalette(NULL);
    return 0;
}

/**
  \brief Converts INDEX32 texels to INDEX16 (the low 16 bits of each index).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834573C0
template <>
int PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_INDEX16>(void *out, const void *in, unsigned int numPixels)
{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = static_cast<uint16_t>(*source);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts INDEX32 texels to P4: two indices per byte, the first in the low nibble; an odd
         last pixel is paired with the index after it.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834573F8
template <>
int PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P4>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);
    const unsigned int numPixelsEven = (numPixels + 1) & ~1u;

    for (unsigned int i = 0; i < numPixelsEven; i += 2)
    {
        const unsigned int low = *source++ & 0xF;
        const unsigned int high = *source++ & 0xF;
        *dest = static_cast<uint8_t>(low | (high << 4));
        ++dest;
    }

    return 0;
}

/**
  \brief Converts INDEX32 texels to P4HH: each 4 bit index in the high nibble of a 32 bit texel.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457458
template <>
int PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P4HH>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        dest[i] = source[i] << 28;
    }

    return 0;
}

/**
  \brief Converts INDEX32 texels to P4HL: each 4 bit index in the low nibble of the high byte of
         a 32 bit texel.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457490
template <>
int PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P4HL>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        dest[i] = rwSelectBits<3, 4>(source[i]) << 24;
    }

    return 0;
}

/**
  \brief Converts INDEX32 texels to P8 (the low 8 bits of each index).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834574C8
template <>
int PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = static_cast<uint8_t>(*source);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts INDEX32 texels to P8H: each 8 bit index in the high byte of a 32 bit texel.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457500
template <>
int PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P8H>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // The low byte of the index: byte 3 of the big-endian word.
        dest[i] = static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(&source[i])[3]) << 24;
    }

    return 0;
}

/// The formats INDEX32 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493F68
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_INDEX32>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, NULL, ImageMover_INDEX32_to_A8R8G8B8, true),
    ImageFormatMoverPair(Image::FORMAT_A32R32G32B32F, NULL, ImageMover_INDEX32_to_A32R32G32B32F, true),
    ImageFormatMoverPair(Image::FORMAT_INDEX16, PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_INDEX16>),
    ImageFormatMoverPair(Image::FORMAT_P4, PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P4>),
    ImageFormatMoverPair(Image::FORMAT_P4HH, PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P4HH>),
    ImageFormatMoverPair(Image::FORMAT_P4HL, PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P4HL>),
    ImageFormatMoverPair(Image::FORMAT_P8, PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P8>),
    ImageFormatMoverPair(Image::FORMAT_P8H, PixelMover<Image::FORMAT_INDEX32, Image::FORMAT_P8H>),
};

/// The number of entries of MoverInfo<Image::FORMAT_INDEX32>::DestinationMovers.
// 0x844934FC
template <>
unsigned int MoverInfo<Image::FORMAT_INDEX32>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_INDEX32>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
