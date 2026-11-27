// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SampleBuffer, the multichannel float sample buffer the mixer passes between plug-ins.

#ifndef RW_AUDIO_CORE_SAMPLEBUFFER_H
#define RW_AUDIO_CORE_SAMPLEBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class System;

/// Buffer of mNumChannels channels of float samples, each mMaxSamples long, one after the other in mpStorage;
/// mNumSamples of them are valid. 3.02 dropped the 2.11.00 reference's SPU slot locking: LockChannel just returns the
/// channel's samples and UnlockChannel does nothing.
class SampleBuffer
{
    System *mpSystem;
    float *mpStorage;
    float *mpTempStore;
    unsigned short mNumSamples;
    unsigned short mMaxSamples;
    unsigned char mNumChannels;

public:
    static unsigned int GetSize(unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, unsigned int *pAlignment, System *pSystem);

    static SampleBuffer *CreateInstance(unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, void *pMem, void *pStorage, System *pSystem);

    // 0x83127BD0
    static unsigned int CalculateStorageSize(unsigned int numChannels, unsigned int maxSamples)
    {
        return numChannels * maxSamples * sizeof(float);
    }

    static unsigned int CalculateSpuStorageSize(unsigned int maxLocks, unsigned int maxSamples);

    void SetStorage(void *pMem);

    void SetMaxSamples(unsigned int maxSamples);

    // 0x83127BE0
    float *LockChannel(unsigned int channel)
    {
        return mpStorage + (channel * mMaxSamples);
    }

    // 0x83127BF8
    void UnlockChannel(unsigned int channel)
    {
        (void)channel;
    }

    // 0x83127C00
    void SetNumSamples(unsigned int numSamples)
    {
        mNumSamples = static_cast<unsigned short>(numSamples);
    }

    // 0x83127C08
    unsigned int GetNumSamples()
    {
        return mNumSamples;
    }

    unsigned int GetMaxSamples();

    unsigned int GetMaxLocks();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_SAMPLEBUFFER_H
