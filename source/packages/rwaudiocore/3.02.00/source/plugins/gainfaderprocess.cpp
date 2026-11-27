// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::GainFader: the gain fader plug-in's processing (the tool-side description is in
/// gainfadertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, gainfaderprocess.cpp:28); the
/// names of the locals are reconstructions.

#include <xtl.h>
#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "../cmn/gainvector.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Applies the fade to the mixer's source buffer in place: starts a requested fade (from the current gain),
         waits for its start time (a start time in the past starts it at once, one whose end has passed is dropped),
         builds the frame's gain envelope with the fade type's curve in the destination buffer, which serves as
         scratch, and multiplies every channel by it. Outside a fade the last gain is applied (nothing at unity).
  \param pPlugIn  The GainFader plug-in.
  \param pMixer   The mixer.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x8315C9C8
BufferStatus GainFader::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    GainFader *pThis = static_cast<GainFader *>(pPlugIn);
    float sampleRate = pMixer->GetOutputSampleRate();

    // Take the newest request: the fade starts from wherever the gain is now.
    if (pThis->mUnservicedRequest == 1)
    {
        pThis->mStartGain = pThis->mLastGain;
        pThis->mFadeTime = pThis->mLastRequest.fadeTime;
        pThis->mStartTime = pThis->mLastRequest.startTime;
        pThis->mFadeType = static_cast<unsigned char>(pThis->mLastRequest.fadeType);
        pThis->mEndGain = pThis->mLastRequest.endGain;
        pThis->mFadeSamplesTotal = static_cast<int>(pThis->mFadeTime * sampleRate);
        if (pThis->mFadeSamplesTotal <= 0)
        {
            pThis->mFadeSamplesTotal = 1;
        }
        pThis->mFadeState = FADESTATE_PENDING;
        pThis->mUnservicedRequest = 0;
    }

    // Start the fade once its start time falls in this frame; mCurrentFadeSample is negative until then.
    if (pThis->mFadeState == FADESTATE_PENDING)
    {
        double timeToStart = 0.0;
        if (pThis->mStartTime != 0.0)
        {
            timeToStart = pThis->mStartTime - pMixer->GetTime();
        }
        int samplesToStart = static_cast<int>(sampleRate * timeToStart);
        if (samplesToStart < MIXER_FRAME_SIZE)
        {
            pThis->mCurrentFadeSample = -samplesToStart;
            if (pThis->mCurrentFadeSample <= pThis->mFadeSamplesTotal - 1)
            {
                // Late: start from the beginning.
                if (pThis->mCurrentFadeSample > 0)
                {
                    pThis->mCurrentFadeSample = 0;
                }
                pThis->mFadeState = FADESTATE_FADING;
            }
            else
            {
                // The whole fade lies in the past.
                pThis->mFadeState = FADESTATE_FINISHED;
            }
        }
    }

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    float *pFadeGainVector = pMixer->GetDstSampleBuffer()->LockChannel(0);

    if (pThis->mFadeState == FADESTATE_FINISHED || pThis->mFadeState == FADESTATE_PENDING)
    {
        if (pThis->mLastGain == 1.0f)
        {
            return BUFFERSTATUS_AVAILABLE;
        }
        for (int sample = 0; sample < MIXER_FRAME_SIZE; ++sample)
        {
            pFadeGainVector[sample] = pThis->mLastGain;
        }
    }
    else
    {
        if (pThis->mFadeType == FADETYPE_LINEARAMPLITUDE)
        {
            GainVectorLinearAmplitude(pFadeGainVector, MIXER_FRAME_SIZE, pThis->mStartGain, pThis->mEndGain,
                                      pThis->mCurrentFadeSample, pThis->mFadeSamplesTotal);
        }
        else if (pThis->mFadeType == FADETYPE_LINEARPOWER)
        {
            GainVectorLinearPower(pFadeGainVector, MIXER_FRAME_SIZE, pThis->mStartGain, pThis->mEndGain,
                                  pThis->mCurrentFadeSample, pThis->mFadeSamplesTotal);
        }
        else
        {
            GainVectorSine(pFadeGainVector, MIXER_FRAME_SIZE, pThis->mStartGain, pThis->mEndGain,
                           pThis->mCurrentFadeSample, pThis->mFadeSamplesTotal);
        }

        pThis->mCurrentFadeSample += MIXER_FRAME_SIZE;
        if (pThis->mCurrentFadeSample >= pThis->mFadeSamplesTotal)
        {
            pThis->mFadeState = FADESTATE_FINISHED;
        }
    }

    const __vector4 *pGainVec = reinterpret_cast<const __vector4 *>(pFadeGainVector);
    for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetInputChannels()); ++channel)
    {
        __vector4 *pSampleVec = reinterpret_cast<__vector4 *>(pSrcSampleBuffer->LockChannel(channel));
        // Four vectors (16 samples) per pass.
        for (int i = 0; i < MIXER_FRAME_SIZE / 4; i += 4)
        {
            pSampleVec[i] = __vmulfp(pGainVec[i], pSampleVec[i]);
            pSampleVec[i + 1] = __vmulfp(pGainVec[i + 1], pSampleVec[i + 1]);
            pSampleVec[i + 2] = __vmulfp(pGainVec[i + 2], pSampleVec[i + 2]);
            pSampleVec[i + 3] = __vmulfp(pGainVec[i + 3], pSampleVec[i + 3]);
        }
        pSrcSampleBuffer->UnlockChannel(channel);
    }

    pThis->mLastGain = pFadeGainVector[MIXER_FRAME_SIZE - 1];
    pThis->mAttribute[ATTRIBUTE_GETCURRENTGAIN].f32 = pThis->mLastGain;
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
