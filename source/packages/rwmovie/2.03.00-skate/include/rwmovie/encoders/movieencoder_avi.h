// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieEncoder_Avi: the AVI movie encoder.

#ifndef RWMOVIE_ENCODERS_MOVIEENCODER_AVI_H
#define RWMOVIE_ENCODERS_MOVIEENCODER_AVI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "bufferedwriter.h"
#include "rwmovie/utils/aviutils.h"

namespace rw {
namespace core {
namespace timer {

class Stopwatch;

} // namespace timer
} // namespace core

namespace movie {

/// IMovieEncoder that writes an AVI (RIFF) file: the headers, the interleaved audio and video chunks and the index of
/// chunks (kept as a list of AVIIndexBlock); it times the encoding with a stopwatch.
class MovieEncoder_Avi : public IMovieEncoder
{
public:
    /// A block of AVI index entries; the blocks form a singly linked list.
    struct AVIIndexBlock
    {
        AVIUtils::AVIIndexEntry *entries;
        unsigned int numEntries;
        MovieEncoder_Avi::AVIIndexBlock *nextBlock;

        // 0x839D9AA8
        void Reset()
        {
            entries = 0;
            numEntries = 0;
            nextBlock = 0;
        }
    };

private:
    EA::Allocator::ICoreAllocator *mAllocator;
    void (*mEncodingErrorCallback)(char *, void *);
    void *mEncodingErrorCallbackData;
    unsigned int mBufferSize;
    BufferedWriter mBufferedWriter;
    IAudioEncoder *mAudioEncoder;
    IVideoEncoder *mVideoEncoder;
    unsigned int mMicrosecondsPerFrame;
    unsigned int mMicrosecondsAudioBuffered;
    unsigned int mTotalFrames;
    unsigned int mTotalAudioBlocks;
    MovieEncoder_Avi::AVIIndexBlock mFirstIndexBlock;
    MovieEncoder_Avi::AVIIndexBlock *mActiveAVIIndexBlock;
    unsigned int mNumAVIIndexEntries;
    unsigned int mNumAVIIndexEntriesPerBlock;
    unsigned int mRiffChunkSize;
    unsigned int mNextChunkOffset;
    rw::core::timer::Stopwatch *mStopwatch;
    float mTotalElapsedTime;

public:
    MovieEncoder_Avi(unsigned int);

    virtual ~MovieEncoder_Avi();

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

    float GetTotalElapsedTime();

    void StartTimer();

    void StopTimer();

private:
    unsigned int WriteAVIHeaders();

    static void EncodeAudioData(unsigned char *, unsigned int, void *);

    static void EncodeVideoData(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *);

    unsigned int PadBuffer(unsigned int, unsigned int);

    void AllocateBuffer();

    void FreeBuffer();

    void AddAVIIndexEntry(AVIUtils::AVIIndexEntry &);

    void FreeAVIIndexEntries();

    void ErrorMessage(char *);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_ENCODERS_MOVIEENCODER_AVI_H
