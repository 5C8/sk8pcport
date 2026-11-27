// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoEncoder_Jpeg: compresses each video frame to a baseline JPEG image (motion JPEG, no DHT
/// markers) with the IJG library and hands it to the encoded-data callback.
/// The rwmovie_jpeg library shipped without debug info, so this file was rebuilt from the binary (layout and the
/// names of locals are reconstructions; definition order from Skate 2's lines).

#include "rwmovie/encoders/videoencoder_jpeg.h"
#include <stdio.h>
#include <string.h>
#include "coreallocator/icoreallocator_interface.h"
#include "rwmovie/utils/ccutils.h"
#include "3rdparty/jpeg/jeamem.h"
#include "3rdparty/jpeg/jpeglib.h"

namespace rw {
namespace movie {

/// Highest quality SetQuality accepts (100 times the IJG quality, 0..100).
enum { kMaxQuality = 10000 };

// 0x839DFD38
VideoEncoder_Jpeg::VideoEncoder_Jpeg()
    : mAllocator(NULL), mEncodedDataCallback(NULL), mEncodingErrorCallback(NULL), mEncodeBuffer(NULL), mEncodeBufferSize(0), mEncodeBufferPos(0),
      mWidth(0), mHeight(0), mFramesPerSecond(0.0f), mBitsPerSecond(0), mQuality(0), mFrameNumber(0)
{
}

// 0x839DF768
VideoEncoder_Jpeg::~VideoEncoder_Jpeg() {}

/**
  \brief Takes the allocator (also the JPEG library's) and allocates the output buffer for one frame (two bytes per
         pixel of the current size; set the size first).
  \param allocator  The allocator for the encoder and the JPEG library.
*/
// 0x839DF778
void VideoEncoder_Jpeg::Init(EA::Allocator::ICoreAllocator *allocator)
{
    mAllocator = allocator;
    EAJPEGSetAllocator(allocator);
    mEncodeBufferSize = mWidth * mHeight * 2;
    mEncodeBuffer = static_cast<unsigned char *>(mAllocator->Alloc(mEncodeBufferSize, "JPEG Encode Buffer", EA::Allocator::MEM_PERM));
}

/// \brief Frees the output buffer.
// 0x839DF7E8
void VideoEncoder_Jpeg::Shutdown()
{
    if (mEncodeBuffer != NULL && mAllocator != NULL)
    {
        mAllocator->Free(mEncodeBuffer, 0);
        mEncodeBuffer = NULL;
        mEncodeBufferSize = 0;
    }
}

// 0x839DF848
void VideoEncoder_Jpeg::SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *), void *userData)
{
    mEncodedDataCallback = callback;
    mEncodedDataCallbackData = userData;
}

// 0x839DF858
void (*VideoEncoder_Jpeg::GetEncodedDataCallback())(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *) { return mEncodedDataCallback; }

// 0x839DF860
void VideoEncoder_Jpeg::SetEncodingErrorCallback(void (*callback)(char *, void *), void *userData)
{
    mEncodingErrorCallback = callback;
    mEncodingErrorCallbackData = userData;
}

// 0x839DF870
void (*VideoEncoder_Jpeg::GetEncodingErrorCallback())(char *, void *) { return mEncodingErrorCallback; }

// 0x839DF878
void VideoEncoder_Jpeg::SetWidth(unsigned int width) { mWidth = width; }

// 0x839DF880
unsigned int VideoEncoder_Jpeg::GetWidth() { return mWidth; }

// 0x839DF888
void VideoEncoder_Jpeg::SetHeight(unsigned int height) { mHeight = height; }

// 0x839DF890
unsigned int VideoEncoder_Jpeg::GetHeight() { return mHeight; }

// 0x839DF898
void VideoEncoder_Jpeg::SetFramesPerSecond(float framesPerSecond) { mFramesPerSecond = framesPerSecond; }

// 0x839DF8A0
float VideoEncoder_Jpeg::GetFramesPerSecond() { return mFramesPerSecond; }

/// \brief Not supported (JPEG has no bit rate; use SetQuality): stores the value and reports an error.
// 0x839DFA38
void VideoEncoder_Jpeg::SetBitsPerSecond(unsigned int bitsPerSecond)
{
    mBitsPerSecond = bitsPerSecond;
    ErrorMessage("VideoEncoder_Jpeg: Cannot invoke SetBytesPerSecond.  Use SetQuality instead.");
}

/// \brief Not supported (use GetQuality): reports an error and returns the value SetBitsPerSecond stored.
// 0x839DFA68
unsigned int VideoEncoder_Jpeg::GetBitsPerSecond()
{
    ErrorMessage("VideoEncoder_Jpeg: Cannot invoke GetBytesPerSecond.  Use GetQuality instead.");
    return mBitsPerSecond;
}

/**
  \brief Sets the compression quality.
  \param quality  0 to 10000 (100 times the IJG quality); higher values report an error and are clamped.
*/
// 0x839DFAB8
void VideoEncoder_Jpeg::SetQuality(unsigned int quality)
{
    if (quality > kMaxQuality)
    {
        ErrorMessage("VideoEncoder_Jpeg: Quality must be between 0 and 10000.");
        mQuality = kMaxQuality;
    }
    else
    {
        mQuality = quality;
    }
}

// 0x839DF8A8
unsigned int VideoEncoder_Jpeg::GetQuality() { return mQuality; }

// 0x839DF8B0
unsigned int VideoEncoder_Jpeg::GetNumPlanes() { return 1; }

// 0x839DF8B8
unsigned int VideoEncoder_Jpeg::GetBitsPerPixel() { return 24; }

/// \brief Size of one decoded frame: YV12, 12 bits per pixel.
// 0x839DF8C0
unsigned int VideoEncoder_Jpeg::GetSuggestedDecoderBufferSize() { return (mWidth * mHeight * 3) / 2; }

// 0x839DF8E0
unsigned int VideoEncoder_Jpeg::GetHandlerFOURCC() { return CCUtils::MakeFOURCC('m', 'j', 'p', 'g'); }

// 0x839DF8F0
unsigned int VideoEncoder_Jpeg::GetFormatFOURCC() { return CCUtils::MakeFOURCC('M', 'J', 'P', 'G'); }

// 0x839DF900
void VideoEncoder_Jpeg::BeginEncoding() { mFrameNumber = 0; }

// 0x839DF910
void VideoEncoder_Jpeg::EndEncoding() {}

/**
  \brief Compresses one frame (every frame is a key frame) into the output buffer and passes it to the
         encoded-data callback with the frame number.
  \param frame  ARGB32 pixels of the encoder's size; another size reports an error and encodes nothing.
*/
// 0x839DFB28
void VideoEncoder_Jpeg::Encode(VideoFrame &frame)
{
    if (frame.width == mWidth && frame.height == mHeight)
    {
        struct jpeg_compress_struct cinfo;
        struct jpeg_error_mgr jerr;

        cinfo.err = jpeg_std_error(&jerr);
        jpeg_create_compress(&cinfo);
        jpeg_inmem_dest(&cinfo, JPGDataCallback, this);

        cinfo.image_width = frame.width;
        cinfo.image_height = frame.height;
        cinfo.input_components = 3;
        cinfo.in_color_space = JCS_RGB;
        jpeg_set_defaults(&cinfo);
        jpeg_set_quality(&cinfo, mQuality / 100, TRUE);
        // Motion JPEG (AVI1) frames carry no Huffman tables: the decoder uses the standard ones.
        cinfo.emit_dht = FALSE;

        mEncodeBufferPos = 0;
        jpeg_start_compress(&cinfo, TRUE);

        unsigned char *lineBuffer = static_cast<unsigned char *>(mAllocator->Alloc(cinfo.image_width * 3, "JPEG Line Buffer", EA::Allocator::MEM_TEMP));
        if (lineBuffer != NULL)
        {
            ARGB32 *pixels = frame.pixels;
            for (int y = 0; y < (int)cinfo.image_height; y++)
            {
                JPGwriteline(pixels, lineBuffer, cinfo.image_width);

                JSAMPROW rowPointer[1];
                rowPointer[0] = lineBuffer;
                jpeg_write_scanlines(&cinfo, rowPointer, 1);

                pixels = reinterpret_cast<ARGB32 *>(reinterpret_cast<unsigned char *>(pixels) + frame.stride);
            }
            mAllocator->Free(lineBuffer, 0);
        }

        jpeg_finish_compress(&cinfo);
        jpeg_destroy_compress(&cinfo);

        if (mEncodedDataCallback != NULL)
        {
            mEncodedDataCallback(mEncodeBuffer, mEncodeBufferPos, mFrameNumber, IVideoEncoder::FRAMETYPE_KEYFRAME, mEncodedDataCallbackData);
        }
        mFrameNumber++;
    }
    else
    {
        ErrorMessage("VideoEncoder_Jpeg: the supplied VideoFrame object has the wrong dimensions.");
    }
}

/**
  \brief Converts one scan line of ARGB32 pixels to the RGB triplets the JPEG library reads (alpha dropped).
  \param pixels  The source pixels.
  \param line    The destination, 3 bytes per pixel.
  \param width   Pixels in the line.
*/
// 0x839DF918
void VideoEncoder_Jpeg::JPGwriteline(ARGB32 *pixels, unsigned char *line, int width)
{
    for (int x = 0; x < width; x++)
    {
        line[0] = pixels->r;
        line[1] = pixels->g;
        line[2] = pixels->b;
        line += 3;
        pixels++;
    }
}

/**
  \brief Destination callback of the JPEG library: appends compressed data to the encoder's output buffer.
  \param data      The compressed bytes.
  \param numBytes  Their count.
  \param userData  The VideoEncoder_Jpeg.
*/
// 0x839DF958
void VideoEncoder_Jpeg::JPGDataCallback(unsigned char *data, unsigned int numBytes, void *userData)
{
    VideoEncoder_Jpeg *encoder = static_cast<VideoEncoder_Jpeg *>(userData);
    if (encoder != NULL)
    {
        // No bound check against mEncodeBufferSize (as in the binary).
        memcpy(encoder->mEncodeBuffer + encoder->mEncodeBufferPos, data, numBytes);
        encoder->mEncodeBufferPos += numBytes;
    }
}

/// \brief Passes a message to the encoding-error callback, if one is set.
// 0x839DF9B8
void VideoEncoder_Jpeg::ErrorMessage(char *message)
{
    if (mEncodingErrorCallback != NULL)
    {
        mEncodingErrorCallback(message, mEncodingErrorCallbackData);
    }
}

} // namespace movie
} // namespace rw
