// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::BufferedWriter: the buffered output of the movie encoders.

#ifndef RWMOVIE_ENCODERS_BUFFEREDWRITER_H
#define RWMOVIE_ENCODERS_BUFFEREDWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/imovieencoder.h"

namespace rw {
namespace movie {

/// Output buffer of a movie encoder: collects the bytes written (little or big endian values included) and passes them with
/// their position to the encoded-data callback when the buffer is flushed; it also tracks the remote (file) position.
class BufferedWriter
{
    void (*mEncodedDataCallback)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *);
    void *mEncodedDataCallbackData;
    unsigned char *mBuffer;
    int mBufferSize;
    int mBufferPos;
    int mBufferRemotePos;
    int mRemoteSize;
    int mRemotePos;

public:
    BufferedWriter();

    ~BufferedWriter();

    void SetEncodedDataCallback(void (*)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *), void *);

    void (*GetEncodedDataCallback())(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *);

    void SetBuffer(unsigned char *, unsigned int);

    unsigned char *GetBuffer();

    void Seek(int, IMovieEncoder::DataWriteOrigin);

    void Write(unsigned char, unsigned int);

    void Write(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin);

    void Write(unsigned char *, unsigned int);

    void WriteLE(unsigned int);

    void WriteLE(unsigned short);

    void WriteBE(unsigned int);

    void WriteBE(unsigned short);

    void FlushBuffer();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_ENCODERS_BUFFEREDWRITER_H
