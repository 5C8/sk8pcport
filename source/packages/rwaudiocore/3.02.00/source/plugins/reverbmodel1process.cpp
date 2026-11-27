// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbModel1: the algorithmic reverb plug-in's comb gains, decay and processing (six comb
/// filters summed into one channel, then fanned out to the output channels through the all-passes).
/// CalculateG2Values is in reverbmodel1shared.cpp here (see there).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// following EAAudioCore's reverbmodel1process.cpp (reverbmodel1process.cpp:403-692 in the Skate 2 PDB); its G1 tables
/// are defined in reverbmodel1.cpp here (see there). GetPlugInDescToolSide, which the address run places after
/// CalculateG2Values, is in reverbmodel1toolside.cpp (tool-side code goes there, as for every plug-in).

#include <math.h>
#include "rw/audio/core/plugins/reverbmodel1.h"
#include "rw/audio/core/channel.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/stackallocator.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Determines the comb low-pass poles (G1): interpolates a G1 table for the sample rate between the two
  nearest G1_SAMPLERATES tables, then each comb's pole at its distance from that table. When the brightness changed
  it is limited to just above the largest pole, the poles are divided by it, and the comb filters and delay lines are
  cleared.
  \param combG1Values  Receives the NUMBER_OF_COMBS poles.
  \param sampleRate    The mixer sample rate.
  \return              1.
*/
// 0x83174798
int ReverbModel1::CalculateG1Values(float *combG1Values, float sampleRate)
{
    float workingSampleRate;

    // Construct a working table of sample rate versus G1 values.
    if (sampleRate >= G1_SAMPLERATES[2])
        workingSampleRate = G1_SAMPLERATES[2];    // 50 kHz
    else if (sampleRate <= G1_SAMPLERATES[0])
        workingSampleRate = G1_SAMPLERATES[0];    // 10 kHz
    else
        workingSampleRate = sampleRate;

    // Determine the table interpolation weights.
    float lowSideWeight;
    float highSideWeight;
    float deltaHighLow;
    int region;
    if (workingSampleRate <= G1_SAMPLERATES[1])
    {
        // 10K <= workingSampleRate <= 25K
        region = 0;
        deltaHighLow = G1_SAMPLERATES[1] - G1_SAMPLERATES[0];
        lowSideWeight = (G1_SAMPLERATES[1] - workingSampleRate) / deltaHighLow;
        highSideWeight = 1.0f - lowSideWeight;
    }
    else
    {
        // 25K < workingSampleRate <= 50K
        region = 1;
        deltaHighLow = G1_SAMPLERATES[2] - G1_SAMPLERATES[1];
        lowSideWeight = (G1_SAMPLERATES[2] - workingSampleRate) / deltaHighLow;
        highSideWeight = 1.0f - lowSideWeight;
    }

    // Interpolate a table for the actual sample rate.
    float g1Values[2][9] = { 0.0f };

    for (int i = 0; i < 9; i++)
    {
        g1Values[0][i] = mG1Values[0][0][i];
        g1Values[1][i] = lowSideWeight * mG1Values[region][1][i] + highSideWeight * mG1Values[region + 1][1][i];
    }

    // Interpolate within it to get the pole for each comb's distance.
    for (int i = 0; i < NUMBER_OF_COMBS; i++)
    {
        float currentDistance = mCombDistances[i];

        int index = 0;
        int valueFound = 0;
        while (!valueFound)
        {
            index++;
            if (currentDistance <= g1Values[0][index])
                valueFound = 1;
        }

        deltaHighLow = g1Values[0][1] - g1Values[0][0];
        lowSideWeight = (g1Values[0][index] - currentDistance) / deltaHighLow;
        highSideWeight = 1.0f - lowSideWeight;

        combG1Values[i] = lowSideWeight * g1Values[1][index - 1] + highSideWeight * g1Values[1][index];
    }

    if (mAttribute[ATTRIBUTE_SETBRIGHTNESS].f32 != mLastBrightness)
    {
        // The poles range from 0 to below 1; a brightness above the largest pole keeps them below 1 (and the
        // division safe).
        float minBrightness = combG1Values[NUMBER_OF_COMBS - 1] + 0.001f;
        if (mAttribute[ATTRIBUTE_SETBRIGHTNESS].f32 < minBrightness)
            mAttribute[ATTRIBUTE_SETBRIGHTNESS].f32 = minBrightness;

        for (int i = 0; i < NUMBER_OF_COMBS; i++)
        {
            CombFilter::CombFilterResetFunc(&mCombFilter[i]);

            // + 1 is for the M+1 sample we read.
            mCombDelayLine[i].Resize(mCombDelays[i] + 1 + COMBBUFFEREXCESS);
            mCombDelayLine[i].Reset(mCombDelays[i] + 1);

            combG1Values[i] = combG1Values[i] / mAttribute[ATTRIBUTE_SETBRIGHTNESS].f32;
        }
    }

    return 1;
}

/**
  \brief Reports the reverb's decay to the voice: the worst-case comb decay (largest feedback gain with the longest
  delay) plus the worst-case all-pass decay, each m - 10 m / log10(g) samples. The latency stays 0 (the comb delays
  are part of the reverb).
*/
// 0x831749D0
void ReverbModel1::UpdateLatencyAndDecay()
{
    // Comb: the largest feedback gain is the shortest comb's, the longest delay the last comb's.
    float g_comb_max = mCombG2Values[0];
    float m_comb_max = static_cast<float>(mCombDelays[NUMBER_OF_COMBS - 1]);
    float Td_comb_max = m_comb_max - (10.0f * m_comb_max / log10f(g_comb_max));

    // All-pass: the largest gain and the largest delay of the channel configuration.
    float g_allpass_max = 0.0f;
    for (int i = 0; i < mNumAllpasses; i++)
    {
        if (mAllPassGains[i] > g_allpass_max)
            g_allpass_max = mAllPassGains[i];
    }

    int m_allpass_maxTemp = 0;
    for (int i = 0; i < mNumAllpasses; i++)
    {
        if (mAllPassDelays[i] > m_allpass_maxTemp)
            m_allpass_maxTemp = mAllPassDelays[i];
    }

    float m_allpass_max = static_cast<float>(m_allpass_maxTemp);
    float Td_allpass_max = m_allpass_max - (10.0f * m_allpass_max / log10f(g_allpass_max));

    SetDecay(Td_comb_max + Td_allpass_max);
}

/**
  \brief Reverberates the mixer's mono frame: the six combs are summed into channel 0, then the all-passes give the
  output channels (mono: one; stereo: right, then left; quad: right for both right channels, left for both left
  ones; 5.1: right, centre, left, the back channels copied from the front ones and the LFE silent). While the reverb
  is off the output is silence.
  \param pPlugIn  The reverb.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83182DC0
BufferStatus ReverbModel1::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    ReverbModel1 *pThis = static_cast<ReverbModel1 *>(pPlugIn);

    // Local buffer of the delay lines: 6 blocks of 32 samples for the crossfade, 10 for the full delay and 8 for
    // the zero delay.
    static const int bufferSize = 24 * 32;
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();
    StackMemoryHandle memHandle;
    pThis->GetSystem()->GetStackAllocator()->Alloc(&memHandle, bufferSize * sizeof(float));

    for (int i = 0; i < NUMBER_OF_COMBS; i++)
    {
        pThis->mCombFilter[i].InitFuncs();
        pThis->mCombDelayLine[i].SetFilter(&pThis->mCombFilter[i]);
        pThis->mCombDelayLine[i].SetLocalBuffer(static_cast<float *>(memHandle.pMem), bufferSize);
    }

    for (int i = 0; i < pThis->mNumAllpasses; i++)
    {
        pThis->mAllPassFilters[i].InitFuncs();
        pThis->mAllPassDelayLines[i].SetFilter(&pThis->mAllPassFilters[i]);
        pThis->mAllPassDelayLines[i].SetLocalBuffer(static_cast<float *>(memHandle.pMem), bufferSize);
    }

    if (pThis->mAttribute[ATTRIBUTE_SETREVERBTIME].f32 <= 0.0f)
    {
        // Off: silence.
        for (unsigned int i = 0; i < static_cast<unsigned int>(pThis->GetOutputChannels()); i++)
            MemSet(pSrcSampleBuffer->LockChannel(i), 0, MIXER_FRAME_SIZE * sizeof(float));
    }
    else
    {
        // The first comb overwrites the destination, the other five add to it (no clearing needed).
        pThis->mCombDelayLine[0].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
        for (int i = 1; i < NUMBER_OF_COMBS; i++)
            pThis->mCombDelayLine[i].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::ADD);

        // The comb sum (channel 0) is the all-passes' source. The all-passes are single channel too: each writes
        // channel 0 of the destination, which is copied out to its channels before the next one runs.
        pMixer->SwapBuffers();
        pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
        pDstSampleBuffer = pMixer->GetDstSampleBuffer();

        unsigned int outputChannels = pThis->GetOutputChannels();
        if (outputChannels == 1)
        {
            pThis->mAllPassDelayLines[0].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
        }
        else if (outputChannels == 2)
        {
            // Right, then left.
            pThis->mAllPassDelayLines[1].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_STEREO_FRONTRIGHT), pDstSampleBuffer->LockChannel(0),
                   MIXER_FRAME_SIZE * sizeof(float));

            pThis->mAllPassDelayLines[0].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
        }
        else if (outputChannels == 4)
        {
            // Right and back right.
            pThis->mAllPassDelayLines[1].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
            float *pMemCpySrc = pDstSampleBuffer->LockChannel(0);
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_QUAD_FRONTRIGHT), pMemCpySrc, MIXER_FRAME_SIZE * sizeof(float));
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_QUAD_BACKRIGHT), pMemCpySrc, MIXER_FRAME_SIZE * sizeof(float));

            // Left and back left.
            pThis->mAllPassDelayLines[0].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_QUAD_BACKLEFT), pDstSampleBuffer->LockChannel(CHANNELINDEX_QUAD_FRONTLEFT),
                   MIXER_FRAME_SIZE * sizeof(float));
        }
        else
        {
            // 5.1: right and back right.
            pThis->mAllPassDelayLines[2].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
            float *pMemCpySrc = pDstSampleBuffer->LockChannel(0);
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_5POINT1_FRONTRIGHT), pMemCpySrc, MIXER_FRAME_SIZE * sizeof(float));
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_5POINT1_BACKRIGHT), pMemCpySrc, MIXER_FRAME_SIZE * sizeof(float));

            // Centre.
            pThis->mAllPassDelayLines[1].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_5POINT1_FRONTCENTER), pDstSampleBuffer->LockChannel(0),
                   MIXER_FRAME_SIZE * sizeof(float));

            // Left and back left.
            pThis->mAllPassDelayLines[0].ApplyFilter(MIXER_FRAME_SIZE, pSrcSampleBuffer, pDstSampleBuffer, IFilter::OVERWRITE);
            MemCpy(pDstSampleBuffer->LockChannel(CHANNELINDEX_5POINT1_BACKLEFT), pDstSampleBuffer->LockChannel(CHANNELINDEX_5POINT1_FRONTLEFT),
                   MIXER_FRAME_SIZE * sizeof(float));

            // No reverb in the LFE.
            MemSet(pDstSampleBuffer->LockChannel(CHANNELINDEX_5POINT1_LFE), 0, MIXER_FRAME_SIZE * sizeof(float));
        }

        pMixer->SwapBuffers();
    }

    pThis->GetSystem()->GetStackAllocator()->Free(&memHandle);
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
