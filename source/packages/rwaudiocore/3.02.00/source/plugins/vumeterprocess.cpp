// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::VuMeter: the VU meter plug-in's processing: running RMS and peak levels per block of
/// mBlockSamples samples, the largest peak ever seen, published as attributes for the speakers of the channel
/// configuration.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the functions' order come from the Skate 2 PDB and the Skate It DWARF (rwaudiocore 4.04.00,
/// vumeterprocess.cpp:35-359).

#include <math.h>
#include "rw/audio/core/plugins/vumeter.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Finishes a channel's block: its peak becomes the peak level and the root of the mean square the RMS level.
  \param channel  The channel.
*/
// 0x831634D0
void VuMeter::CalculateLevels(int channel)
{
    mPeakLevel[channel] = mPeakCollected[channel];
    mRMSCollected[channel] /= mBlockSamples;
    mRMSLevel[channel] = sqrtf(mRMSCollected[channel]);
}

/**
  \brief Publishes the levels as the attributes of the speakers of the channel configuration (mono: centre; stereo:
  front left and right; quad: front and rear left and right; else the six channels in attribute order).
*/
// 0x83163528
void VuMeter::UpdateAttributes()
{
    unsigned int numChannels = GetOutputChannels();
    if (numChannels == 1)
    {
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_CENTER].f32 = mMaxPeakLevel[0];
        mAttribute[ATTRIBUTE_GETPEAK_CENTER].f32 = mPeakLevel[0];
        mAttribute[ATTRIBUTE_GETRMS_CENTER].f32 = mRMSLevel[0];
    }
    else if (numChannels == 2)
    {
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_FRONTLEFT].f32 = mMaxPeakLevel[0];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_FRONTRIGHT].f32 = mMaxPeakLevel[1];
        mAttribute[ATTRIBUTE_GETPEAK_FRONTLEFT].f32 = mPeakLevel[0];
        mAttribute[ATTRIBUTE_GETPEAK_FRONTRIGHT].f32 = mPeakLevel[1];
        mAttribute[ATTRIBUTE_GETRMS_FRONTLEFT].f32 = mRMSLevel[0];
        mAttribute[ATTRIBUTE_GETRMS_FRONTRIGHT].f32 = mRMSLevel[1];
    }
    else if (numChannels == 4)
    {
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_FRONTLEFT].f32 = mMaxPeakLevel[0];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_FRONTRIGHT].f32 = mMaxPeakLevel[1];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_REARLEFT].f32 = mMaxPeakLevel[2];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_REARRIGHT].f32 = mMaxPeakLevel[3];
        mAttribute[ATTRIBUTE_GETPEAK_FRONTLEFT].f32 = mPeakLevel[0];
        mAttribute[ATTRIBUTE_GETPEAK_FRONTRIGHT].f32 = mPeakLevel[1];
        mAttribute[ATTRIBUTE_GETPEAK_REARLEFT].f32 = mPeakLevel[2];
        mAttribute[ATTRIBUTE_GETPEAK_REARRIGHT].f32 = mPeakLevel[3];
        mAttribute[ATTRIBUTE_GETRMS_FRONTLEFT].f32 = mRMSLevel[0];
        mAttribute[ATTRIBUTE_GETRMS_FRONTRIGHT].f32 = mRMSLevel[1];
        mAttribute[ATTRIBUTE_GETRMS_REARLEFT].f32 = mRMSLevel[2];
        mAttribute[ATTRIBUTE_GETRMS_REARRIGHT].f32 = mRMSLevel[3];
    }
    else
    {
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_FRONTLEFT].f32 = mMaxPeakLevel[0];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_CENTER].f32 = mMaxPeakLevel[1];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_FRONTRIGHT].f32 = mMaxPeakLevel[2];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_REARLEFT].f32 = mMaxPeakLevel[3];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_REARRIGHT].f32 = mMaxPeakLevel[4];
        mAttribute[ATTRIBUTE_GETLARGESTPEAK_LFE].f32 = mMaxPeakLevel[5];
        mAttribute[ATTRIBUTE_GETPEAK_FRONTLEFT].f32 = mPeakLevel[0];
        mAttribute[ATTRIBUTE_GETPEAK_CENTER].f32 = mPeakLevel[1];
        mAttribute[ATTRIBUTE_GETPEAK_FRONTRIGHT].f32 = mPeakLevel[2];
        mAttribute[ATTRIBUTE_GETPEAK_REARLEFT].f32 = mPeakLevel[3];
        mAttribute[ATTRIBUTE_GETPEAK_REARRIGHT].f32 = mPeakLevel[4];
        mAttribute[ATTRIBUTE_GETPEAK_LFE].f32 = mPeakLevel[5];
        mAttribute[ATTRIBUTE_GETRMS_FRONTLEFT].f32 = mRMSLevel[0];
        mAttribute[ATTRIBUTE_GETRMS_CENTER].f32 = mRMSLevel[1];
        mAttribute[ATTRIBUTE_GETRMS_FRONTRIGHT].f32 = mRMSLevel[2];
        mAttribute[ATTRIBUTE_GETRMS_REARLEFT].f32 = mRMSLevel[3];
        mAttribute[ATTRIBUTE_GETRMS_REARRIGHT].f32 = mRMSLevel[4];
        mAttribute[ATTRIBUTE_GETRMS_LFE].f32 = mRMSLevel[5];
    }
}

/**
  \brief Collects the peak (absolute value) and sum of squares of each channel's samples, four at a time where the
  block allows, finishing a block's levels every mBlockSamples samples. Every channel starts at the same position in
  the block.
  \param pSrcSampleBuffer  The samples.
  \param inputNumSamples   Number of samples in each channel.
*/
// 0x83176208
void VuMeter::UpdateRunningPeakandRMS(SampleBuffer *pSrcSampleBuffer, int inputNumSamples)
{
    int numChannels = GetOutputChannels();
    int curBlockSamples = 0;

    for (int channel = 0; channel < numChannels; channel++)
    {
        curBlockSamples = mCurBlockSamples;

        float *pSrc = pSrcSampleBuffer->LockChannel(channel);
        float *pSrcEnd = pSrc + inputNumSamples;

        while (pSrc < pSrcEnd)
        {
            // Up to the end of the block or of the samples, in groups of four.
            int samplesLeft = pSrcEnd - pSrc;
            int samplesToProcess = mBlockSamples - curBlockSamples;
            if (samplesToProcess > samplesLeft)
                samplesToProcess = samplesLeft;
            samplesToProcess &= ~3;

            if (samplesToProcess != 0)
            {
                for (int i = 0; i < samplesToProcess; i += 4)
                {
                    float abs0 = pSrc[0] > 0.0f ? pSrc[0] : pSrc[0] * -1.0f;
                    float abs1 = pSrc[1] > 0.0f ? pSrc[1] : pSrc[1] * -1.0f;
                    float abs2 = pSrc[2] > 0.0f ? pSrc[2] : pSrc[2] * -1.0f;
                    float abs3 = pSrc[3] > 0.0f ? pSrc[3] : pSrc[3] * -1.0f;

                    if (mPeakCollected[channel] < abs0)
                        mPeakCollected[channel] = abs0;
                    if (mPeakCollected[channel] < abs1)
                        mPeakCollected[channel] = abs1;
                    if (mPeakCollected[channel] < abs2)
                        mPeakCollected[channel] = abs2;
                    if (mPeakCollected[channel] < abs3)
                        mPeakCollected[channel] = abs3;

                    if (mMaxPeakLevel[channel] < mPeakCollected[channel])
                        mMaxPeakLevel[channel] = mPeakCollected[channel];

                    mRMSCollected[channel] += pSrc[0] * pSrc[0];
                    mRMSCollected[channel] += pSrc[1] * pSrc[1];
                    mRMSCollected[channel] += pSrc[2] * pSrc[2];
                    mRMSCollected[channel] += pSrc[3] * pSrc[3];

                    pSrc += 4;
                    curBlockSamples += 4;
                }
            }
            else
            {
                // Fewer than four samples to the end of the block or of the samples: one at a time.
                float abs0 = pSrc[0] > 0.0f ? pSrc[0] : pSrc[0] * -1.0f;

                if (mPeakCollected[channel] < abs0)
                    mPeakCollected[channel] = abs0;
                if (mMaxPeakLevel[channel] < abs0)
                    mMaxPeakLevel[channel] = abs0;

                curBlockSamples++;
                mRMSCollected[channel] += pSrc[0] * pSrc[0];
                pSrc++;
            }

            if (curBlockSamples >= mBlockSamples)
            {
                curBlockSamples = 0;
                CalculateLevels(channel);
                ResetCollectedData(channel);
            }
        }
    }

    mCurBlockSamples = curBlockSamples;
}

/**
  \brief Measures the mixer's source buffer (passed through unchanged) and publishes the levels; tells the timer client
  that the levels are current.
  \param pPlugIn  The VU meter.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83176458
BufferStatus VuMeter::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    VuMeter *pThis = static_cast<VuMeter *>(pPlugIn);

    pThis->UpdateRunningPeakandRMS(pMixer->GetSrcSampleBuffer(), MIXER_FRAME_SIZE);
    pThis->UpdateAttributes();
    pThis->mUpdateAvailable = 1;
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
