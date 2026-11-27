// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioDecoder_Snd9: movie audio "decoder" that hands the movie's audio stream to a Snd9 sound
/// stream tap, which decodes and plays it.
/// The rwmovie_snd9 library shipped without debug info, so this file was rebuilt from the binary (layout,
/// names of statics and locals are reconstructions).

#include "rwmovie/decoders/audiodecoder_snd9.h"

#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rw/core/filesys/stream.h"
#include "snd/sndo.h"

namespace rw {
namespace movie {

// Sizes of the sound stream tap, passed both to SNDSTRM_overheadtap (to size the overhead buffer) and to
// SNDSTRM_createtap; their meaning in the Snd9 API is not known.
enum
{
    kTapSize1 = 1,
    kTapSize2 = 30
};

// A sound stream handle or sound request handle that has not been created yet.
enum
{
    kInvalidSndHandle = -1
};

// Alignment of the tap overhead buffer.
enum
{
    kTapOverheadAlignment = 16
};

/**
  \brief Constructs the decoder with no sound stream yet.

  The sound stream tap is created later, by SetStreamTapHandle, and destroyed by Shutdown; its handle and
  the handle of the sound request queued in it stay kInvalidSndHandle until then. Init can replace the
  allocator.

  \param allocator  Allocator of the tap overhead buffer; must not be NULL.
*/
// 0x839DFF70
AudioDecoder_Snd9::AudioDecoder_Snd9(EA::Allocator::ICoreAllocator *allocator)
{
    EA_ASSERT_MSG(allocator, "allocator is NULL\n");
    mAllocator = allocator;
    mStreamTapHandle = NULL;
    mStreamRequestId = 0;
    mStrmTapOverheadBuf = NULL;
    mStrmTapSndstreamHandle = kInvalidSndHandle;
    mSndRequestHandle = kInvalidSndHandle;
}

/**
  \brief Destroys the decoder; Shutdown releases the sound stream.
*/
// 0x839DFDD0
AudioDecoder_Snd9::~AudioDecoder_Snd9()
{
}

/**
  \brief Sets the allocator of the tap overhead buffer; the audio format arguments are not used.
  \param allocator  Allocator of the tap overhead buffer.
*/
// 0x839DFDE0
void AudioDecoder_Snd9::Init(EA::Allocator::ICoreAllocator *allocator, unsigned int, unsigned int, unsigned int)
{
    mAllocator = allocator;
}

/**
  \brief Destroys the sound stream, if one was created, and frees the tap overhead buffer.
*/
// 0x839DFDE8
void AudioDecoder_Snd9::Shutdown()
{
    if (mStrmTapSndstreamHandle >= 0)
    {
        SNDSTRM_destroy(mStrmTapSndstreamHandle);
    }

    if (mAllocator != NULL && mStrmTapOverheadBuf != NULL)
    {
        mAllocator->Free(mStrmTapOverheadBuf, 0);
        mStrmTapOverheadBuf = NULL;
    }
}

/**
  \brief Creates a sound stream tap on the movie's stream and queues the movie's sound request in it.
  \param streamTapHandle  File system stream the audio is read from; NULL creates nothing.
  \param streamRequestId  Sound request to queue in the tap; 0 queues none.
*/
// 0x839DFE58
void AudioDecoder_Snd9::SetStreamTapHandle(rw::core::filesys::Stream *streamTapHandle, int streamRequestId)
{
    mStreamTapHandle = streamTapHandle;
    mStreamRequestId = streamRequestId;

    if (streamTapHandle != NULL)
    {
        int overheadSize = SNDSTRM_overheadtap(kTapSize1, kTapSize2);
        mStrmTapOverheadBuf = mAllocator->Alloc(overheadSize, "tapOverhead", EA::Allocator::MEM_PERM,
                                                kTapOverheadAlignment, 0);

        SNDPLAYOPTS playOptions;
        SNDplaysetdef(&playOptions);
        mStrmTapSndstreamHandle = SNDSTRM_createtap(mStreamTapHandle, &playOptions, kTapSize1, kTapSize2,
                                                    mStrmTapOverheadBuf, overheadSize);
        if (mStrmTapSndstreamHandle < 0)
        {
            // No sound stream: the stream and the overhead buffer are not needed any more.
            mStreamTapHandle->Destroy();
            mAllocator->Free(mStrmTapOverheadBuf, 0);
            mStrmTapOverheadBuf = NULL;
        }

        if (mStreamRequestId != 0)
        {
            mSndRequestHandle = SNDSTRM_queuerequestid(mStrmTapSndstreamHandle, -1, mStreamRequestId);
        }
    }
}

/**
  \brief Does nothing: the sound stream tap decodes and plays the audio itself.
*/
// 0x839DFF58
void AudioDecoder_Snd9::Decode(AudioRenderable **)
{
}

/**
  \brief Returns the handle of the sound stream tap.
  \return  The handle, -1 while there is none (or SNDSTRM_createtap's error code).
*/
// 0x839DFF60
int AudioDecoder_Snd9::GetSndStrmHandle()
{
    return mStrmTapSndstreamHandle;
}

/**
  \brief Returns the handle of the movie's sound request queued in the tap.
  \return  The handle, -1 while there is none.
*/
// 0x839DFF68
int AudioDecoder_Snd9::GetSndRequestHandle()
{
    return mSndRequestHandle;
}

} // namespace movie
} // namespace rw
