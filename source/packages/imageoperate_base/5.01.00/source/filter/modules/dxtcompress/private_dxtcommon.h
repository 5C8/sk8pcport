// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DXT helpers shared by the DXT compressor and the DXT pixel movers: conversion between R5G6B5 and
/// A8R8G8B8 colours, decoding of the colour palette of a DXT colour block and of the alpha palette of
/// a DXT5 alpha block, and the conversion between a DXTn format and its byte-swapped variant.
///
/// ImageMover_DXT_to_DXT_SWAPPED asserts with __LINE__: the functions sit on their lines of the
/// original header (the PDB's), so the line numbers are the ones the game passes.

#ifndef SOURCE_FILTER_MODULES_DXTCOMPRESS_PRIVATE_DXTCOMMON_H
#define SOURCE_FILTER_MODULES_DXTCOMPRESS_PRIVATE_DXTCOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/result.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/psdmeta.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Compresses one 4x4 block of A8R8G8B8 texels into a DXTn or DXN block (dxtcommon.cpp).
  \param format   The DXT format of the block.
  \param out      Where the compressed block (8 or 16 bytes) is written.
  \param in       The top left texel of the block.
  \param inPitch  The distance in bytes between two rows of texels in in.
*/
void RwDxtCompress(const Image::Format &format, void **out, const ArgbTemplate<unsigned char, unsigned int, 255> *in, unsigned int inPitch);

/**
  \brief Builds a whole 4x4 block from a partial one at the right or bottom edge of an image
         (dxtcommon.cpp): copies its width x height texels and fills the rest of the block with
         their average colour.
  \param outBlock  The 4x4 block to fill.
  \param outPitch  The distance in bytes between two rows of outBlock.
  \param in        The top left texel of the partial block.
  \param inPitch   The distance in bytes between two rows of texels in in.
  \param width     The number of texel columns of the partial block (at most 4).
  \param height    The number of texel rows of the partial block (at most 4).
*/
void RwDxtExpandToBlockSize(ArgbTemplate<unsigned char, unsigned int, 255> *outBlock, unsigned int outPitch, const ArgbTemplate<unsigned char, unsigned int, 255> *in, unsigned int inPitch, unsigned int width, unsigned int height);





























































































/**
  \brief Expands an R5G6B5 colour to an opaque A8R8G8B8 one. The top bits of each channel are
         repeated in its new low bits, so that full intensity (0x1F, 0x3F) becomes 0xFF.
  \param out  Receives the colour.
  \param in   The colour: red in bits 15 to 11, green in bits 10 to 5, blue in bits 4 to 0.
*/
// 0x83460FA0
inline void RwR5G6B5ToA8R8G8B8(ArgbTemplate<unsigned char, unsigned int, 255> &out, const unsigned short &in)
{
    const unsigned int red = (in >> 11) << 3;
    const unsigned int green = ((in >> 5) & 0x3F) << 2;
    const unsigned int blue = (in & 0x1F) << 3;

    out.Set(255, red | (red >> 5), green | (green >> 6), blue | (blue >> 5));
}



/**
  \brief Reduces an A8R8G8B8 colour to R5G6B5 by dropping the low bits of each channel (and alpha).
  \param out  Receives the colour: red in bits 15 to 11, green in bits 10 to 5, blue in bits 4 to 0.
  \param in   The colour.
*/
// 0x83460FE0
inline void A8R8G8B8ToRwR5G6B5(unsigned short &out, const ArgbTemplate<unsigned char, unsigned int, 255> &in)
{
    out = static_cast<unsigned short>(((in.GetR() >> 3) << 11) | ((in.GetG() >> 2) << 5) | (in.GetB() >> 3));
}




/**
  \brief Decodes the palette of a DXT colour block: its two colours and the two between them. With
         col0 < col1 the block has three colours and transparent black (the DXT1 one-bit alpha
         mode), otherwise four opaque colours.
  \param outCols     Receives the four colours.
  \param colorBlock  The colour block.
*/
// 0x83461010
inline void RwColorBlockDxtChoices(ArgbTemplate<unsigned char, unsigned int, 255> *const &outCols, const DxtBlock::ColorBlock &colorBlock)
{
    RwR5G6B5ToA8R8G8B8(outCols[0], colorBlock.col0);
    RwR5G6B5ToA8R8G8B8(outCols[1], colorBlock.col1);

    const bool hasAlpha = colorBlock.col0 < colorBlock.col1;

    if (!hasAlpha)
    {
        // Four colours: the points a third and two thirds of the way from colour 0 to colour 1.
        outCols[2].Set(255,
                       2 * outCols[0].GetR() / 3 + outCols[1].GetR() / 3,
                       2 * outCols[0].GetG() / 3 + outCols[1].GetG() / 3,
                       2 * outCols[0].GetB() / 3 + outCols[1].GetB() / 3);
        outCols[3].Set(255,
                       outCols[0].GetR() / 3 + 2 * outCols[1].GetR() / 3,
                       outCols[0].GetG() / 3 + 2 * outCols[1].GetG() / 3,
                       outCols[0].GetB() / 3 + 2 * outCols[1].GetB() / 3);
    }
    else
    {
        // Three colours: the midpoint, then transparent black.
        outCols[2].Set(255,
                       (outCols[0].GetR() >> 1) + (outCols[1].GetR() >> 1),
                       (outCols[0].GetG() >> 1) + (outCols[1].GetG() >> 1),
                       (outCols[0].GetB() >> 1) + (outCols[1].GetB() >> 1));
        outCols[3].Set(0, 0, 0, 0);
    }
}










/**
  \brief Decodes the palette of a DXT5 alpha block: its two alphas and six between them in steps of
         a seventh (when alpha0 > alpha1), or four in steps of a fifth followed by 0 and 255.
  \param outAlphas   Receives the eight alphas.
  \param alphaBlock  The alpha block.
*/
// 0x8344E348
inline void RwDxt5AlphaBlockDxtChoices(unsigned char *const &outAlphas, const DxtBlock::Dxt5AlphaBlock &alphaBlock)
{
    if (alphaBlock.alpha0 > alphaBlock.alpha1)
    {
        outAlphas[0] = alphaBlock.alpha0;
        outAlphas[1] = alphaBlock.alpha1;
        outAlphas[2] = static_cast<unsigned char>((6 * alphaBlock.alpha0 + 1 * alphaBlock.alpha1 + 3) / 7);
        outAlphas[3] = static_cast<unsigned char>((5 * alphaBlock.alpha0 + 2 * alphaBlock.alpha1 + 3) / 7);
        outAlphas[4] = static_cast<unsigned char>((4 * alphaBlock.alpha0 + 3 * alphaBlock.alpha1 + 3) / 7);
        outAlphas[5] = static_cast<unsigned char>((3 * alphaBlock.alpha0 + 4 * alphaBlock.alpha1 + 3) / 7);
        outAlphas[6] = static_cast<unsigned char>((2 * alphaBlock.alpha0 + 5 * alphaBlock.alpha1 + 3) / 7);
        outAlphas[7] = static_cast<unsigned char>((1 * alphaBlock.alpha0 + 6 * alphaBlock.alpha1 + 3) / 7);
    }
    else
    {
        outAlphas[0] = alphaBlock.alpha0;
        outAlphas[1] = alphaBlock.alpha1;
        outAlphas[2] = static_cast<unsigned char>((4 * alphaBlock.alpha0 + 1 * alphaBlock.alpha1 + 2) / 5);
        outAlphas[3] = static_cast<unsigned char>((3 * alphaBlock.alpha0 + 2 * alphaBlock.alpha1 + 2) / 5);
        outAlphas[4] = static_cast<unsigned char>((2 * alphaBlock.alpha0 + 3 * alphaBlock.alpha1 + 2) / 5);
        outAlphas[5] = static_cast<unsigned char>((1 * alphaBlock.alpha0 + 4 * alphaBlock.alpha1 + 2) / 5);
        outAlphas[6] = 0;
        outAlphas[7] = 255;
    }
}


/**
  \brief Converts an image between a DXTn format and its byte-swapped variant DXTn_SWAPPED.
  \param out  The output image, with the input's dimensions, mipmap levels and type; it gets
              outFormat and no palette.
  \param in   The input image.
  \return     0.
*/
// 0x83484448: ImageMover_DXT_to_DXT_SWAPPED<Image::FORMAT_DXT1_SWAPPED> (0x83484868 <FORMAT_DXT2_SWAPPED>,
//     0x83484C88 <FORMAT_DXT3_SWAPPED>, 0x834850A8 <FORMAT_DXT3>, 0x834854C8 <FORMAT_DXT4_SWAPPED>,
//     0x834858E8 <FORMAT_DXT5_SWAPPED>, 0x83485D08 <FORMAT_DXT5>)
template <Image::Format outFormat>
int ImageMover_DXT_to_DXT_SWAPPED(const rw::Resource &, Image &out, const Image &in)
{
    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // DXTn and DXTn_SWAPPED differ only in the byte order of the 16-bit words their blocks are made
    // of: the output keeps the input's size and layout and gets the input's pixels with the bytes of
    // every word swapped. The input may share the output's pixels. The resource (the conversion's
    // work memory) is not used.
    rwASSERT(out.GetWidth() == in.GetWidth());
    rwASSERT(out.GetHeight() == in.GetHeight());
    rwASSERT(out.GetNumMipmapLevels() == in.GetNumMipmapLevels());
    rwASSERT(out.GetType() == in.GetType());
    rwASSERT(out.GetNumVolumeSlices() == in.GetNumVolumeSlices());

    out.GetImageDescriptor().SetFormat(outFormat);
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.SetPalette(NULL);
    result = in.Lock(Image::LOCK_READ, inLock, 0, Image::CUBEFACES_FIRST);
    rwASSERT(RW_SUCCEEDED(result));
    result = out.Lock(Image::LOCK_WRITE, outLock, 0, Image::CUBEFACES_FIRST);
    rwASSERT(RW_SUCCEEDED(result));
    // The pixels are copied as one block.
    rwASSERTM(inLock.pitch == outLock.pitch, ("Change in pitch not yet supported for this conversion"));

    const unsigned int pixelBufferSize = in.GetPixelBufferSize();

    if (inLock.pixels != outLock.pixels)
    {
        RwMemcpy(outLock.pixels, inLock.pixels, pixelBufferSize);
    }

    // Swap the bytes of every 16-bit word, in place in the output.
    unsigned short *words = static_cast<unsigned short *>(outLock.pixels);

    for (unsigned int i = 0; i < pixelBufferSize / 2; ++i)
    {
        words[i] = static_cast<unsigned short>((words[i] << 8) | (words[i] >> 8));
    }

    in.Unlock(inLock);
    out.Unlock(outLock);

    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // SOURCE_FILTER_MODULES_DXTCOMPRESS_PRIVATE_DXTCOMMON_H
