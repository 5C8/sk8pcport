// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::MovieEncoder: records the game's video and audio into an AVI or FLV movie file (and takes JPEG photos).

#ifndef FE_MOVIEENCODER_MOVIEENCODER_HPP
#define FE_MOVIEENCODER_MOVIEENCODER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/internal/smart_ptr.h"
#include "EASTL/scoped_ptr.h"
#include "job_manager/job.h"
#include "rwmovie/imovieencoder.h"
#include "rw/core/filesys/ifilestream.h"       // rw::core::filesys::DefaultFileStream

#include <stdio.h>

namespace JPEG {

struct tImageData;

} // namespace JPEG

namespace xcore {

class Allocator;

} // namespace xcore

namespace Sk8 {

class MovieEncoderAllocator;

/// Movie recorder of the replay editor: a job grabs each rendered frame (and the audio mix) and feeds them to
/// rwmovie video (VP6 or JPEG), audio (IMA ADPCM) and container (AVI or FLV) encoders that write the file.
class MovieEncoder
{
public:
    enum EMovieType
    {
        EMovieType_AVI_JPEG = 0,
        EMovieType_AVI_VP6 = 1,
        EMovieType_AVI_VP6_Flipped = 2,
        EMovieType_FLV_VP6 = 3,
    };

    /// Encoding settings: container and codec, compression buffer size, quality, data rate, frame rate, file name.
    struct Settings
    {
        MovieEncoder::EMovieType mMovieType;
        unsigned int mCompressionBufferSize;
        unsigned int mQuality;
        unsigned int mKBytesPerSecond;
        float mFramesPerSecond;
        char mFilename[256];

        Settings()
        : mMovieType(EMovieType_AVI_VP6_Flipped),
              mCompressionBufferSize(0),
              mQuality(1000),
              mKBytesPerSecond(140),
              mFramesPerSecond(0.0)
        {
            mFilename[0] = 0;
        }
    };

    /// User data of the encoder callbacks: the movie encoder and the output file stream.
    struct MovieEncodingUserData
    {
        rw::movie::IMovieEncoder *encoder;
        rw::core::filesys::DefaultFileStream file;

        // (constructor and destructor: compiler-generated, as the PDB has it)

    };

    /// The grabbed frame: texture size, visible size and its pixel buffer.
    struct TextureData
    {
        unsigned int width;
        unsigned int height;
        unsigned int viewWidth;
        unsigned int viewHeight;
        char *buffer;
        unsigned int bufferSize;
    };

    /// Argument of the frame grab job: the encoder and whether the frame is a thumbnail.
    struct JobData
    {
        MovieEncoder *encoder;
        bool thumbnail;
    };

private:
    eastl::scoped_ptr<MovieEncoderAllocator,eastl::smart_ptr_deleter<MovieEncoderAllocator> > mAllocator;
    eastl::scoped_ptr<EA::Jobs::Job,eastl::smart_ptr_deleter<EA::Jobs::Job> > mJob;
    MovieEncoder::JobData mJobData;
    rw::movie::VideoFrame mVideoFrame;
    MovieEncoder::Settings mSettings;
    MovieEncoder::MovieEncodingUserData mUserData;
    MovieEncoder::TextureData mTextureData;
    rw::movie::AudioSamples mAudioSampleBuffer;
    _iobuf *mAudioCaptureFile;
    rw::movie::IVideoEncoder *mVideoEncoder;
    rw::movie::IAudioEncoder *mAudioEncoder;
    rw::movie::IMovieEncoder *mMovieEncoder;

public:
    MovieEncoder();

    ~MovieEncoder();

    void StartEncoding(const MovieEncoder::Settings &settings);

    void StopEncoding();

    bool GrabFrame(bool thumbnail);

    const char *GetMovieFileExtension() const;

    const MovieEncoder::Settings &GetSettings() const;

    bool TakePhoto(JPEG::tImageData &image, unsigned int &bufferSize);

private:
    static void EncodingDataCallback(unsigned char *data, unsigned int numBytes, int offset, rw::movie::IMovieEncoder::DataWriteOrigin origin, void *userData);

    static void EncodingErrorCallback(char *message, void *userData);

    rw::movie::VideoFrame AllocateFrameBuffer(unsigned int width, unsigned int height);

    void FreeFrameBuffers();

    void StartVideoEncoder();

    void StartAudioEncoder();

    void StartMovieEncoder();

    static void GrabFrameProxy(unsigned int id, unsigned int data, unsigned int dataSize, unsigned int formal);

    void GrabFrameImpl(bool thumbnail);

    void GrabAudioFrame();

    rw::movie::AudioSamples AllocateAudioBuffer(unsigned int samplesPerSecond, unsigned int numChannels, unsigned int maxSamples);

    void FreeAudioBuffer(rw::movie::AudioSamples &samples);
};

/// Allocator handed to the rwmovie encoders: blocks of 32 KB or more come from the container allocator, the rest
/// (and container failures) from the heap, whose blocks are remembered so Free can tell them apart.
class MovieEncoderAllocator : public EA::Allocator::ICoreAllocator
{
    typedef eastl::fixed_vector<void *,32,1,eastl::allocator> AddressContainer;
    xcore::Allocator *mContainer;
    xcore::Allocator *mHeap;
    eastl::fixed_vector<void *,32,1,eastl::allocator> mHeapAllocations;

public:
    MovieEncoderAllocator();

    virtual ~MovieEncoderAllocator();

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags);

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset);

    virtual void Free(void *block, unsigned int size);
};

} // namespace Sk8

#endif // FE_MOVIEENCODER_MOVIEENCODER_HPP
