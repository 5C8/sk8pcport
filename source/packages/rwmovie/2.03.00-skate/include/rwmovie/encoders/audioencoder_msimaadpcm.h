// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioEncoder_MsImaAdpcm: encoder of 16-bit PCM audio to MS IMA ADPCM (movie recording).

#ifndef RWMOVIE_ENCODERS_AUDIOENCODER_MSIMAADPCM_H
#define RWMOVIE_ENCODERS_AUDIOENCODER_MSIMAADPCM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/renderable.h"

namespace rw {
namespace movie {

class MsImaAdpcm;

/// Encoder of 16-bit PCM audio to MS IMA ADPCM blocks: Init allocates the MsImaAdpcm codec ("AudioEncoder_MsImaAdpcm
/// internal codec.") and the encode buffer ("AudioEncoder_MsImaAdpcm encode buffer."); Encode encodes the samples in
/// pieces of at most mSamplesInBuffer samples into the buffer and hands each piece to the encoded data callback
/// (samples with another rate or channel count go to the error callback instead).
class AudioEncoder_MsImaAdpcm : public IAudioEncoder
{
protected:
    EA::Allocator::ICoreAllocator *mAllocator;
    void (*mEncodedDataCallback)(unsigned char *, unsigned int, void *);
    void (*mEncodingErrorCallback)(char *, void *);
    void *mEncodedDataCallbackData;
    void *mEncodingErrorCallbackData;
    unsigned int mSamplesPerSecond;
    unsigned int mNumChannels;
    MsImaAdpcm *mMsImaAdpcm;
    unsigned char *mBuffer;
    unsigned int mBufferSize;
    unsigned int mSamplesInBuffer;
    bool mIsFirstSample;

public:
    AudioEncoder_MsImaAdpcm(unsigned int);

    virtual ~AudioEncoder_MsImaAdpcm();

    virtual void Init(EA::Allocator::ICoreAllocator *);

    virtual void Shutdown();

    virtual void SetEncodedDataCallback(void (*)(unsigned char *, unsigned int, void *), void *);

    virtual void (*GetEncodedDataCallback())(unsigned char *, unsigned int, void *);

    virtual void SetEncodingErrorCallback(void (*)(char *, void *), void *);

    virtual void (*GetEncodingErrorCallback())(char *, void *);

    virtual void SetSamplesPerSecond(unsigned int);

    virtual unsigned int GetSamplesPerSecond();

    virtual void SetNumChannels(unsigned int);

    virtual unsigned int GetNumChannels();

    virtual unsigned int GetBitsPerSecond();

    virtual unsigned int GetQuality();

    virtual unsigned int GetBitsPerSample();

    virtual unsigned int GetBlockSize();

    virtual unsigned int GetSamplesPerBlock();

    virtual unsigned int GetSuggestedDecoderBufferSize();

    virtual unsigned int GetFormatFOURCC();

    virtual void Encode(AudioSamples &);

    virtual void BeginEncoding();

    virtual void EndEncoding();

protected:
    void ErrorMessage(char *);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_ENCODERS_AUDIOENCODER_MSIMAADPCM_H
