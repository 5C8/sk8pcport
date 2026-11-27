// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::RawPuller2: the raw data puller plug-in's processing (pulls each frame's samples from the user
/// callback).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name is a reconstruction (UNPROVEN, see rawpuller2.cpp).

#include "rw/audio/core/plugins/rawpuller2.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// The callback's destination, one block of samples per channel (file static: .bss 0x8459D380, 0x3000 bytes, no
/// symbol; six channels of 512 samples).
static float sPullBuffer[6 * 512];

/**
  \brief Notes how many samples the mixer wants (the callback is asked for them in Process).
  \param pPlugIn                 The puller plug-in.
  \param pMixer                  The mixer running the voice.
  \param discontinuity           Not used.
  \param outputSamplesRequested  The number of samples the mixer wants.
  \return                        0.
*/
// 0x83160668
int RawPuller2::PreProcess(PlugIn *pPlugIn, Mixer *, bool, int outputSamplesRequested)
{
    RawPuller2 *pThis = static_cast<RawPuller2 *>(pPlugIn);
    pThis->mSamplesRequested = outputSamplesRequested;
    return 0;
}

/**
  \brief Pulls the requested samples from the user callback into the voice's buffer. A changed format only passes
  the new channel count and sample rate to the mixer (no samples this frame).
  \param pPlugIn  The puller plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE, or BUFFERSTATUS_UNAVAILABLE when not playing or the callback had no data.
*/
// 0x83160678
BufferStatus RawPuller2::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    RawPuller2 *pThis = static_cast<RawPuller2 *>(pPlugIn);

    if (!pThis->mpPullCallback)
        return BUFFERSTATUS_UNAVAILABLE;

    unsigned int numChannels = pThis->mPlayNumChannels;

    if (pThis->mFormatChanged)
    {
        pMixer->SetSrcNumChannels(numChannels);
        pMixer->SetSrcNumSamples(0);
        pMixer->SetSrcSampleRate(pThis->mPlaySampleRate);
        pThis->mFormatChanged = false;
        return BUFFERSTATUS_AVAILABLE;
    }

    float pitch = pMixer->GetPitch();
    pMixer->SwapBuffers();
    pMixer->SetSrcNumChannels(numChannels);
    pMixer->SetSrcNumSamples(pThis->mSamplesRequested);
    pMixer->SetSrcSampleRate(pThis->mPlaySampleRate);

    if (!pThis->mpPullCallback(pThis->mSamplesRequested, sPullBuffer, pitch, pThis->mpContext))
        return BUFFERSTATUS_UNAVAILABLE;

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    for (unsigned int channel = 0; channel < numChannels; channel++)
    {
        MemCpy(pSrcSampleBuffer->LockChannel(channel), sPullBuffer + pThis->mSamplesRequested * channel,
            pThis->mSamplesRequested * sizeof(float));
    }

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
