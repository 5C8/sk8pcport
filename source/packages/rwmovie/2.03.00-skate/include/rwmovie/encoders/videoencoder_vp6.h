// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoEncoder_Vp6: the On2 VP6 video encoder.

#ifndef RWMOVIE_ENCODERS_VIDEOENCODER_VP6_H
#define RWMOVIE_ENCODERS_VIDEOENCODER_VP6_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/renderable.h"

struct COMP_CONFIG_VP6;
struct CP_INSTANCE;

namespace rw {
namespace movie {

class ARGB32ToYV12;

/// IVideoEncoder that compresses video frames with the On2 VP6 codec (CP_INSTANCE is the codec's compressor; frames are
/// converted to YV12 by ARGB32ToYV12) and hands the encoded data to the encoded-data callback; it can encode key frames
/// only.
class VideoEncoder_Vp6 : public IVideoEncoder
{
    EA::Allocator::ICoreAllocator *mAllocator;
    void (*mEncodedDataCallback)(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *);
    void (*mEncodingErrorCallback)(char *, void *);
    void *mEncodedDataCallbackData;
    void *mEncodingErrorCallbackData;
    bool mKeyFramesOnly;
    unsigned int mWidth;
    unsigned int mHeight;
    float mFramesPerSecond;
    unsigned int mKBitsPerSecond;
    unsigned int mQuality;
    unsigned int mSpeed;
    unsigned int mFrameNumber;
    unsigned char *mEncodeBuffer;
    CP_INSTANCE *mCpInstance;
    ARGB32ToYV12 *mARGB32ToYV12;

public:
    VideoEncoder_Vp6(unsigned int, bool);

    virtual ~VideoEncoder_Vp6();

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
    void SetupCompressionConfig(COMP_CONFIG_VP6 *);

    void ErrorMessage(char *);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_ENCODERS_VIDEOENCODER_VP6_H
