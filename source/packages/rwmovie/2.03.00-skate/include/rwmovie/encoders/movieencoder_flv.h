// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieEncoder_Flv: the FLV movie encoder.

#ifndef RWMOVIE_ENCODERS_MOVIEENCODER_FLV_H
#define RWMOVIE_ENCODERS_MOVIEENCODER_FLV_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/utils/flvutils.h"
#include "rwmovie/imovieencoder.h"

namespace rw {
namespace movie {

/// IMovieEncoder that writes an FLV (Flash video) file: the header, the script data properties, and one tag per video
/// frame and audio block with time stamps in milliseconds.
class MovieEncoder_Flv : public IMovieEncoder
{
    EA::Allocator::ICoreAllocator *mAllocator;
    void (*mEncodedDataCallback)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *);
    void (*mEncodingErrorCallback)(char *, void *);
    void *mDataCallbackUserData;
    void *mErrorCallbackUserData;
    IVideoEncoder *mVideoEncoder;
    IAudioEncoder *mAudioEncoder;
    FLVUtils::FLVVideoFormat mVideoFormat;
    FLVUtils::FLVSoundFormat mAudioFormat;
    IMovieEncoder::DataWriteOrigin mWriteOrigin;
    unsigned int mFrameCount;
    double mCurrentVideoTimeStamp;
    double mMillisecondsPerFrame;
    double mCurrentAudioTimeStamp;
    double mMillisecondsPerSample;
    unsigned int mPreviousTagSize;

public:
    MovieEncoder_Flv();

    virtual ~MovieEncoder_Flv();

    virtual void Init(EA::Allocator::ICoreAllocator *);

    virtual void Shutdown();

    virtual void SetEncodedDataCallback(void (*)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *), void *);

    virtual void (*GetEncodedDataCallback())(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *);

    virtual void SetEncodingErrorCallback(void (*)(char *, void *), void *);

    virtual void (*GetEncodingErrorCallback())(char *, void *);

    virtual void SetVideoEncoder(IVideoEncoder *);

    virtual IVideoEncoder *GetVideoEncoder();

    virtual void SetAudioEncoder(IAudioEncoder *);

    virtual IAudioEncoder *GetAudioEncoder();

    virtual void BeginEncoding();

    virtual void EndEncoding();

    virtual IMovieEncoder::DataExpected NextDataExpected();

    virtual void AddAudioSamples(AudioSamples &);

    virtual void AddVideoFrame(VideoFrame &);

private:
    static void EncodeAudioData(unsigned char *, unsigned int, void *);

    static void EncodeVideoData(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *);

    unsigned int Write(const void *, unsigned int, int);

    unsigned int Write8(unsigned int, int);

    unsigned int Write16(unsigned int, int);

    unsigned int Write24(unsigned int, int);

    unsigned int Write32(unsigned int, int);

    unsigned int Write64(unsigned __int64, int);

    unsigned int WriteScriptDataString(const char *);

    unsigned int WriteScriptNumber(double);

    unsigned int WriteScriptBool(bool);

    unsigned int WriteProperty(const char *, bool);

    unsigned int WriteProperty(const char *, double);

    unsigned int WriteTagHeader(FLVUtils::FLVTagType, unsigned int, unsigned int);

    void WriteProperties();

    void WriteHeader();

    void WriteVideoFrame(const void *, unsigned int, const void *, unsigned int, unsigned int, bool);

    void WriteAudioData(const void *, unsigned int, unsigned int);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_ENCODERS_MOVIEENCODER_FLV_H
