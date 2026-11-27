// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::MovieEncoder (records the replay editor's video and audio into an AVI or FLV file, takes JPEG photos) and
/// Sk8::MovieEncoderAllocator (the allocator it gives the rwmovie and VP6 encoders).

#include "movieencoder.hpp"

#include "assets/gameassetmanager.h"
#include "audio/audiocore.h"
#include "coreallocator/icoreallocator_interface.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"
#include "main/pauseman.h"
#include "render/imageoperateman.h"
#include "render/jpeg.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "renderengine/texturehelper.h"
#include "rwmovie/encoders/audioencoder_flvimaadpcm.h"
#include "rwmovie/encoders/audioencoder_msimaadpcm.h"
#include "rwmovie/encoders/movieencoder_avi.h"
#include "rwmovie/encoders/movieencoder_flv.h"
#include "rwmovie/encoders/videoencoder_jpeg.h"
#include "rwmovie/encoders/videoencoder_vp6.h"
#include "vp6/decode.h"
#include "xcore/impl/xallocator.h"
#include <exception>
#include <stdio.h>
#include <string.h>

/// The xcore allocator singleton (core and resource allocators per memory category, the container allocator).
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

namespace {

/// Allocations of at least this size go to the container allocator first (MovieEncoderAllocator::Alloc).
enum { kContainerAllocMinSize = 0x8000 };

// 0x8383B4A0
/**
  \brief The height of a 4:3 picture.
  \param width  Its width.
  \return       width * 3 / 4.
*/
#line 19
unsigned int Get43Height(unsigned int width)
{
    return width * 3 / 4;
}

// 0x83824CD8
/**
  \brief Creates the video encoder of a movie type: JPEG for AVI_JPEG, VP6 (quality range 10, not flipped) for
         the VP6 types.
  \param settings  The encoding settings.
  \return          The new encoder (NULL for an unknown type, after an assert).
*/
#line 27
rw::movie::IVideoEncoder *CreateVideoEncoder(const Sk8::MovieEncoder::Settings &settings)
{
    switch (settings.mMovieType)
    {
    case Sk8::MovieEncoder::EMovieType_AVI_JPEG:
        {
            return new (kMemCategory_MoviePlayer, "VideoEncoder_Jpeg", EA::Allocator::MEM_PERM) rw::movie::VideoEncoder_Jpeg();
        }
        break;
    case Sk8::MovieEncoder::EMovieType_AVI_VP6:
    case Sk8::MovieEncoder::EMovieType_AVI_VP6_Flipped:
    case Sk8::MovieEncoder::EMovieType_FLV_VP6:
        {
            return new (kMemCategory_MoviePlayer, "VideoEncoder_VP6", EA::Allocator::MEM_PERM) rw::movie::VideoEncoder_Vp6(10, false);
        }
        break;
    default:
        XCORE_ASSERT(xFAIL);
    }

    return NULL;
}

// 0x83824DF8
/**
  \brief Creates the container encoder of a movie type: AVI (with the settings' compression buffer size) or FLV.
  \param settings  The encoding settings.
  \return          The new encoder (NULL for an unknown type, after an assert).
*/
#line 52
rw::movie::IMovieEncoder *CreateMovieEncoder(const Sk8::MovieEncoder::Settings &settings)
{
    switch (settings.mMovieType)
    {
    case Sk8::MovieEncoder::EMovieType_AVI_JPEG:
    case Sk8::MovieEncoder::EMovieType_AVI_VP6:
    case Sk8::MovieEncoder::EMovieType_AVI_VP6_Flipped:
        {
            return new (kMemCategory_MoviePlayer, "MovieEncoder_Avi", EA::Allocator::MEM_PERM) rw::movie::MovieEncoder_Avi(settings.mCompressionBufferSize);
        }
        break;
    case Sk8::MovieEncoder::EMovieType_FLV_VP6:
        {
            return new (kMemCategory_MoviePlayer, "MovieEncoder_Flv", EA::Allocator::MEM_PERM) rw::movie::MovieEncoder_Flv();
        }
        break;
    default:
        XCORE_ASSERT(xFAIL);
    }

    return NULL;
}

// 0x83824F18
/**
  \brief Creates the audio encoder of a movie type: Microsoft IMA ADPCM (32 KB buffer) for AVI, FLV IMA ADPCM for FLV.
  \param settings  The encoding settings.
  \return          The new encoder (NULL for an unknown type, after an assert).
*/
#line 77
rw::movie::IAudioEncoder *CreateAudioEncoder(const Sk8::MovieEncoder::Settings &settings)
{
    switch (settings.mMovieType)
    {
    case Sk8::MovieEncoder::EMovieType_AVI_JPEG:
    case Sk8::MovieEncoder::EMovieType_AVI_VP6:
    case Sk8::MovieEncoder::EMovieType_AVI_VP6_Flipped:
        {
            return new (kMemCategory_MoviePlayer, "AudioEncoder_MsImaAdpcm", EA::Allocator::MEM_PERM) rw::movie::AudioEncoder_MsImaAdpcm(0x8000);
        }
        break;
    case Sk8::MovieEncoder::EMovieType_FLV_VP6:
        {
            return new (kMemCategory_MoviePlayer, "AudioEncoder_FlvImaAdpcm", EA::Allocator::MEM_PERM) rw::movie::AudioEncoder_FlvImaAdpcm();
        }
        break;
    default:
        XCORE_ASSERT(xFAIL);
    }

    return NULL;
}

// 0x83825038
/**
  \brief The file extension of a movie type.
  \param settings  The encoding settings.
  \return          "avi" or "flv" (NULL for an unknown type, after an assert).
*/
#line 102
const char *GetExtension(const Sk8::MovieEncoder::Settings &settings)
{
    switch (settings.mMovieType)
    {
    case Sk8::MovieEncoder::EMovieType_AVI_JPEG:
    case Sk8::MovieEncoder::EMovieType_AVI_VP6:
    case Sk8::MovieEncoder::EMovieType_AVI_VP6_Flipped:
        {
            return "avi";
        }
        break;
    case Sk8::MovieEncoder::EMovieType_FLV_VP6:
        {
            return "flv";
        }
        break;
    default:
        XCORE_ASSERT(xFAIL);
    }

    return NULL;
}

} // namespace

namespace Sk8 {

// 0x8383B4B8
/**
  \brief Takes the container allocator and the movie player's heap, and makes this the VP6 codec's allocator.
*/
#line 133
MovieEncoderAllocator::MovieEncoderAllocator()
{

    mContainer = TheXAllocator::Get().AcquireContainerAllocator();
    mHeap = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_MoviePlayer);

    XCORE_ASSERT(mContainer != NULL);
    XCORE_ASSERT(mHeap != NULL);

    vp6::SetAllocator(this);
}

// 0x8383B948
/**
  \brief Gives the container allocator back and clears the VP6 codec's allocator.
*/
MovieEncoderAllocator::~MovieEncoderAllocator()
{
    TheXAllocator::Get().ReleaseContainerAllocator();
    vp6::SetAllocator(NULL);
}

// 0x8383B5A0
/**
  \brief Allocates a block: from the container allocator when it is big enough (and the container has room),
         else from the heap, whose blocks are remembered for Free.
  \param size   Size in bytes.
  \param name   Debug name.
  \param flags  EA::Allocator flags.
  \return       The block.
*/
#line 151
void *MovieEncoderAllocator::Alloc(unsigned int size, const char *name, unsigned int flags)
{

    void *ptr = NULL;
    if (size >= kContainerAllocMinSize)
    {
        ptr = mContainer->Alloc(size, name, flags | xcore::kMB_ALLOW_FAIL);

        if (ptr == NULL)
        {
            XCORE_SPAM("MovieEncoderAllocator: Container Alloc Failed! %d bytes for %s\n", size, name);
        }
    }

    if (ptr == NULL)
    {
        ptr = mHeap->Alloc(size, name, flags);
        mHeapAllocations.push_back(ptr);
        XCORE_SPAM("MovieEncoderAllocator: Heap Alloc [%p] %d bytes for %s\n", ptr, size, name);
    }
    else
    {
        XCORE_SPAM("MovieEncoderAllocator: Container Alloc [%p] %d bytes for %s\n", ptr, size, name);
    }

    return ptr;
}

// 0x8383B718
/**
  \brief Aligned allocation: only the default alignment is supported, so this is Alloc.
  \param size         Size in bytes.
  \param name         Debug name.
  \param flags        EA::Allocator flags.
  \param align        Alignment (at most xcore::kDEFAULT_ALIGN).
  \param alignOffset  Alignment offset (must be 0).
  \return             The block.
*/
#line 179
void *MovieEncoderAllocator::Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
    XCORE_ASSERT(alignOffset == 0);
    XCORE_ASSERT(align <= xcore::kDEFAULT_ALIGN);
    return Alloc(size, name, flags);
}

// 0x8383B7C0
/**
  \brief Frees a block to the allocator it came from (the heap if it is in the heap list, else the container).
  \param block  The block.
  \param size   Its size.
*/
#line 186
void MovieEncoderAllocator::Free(void *block, unsigned int size)
{
    AddressContainer::iterator it = eastl::find(mHeapAllocations.begin(), mHeapAllocations.end(), block);
    if (it != mHeapAllocations.end())
    {
        // Heap block.
        xcore::vector_eraseback(mHeapAllocations, it);
        mHeap->Free(block, size);

        XCORE_SPAM("MovieEncoderAllocator: Heap Free [%p]\n", block);
    }
    else
    {
        // Container block.
        XCORE_SPAM("MovieEncoderAllocator: Container Free [%p]\n", block);
        mContainer->Free(block, size);
    }
}

// 0x838250C8
/**
  \brief Creates an idle encoder (no encoders, buffers or job).
*/
MovieEncoder::MovieEncoder()
{
    mVideoEncoder = NULL;
    mAudioEncoder = NULL;
    mMovieEncoder = NULL;
    mAudioCaptureFile = NULL;
    mAudioSampleBuffer.samples = NULL;
    mVideoFrame.pixels = NULL;

    rw::core::stdc::MemClear(&mTextureData, sizeof(mTextureData));
}

// 0x83825178
/**
  \brief Destroys the encoder, which must have been stopped (StopEncoding).
*/
#line 228
MovieEncoder::~MovieEncoder()
{
    XCORE_ASSERT(mVideoEncoder == NULL);
    XCORE_ASSERT(mAudioEncoder == NULL);
    XCORE_ASSERT(mMovieEncoder == NULL);

    XCORE_ASSERT(mAudioSampleBuffer.samples == NULL);


    XCORE_ASSERT(mVideoFrame.pixels == NULL);
    XCORE_ASSERT(mTextureData.buffer == NULL);
}

// 0x838252C0
/**
  \brief The file extension of the current movie type ("avi" or "flv").
*/
const char *MovieEncoder::GetMovieFileExtension() const
{
    return GetExtension(mSettings);
}

// 0x838252F0
/**
  \brief Starts recording: checks and keeps the settings, then starts the video, audio and container encoders.
  \param settings  The encoding settings.
*/
#line 248
void MovieEncoder::StartEncoding(const MovieEncoder::Settings &settings)
{
    XCORE_ASSERT(settings.mCompressionBufferSize != 0);
    XCORE_ASSERT(settings.mQuality <= 10000);
    XCORE_ASSERT(settings.mKBytesPerSecond >= 10);
    XCORE_ASSERT(settings.mFramesPerSecond > 0.0f);
    mSettings = settings;


    StartVideoEncoder();
    StartAudioEncoder();
    StartMovieEncoder();
}

// 0x83825408
/**
  \brief Creates and sets up the video encoder (frame rate, quality, bit rate for VP6, the 4:3 size of the visible
         part of the down-sampled screen), the encoder allocator, the grab buffer and the encoder's frame buffer.
*/
#line 264
void MovieEncoder::StartVideoEncoder()
{
    XCORE_ASSERT(mVideoEncoder == NULL);
    mVideoEncoder = CreateVideoEncoder(mSettings);


    mVideoEncoder->SetFramesPerSecond(mSettings.mFramesPerSecond);
    mVideoEncoder->SetQuality(mSettings.mQuality);
    if (mSettings.mMovieType == EMovieType_AVI_VP6 || mSettings.mMovieType == EMovieType_AVI_VP6_Flipped || mSettings.mMovieType == EMovieType_FLV_VP6)
        mVideoEncoder->SetBitsPerSecond(mSettings.mKBytesPerSecond * 8 * 1024);

    mAllocator.reset(new (kMemCategory_MoviePlayer, "MovieEncoderAllocator", EA::Allocator::MEM_PERM) MovieEncoderAllocator);
    EA::Allocator::ICoreAllocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_MoviePlayer);

    int texWidth, texHeight, viewWidth, viewHeight;
    unsigned int bufferSize;
    Render::RenderMan::Get()->GetPostFX().GetDownSampledScreenTextureSize(&texWidth, &texHeight, &viewWidth, &viewHeight, &bufferSize);

    // Buffer the down-sampled screen is extracted into for each frame (GrabFrame).
    XCORE_ASSERT(mTextureData.buffer == NULL);
    mTextureData.width = texWidth;
    mTextureData.height = texHeight;
    mTextureData.viewWidth = viewWidth;
    mTextureData.viewHeight = viewHeight;
    mTextureData.bufferSize = bufferSize;
    mTextureData.buffer = static_cast<char *>(coreAllocator->Alloc(mTextureData.bufferSize, "TextureBuffer", 0, 16, 0));
    XCORE_ASSERT(mTextureData.buffer != NULL);

    // The movie is the visible width at 4:3.
    unsigned int encoderWidth = viewWidth;
    unsigned int encoderHeight = Get43Height(encoderWidth);
    mVideoEncoder->SetWidth(encoderWidth);
    mVideoEncoder->SetHeight(encoderHeight);
    mVideoEncoder->Init(coreAllocator);

    mVideoFrame = AllocateFrameBuffer(mVideoEncoder->GetWidth(), mVideoEncoder->GetHeight());
}

// 0x838257B0
/**
  \brief Creates and sets up the audio encoder (22050 Hz stereo, a buffer of two frames of samples) and starts
         capturing the audio mix into the sample buffer.
*/
#line 305
void MovieEncoder::StartAudioEncoder()
{

    XCORE_ASSERT(mAudioEncoder == NULL);
    mAudioEncoder = CreateAudioEncoder(mSettings);

    if (mAudioEncoder == NULL)
    {
        return;
    }

    unsigned int samplesPerSec = 22050;

    mAudioSampleBuffer = AllocateAudioBuffer(samplesPerSec, 2, (samplesPerSec * 2) / mSettings.mFramesPerSecond);
    mAudioSampleBuffer.numSamples = 0;

    mAudioEncoder->SetNumChannels(mAudioSampleBuffer.numChannels);
    mAudioEncoder->SetSamplesPerSecond(mAudioSampleBuffer.samplesPerSecond);

    mAudioEncoder->Init(EA::Allocator::ICoreAllocator::GetDefaultAllocator());

    // mAudioCaptureFile, when set, also gets the raw samples (nothing in the shipped code opens it).



    SingletonHolder<Audio::AudioCore, DynamicMemorySingletonTypeTraits<Audio::AudioCore> >::Get().StartSampleCapture(&mAudioSampleBuffer, mAudioSampleBuffer.numSamples, mAudioCaptureFile);
}

// 0x83825978
/**
  \brief Creates the container encoder, gives it the video and audio encoders, opens the output file and starts
         encoding.
*/
#line 335
void MovieEncoder::StartMovieEncoder()
{

    XCORE_ASSERT(mMovieEncoder == NULL);
    XCORE_ASSERT(mVideoEncoder != NULL);

    EA::Allocator::ICoreAllocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_MoviePlayer);

    mMovieEncoder = CreateMovieEncoder(mSettings);

    mMovieEncoder->SetVideoEncoder(mVideoEncoder);
    mMovieEncoder->SetAudioEncoder(mAudioEncoder);

    mUserData.file.Open(mSettings.mFilename, rw::core::filesys::AsyncOp::FOPEN_READWRITE | rw::core::filesys::AsyncOp::FOPEN_CREATE | rw::core::filesys::AsyncOp::FOPEN_OVERWRITE);

    mUserData.encoder = mMovieEncoder;

    mMovieEncoder->SetEncodedDataCallback(MovieEncoder::EncodingDataCallback, &mUserData);
    mMovieEncoder->SetEncodingErrorCallback(MovieEncoder::EncodingErrorCallback, NULL);
    mMovieEncoder->Init(coreAllocator);

    mMovieEncoder->BeginEncoding();
}

// 0x83825B48
/**
  \brief Entry point of the frame grab job.
  \param id        Job id (unused).
  \param data      The job's data: a MovieEncoder::JobData.
  \param dataSize  Its size (unused).
*/
#line 361
void MovieEncoder::GrabFrameProxy(unsigned int id, unsigned int data, unsigned int dataSize, unsigned int)
{
    MovieEncoder::JobData *jobData = reinterpret_cast<MovieEncoder::JobData *>(data);
    XCORE_ASSERT(jobData);
    jobData->encoder->GrabFrameImpl(jobData->thumbnail);
}

// 0x83825BB8
/**
  \brief Grabs the current frame: extracts the down-sampled screen and starts a job that encodes it (and the
         audio), unless the previous frame's job is still running, the stream focus is not loaded or the game is
         not paused for encoding.
  \param thumbnail  Also write a JPEG thumbnail of this frame.
  \return           Whether a frame was grabbed.
*/
#line 370
bool MovieEncoder::GrabFrame(bool thumbnail)
{
    if (mJob && !mJob->IsDone())
    {
        return false;
    }

    // Only while the world is streamed in
    if (!SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().IsStreamFocusLoaded())
    {
        return false;
    }

    // and the game is held for encoding.
    if (!ThePauseMan::Instance().IsActive(kPAUSE_FLAG_ENCODING))
    {
        return false;
    }

    mJob.reset(new EA::Jobs::Job);
    mJob->SetCode(MovieEncoder::GrabFrameProxy);
    mJob->SetData(&mJobData, sizeof(mJobData));
    mJob->SetAffinity(EA::Jobs::JOB_AFFINITY_0);
    mJob->SetName("encoderjob");

    mJobData.encoder = this;
    mJobData.thumbnail = thumbnail;


    renderengine::TextureHelper *dsst = static_cast<renderengine::TextureHelper *>(Render::RenderMan::Get()->GetPostFX().GetDownSampledScreenTexture());


    if (!dsst->Extract(mTextureData.buffer, mTextureData.bufferSize, 0, 0))
    {
        XCORE_ASSERT_MSG(false, "Error: Extracting pixel data!\n");
        return false;
    }


    SingletonHolder<Job::cJobManager, DynamicMemorySingletonTypeTraits<Job::cJobManager> >::Get().GetJobScheduler().AddJobs(mJob.get(), 1);

    return true;
}

// 0x83825DB8
/**
  \brief The frame grab job: copies the visible lines of the grabbed screen into the middle of the video frame,
         encodes the audio and the frame (bottom-up for EMovieType_AVI_VP6_Flipped), and for a thumbnail writes
         a 160-pixel-wide JPEG next to the movie file.
  \param thumbnail  Also write the thumbnail.
*/
#line 416
void MovieEncoder::GrabFrameImpl(bool thumbnail)
{
    // The visible lines are centered vertically in the (4:3) frame.
    unsigned int heightStart = (mVideoFrame.height - mTextureData.viewHeight) / 2;
    unsigned int heightEnd = heightStart + mTextureData.viewHeight;
    XCORE_ASSERT(heightEnd <= mVideoFrame.height);

    unsigned int srcStride = mTextureData.width;
    unsigned int dstStride = mVideoFrame.width;
    unsigned int copyCount = dstStride * 4;

    unsigned int *srcStart = reinterpret_cast<unsigned int *>(mTextureData.buffer);
    unsigned int *dstStart = reinterpret_cast<unsigned int *>(mVideoFrame.pixels) + heightStart * dstStride;


    for (unsigned int h = heightStart; h < heightEnd; ++h)
    {
        rw::core::stdc::MemCopy(dstStart, srcStart, copyCount);
        srcStart += srcStride;
        dstStart += dstStride;
    }



    if (mAudioEncoder != NULL)
    {
        GrabAudioFrame();
    }

    if (mSettings.mMovieType == EMovieType_AVI_VP6_Flipped)
    {
        // The same frame read bottom-up: start at the last line, negative stride.
        rw::movie::VideoFrame flipped;
        flipped.width = mVideoFrame.width;
        flipped.height = mVideoFrame.height;
        flipped.stride = -mVideoFrame.stride;

        flipped.pixels = reinterpret_cast<rw::movie::ARGB32 *>(reinterpret_cast<char *>(mVideoFrame.pixels) + (mVideoFrame.height - 1) * mVideoFrame.stride);

        mMovieEncoder->AddVideoFrame(flipped);
    }
    else
    {
        mMovieEncoder->AddVideoFrame(mVideoFrame);
    }


    if (thumbnail)
    {
        EA::Allocator::ICoreAllocator &allocator = TheXAllocator::Get().GetCoreAllocator(kMemCategory_MoviePlayer);

        int bpp = 32;

        JPEG::tImageData writeImage;
        writeImage.width = mVideoFrame.width;
        writeImage.height = mVideoFrame.height;
        writeImage.rowpitch = mVideoFrame.width * (bpp >> 3);
        writeImage.bpp = bpp;
        writeImage.data = mVideoFrame.pixels;

        JPEG::tImageData thumbImage;
        thumbImage.width = 160;
        thumbImage.height = Get43Height(thumbImage.width);
        thumbImage.rowpitch = thumbImage.width * (bpp >> 3);
        thumbImage.bpp = bpp;
        thumbImage.data = allocator.Alloc(thumbImage.width * thumbImage.height * 4, "TempJPG", 0);


        XCORE_ASSERT(Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( writeImage, thumbImage ));

        // The thumbnail is the movie's file name with the extension .JPG.
        char thumbnailFile[256];
        strcpy(thumbnailFile, mSettings.mFilename);
        char *extension = strrchr(thumbnailFile, '.');
        if (extension != NULL)
        {
            *extension = '\0';
        }
        strcat(thumbnailFile, ".JPG");

        JPEG::WriteJPEG(thumbnailFile, thumbImage, allocator, 80);


        allocator.Free(thumbImage.data, 0);
    }
}

// 0x83826180
/**
  \brief Stops recording: waits for the frame job, stops the audio capture, ends the movie and closes the file,
         then frees the buffers and destroys the encoders and the allocator.
*/
void MovieEncoder::StopEncoding()
{
    if (mJob)
    {
        mJob->WaitOn(NULL, NULL, -1);
        mJob.reset(NULL);
    }

    SingletonHolder<Audio::AudioCore, DynamicMemorySingletonTypeTraits<Audio::AudioCore> >::Get().StopSampleCapture();
    if (mAudioCaptureFile != NULL)
    {
        fclose(mAudioCaptureFile);
    }
    mAudioCaptureFile = NULL;

    mMovieEncoder->EndEncoding();
    mUserData.file.Close();

    FreeFrameBuffers();

    if (mVideoEncoder != NULL)
    {
        mVideoEncoder->Shutdown();
    }

    FreeAudioBuffer(mAudioSampleBuffer);

    if (mAudioEncoder != NULL)
    {
        mAudioEncoder->Shutdown();
    }

    if (mMovieEncoder != NULL)
    {
        mMovieEncoder->Shutdown();
    }

    delete mVideoEncoder;
    mVideoEncoder = NULL;
    delete mAudioEncoder;
    mAudioEncoder = NULL;
    delete mMovieEncoder;
    mMovieEncoder = NULL;

    mAllocator.reset(NULL);
}

// 0x83826400
/**
  \brief Pumps one frame's time of the captured audio into the sample buffer and gives the samples to the
         movie encoder.
*/
void MovieEncoder::GrabAudioFrame()
{
    SingletonHolder<Audio::AudioCore, DynamicMemorySingletonTypeTraits<Audio::AudioCore> >::Get().SampleCapturePumpDac(1.0 / mVideoEncoder->GetFramesPerSecond());

    mMovieEncoder->AddAudioSamples(mAudioSampleBuffer);
    mAudioSampleBuffer.numSamples = 0;
}

// 0x838264A0
/**
  \brief Encoded data callback of the movie encoder: seeks the output file as asked, then writes the data.
  \param data      The encoded data.
  \param numBytes  Its size.
  \param offset    Seek offset, relative to origin.
  \param origin    Where offset counts from.
  \param userData  The MovieEncodingUserData.
*/
void MovieEncoder::EncodingDataCallback(unsigned char *data, unsigned int numBytes, int offset, rw::movie::IMovieEncoder::DataWriteOrigin origin, void *userData)
{
    if (userData != NULL)
    {
        MovieEncodingUserData *movieUserData = static_cast<MovieEncodingUserData *>(userData);

        if (movieUserData->encoder != NULL)
        {
            switch (origin)
            {
            case rw::movie::IMovieEncoder::DATAWRITEORIGIN_START:
                movieUserData->file.Seek(offset, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
                break;
            case rw::movie::IMovieEncoder::DATAWRITEORIGIN_END:
                movieUserData->file.Seek(offset, rw::core::filesys::IFileStream::SEEKORIGIN_END);
                break;
            case rw::movie::IMovieEncoder::DATAWRITEORIGIN_CURRENT:
                movieUserData->file.Seek(offset, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                break;
            }

            movieUserData->file.Write(data, numBytes);
        }
    }
}

// 0x838265C8
/**
  \brief Encoding error callback of the movie encoder: asserts with the message.
  \param message   The error message.
  \param userData  Unused.
*/
#line 594
void MovieEncoder::EncodingErrorCallback(char *message, void *userData)
{
    XCORE_ASSERT_MSG(false, "MovieEncoder: Error! %s\n", message);
}

// 0x83826620
/**
  \brief Allocates a sample buffer (16-bit samples) from the movie player's resource allocator.
  \param samplesPerSecond  Sample rate.
  \param numChannels       Number of channels.
  \param maxSamples        Capacity, in samples per channel.
  \return                  The buffer (numSamples = maxSamples).
*/
rw::movie::AudioSamples MovieEncoder::AllocateAudioBuffer(unsigned int samplesPerSecond, unsigned int numChannels, unsigned int maxSamples)
{
    rw::movie::AudioSamples samples;
    samples.samplesPerSecond = samplesPerSecond;
    samples.numChannels = numChannels;
    samples.numSamples = maxSamples;

    rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_MoviePlayer);
    samples.samples = static_cast<short *>(resourceAllocator.Allocate(rw::ResourceDescriptor(rw::MemoryResourceDescriptor(maxSamples * numChannels * sizeof(short), 4)), "MovieEncoder AudioSamples").GetMemoryResource());

    return samples;
}

// 0x83826748
/**
  \brief Frees a sample buffer from AllocateAudioBuffer (if it has one).
  \param samples  The buffer; its samples pointer is cleared.
*/
void MovieEncoder::FreeAudioBuffer(rw::movie::AudioSamples &samples)
{
    if (samples.samples != NULL)
    {
        rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_MoviePlayer);
        resourceAllocator.Free(samples.samples);
        samples.samples = NULL;
    }
}

// 0x838267C0
/**
  \brief Allocates a cleared 32-bit frame buffer from the movie player's resource allocator.
  \param width   Width in pixels.
  \param height  Height in pixels.
  \return        The frame.
*/
rw::movie::VideoFrame MovieEncoder::AllocateFrameBuffer(unsigned int width, unsigned int height)
{
    rw::movie::VideoFrame frame;
    frame.width = width;
    frame.height = height;

    rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_MoviePlayer);

    frame.stride = width * 4;
    unsigned int frameBufferNumBytes = height * frame.stride;
    frame.pixels = static_cast<rw::movie::ARGB32 *>(resourceAllocator.Allocate(rw::ResourceDescriptor(rw::MemoryResourceDescriptor(frameBufferNumBytes, 4)), "MovieEncoder VideoFrame").GetMemoryResource());
    memset(frame.pixels, 0, frameBufferNumBytes);

    return frame;
}

// 0x838268F8
/**
  \brief Frees the video frame and the grab buffer, and clears both descriptions.
*/
#line 659
void MovieEncoder::FreeFrameBuffers()
{
    XCORE_ASSERT(mVideoFrame.pixels != NULL);
    XCORE_ASSERT(mTextureData.buffer != NULL);

    rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_MoviePlayer);
    resourceAllocator.Free(mVideoFrame.pixels);
    resourceAllocator.Free(mTextureData.buffer);

    rw::core::stdc::MemClear(&mVideoFrame, sizeof(mVideoFrame));
    rw::core::stdc::MemClear(&mTextureData, sizeof(mTextureData));
}

// 0x838269D8
/**
  \brief Takes a photo: extracts the down-sampled screen into a new buffer.
  \param image       Gets the image (32 bpp; the texture's width and height; data is the buffer, which the
                     caller frees with the movie player's core allocator).
  \param bufferSize  Gets the buffer's size.
  \return            Whether the screen could be extracted.
*/
#line 675
bool MovieEncoder::TakePhoto(JPEG::tImageData &image, unsigned int &bufferSize)
{
    int texWidth, texHeight, viewWidth, viewHeight;
    Render::RenderMan::Get()->GetPostFX().GetDownSampledScreenTextureSize(&texWidth, &texHeight, &viewWidth, &viewHeight, NULL);
    renderengine::TextureHelper *dsst = static_cast<renderengine::TextureHelper *>(Render::RenderMan::Get()->GetPostFX().GetDownSampledScreenTexture());






    bufferSize = dsst->GetLinearBufferSize(0);
    EA::Allocator::ICoreAllocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_MoviePlayer);
    char *buffer = static_cast<char *>(coreAllocator->Alloc(bufferSize, "TextureBuffer", 0, 16, 0));
    XCORE_ASSERT(buffer != NULL);


    if (!dsst->Extract(buffer, bufferSize, 0, 0))
    {
        XCORE_ASSERT_MSG(false, "Error: Extracting pixel data!\n");
        return false;
    }


    int bpp = 32;
    int rowpitch = texWidth * (bpp >> 3);


    image.width = texWidth;
    image.height = texHeight;
    image.rowpitch = rowpitch;
    image.bpp = bpp;
    image.data = buffer;


    return true;
}

} // namespace Sk8
