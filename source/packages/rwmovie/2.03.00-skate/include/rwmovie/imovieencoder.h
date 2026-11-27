// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IMovieEncoder: interface of the movie encoders, which combine a video and an audio encoder into one container.

#ifndef RWMOVIE_IMOVIEENCODER_H
#define RWMOVIE_IMOVIEENCODER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderable.h"

namespace rw {
namespace movie {

/// Interface of the movie encoders (implemented by MovieEncoder_Avi and MovieEncoder_Flv): combines a video encoder and
/// an audio encoder into a container. The encoded data is handed to a callback (data, size, offset, write origin, user
/// data); NextDataExpected says whether audio samples or a video frame must be added next.
class IMovieEncoder : public IEncoder
{
public:
    /// Where the data the encoded data callback delivers goes in the output: from the start, from the end or at the current position.
    enum DataWriteOrigin
    {
        DATAWRITEORIGIN_START = 1,
        DATAWRITEORIGIN_END = 2,
        DATAWRITEORIGIN_CURRENT = 3,
    };

    /// What the encoder wants next: unknown, audio samples or a video frame.
    enum DataExpected
    {
        DATAEXPECTED_UNKNOWN = 0,
        DATAEXPECTED_AUDIOSAMPLES = 1,
        DATAEXPECTED_VIDEOFRAME = 2,
    };

    typedef void (*EncodedDataCallback)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *);

    virtual void SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *), void *userData) = 0;

    virtual void (*GetEncodedDataCallback())(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *) = 0;

    virtual void SetVideoEncoder(IVideoEncoder *videoEncoder) = 0;

    virtual IVideoEncoder *GetVideoEncoder() = 0;

    virtual void SetAudioEncoder(IAudioEncoder *audioEncoder) = 0;

    virtual IAudioEncoder *GetAudioEncoder() = 0;

    virtual IMovieEncoder::DataExpected NextDataExpected() = 0;

    virtual void AddAudioSamples(AudioSamples &samples) = 0;

    virtual void AddVideoFrame(VideoFrame &frame) = 0;
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_IMOVIEENCODER_H
