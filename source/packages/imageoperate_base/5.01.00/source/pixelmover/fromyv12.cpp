// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The YV12 image mover: planar YUV 4:2:0 (a Y plane, then V and U planes at half width and half
/// height) to A8R8G8B8, and the table of YV12's movers.

#include "eabase/eabase.h"
#include "rw/core/base/ostypes.h"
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

/**
  \brief Converts a YV12 image to A8R8G8B8 (the reverse of ImageMover_A8R8G8B8_to_YV12_apply).
  \param out  The output image, with the input's dimensions, mipmap levels and type; it gets
              FORMAT_A8R8G8B8 and no palette. Only red, green and blue are written.
  \param in   The input image (YV12).
  \return     0.
*/
// 0x8348CE90
int ImageMover_YV12_to_A8R8G8B8(const rw::Resource &, Image &out, const Image &in)


{
    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // Every 2 x 2 block of output texels shares the U and V of the block. Every level locks
    // mipmap level 0 and is read and written at its start, as the YV12 writer does. The
    // resource (the conversion's work memory) is not used.









    rwASSERT(out.GetWidth() == in.GetWidth());
    rwASSERT(out.GetHeight() == in.GetHeight());
    rwASSERT(in.GetFormat() == Image::FORMAT_YV12);
    rwASSERT(out.GetNumMipmapLevels() == in.GetNumMipmapLevels());
    rwASSERT(out.GetType() == in.GetType());
    rwASSERT(out.GetNumVolumeSlices() == in.GetNumVolumeSlices());
    out.GetImageDescriptor().SetFormat(Image::FORMAT_A8R8G8B8);
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.SetPalette(NULL);

    for (unsigned int mipLevel = 0; mipLevel < in.GetNumMipmapLevels(); ++mipLevel)
    {
        result = in.Lock(Image::LOCK_READ, inLock, 0, in.GetActiveFace());



        rwASSERT(RW_SUCCEEDED(result));
        result = out.Lock(Image::LOCK_WRITE, outLock, 0, out.GetActiveFace());
        rwASSERT(RW_SUCCEEDED(result));
        const unsigned int width = rw::math::fpu::Max(in.GetWidth(0) >> mipLevel, 1u);
        const unsigned int height = rw::math::fpu::Max(in.GetHeight(0) >> mipLevel, 1u);
        const uint8_t *inSlice = static_cast<const uint8_t *>(inLock.pixels);
        uint8_t *outSlice = static_cast<uint8_t *>(outLock.pixels);
        for (unsigned int volumeSlice = 0; volumeSlice < inLock.volumeDepth; ++volumeSlice)
        {
            // YV12: the Y plane, then the V and U planes at half width and height, each plane
            // starting on a multiple of the output pitch (as the writer lays them out).
            const unsigned int halfWidth = width >> 1;
            const unsigned int halfHeight = height >> 1;
            const uint8_t *yRow0 = inSlice;
            const uint8_t *yRow1 = inSlice + width;
            uint8_t *outRow = outSlice;
            const unsigned int vOffset = rw::SizeAlign(width * height, outLock.pitch);
            const uint8_t *vPlane = inSlice + vOffset;
            const unsigned int uOffset = rw::SizeAlign(vOffset + halfWidth * halfHeight, outLock.pitch);
            const uint8_t *uPlane = inSlice + uOffset;
            for (unsigned int y = 0; y < halfHeight; ++y)
            {
                Argb *dest0 = reinterpret_cast<Argb *>(outRow);
                Argb *dest1 = reinterpret_cast<Argb *>(outRow + outLock.pitch);
                for (unsigned int x = 0; x < halfWidth; ++x)
                {
                    rw::graphics::RwYUV yuv00;
                    rw::graphics::RwYUV yuv01;
                    rw::graphics::RwYUV yuv10;
                    rw::graphics::RwYUV yuv11;
                    yuv00.Y = *yRow0++;
                    yuv01.Y = *yRow0++;
                    yuv10.Y = *yRow1++;
                    yuv11.Y = *yRow1++;
                    yuv00.U = yuv01.U = yuv10.U = yuv11.U = *uPlane++;
                    yuv00.V = yuv01.V = yuv10.V = yuv11.V = *vPlane++;
                    (dest0++)->FromYUV(yuv00);
                    (dest0++)->FromYUV(yuv01);
                    (dest1++)->FromYUV(yuv10);
                    (dest1++)->FromYUV(yuv11);
                }
                outRow += 2 * outLock.pitch;
                yRow0 += width;
                yRow1 += width;
            }
            // Both images step by the input's slice offset.
            inSlice += inLock.sliceOffset;
            outSlice += inLock.sliceOffset;
        }
        in.Unlock(inLock);
        out.Unlock(outLock);
    }
    return 0;
}

/// The formats YV12 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844946E8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_YV12>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, NULL, ImageMover_YV12_to_A8R8G8B8, false),
};

/// The number of entries of MoverInfo<Image::FORMAT_YV12>::DestinationMovers.
// 0x84493544
template <>
unsigned int MoverInfo<Image::FORMAT_YV12>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_YV12>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
