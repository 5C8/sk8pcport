// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoRenderable: construction, use count and data buffer sizes of a decoded video frame.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines; GetDataBufSizes starts on Skate 2's line, rwmovie 3.01.01, which has the same file).

#include "rwmovie/renderable.h"
#include <stddef.h>
#include "eaassert/eaassert.h"

namespace rw {
namespace movie {






/// \brief Creates an empty frame: no buffers, no size, no format yet, marked valid by the magic number.
// 0x839CEEB0
VideoRenderable::VideoRenderable()
{
    mData[0] = NULL;
    mData[1] = NULL;
    mData[2] = NULL;
    mSize[0] = 0;
    mSize[1] = 0;
    mSize[2] = 0;
    mWidth = 0;
    mHeight = 0;
    mFormat = VIDEOFORMAT_MAXNUM;
    mFrameNumber = 0;
    mNumBuffersUsed = 0;
    mUseCount = 0;
    mContext[0] = NULL;
    mContext[1] = NULL;
    mContext[2] = NULL;
    mMagicNumber = MAGIC_NUMBER;
    mIsReadyToRender = false;
    mDropFrameFlag = false;
    mFlipFlag = false;
}


/// \brief Destroys the frame and clears its magic number, so a stale pointer fails CheckValidity.
// 0x839CEF10
VideoRenderable::~VideoRenderable()
{
    mMagicNumber = 0;
}


/// \brief A renderer holds on to the frame (it is not reused while the count is above zero).
// 0x839CEF20
void VideoRenderable::IncrementUseCount()
{
    mUseCount++;
}


/// \brief A renderer has let go of the frame.
// 0x839CEF30
void VideoRenderable::DecrementUseCount()
{
    mUseCount--;
    EA_ASSERT_MSG(mUseCount>=0, ("VideoRenderable::DecrementUseCount: mUseCount is now negative.\n"));
}


/**
  \brief Computes the size of each data buffer of a frame: YV12 frames use one buffer for the three planes or
         one per plane (Y, then the quarter-size U and V), RGB24 and ARGB32 frames one buffer.
  \param width       The frame width in pixels.
  \param height      The frame height in pixels.
  \param format      The pixel format.
  \param numBuffers  The number of buffers: 1 or 3 (3 only for YV12).
  \param bufSizes    Receives the three buffer sizes in bytes (0 for an unused buffer).
*/
// 0x839CEFA0
void VideoRenderable::GetDataBufSizes(unsigned int width, unsigned int height, VideoRenderable::VideoFormat format, unsigned int numBuffers, unsigned int bufSizes[])




{
    EA_ASSERT_MSG(numBuffers==1||numBuffers==3, "VideoRenderable::GetDataBufSizes: expected numBuffers to be 1 or 3.\n");

    switch (format)
    {
        case VIDEOFORMAT_YV12:
        case VIDEOFORMAT_YV12_BORDER48:
            if (numBuffers == 1)
            {
                // Y, U and V planes in one buffer: 12 bits per pixel
                bufSizes[0] = (width * height) / 2 * 3;
                bufSizes[1] = 0;
                bufSizes[2] = 0;
            }
            else
            {
                EA_ASSERT_MSG(numBuffers==3, "VideoRenderable::GetDataBufSizes: expected numBuffers to be 3.\n");
                bufSizes[0] = width * height;
                bufSizes[1] = (width * height) / 4;
                bufSizes[2] = (width * height) / 4;
            }
            break;

        case VIDEOFORMAT_RGB24:
            if (numBuffers == 1)
            {
                bufSizes[0] = width * height * 3;
                bufSizes[1] = 0;
                bufSizes[2] = 0;
            }
            else
                EA_FAIL_MSG("VideoRenderable::GetDataBufSizes: Do you really want more than 1 buffer for RGB24 data?\n");
            break;

        case VIDEOFORMAT_ARGB32:
            if (numBuffers == 1)
            {
                // 4 bytes per pixel, alpha included
                bufSizes[0] = width * height * 4;
                bufSizes[1] = 0;
                bufSizes[2] = 0;
            }
            else
                EA_FAIL_MSG("VideoRenderable::GetDataBufSizes: Do you really want more than 1 buffer for ARGB32 data?\n");
            break;

        default:
            break;
    }
}


/**
  \brief Returns the size in bytes of a frame's data in one buffer.
  \param width   The frame width in pixels.
  \param height  The frame height in pixels.
  \param format  The pixel format.
  \return        The size, 0 for an unknown format.
*/
// 0x839CF188
unsigned int VideoRenderable::GetDataBufSize(unsigned int width, unsigned int height, VideoRenderable::VideoFormat format)
{
    unsigned int size = 0;

    switch (format)
    {
        case VIDEOFORMAT_YV12:
        case VIDEOFORMAT_YV12_BORDER48:
            size = (width * height) / 2 * 3;
            break;
        case VIDEOFORMAT_RGB24:
            size = width * height * 3;
            break;
        case VIDEOFORMAT_ARGB32:
            size = width * height * 4;
            break;
        default:
            break;
    }

    return size;
}

} // namespace movie
} // namespace rw
