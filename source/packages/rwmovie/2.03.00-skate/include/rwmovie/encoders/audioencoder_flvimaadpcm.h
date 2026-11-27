// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioEncoder_FlvImaAdpcm: the audio encoder of FLV IMA ADPCM sound.

#ifndef RWMOVIE_ENCODERS_AUDIOENCODER_FLVIMAADPCM_H
#define RWMOVIE_ENCODERS_AUDIOENCODER_FLVIMAADPCM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/renderable.h"

namespace rw {
namespace movie {

class FlvImaAdpcm;

/// IAudioEncoder that encodes PCM samples as IMA ADPCM blocks for an FLV file (through FlvImaAdpcm) and hands each encoded
/// block to the encoded-data callback.
class AudioEncoder_FlvImaAdpcm : public IAudioEncoder
{
protected:
    EA::Allocator::ICoreAllocator *mAllocator;
    void (*mEncodedDataCallback)(unsigned char *, unsigned int, void *);
    void (*mEncodingErrorCallback)(char *, void *);
    void *mEncodedDataCallbackData;
    void *mEncodingErrorCallbackData;
    unsigned int mSamplesPerSecond;
    unsigned int mNumChannels;
    FlvImaAdpcm *mFlvImaAdpcm;
    unsigned char *mBuffer;
    bool mIsFirstSample;

public:
    AudioEncoder_FlvImaAdpcm();

    virtual ~AudioEncoder_FlvImaAdpcm();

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

#endif // RWMOVIE_ENCODERS_AUDIOENCODER_FLVIMAADPCM_H
