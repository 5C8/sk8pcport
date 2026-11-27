// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers private to the pixel movers (source/pixelmover/from*.cpp): the destination format / mover
/// pairs of the conversion tables, and the bit-field helpers that widen, narrow and extract channel
/// bits of packed texels.

#ifndef SOURCE_PIXELMOVER_PRIVATE_PIXELMOVER_H
#define SOURCE_PIXELMOVER_PRIVATE_PIXELMOVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/scalar.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// One entry of a source format's conversion table: a destination format and the mover (pixel or
/// image mover) that converts to it. A default-constructed entry (FORMAT_NA, no mover) ends a table.
struct ImageFormatMoverPair
{
    Image::Format dstFormat;
    MoverContainer dstMover;

    // 0x834453B0
    ImageFormatMoverPair()
    : dstFormat(Image::FORMAT_NA)
    , dstMover(NULL)
    {
    }

    // 0x834453C8
    ImageFormatMoverPair(const Image::Format &inDstFormat, int (*mover)(void *, const void *, unsigned int))
    : dstFormat(inDstFormat)
    , dstMover(mover)
    {
    }

    // 0x834453E0
    ImageFormatMoverPair(const Image::Format &inDstFormat, rw::ResourceDescriptor (*getResourceDescriptor)(const Image &, const Image &), int (*mover)(const rw::Resource &, Image &, const Image &), bool inPlace)
    : dstFormat(inDstFormat)
    , dstMover(getResourceDescriptor, mover, inPlace)
    {
    }
};

/// The conversion table of one source format (an Image::Format value): its destination formats
/// with their movers, and their count. Each format's pixel mover module defines its specialization's
/// members; DefaultConverterFactory looks them up by format.
template <int FORMAT>
struct MoverInfo
{
    static ImageFormatMoverPair DestinationMovers[];
    static unsigned int NumDestinationMovers;
};

/// Converts numPixels pixels of format SRC at in to format DST at out (both Image::Format values);
/// returns 0. Each format's pixel mover module specializes it for the formats it converts to.
template <int SRC, int DST>
int PixelMover(void *out, const void *in, unsigned int numPixels);

/**
  \brief Widens an unsigned field of FROM bits to TO bits by repeating its bit pattern downwards
         (5-bit 0x1F becomes 8-bit 0xFF, 0x10 becomes 0x84), so that zero and full scale stay exact.
  \param x  The field, in the low FROM bits.
  \return   The field widened to TO bits.
*/
// 0x8345AAD0: <1,4>
// 0x8345AB10: <1,8>
// 0x8345AB50: <2,8>
// 0x8345ABF0: <4,5>
// 0x8345AC00: <4,6>
// 0x8345ABA0: <4,8>
// 0x8345ABB8: <4,24>
// 0x8345AB38: <5,6>
// 0x8345A150: <5,8>
// 0x8345A168: <6,8>
// 0x8345AC68: <8,10>
// 0x8345AC48: <8,16>
// 0x8345AC30: <8,24>
template <int FROM, int TO>
inline unsigned int rwGrowBits(unsigned int x)
{
    // The field moves to the top of the TO bits and is copied down FROM bits at a time while more
    // than FROM low bits are still empty; the last copy fills the rest (and drops what falls off).
    // bitsLeft counts the empty low bits beyond that last copy. The guarded do-while is the form
    // the binary has: a plain while/for loop of one-bit steps (<1,4>, <1,8>) is fully unrolled.
    unsigned int result = x << (TO - FROM);
    int bitsLeft = TO - FROM - FROM;
    if (bitsLeft > 0)
    {
        do
        {
            result |= result >> FROM;
            bitsLeft -= FROM;
        } while (bitsLeft > 0);
    }
    return result | (result >> FROM);
}

/**
  \brief Narrows an unsigned field of FROM bits to its TO most significant bits.
  \param x  The field, in the low FROM bits.
  \return   The field narrowed to TO bits.
*/
// 0x8345AB00: <5,4>
// 0x8345AE70: <6,4>
// 0x8345AC58: <8,1>
// 0x8345AC60: <8,2>
// 0x8345A1D0: <8,4>
// 0x8345A180: <8,5>
// 0x8345A188: <8,6>
// 0x8345AB80: <10,8>
// 0x8345AAC0: <16,8>
template <int FROM, int TO>
inline unsigned int rwShrinkBits(unsigned int x)
{
    return x >> (FROM - TO);
}

/**
  \brief Extracts a bit field of a packed texel.
  \param x  The packed texel.
  \return   The COUNT bits whose highest bit is bit HIGHBIT of x, moved down to bit 0.
*/
// 0x8345ABB0: <3,4>
// 0x8345A178: <4,5>
// 0x8345AB98: <7,4>
// 0x8345AC28: <7,8>
// 0x8345AB08: <9,5>
// 0x8345AB90: <9,10>
// 0x8345A160: <10,6>
// 0x8345ABE8: <11,4>
// 0x8345AAF8: <14,5>
// 0x8345AAC8: <15,1>
// 0x8345ABE0: <15,4>
// 0x8345A148: <15,5>
// 0x8345AE68: <15,6>
// 0x8345AC20: <15,8>
// 0x8345AB88: <19,10>
// 0x8345AE88: <22,23>
// 0x8345AC18: <23,8>
// 0x8345AB78: <29,10>
// 0x8345AE80: <30,8>
// 0x8345AE78: <31,1>
// 0x8345AB48: <31,2>
// 0x8345AC10: <31,8>
template <int HIGHBIT, int COUNT>
inline unsigned int rwSelectBits(unsigned int x)
{
    return (x >> (HIGHBIT + 1 - COUNT)) & ((1u << COUNT) - 1);
}

/**
  \brief Converts a float channel to an unsigned field of BITS bits: clamped to [0, 1], scaled to
         the field's maximum and rounded to nearest.
  \param x  The channel.
  \return   The field, in the low BITS bits, as a T.
*/
// not in the binary: always inlined into the float pixel movers (froma32r32g32b32f.cpp), whose
// code it reproduces. The result type matters: converted straight to a byte, the rounded value
// skips the round to single precision that a conversion to unsigned int does.
template <typename T, int BITS>
inline T rwRealToBits(float x)
{
    return static_cast<T>(
        rw::math::fpu::Round(rw::math::fpu::Clamp(x, 0.0f, 1.0f) * static_cast<float>((1 << BITS) - 1)));
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // SOURCE_PIXELMOVER_PRIVATE_PIXELMOVER_H
