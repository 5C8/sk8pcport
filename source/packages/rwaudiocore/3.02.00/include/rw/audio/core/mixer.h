// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Mixer, which runs the voices' plug-in chains for each mixer frame.

#ifndef RW_AUDIO_CORE_MIXER_H
#define RW_AUDIO_CORE_MIXER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class PlugIn;
class SampleBuffer;
class System;
class Voice;

/// The audio core's mixer: Execute runs every voice's plug-in chain for one mixer frame (the input plug-ins, then
/// each plug-in's process function), timing voices and plug-ins with GetCpuCycle. Its three frame buffers (mBuffer,
/// 256 samples x 64 channels each, 128-byte aligned) are wrapped in the sample buffers the plug-ins read and write;
/// SwapBuffers exchanges source and destination. While a plug-in runs, the mixer holds its source format, the
/// accumulated pitch and the mix time.
class Mixer
{
    // MIXER_FRAME_SIZE (256) * MAX_ROUTE_CHANNELS (64) samples per buffer in the rwaudiocore 2.11.00 reference.
    __declspec(align(128)) float mBuffer[3][16384];
    double mCurrentMixTime;
    System *mpSystem;
    SampleBuffer *mpSampleBuffer[3];
    MixerExecuteParams *mpMixerExecuteParams;
    unsigned int mMixerCpuCycles;
    int mSrcNumSamples;
    float mSrcSampleRate;
    float mTotalPitch;
    unsigned char mSrcNumChannels;

public:
    Mixer();

    // 0x83127C10
    void SetSystem(System *pSystem)
    {
        mpSystem = pSystem;
    }

    BufferStatus Execute(MixerExecuteParams *pMixerExecuteParams);

    // 0x83127C20
    SampleBuffer *GetSrcSampleBuffer()
    {
        return mpSampleBuffer[0];
    }

    // 0x83127C30
    SampleBuffer *GetDstSampleBuffer()
    {
        return mpSampleBuffer[1];
    }

    // 0x83127C40
    void SwapBuffers()
    {
        SampleBuffer *pTempSampleBuffer = mpSampleBuffer[1];
        mpSampleBuffer[1] = mpSampleBuffer[0];
        mpSampleBuffer[0] = pTempSampleBuffer;
    }

    // 0x83127C68
    void SetPitch(float pitch)
    {
        mTotalPitch = pitch;
    }

    // 0x83127C78
    void ScalePitch(float pitch)
    {
        mTotalPitch *= pitch;
    }

    // 0x83127C90
    float GetPitch()
    {
        return mTotalPitch;
    }

    // 0x83127CA0
    int GetSrcNumSamples()
    {
        return mSrcNumSamples;
    }

    // 0x83127CB0
    int GetSrcNumChannels()
    {
        return mSrcNumChannels;
    }

    // 0x83127CC0
    float GetSrcSampleRate()
    {
        return mSrcSampleRate;
    }

    // 0x83127CD0
    void SetSrcNumSamples(int numSamples)
    {
        mSrcNumSamples = numSamples;
    }

    // 0x83127CE0
    void SetSrcNumChannels(int numChannels)
    {
        mSrcNumChannels = static_cast<unsigned char>(numChannels);
    }

    // 0x83127CF0
    void SetSrcSampleRate(float sampleRate)
    {
        mSrcSampleRate = sampleRate;
    }

    // 0x83127D00
    double GetTime()
    {
        return mCurrentMixTime;
    }

    // 0x83127D10
    float GetOutputSampleRate()
    {
        return mpMixerExecuteParams->outputSampleRate;
    }

    // 0x83127D28
    unsigned int GetCpuCycles()
    {
        return mMixerCpuCycles;
    }

private:
    VoiceListNode *GetNextVoiceListNode(int voiceIndex);

    Voice *LoadVoice(VoiceListNode *pVoiceListNode);

    void LoadPlugIn(PlugInLocationDesc *pPlugInLocationDesc, PlugIn *pPlugIn, int (**ppPreProcessFn)(PlugIn *, Mixer *, bool, int), BufferStatus (**ppProcessFn)(PlugIn *, Mixer *, bool), unsigned int *pSpuCodeAddr);

    void SaveVoice(VoiceListNode *pVoiceListNode);

    BufferStatus HandleBufferStatusUnavailable(Voice *pVoice, PlugIn *pPlugIn, int numSamples);

    BufferStatus ProcessInputPlugIns(PlugInLocationDesc *pPlugInLocationDesc, VoiceListNode *pVoiceListNode, Voice *pVoice);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_MIXER_H
