// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SinePlayer: the sine player plug-in's processing (the tool-side description is in
/// sineplayertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, sineplayerprocess.cpp:26).

#include <math.h>
#include "rw/audio/core/plugins/sineplayer.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/private/pbase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Notes how many samples the mixer wants from this source plug-in.
  \param pPlugIn                 The sine player.
  \param outputSamplesRequested  Samples to generate in Process.
  \return                        0: a source plug-in needs no input.
*/
// 0x83161C08
int SinePlayer::PreProcess(PlugIn *pPlugIn, Mixer *, bool, int outputSamplesRequested)
{
    SinePlayer *pThis = static_cast<SinePlayer *>(pPlugIn);
    pThis->mOutputSamplesRequested = outputSamplesRequested;
    return 0;
}

/**
  \brief Generates the sine wave (peak 1.0) at the frequency attribute into every output channel, silence before
  the start time (sample accurate), and swaps the mixer's buffers.
  \param pPlugIn  The sine player.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_UNAVAILABLE while stopped, else BUFFERSTATUS_AVAILABLE.
*/
// 0x83161C18
BufferStatus SinePlayer::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    SinePlayer *pThis = static_cast<SinePlayer *>(pPlugIn);
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    pMixer->SetSrcNumSamples(pThis->mOutputSamplesRequested);
    pMixer->SetSrcNumChannels(pThis->GetOutputChannels());
    pMixer->SetSrcSampleRate(pMixer->GetOutputSampleRate());

    if (!pThis->mPlaying)
        return BUFFERSTATUS_UNAVAILABLE;

    // Phase step per output sample, including any pitch shift of the voice.
    float twoPi = 2.0f * PI;
    float increment = pMixer->GetPitch() / pMixer->GetOutputSampleRate() * pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 *
        twoPi;

    for (int i = 0; i < pThis->mOutputSamplesRequested; i++)
    {
        double startTime = pMixer->GetTime() + static_cast<float>(i) * (1.0f / pMixer->GetOutputSampleRate());

        if (startTime >= pThis->mStartTime)
        {
            for (unsigned int j = 0; j < static_cast<unsigned int>(pThis->GetOutputChannels()); j++)
            {
                float *pDst = pDstSampleBuffer->LockChannel(j);
                pDst[i] = static_cast<float>(sin(pThis->mAngle));
            }
        }
        else
        {
            for (unsigned int j = 0; j < static_cast<unsigned int>(pThis->GetOutputChannels()); j++)
            {
                float *pDst = pDstSampleBuffer->LockChannel(j);
                pDst[i] = 0.0f;
            }
        }

        pThis->mAngle += increment;
        if (pThis->mAngle >= twoPi)
            pThis->mAngle -= twoPi;
    }

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
