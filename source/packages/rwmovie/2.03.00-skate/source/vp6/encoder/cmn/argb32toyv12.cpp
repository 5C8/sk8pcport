// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::ARGB32ToYV12: converts the ARGB32 frames given to the VP6 encoder to YV12 with lookup tables.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the binary's
/// lines, functions on the lines of Skate 2's copy, rwmovie 3.01.01).

#include "argb32toyv12.h"
#include <stddef.h>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "eabase/eabase.h"
#include "rwmovie/renderable.h"
#include "lutbl.h"

namespace rw {
namespace movie {

/// \brief Creates the converter and its frame buffer for frames of the given size (multiples of 16).
// 0x839E1EB8
ARGB32ToYV12::ARGB32ToYV12(EA::Allocator::ICoreAllocator *allocator, unsigned int width, unsigned int height)
{
    mAllocator = allocator;
    mYUVBuffer = NULL;
    AllocateBuffers(width, height);
}

/// \brief Destroys the converter and frees its frame buffer.
// 0x839E1F00
ARGB32ToYV12::~ARGB32ToYV12()
{
    FreeBuffers();
}

// 0x839E19D8
void ARGB32ToYV12::AllocateBuffers(unsigned int width, unsigned int height)
{
    EA_ASSERT_MSG(mAllocator != NULL, "Allocator must be non-null.");
    EA_ASSERT_MSG(width > 0, "Width must be non-zero.");
    EA_ASSERT_MSG(height > 0, "Height must be non-zero.");
    EA_ASSERT_MSG(width == ((width + 15)&0xFFFFFFF0), "Input width must be a multiple of 16.");
    EA_ASSERT_MSG(height == ((height + 15)&0xFFFFFFF0), "Input height must be a multiple of 16.");
    mYUVBuffer = static_cast<unsigned char *>(mAllocator->Alloc((width * height * 3) / 2, "ARGB32->YUV conversion buffer.", EA::Allocator::MEM_PERM));

    YStride = width;
    YWidth = width;
    YHeight = height;
    YBuffer = reinterpret_cast<char *>(mYUVBuffer);
    UBuffer = YBuffer + YWidth * YHeight;
    UVStride = YWidth / 2;
    UVWidth = YWidth / 2;
    UVHeight = YHeight / 2;
    VBuffer = UBuffer + UVWidth * UVHeight;
}

/// \brief Frees the frame buffer.
// 0x839E1BD8
void ARGB32ToYV12::FreeBuffers()
{
    if (mYUVBuffer != NULL)
    {
        mAllocator->Free(mYUVBuffer, 0);
        mYUVBuffer = NULL;
    }
}

/// \brief Converts an ARGB32 frame of the converter's size into its YV12 frame.
// 0x839E1F58
void ARGB32ToYV12::Convert(VideoFrame &frame)
{
    EA_ASSERT_MSG(frame.width == static_cast<uint32_t>(YWidth), "Width of image has changed.");
    EA_ASSERT_MSG(frame.height == static_cast<uint32_t>(YHeight), "Height of image has changed.");

    CC_RGB32toYV12_C(frame.pixels, YWidth, YHeight, reinterpret_cast<unsigned char *>(YBuffer), reinterpret_cast<unsigned char *>(UBuffer),
                     reinterpret_cast<unsigned char *>(VBuffer), frame.stride, YWidth);
}




/**
  \brief Converts a bottom-up ARGB32 image (its last row becomes the first Y row) to YV12 (BT.601): each 2x2 block
         gives four Y values and one U and one V value from its average colour. SrcPitch is bytes per image row,
         DstPitch bytes per Y row (half of it per U and V row); the size is even.
*/
// 0x839E1C30
void ARGB32ToYV12::CC_RGB32toYV12_C(ARGB32 *RGBABuffer, int ImageWidth, int ImageHeight, unsigned char *YBuffer, unsigned char *UBuffer,
                                    unsigned char *VBuffer, int SrcPitch, int DstPitch)
{
    // Two source rows per pass, from the bottom of the image.
    unsigned char *RGBPtr1 = reinterpret_cast<unsigned char *>(RGBABuffer) + (ImageHeight - 1) * SrcPitch;
    unsigned char *RGBPtr2 = RGBPtr1 - SrcPitch;

    for (int HeightCtr = ImageHeight; HeightCtr != 0; HeightCtr -= 2)
    {
        unsigned char *rgb1 = RGBPtr1;
        unsigned char *rgb2 = RGBPtr2;

        for (int x = 0; x < ImageWidth; x += 2)
        {
            // The ARGB32 bytes: alpha, red, green, blue.
            int r = rgb1[1];
            int g = rgb1[2];
            int b = rgb1[3];
            YBuffer[x] = static_cast<unsigned char>((YRMult[r] + YGMult[g] + YBMult[b]) >> 15);
            int rSum = r;
            int gSum = g;
            int bSum = b;

            r = rgb2[1];
            g = rgb2[2];
            b = rgb2[3];
            YBuffer[DstPitch + x] = static_cast<unsigned char>((YRMult[r] + YGMult[g] + YBMult[b]) >> 15);
            rSum += r;
            gSum += g;
            bSum += b;

            r = rgb1[5];
            g = rgb1[6];
            b = rgb1[7];
            YBuffer[x + 1] = static_cast<unsigned char>((YRMult[r] + YGMult[g] + YBMult[b]) >> 15);
            rSum += r;
            gSum += g;
            bSum += b;

            r = rgb2[5];
            g = rgb2[6];
            b = rgb2[7];
            YBuffer[DstPitch + x + 1] = static_cast<unsigned char>((YRMult[r] + YGMult[g] + YBMult[b]) >> 15);
            rSum += r;
            gSum += g;
            bSum += b;

            // The average of the four pixels, rounded.
            r = (rSum + 2) >> 2;
            g = (gSum + 2) >> 2;
            b = (bSum + 2) >> 2;
            UBuffer[x >> 1] = static_cast<unsigned char>((URMult[r] + UGMult[g] + UBVRMult[b]) >> 15);
            VBuffer[x >> 1] = static_cast<unsigned char>((UBVRMult[r] + VGMult[g] + VBMult[b]) >> 15);

            rgb1 += 2 * sizeof(ARGB32);
            rgb2 += 2 * sizeof(ARGB32);
        }

        RGBPtr1 -= 2 * SrcPitch;
        RGBPtr2 -= 2 * SrcPitch;
        YBuffer += 2 * DstPitch;
        UBuffer += DstPitch >> 1;
        VBuffer += DstPitch >> 1;
    }
}

} // namespace movie
} // namespace rw
