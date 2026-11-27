// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pause: the pause plug-in's pre-processing (how many samples to ask the source for) and
/// processing (the gain ramps into and out of the pause).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB file list (rwaudiocore 4.04.00), the code from the binary (the newer
/// EAAudioCore Pause is a different design).

#include "rw/audio/core/plugins/pause.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Decides how many samples the source plug-ins are asked for. Unpaused, all of them (a ramp up of
  PAUSE_RAMP_SAMPLES starts when the plug-in was pausing or paused). Paused, only the rest of the ramp down (starting
  one when the plug-in was playing), then none. On a discontinuity the requested state takes effect at once.
  \param pPlugIn                 The pause plug-in.
  \param pMixer                  The mixer running the voice.
  \param discontinuity           True on the first frame after a discontinuity.
  \param outputSamplesRequested  The number of samples the mixer wants.
  \return                        The number of samples to ask the source for.
*/
// 0x83160038
int Pause::PreProcess(PlugIn *pPlugIn, Mixer *, bool discontinuity, int outputSamplesRequested)
{
    Pause *pThis = static_cast<Pause *>(pPlugIn);
    pThis->mOutputSamplesRequested = static_cast<unsigned short>(outputSamplesRequested);

    if (discontinuity || pThis->mDiscontinuity)
    {
        pThis->mDiscontinuity = true;

        // No ramp across a discontinuity.
        if (pThis->mAttribute[ATTRIBUTE_SETPAUSECONTROL].f32 == PAUSECONTROL_PAUSED)
        {
            pThis->mPauseState = STATE_PAUSED;
            pThis->mSamplesRemainingUntilStateChange = 0;
        }
        else if (pThis->mAttribute[ATTRIBUTE_SETPAUSECONTROL].f32 == PAUSECONTROL_UNPAUSED)
        {
            pThis->mPauseState = STATE_UNPAUSED;
            pThis->mSamplesRemainingUntilStateChange = 0;
        }
    }

    if (pThis->mAttribute[ATTRIBUTE_SETPAUSECONTROL].f32 == PAUSECONTROL_UNPAUSED)
    {
        if (pThis->mPauseState == STATE_PAUSED || pThis->mPauseState == STATE_PAUSING)
            pThis->mSamplesRemainingUntilStateChange = PAUSE_RAMP_SAMPLES;

        return outputSamplesRequested;
    }

    switch (pThis->mPauseState)
    {
    case STATE_PAUSED:
        return 0;

    case STATE_UNPAUSED:
    case STATE_UNPAUSING:
        // Start the ramp down.
        pThis->mSamplesRemainingUntilStateChange = PAUSE_RAMP_SAMPLES;
        // fall through

    case STATE_PAUSING:
    {
        // Only the rest of the ramp.
        int samples = pThis->mSamplesRemainingUntilStateChange;
        if (samples > outputSamplesRequested)
            samples = outputSamplesRequested;

        pThis->mOutputSamplesRequested = static_cast<unsigned short>(samples);
        return samples;
    }

    default:
        return 0;
    }
}

/**
  \brief Applies the pause. Fully paused, the source buffer is cleared and the mixer told how many samples it holds;
  fully unpaused, the signal passes. Otherwise the gain ramps (by the remaining ramp length) towards 1 or 0 over the
  first samples of the frame and the rest is copied, then the buffers are swapped.
  \param pPlugIn  The pause plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83160130
BufferStatus Pause::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Pause *pThis = static_cast<Pause *>(pPlugIn);
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();

    if (pThis->mAttribute[ATTRIBUTE_SETPAUSECONTROL].f32 == PAUSECONTROL_PAUSED && pThis->mPauseState == STATE_PAUSED)
    {
        // Paused: silence.
        pMixer->SetSrcNumSamples(pThis->mOutputSamplesRequested);
        for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); channel++)
            MemSet(pSrcSampleBuffer->LockChannel(channel), 0, pThis->mOutputSamplesRequested * sizeof(float));

        return BUFFERSTATUS_AVAILABLE;
    }

    pThis->mDiscontinuity = false;

    if (pThis->mAttribute[ATTRIBUTE_SETPAUSECONTROL].f32 == PAUSECONTROL_UNPAUSED
        && pThis->mPauseState == STATE_UNPAUSED)
        return BUFFERSTATUS_AVAILABLE;

    unsigned int rampSamples = pThis->mSamplesRemainingUntilStateChange;
    unsigned int numSamples = pMixer->GetSrcNumSamples();
    float gainIncrement;

    if (pThis->mAttribute[ATTRIBUTE_SETPAUSECONTROL].f32 == PAUSECONTROL_UNPAUSED)
    {
        // Ramp up; unpaused once the ramp ends in this frame.
        pThis->mPauseState = STATE_UNPAUSED;
        if (rampSamples > numSamples)
        {
            pThis->mPauseState = STATE_UNPAUSING;
            rampSamples = numSamples;
        }

        gainIncrement = (1.0f - pThis->mGain) / static_cast<float>(pThis->mSamplesRemainingUntilStateChange);
    }
    else
    {
        // Ramp down; paused once the ramp ends in this frame.
        pThis->mPauseState = STATE_PAUSED;
        if (rampSamples > numSamples)
        {
            pThis->mPauseState = STATE_PAUSING;
            rampSamples = numSamples;
        }

        gainIncrement = (pThis->mGain * -1.0f) / static_cast<float>(pThis->mSamplesRemainingUntilStateChange);
    }

    // The gain reached (the binary's initial value is only stored when there are no channels).
    float gain = 2.0f;

    for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); channel++)
    {
        float *pSrc = pSrcSampleBuffer->LockChannel(channel);
        float *pDst = pDstSampleBuffer->LockChannel(channel);

        gain = pThis->mGain;
        unsigned int i;
        for (i = 0; i < rampSamples; i++)
        {
            *pDst++ = *pSrc++ * gain;
            gain += gainIncrement;
        }

        for (i = 0; i < numSamples - rampSamples; i++)
            *pDst++ = *pSrc++;
    }

    pThis->mSamplesRemainingUntilStateChange =
        static_cast<unsigned char>(pThis->mSamplesRemainingUntilStateChange - rampSamples);

    if (pThis->mPauseState == STATE_UNPAUSED)
        pThis->mGain = 1.0f;
    else if (pThis->mPauseState == STATE_PAUSED)
        pThis->mGain = 0.0f;
    else
        pThis->mGain = gain;

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
