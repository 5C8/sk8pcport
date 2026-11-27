// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoEncoder_Jpeg: the JPEG video encoder.

#ifndef RWMOVIE_ENCODERS_VIDEOENCODER_JPEG_H
#define RWMOVIE_ENCODERS_VIDEOENCODER_JPEG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/renderable.h"

namespace rw {
namespace movie {

/// IVideoEncoder that compresses each video frame to a JPEG image (JPGwriteline converts one scan line of ARGB32 pixels)
/// and hands the encoded data to the encoded-data callback.
class VideoEncoder_Jpeg : public IVideoEncoder
{
    EA::Allocator::ICoreAllocator *mAllocator;
    void (*mEncodedDataCallback)(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *);
    void (*mEncodingErrorCallback)(char *, void *);
    void *mEncodedDataCallbackData;
    void *mEncodingErrorCallbackData;
    unsigned char *mEncodeBuffer;
    unsigned int mEncodeBufferSize;
    unsigned int mEncodeBufferPos;
    unsigned int mWidth;
    unsigned int mHeight;
    float mFramesPerSecond;
    unsigned int mBitsPerSecond;
    unsigned int mQuality;
    unsigned int mFrameNumber;

public:
    VideoEncoder_Jpeg();

    virtual ~VideoEncoder_Jpeg();

    virtual void Init(EA::Allocator::ICoreAllocator *);

    virtual void Shutdown();

    virtual void SetEncodedDataCallback(void (*)(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *), void *);

    virtual void (*GetEncodedDataCallback())(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *);

    virtual void SetEncodingErrorCallback(void (*)(char *, void *), void *);

    virtual void (*GetEncodingErrorCallback())(char *, void *);

    virtual void SetWidth(unsigned int);

    virtual unsigned int GetWidth();

    virtual void SetHeight(unsigned int);

    virtual unsigned int GetHeight();

    virtual void SetFramesPerSecond(float);

    virtual float GetFramesPerSecond();

    virtual void SetBitsPerSecond(unsigned int);

    virtual unsigned int GetBitsPerSecond();

    virtual void SetQuality(unsigned int);

    virtual unsigned int GetQuality();

    virtual unsigned int GetNumPlanes();

    virtual unsigned int GetBitsPerPixel();

    virtual unsigned int GetSuggestedDecoderBufferSize();

    virtual unsigned int GetHandlerFOURCC();

    virtual unsigned int GetFormatFOURCC();

    virtual void BeginEncoding();

    virtual void EndEncoding();

    virtual void Encode(VideoFrame &);

private:
    void JPGwriteline(ARGB32 *, unsigned char *, int);

    static void JPGDataCallback(unsigned char *, unsigned int, void *);

    void ErrorMessage(char *);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_ENCODERS_VIDEOENCODER_JPEG_H
