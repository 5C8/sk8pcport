// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Rechannel: the rechannel plug-in's processing (folds the source to the voice's channel count).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB file list (rwaudiocore 4.04.00), the code follows EAAudioCore's
/// rechannelprocess.cpp (without its assert and the channel unlocks).

#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/rechannelgainwrite.h"

namespace rw {
namespace audio {
namespace core {

/// Most channels a sample buffer has.
#define RECHANNEL_MAX_CHANNELS 6

/**
  \brief Asks the source for as many samples as the mixer wants.
  \param pPlugIn                 Not used.
  \param pMixer                  Not used.
  \param discontinuity           Not used.
  \param outputSamplesRequested  The number of samples the mixer wants.
  \return                        outputSamplesRequested.
*/
// 0x83160828
int Rechannel::PreProcess(PlugIn *, Mixer *, bool, int outputSamplesRequested)
{
    return outputSamplesRequested;
}

/**
  \brief Folds the source to the plug-in's output channel count (up or down, with ReChannelGainWrite at unity gain)
  when the counts differ, then swaps the buffers and passes the new count on. A frame of zero samples sets the input
  channel count.
  \param pPlugIn  The rechannel plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83160830
BufferStatus Rechannel::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Rechannel *pThis = static_cast<Rechannel *>(pPlugIn);
    unsigned int numSamples = static_cast<unsigned int>(pMixer->GetSrcNumSamples());
    unsigned int numChannels = static_cast<unsigned int>(pMixer->GetSrcNumChannels());

    if (numSamples == 0)
        pThis->SetInputChannels(static_cast<unsigned char>(numChannels));

    if (numChannels == static_cast<unsigned int>(pThis->GetOutputChannels()))
        return BUFFERSTATUS_AVAILABLE;

    if (numSamples)
    {
        float *pSrcPointers[RECHANNEL_MAX_CHANNELS];
        float *pDstPointers[RECHANNEL_MAX_CHANNELS];
        SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
        SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

        // Channels beyond RECHANNEL_MAX_CHANNELS are dropped.
        unsigned int numChannelsTemp = numChannels;
        if (numChannelsTemp > RECHANNEL_MAX_CHANNELS)
            numChannelsTemp = RECHANNEL_MAX_CHANNELS;

        for (unsigned int i = 0; i < numChannelsTemp; i++)
            pSrcPointers[i] = pSrcSampleBuffer->LockChannel(i);

        for (unsigned int i = 0; i < static_cast<unsigned int>(pThis->GetOutputChannels()); i++)
            pDstPointers[i] = pDstSampleBuffer->LockChannel(i);

        ReChannelGainWrite(pDstPointers, pSrcPointers, 1.0f, static_cast<unsigned int>(pThis->GetOutputChannels()),
            numChannels, numSamples);
    }

    pMixer->SwapBuffers();
    pMixer->SetSrcNumChannels(pThis->GetOutputChannels());
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
