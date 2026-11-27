// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoDecoder_Vp6: decodes the On2 VP6 video of a movie stream into video renderables (on the job
/// scheduler or on the calling thread) and copies the decoded YUV planes into the renderable's buffers.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines; names from the assert texts and the Skate 2 PDB, rwmovie 3.01.01).

#include "rwmovie/decoders/videodecoder_vp6.h"
#include <stddef.h>
#include <ppcintrinsics.h>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rw/core/filesys/stream.h"
#include "rw/core/stdc/string.h"
#include "rwmovie/renderable.h"
#include "vp6/codec_common_interface.h"
#include "vp6/decode.h"
#include "vp6/vfw_pb_interface.h"

namespace rw {
namespace movie {

/// Pixels the VP6 decoder adds around the luma plane on each side (48, so 96 per dimension); the chroma planes have
/// half of it.
enum
{
    kVp6Border = 48,
    kVp6BorderTotal = 96,
    kVp6UVBorder = 24
};

/// Size of a cache line: the copies prefetch (__dcbt) and flush (__dcbf) the source a line at a time.
enum { kCacheLineSize = 128 };

#line 84
/**
  \brief Creates the decoder. VP6 decoding on this platform runs on the job scheduler, so one is required.
  \param decodedFormat  The format of the decoded frames: VIDEOFORMAT_YV12 or VIDEOFORMAT_YV12_BORDER48 (anything
                        else gives VIDEOFORMAT_YV12).
  \param                The decode environment (unused: the jobs are always used).
  \param jobScheduler   The job scheduler the frames are decoded on.
  \param jobAffinity    The affinity of the decode jobs.
*/
// 0x839E0C58
VideoDecoder_Vp6::VideoDecoder_Vp6(VideoRenderable::VideoFormat decodedFormat, DecodeEnvironment, EA::Jobs::JobScheduler *jobScheduler, EA::Jobs::JobAffinity jobAffinity)
{
    mAllocator = NULL;
    mStreamTapHandle = NULL;
    mFrameNumber = 0;
    mWidth = 0;
    mHeight = 0;
    mUseJOBs = true;

    EA_ASSERT_MSG(jobScheduler, "VP6 decoding on XENON needs a job scheduler instance!\n");
    mjobScheduler = jobScheduler;
    mjobAffinity = jobAffinity;

    // Only the two YV12 layouts can be produced.
    mDecodedFormat = VideoRenderable::VIDEOFORMAT_YV12;
    if ((decodedFormat == VideoRenderable::VIDEOFORMAT_YV12) || (decodedFormat == VideoRenderable::VIDEOFORMAT_YV12_BORDER48))
    {
        mDecodedFormat = decodedFormat;
    }
}


/// \brief Destroys the decoder (Shutdown has stopped the VP6 decoder).
// 0x839E00F0
VideoDecoder_Vp6::~VideoDecoder_Vp6()
{
}




/**
  \brief Starts the VP6 decoder for frames of the given size; its memory comes from the allocator.
  \param allocator  The allocator.
  \param width      The frame width in pixels.
  \param height     The frame height in pixels.
*/
// 0x839E0100
void VideoDecoder_Vp6::Init(EA::Allocator::ICoreAllocator *allocator, unsigned int width, unsigned int height)
{
    EA_ASSERT_MSG(allocator, "allocator is NULL\n");
    EA_ASSERT_MSG(width>0, "VideoDecoder_Vp6::Init: width is 0!\n");
    EA_ASSERT_MSG(height>0, "VideoDecoder_Vp6::Init: height is 0!\n");

    mAllocator = allocator;
    mWidth = width;
    mHeight = height;

    vp6::SetAllocator(allocator);
    VP6_VPInitLibrary();

    int bRet = VP6_StartDecoder(&mVp6Instance, mWidth, mHeight, mUseJOBs, mjobScheduler, mjobAffinity);
#line 156
    EA_ASSERT_MSG(bRet, "VideoDecoder_Vp6::Init: VP6_StartDecoder() failed");
}


/// \brief Returns the frame width.
// 0x839E0270
unsigned int VideoDecoder_Vp6::GetWidth()
{
    return mWidth;
}


/// \brief Returns the frame height.
// 0x839E0278
unsigned int VideoDecoder_Vp6::GetHeight()
{
    return mHeight;
}

#line 187
/// \brief Stops the VP6 decoder and releases the library.
// 0x839E0280
void VideoDecoder_Vp6::Shutdown()
{
    int bRet = VP6_StopDecoder(&mVp6Instance);
    EA_ASSERT_MSG(bRet, "VideoDecoder_Vp6::~VideoDecoder_Vp6: VP6_StopDecoder() failed");

    VP6_VPDeInitLibrary();
}


/// \brief Returns the format of the decoded frames.
// 0x839E02F0
VideoRenderable::VideoFormat VideoDecoder_Vp6::GetDecodedFormat()
{
    return mDecodedFormat;
}


/// \brief Sets the stream tap the encoded frames are read from.
// 0x839E02F8
void VideoDecoder_Vp6::SetStreamTapHandle(rw::core::filesys::Stream *streamTapHandle)
{
    mStreamTapHandle = streamTapHandle;
}

#line 237
/**
  \brief Copies a decoded frame into a video renderable. A VIDEOFORMAT_YV12 renderable gets the visible picture
         (the borders are skipped), prefetching the next source row and flushing the copied one; any other format
         gets the whole frame with its borders (VIDEOFORMAT_YV12_BORDER48), in one copy when the sizes match.
  \param videoRenderable  The renderable: its format, its buffers (one for the three planes, or one per plane) and
                          their strides; gets the frame's size and format.
  \param width            The size of the renderable's frames.
  \param height
  \param YUVBuffer        The decoded frame: Y, U and V planes, each with its border.
  \param srcWidth         The decoded picture size.
  \param srcHeight
*/
// 0x839E0300
void TransferYUVBuffer(VideoRenderable *videoRenderable, int width, int height, char *YUVBuffer, int srcWidth, int srcHeight)
{
    int numBuffers = videoRenderable->GetNumBuffersUsed();
    char *pYDst;
    char *pUDst;
    char *pVDst;

    if (videoRenderable->GetFormat() == VideoRenderable::VIDEOFORMAT_YV12)
    {
        // The visible picture only.
        if (numBuffers == 1)
        {
            pYDst = reinterpret_cast<char *>(videoRenderable->GetData(0));
            pUDst = pYDst + srcWidth * srcHeight;
            pVDst = pYDst + 5 * srcWidth * srcHeight / 4;
        }
        else
        {
            pYDst = reinterpret_cast<char *>(videoRenderable->GetData(0));
            pUDst = reinterpret_cast<char *>(videoRenderable->GetData(1));
            pVDst = reinterpret_cast<char *>(videoRenderable->GetData(2));
        }
        EA_ASSERT_MSG((pYDst != NULL) && (pUDst != NULL) && (pVDst != NULL), "Error in copying YUV frame buffers to videorenderables");

        // Y plane: prefetch the first source row, then copy the rows of the picture, flushing each copied source
        // row and prefetching the next one.
        const int numRowsPrefetchY = 1;
        unsigned int yStride = videoRenderable->GetStride(0);
        int srcStride = srcWidth + kVp6BorderTotal;
        char *pSrc = YUVBuffer;
        unsigned int i;
        int row;

        for (i = 0; i < srcWidth; i += kCacheLineSize)
        {




            EA_ASSERT_MSG((((uintptr_t)pSrc+i) & -128) >= (uintptr_t)YUVBuffer, "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line underruns desired buffer.\n");
            EA_ASSERT_MSG(((((uintptr_t)pSrc+i) & (-128))+128) <= (uintptr_t)YUVBuffer + ((srcWidth+96)*(srcHeight+96)),
                "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line overruns desired buffer.\n");
            __dcbt(i, pSrc);
        }

        pSrc = YUVBuffer + kVp6Border * srcStride + kVp6Border;
        for (row = 0; row < srcHeight; row++)
        {
            rw::core::stdc::MemCopy(pYDst, pSrc, srcWidth);
            for (i = 0; i < srcWidth; i += kCacheLineSize)
            {
                __dcbf(i, pSrc);
#line 311
                EA_ASSERT_MSG((((uintptr_t)pSrc+numRowsPrefetchY*srcStride+i) & -128) >= (uintptr_t)YUVBuffer, "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line underruns desired buffer.\n");
                EA_ASSERT_MSG(((((uintptr_t)pSrc+numRowsPrefetchY*srcStride+i) & (-128))+128) <= (uintptr_t)YUVBuffer+ ((srcWidth+96)*(srcHeight+96)),
                    "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line overruns desired buffer.\n");
                __dcbt(i, pSrc + numRowsPrefetchY * srcStride);
            }
            pYDst += yStride;
            pSrc += srcStride;
        }

        // U plane: half the size, half the border.
        const int numRowsPrefetchUV = 1;
        unsigned int uStride = videoRenderable->GetStride(1);
        srcStride = srcStride >> 1;
        pSrc = YUVBuffer + (srcWidth + kVp6BorderTotal) * (srcHeight + kVp6BorderTotal);

        for (i = 0; i < (srcWidth >> 1); i += kCacheLineSize)
        {
#line 337
            EA_ASSERT_MSG((((uintptr_t)pSrc+i) & -128) >= (uintptr_t)(YUVBuffer + (srcWidth+96)*(srcHeight+96)), "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line underruns desired buffer.\n");
            EA_ASSERT_MSG((((((uintptr_t)pSrc+i) & (-128))+128) <= (uintptr_t)(YUVBuffer+ (srcWidth+96)*(srcHeight+96)) + ((srcWidth+96)*(srcHeight+96)/4)),
                "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line overruns desired buffer.\n");
            __dcbt(i, pSrc);
        }

        pSrc += kVp6UVBorder * srcStride + kVp6UVBorder;
        for (row = 0; row < (srcHeight >> 1); row++)
        {
            rw::core::stdc::MemCopy(pUDst, pSrc, srcWidth >> 1);
            for (i = 0; i < (srcWidth >> 1); i += kCacheLineSize)
            {
                __dcbf(i, pSrc);






                EA_ASSERT_MSG(((((uintptr_t)pSrc+numRowsPrefetchUV*srcStride+i) & -128) >= (uintptr_t)(YUVBuffer + (srcWidth+96)*(srcHeight+96))), "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line underruns desired buffer.\n");
                EA_ASSERT_MSG((((((uintptr_t)pSrc+numRowsPrefetchUV*srcStride+i) & (-128))+128) <= (uintptr_t)(YUVBuffer + ((srcWidth+96)*(srcHeight+96)) + ((srcWidth+96)*(srcHeight+96)/4))),
                    "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line overruns desired buffer.\n");
                __dcbt(i, pSrc + numRowsPrefetchUV * srcStride);
            }
            pUDst += uStride;
            pSrc += srcStride;
        }

        // V plane: after the U plane.
        unsigned int vStride = videoRenderable->GetStride(2);
        pSrc = YUVBuffer + 5 * (srcWidth + kVp6BorderTotal) * (srcHeight + kVp6BorderTotal) / 4;

        for (i = 0; i < (srcWidth >> 1); i += kCacheLineSize)
        {
#line 378
            EA_ASSERT_MSG(((((uintptr_t)pSrc+i) & -128) >= (uintptr_t)(YUVBuffer + (((srcWidth+96)*(srcHeight+96))>>2)*5)), "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line underruns desired buffer.\n");
            EA_ASSERT_MSG(((((uintptr_t)pSrc+i) & (-128))+128) <= (uintptr_t)(YUVBuffer + (((srcWidth+96)*(srcHeight+96))>>2)*5) + ((srcWidth+96)*(srcHeight+96)/4),
                "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line overruns desired buffer.\n");
            __dcbt(i, pSrc);
        }

        pSrc += kVp6UVBorder * srcStride + kVp6UVBorder;
        for (row = 0; row < (srcHeight >> 1); row++)
        {
            rw::core::stdc::MemCopy(pVDst, pSrc, srcWidth >> 1);
            for (i = 0; i < (srcWidth >> 1); i += kCacheLineSize)
            {
                __dcbf(i, pSrc);






                EA_ASSERT_MSG((((uintptr_t)pSrc+numRowsPrefetchUV*srcStride+i) & -128) >= (uintptr_t)(YUVBuffer + ((((srcWidth+96)*(srcHeight+96))>>2)*5)), "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line underruns desired buffer.\n");
                EA_ASSERT_MSG(((((uintptr_t)pSrc+numRowsPrefetchUV*srcStride+i) & (-128))+128) <= (uintptr_t)(YUVBuffer + (((srcWidth+96)*(srcHeight+96))>>2)*5) + ((srcWidth+96)*(srcHeight+96)/4),
                    "VideoDecoder_Vp6::Decode: Error using __dcbt!  Cache line overruns desired buffer.\n");
                __dcbt(i, pSrc + numRowsPrefetchUV * srcStride);
            }
            pVDst += vStride;
            pSrc += srcStride;
        }

        videoRenderable->SetFormat(VideoRenderable::VIDEOFORMAT_YV12);
    }
    else
    {
        // The whole frame with its borders.
        if (numBuffers == 1)
        {
            if ((srcWidth == width) && (srcHeight == height))
            {
                // The same size: one copy of the three planes.
                unsigned int size = (3 * (width + kVp6BorderTotal) * (height + kVp6BorderTotal)) >> 1;
                rw::core::stdc::MemCopy(videoRenderable->GetData(0), YUVBuffer, size);
                videoRenderable->SetSize(size, 0);
                videoRenderable->SetFormat(VideoRenderable::VIDEOFORMAT_YV12_BORDER48);
                goto setSizes;
            }

            pYDst = reinterpret_cast<char *>(videoRenderable->GetData(0));
            int planeSize = (width + kVp6BorderTotal) * (height + kVp6BorderTotal);
            pUDst = pYDst + planeSize;
            pVDst = pYDst + 5 * planeSize / 4;
        }
        else
        {
            pYDst = reinterpret_cast<char *>(videoRenderable->GetData(0));
            pUDst = reinterpret_cast<char *>(videoRenderable->GetData(1));
            pVDst = reinterpret_cast<char *>(videoRenderable->GetData(2));
        }
#line 445
        EA_ASSERT_MSG((pYDst != NULL) && (pUDst != NULL) && (pVDst != NULL), "Error in copying YUV frame buffers to videorenderables");

        int rows = srcHeight + kVp6BorderTotal;
        int rowSize = srcWidth + kVp6BorderTotal;
        unsigned int yStride = videoRenderable->GetStride(0);
        char *pSrc = YUVBuffer;
        int row;
        for (row = 0; row < rows; row++)
        {
            rw::core::stdc::MemCopy(pYDst, pSrc, rowSize);
            pYDst += yStride;
            pSrc += rowSize;
        }

        unsigned int uStride = videoRenderable->GetStride(1);
        int planeSize = rows * rowSize;
        int uvRows = rows >> 1;
        int uvRowSize = (srcWidth >> 1) + kVp6Border;
        pSrc = YUVBuffer + planeSize;
        for (row = 0; row < uvRows; row++)
        {
            rw::core::stdc::MemCopy(pUDst, pSrc, uvRowSize);
            pUDst += uStride;
            pSrc += uvRowSize;
        }

        unsigned int vStride = videoRenderable->GetStride(2);
        pSrc = YUVBuffer + 5 * planeSize / 4;
        for (row = 0; row < uvRows; row++)
        {
            rw::core::stdc::MemCopy(pVDst, pSrc, uvRowSize);
            pVDst += vStride;
            pSrc += uvRowSize;
        }

        videoRenderable->SetFormat(VideoRenderable::VIDEOFORMAT_YV12_BORDER48);
    }

setSizes:
    unsigned int frameSize = srcWidth * srcHeight;
    if (numBuffers == 1)
    {
        videoRenderable->SetSize(frameSize * 3 / 2, 0);
    }
    else
    {
        videoRenderable->SetSize(frameSize, 0);
        videoRenderable->SetSize(frameSize / 4, 1);
        videoRenderable->SetSize(frameSize / 4, 2);
    }
    videoRenderable->SetWidth(srcWidth);
    videoRenderable->SetHeight(srcHeight);
}


/// \brief Returns the number of the next frame to decode.
// 0x839E0C48
int VideoDecoder_Vp6::GetCurrentFrameNumber()
{
    return mFrameNumber;
}


/// \brief Returns the stream tap the encoded frames are read from.
// 0x839E0C50
rw::core::filesys::Stream *VideoDecoder_Vp6::GetStreamTapHandle()
{
    return mStreamTapHandle;
}


/**
  \brief Called by the decode job when a frame is decoded: gives the chunk back to the stream tap, copies the frame
         into the renderable and marks it ready.
  \param frameNumber      The frame number Decode passed.
  \param YUVBuffer        The decoded frame.
  \param srcWidth         The decoded picture size.
  \param srcHeight
  \param videoRenderable  The VideoRenderable to fill.
  \param decoder          The VideoDecoder_Vp6.
  \param chunk            The stream chunk the frame was decoded from.
*/
// 0x839E0D60
void cbDecodeFrameJOB(int frameNumber, char *YUVBuffer, int srcWidth, int srcHeight, void *videoRenderable, void *decoder, void *chunk)
{
    VideoRenderable *renderable = static_cast<VideoRenderable *>(videoRenderable);
    VideoDecoder_Vp6 *vp6Decoder = static_cast<VideoDecoder_Vp6 *>(decoder);

    vp6Decoder->GetStreamTapHandle()->ReleaseChunk(static_cast<rw::core::filesys::Stream::ChunkInfo *>(chunk));
    TransferYUVBuffer(renderable, vp6Decoder->GetWidth(), vp6Decoder->GetHeight(), YUVBuffer, srcWidth, srcHeight);
    renderable->SetFrameNumber(frameNumber);
    renderable->SetReadyToRender(true);
}



/**
  \brief Decodes the next frame of the stream tap into a video renderable. With the jobs the renderable is
         filled (and marked ready) later by cbDecodeFrameJOB; an empty chunk is a dropped frame.
  \param frameNumber      The frame to decode: must be the next one.
  \param videoRenderable  The renderable to fill.
  \return                 False when the stream tap has no chunk yet or the decoder failed.
*/
// 0x839E0DC0
bool VideoDecoder_Vp6::Decode(int frameNumber, VideoRenderable *videoRenderable)
{
    EA_ASSERT_MSG(videoRenderable, "VideoDecoder_Vp6::Decode: videoRenderable is NULL\n");
    EA_ASSERT_MSG(videoRenderable->CheckValidity(), "VideoDecoder_Vp6::Decode: videoRenderable is invalid\n");
    EA_ASSERT_MSG(frameNumber==mFrameNumber, "VideoDecoder_Vp6::Decode: requested frameNumber != internal frameNumber\n");
    EA_ASSERT_MSG(mStreamTapHandle, "VideoDecoder_Vp6::Decode: streamTapHandle is NULL!\n");

    rw::core::filesys::Stream::ChunkInfo *chunk = mStreamTapHandle->GetChunk();
    bool result = false;

    if (chunk != NULL)
    {
        unsigned int size = chunk->size;
        char *pData = static_cast<char *>(chunk->pData);

        // The decoded frames are upside down.
        videoRenderable->SetFrameContentFlippedFlag(true);

        if (size == 0)
        {
            // An empty chunk: the frame is dropped.
            mStreamTapHandle->ReleaseChunk(chunk);
            videoRenderable->SetReadyToRender(true);
            videoRenderable->SetFrameNumber(mFrameNumber);
            videoRenderable->SetDropFrameFlag(true);
            mFrameNumber++;
            return true;
        }

        videoRenderable->SetDropFrameFlag(false);
#line 586
        EA_ASSERT_MSG(mVp6Instance!=NULL, "VideoDecoder_Vp6::Decode: Null VP6 instance\n");

        int ret;
        if (mUseJOBs)
        {
            // The job calls cbDecodeFrameJOB, which releases the chunk and fills the renderable.
            videoRenderable->SetReadyToRender(false);
            ret = VP6_DecodeFrameToYUV_JOB(mVp6Instance, pData, size, mWidth, mHeight, mFrameNumber, cbDecodeFrameJOB, videoRenderable, this, chunk);
#line 607
            EA_ASSERT_MSG(ret==0, "VideoDecoder_Vp6::Decode: VP6_DecodeFrameToYUV_JOB() error\n");
        }
        else
        {
            ret = VP6_DecodeFrameToYUV(mVp6Instance, pData, size, mWidth, mHeight);




            EA_ASSERT_MSG(ret==0, "VideoDecoder_Vp6::Decode: VP6_DecodeFrameToYUV() error\n");
            mStreamTapHandle->ReleaseChunk(chunk);

            if (ret == 0)
            {
                YUV_BUFFER_CONFIG yuvConfig;
                VP6_GetYUVConfig(mVp6Instance, &yuvConfig);
                TransferYUVBuffer(videoRenderable, mWidth, mHeight, yuvConfig.YBufferStart, yuvConfig.YWidth, yuvConfig.YHeight);
                videoRenderable->SetFrameNumber(mFrameNumber);
                videoRenderable->SetReadyToRender(true);
            }
        }

        mFrameNumber++;
        result = (ret == 0);
    }

    return result;
}

} // namespace movie
} // namespace rw
